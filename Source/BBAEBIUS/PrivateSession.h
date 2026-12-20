#pragma once
#include "PrivateWire.h"
#include "PrivateSnapshot.h"

namespace Sand::Custom {
// Single-threaded protocol owner. A disposable connection index and a player's
// long-lived seat are deliberately different. Never trust a supplied actor ID.
struct Session {
    using Byte=Wire::Byte;
    using Op=Wire::Op;
    static constexpr int MaxLinks=MaxPlayers+4;
    static constexpr float Step=1.f/60.f;
    static_assert(Wire::MaxBody>=Snapshot::Capacity);

    // Full poses supersede stale poses, but an impact lasting one tick is
    // audible only once. Re-attach at most the last five skipped cue sets to
    // a recovering connection. Healthy peers still share one encoded frame.
    struct RecentCues {
        static constexpr int Size=5;
        int history[Size][MaxPlayers]{};
        int head=0;
        void remember(const int* cues){
            for(int i=0;i<MaxPlayers;++i)history[head][i]=cues[i];
            head=(head+1)%Size;
        }
        void merge(int* output,const int* now,int skipped)const{
            for(int i=0;i<MaxPlayers;++i){
                output[i]=now[i];
                for(int k=1;k<=Size&&k<=skipped;++k)output[i]|=history[(head+Size-k)%Size][i];
            }
        }
    };
    struct Pipe {
        Wire::Stream rx,tx;
        int seat=-1;
        bool open=false,ending=false,received=false,flushAttempt=false;
        float idle=0,closing=0,tokens=180;
        int lagged=0;
        bool send(Op op,const Byte* payload=nullptr,int n=0){
            return open&&!ending&&tx.send(op,payload,n);
        }
    };
    Pipe links[MaxLinks]{};
    Room room{};
    Battle battle{};
    bool hosting=false,haveFrame=false;
    int local=-1;
    Fault failed=Fault::None;
    Error notice=Error::Ok;
    unsigned noticeSerial=0,revision=1,frames=0;
    // Host-local incarnations keep a pending kick bound to the person
    // originally selected, even if a new join reuses their seat number.
    unsigned generations[MaxPlayers]{};
    bool sameGuest(int seat,unsigned generation)const{
        return seat>0&&seat<MaxPlayers&&room.seats[seat].present&&generations[seat]==generation;
    }
    int sounds[MaxPlayers]{};
    int consume(int i){int cue=sounds[i];sounds[i]=0;return cue;}
    bool joined()const{return local>=0&&local<MaxPlayers&&room.seats[local].present;}
    bool fighting()const{return joined()&&haveFrame&&(room.stage==Stage::Playing||room.stage==Stage::Results);}

    // Only called on a fresh session.
    void host(unsigned pin,bool synchronize=false,Alias alias={}){
        hosting=true;local=0;room.open(synchronize);code=pin;
        if(alias.valid())room.seats[0].alias=alias;
    }
    bool attach(int index){
        if(index<0||index>=MaxLinks||links[index].open||(!hosting&&index!=0))return false;
        links[index]=Pipe{};links[index].open=true;
        return true;
    }
    void join(unsigned pin,Alias alias={}){
        attach(0);
        Byte p[4+Wire::NameBytes];Wire::put32(p,pin);Wire::writeName(p+4,alias);
        links[0].send(Op::Hello,p,sizeof p);
    }
    void detach(int index,Fault cause=Fault::Closed){
        auto& link=links[index];
        if(!link.open)return;
        if(hosting)vacate(link);
        else if(failed==Fault::None)failed=cause;
        link=Pipe{};
    }
    void reject(int index,Fault why){
        auto& link=links[index];
        if(!link.open||link.ending)return;
        if(!hosting){detach(index,why);return;}
        vacate(link);
        Byte value=Byte(why);
        link.send(Op::Reject,&value,1);
        link.ending=true;
    }
    Fault receive(int index,const Byte* bytes,int n){
        Pipe& link=links[index];
        if(!link.open||link.ending)return Fault::Closed;
        Fault result=!link.rx.append(bytes,n)?Fault::Overload:
            link.rx.parse([&](Op op,const Byte* p,int len){
                if((link.tokens-=1)<0)return Fault::Overload;
                Fault error=hosting?fromGuest(link,op,p,len):fromHost(op,p,len);
                if(error==Fault::None){link.idle=0;link.received=true;}
                return error;
            });
        if(result!=Fault::None)reject(index,result);
        return result;
    }

    Error command(Action what,int value=0){
        if(!joined())return alert(Error::Busy);
        if(hosting){
            const Error result=apply(0,what,value);
            return result==Error::Ok?result:alert(result);
        }
        if(what!=Action::Team&&what!=Action::Weapon&&what!=Action::Ready&&what!=Action::Prepared&&
           what!=Action::Character&&what!=Action::Variant)return alert(Error::Denied);
        if(value<0||value>255)return alert(Error::Invalid);
        Byte p[6]={Byte(what),Byte(value)};
        Wire::put32(p+2,revision);
        if(!links[0].send(Op::Action,p,6))failed=Fault::Overload;
        return Error::Ok;
    }

    void advance(float seconds,const Input& controls){
        if(failed!=Fault::None||!std::isfinite(seconds)||seconds<0)return;
        pulse+=seconds;
        for(int index=0;index<MaxLinks;++index){
            auto& link=links[index];
            if(!link.open)continue;
            if(link.ending){
                // receive/reject can run immediately before this update. Give
                // the transport its first write even after a long render stall.
                if(!link.tx.size()||(link.flushAttempt&&(link.closing+=seconds)>.5f))detach(index);
                else link.flushAttempt=true;
                continue;
            }
            if(!link.received)link.idle+=seconds;
            link.received=false;
            if(link.idle>(link.seat==-1?8.f:14.f)){detach(index,Fault::Timeout);continue;}
            link.tokens=fminf(180,link.tokens+seconds*130);
            if(pulse>=1&&link.seat>=0&&(!hosting||!dirty)&&!link.tx.size())link.send(Op::Pulse);
        }
        if(pulse>=1)pulse=0;
        if(!joined()||failed!=Fault::None)return;
        if(!hosting){
            if(room.stage==Stage::Playing&&haveFrame){
                inputWait+=seconds;
                if(inputWait>=Step-.0001f||controls.keys!=lastKeys||controls.returnOf){
                    Byte p[Wire::InputBytes];Wire::writeInput(p,controls,room.round);
                    if(!links[0].send(Op::Input,p,Wire::InputBytes))failed=Fault::Overload;
                    inputWait=0;lastKeys=controls.keys;
                }
            }
            return;
        }

        bool finalFrame=false;
        float dt=fminf(seconds,.2f);
        if(room.stage==Stage::Loading){
            if((loading+=seconds)>90.f){apply(0,Action::Cancel,0);alert(Error::NotReady);}
        }else if(room.stage==Stage::Countdown){
            room.tick(dt);
            if(room.stage==Stage::Playing){
                battle.start(room);
                clearRound();
                for(int i=0;i<MaxPlayers;++i)keys[i].current.yaw=room.seats[i].team?Tau*.5f:0;
                haveFrame=true;dirty=true;sendWait=1;
            }
        }else if(room.stage==Stage::Playing){
            keys[0].sample(Wire::clean(controls));
            for(auto& q:keys)q.expire(seconds);
            remainder+=dt;
            while(remainder+1.e-6f>=Step){
                Input accepted[MaxPlayers]{};
                for(int i=0;i<MaxPlayers;++i)accepted[i]=keys[i].next();
                battle.step(room,accepted,Step);
                remainder-=Step;
                for(int i=0;i<MaxPlayers;++i){
                    pending[i]|=battle.sounds[i];sounds[i]|=battle.sounds[i];
                }
                if(battle.winner>=0){
                    room.finish(battle.winner);
                    dirty=finalFrame=true;
                    break;
                }
            }
        }
        roomWait+=seconds;
        if(dirty||(room.stage==Stage::Countdown&&roomWait>=.1f)){
            // Evict backed-up writers *before* freezing the roster. A frame
            // and the roster in front of it must describe the same seats.
            for(int i=0;i<MaxLinks;++i)if(links[i].seat>=0&&
                links[i].tx.size()>Wire::MaxBacklog-Wire::RoomBytes-Wire::Header)detach(i,Fault::Overload);
            for(auto& link:links)if(link.seat>=0)sendRoom(link);
            roomWait=0;dirty=false;
        }
        if(room.stage==Stage::Playing||finalFrame){
            sendWait+=seconds;
            if(finalFrame||sendWait>=1.f/24){
                sendWait=std::fmod(sendWait,1.f/24.f);
                const unsigned roster=Wire::mask(room);
                const int n=Snapshot::encode(packet,Snapshot::Capacity,battle.fighters,battle.climate,
                                             battle.time,roster,pending,battle.lastHitBy);
                if(!n){failed=Fault::Malformed;return;}
                ++frames;
                for(int i=0;i<MaxLinks;++i){
                    auto& link=links[i];
                    if(link.seat<0)continue;
                    // Don't pile obsolete frames on a slow connection. Never
                    // discard a partially transmitted frame or a state change.
                    if(!finalFrame&&link.tx.size()>n+2*Wire::Header){
                        if(++link.lagged>96)detach(i,Fault::Overload);
                        continue;
                    }
                    if(link.lagged){
                        int cues[MaxPlayers];
                        recent.merge(cues,pending,link.lagged);
                        link.lagged=0;
                        Byte recovered[Snapshot::Capacity];
                        if(Snapshot::encode(recovered,Snapshot::Capacity,battle.fighters,battle.climate,
                                            battle.time,roster,cues,battle.lastHitBy)!=n||
                           !link.send(Op::Frame,recovered,n))detach(i,Fault::Overload);
                    }else if(!link.send(Op::Frame,packet,n))detach(i,Fault::Overload);
                }
                recent.remember(pending);
                for(auto& cue:pending)cue=0;
            }
        }
    }

private:
    // Mouse taps can start and end between simulation ticks. Preserve edges in
    // order and coalesce only samples with identical buttons. Queues are bounded.
    struct Controls {
        Input current{},edges[8]{};
        float age=0;
        bool fresh=false;
        int count=0;
        void sample(Input in){
            age=0;fresh=true;
            if(in.cancel){current=in;count=0;return;}
            Input& last=count?edges[count-1]:current;
            if((in.keys==last.keys&&in.returnOf==last.returnOf)||count==8)last=in;
            else edges[count++]=in;
        }
        void expire(float dt){
            // A just-received control is fresh even if loading the previous
            // render frame took longer than the input lease.
            if(fresh){fresh=false;return;}
            if((age+=dt)>.55f){current.keys=0;current.freeLook=false;current.cancel=true;current.returnOf=0;current.line=BladeLine::Free;count=0;}
        }
        Input next(){
            if(count){
                current=edges[0];--count;
                for(int i=0;i<count;++i)edges[i]=edges[i+1];
            }
            return current;
        }
    };
    Controls keys[MaxPlayers]{};
    RecentCues recent{};
    int pending[MaxPlayers]{},lastKeys=0;
    Byte packet[Snapshot::Capacity]{};
    unsigned code=0;
    float remainder=0,sendWait=0,pulse=0,roomWait=0,inputWait=0,loading=0;
    bool dirty=false;

    void clearRound(){
        recent=RecentCues{};
        for(auto& link:links)link.lagged=0;
        for(auto& q:keys)q=Controls{};
        for(auto& cue:pending)cue=0;
        for(auto& cue:sounds)cue=0;
        haveFrame=false;remainder=sendWait=inputWait=0;lastKeys=0;
    }
    void vacate(Pipe& link){
        if(link.seat<=0)return;
        room.leave(link.seat);
        keys[link.seat]=Controls{};link.seat=-1;
        dirty=true;
    }
    Error alert(Error value){notice=value;++noticeSerial;return value;}
    bool sendRoom(Pipe& link){
        Byte body[Wire::RoomBytes];
        Wire::writeRoom(body,room,link.seat,revision);
        return link.send(Op::Room,body,Wire::RoomBytes);
    }
    Error apply(int seat,Action what,int value){
        const int oldTeam=room.seats[seat].team,weather=room.weather,limit=room.limit;
        const auto error=room.apply(seat,what,value);
        if(error!=Error::Ok)return error;
        if(what==Action::Kick){
            for(int i=0;i<MaxLinks;++i)if(links[i].seat==value)reject(i,Fault::Kicked);
        }
        if(what==Action::Ban||weather!=room.weather||limit!=room.limit||
            oldTeam!=room.seats[seat].team||what==Action::Return)++revision;
        if(what==Action::Start||what==Action::Cancel){loading=0;++revision;}
        if(what==Action::Return)clearRound();
        dirty=true;
        return Error::Ok;
    }
    Fault fromGuest(Pipe& link,Op op,const Byte* p,int n){
        if(link.seat<0){
            Alias alias;
            if(op!=Op::Hello||n!=4+Wire::NameBytes||!Wire::readName(p+4,alias))return Fault::Malformed;
            if(Wire::u32(p)!=code)return Fault::WrongCode;
            int slot=-1;
            auto error=room.join(slot);
            if(error!=Error::Ok)return error==Error::Full?Fault::Full:Fault::Busy;
            room.seats[slot].alias=alias;
            ++generations[slot];link.seat=slot;dirty=true;
            return Fault::None;
        }
        if(op==Op::Pulse&&n==0)return Fault::None;
        if(op==Op::Action&&n==6){
            const Action what=Action(p[0]);
            Error error=((what==Action::Ready&&p[1])||what==Action::Prepared)&&Wire::u32(p+2)!=revision?
                Error::NotReady:apply(link.seat,what,p[1]);
            if(error!=Error::Ok){
                Byte message=Byte(error);
                if(!link.send(Op::Notice,&message,1))return Fault::Overload;
            }
            return Fault::None;
        }
        if(op==Op::Input){
            Input sample{};
            if(!Wire::readInput(p,n,sample))return Fault::Malformed;
            if(room.stage==Stage::Playing&&Wire::u32(p)==room.round)keys[link.seat].sample(sample);
            return Fault::None;
        }
        return Fault::Malformed;
    }
    Fault fromHost(Op op,const Byte* p,int n){
        if(op==Op::Reject&&n==1&&p[0]>0&&p[0]<=Byte(Fault::Malformed))return Fault(p[0]);
        if(op==Op::Room){
            Room next;
            int seat=-1;
            if(!Wire::readRoom(p,n,next,seat,revision)||seat<=0||(local>=0&&seat!=local))
                return Fault::Malformed;
            if(next.round!=room.round||next.stage==Stage::Lobby)clearRound();
            room=next;local=seat;links[0].seat=seat;
            battle.winner=room.winner;
            return Fault::None;
        }
        if(!joined())return Fault::Malformed;
        if(op==Op::Pulse&&n==0)return Fault::None;
        if(op==Op::Notice&&n==1&&p[0]<=Byte(Error::Unbalanced)){
            alert(Error(p[0]));return Fault::None;
        }
        if(op==Op::Frame&&(room.stage==Stage::Playing||room.stage==Stage::Results)){
            if(!Snapshot::decode(p,n,battle.fighters,battle.climate,battle.time,
                    Wire::mask(room),battle.sounds,battle.lastHitBy))return Fault::Malformed;
            for(int i=0;i<MaxPlayers;++i)sounds[i]|=battle.sounds[i];
            haveFrame=true;++frames;
            return Fault::None;
        }
        return Fault::Malformed;
    }
};
} // namespace Sand::Custom
