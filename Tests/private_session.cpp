#include "../Source/BBAEBIUS/PrivateSession.h"
#include <cassert>
#include <deque>
#include <cstdio>
#include <memory>
#include <limits>

using namespace Sand::Custom;
using Wire::Byte;
constexpr unsigned testPin=654321;

static Fault transfer(Session& a,int from,Session& b,int to,int slice=0){
    auto& output=a.links[from].tx;
    while(output.size()){
        int n=slice?std::min(slice,output.size()):output.size();
        Fault error=b.receive(to,output.data(),n);
        output.pop(n);
        if(error!=Fault::None)return error;
    }
    return Fault::None;
}
static void roundtrip(){
    auto host=std::make_unique<Session>();host->host(testPin);
    auto guest=std::make_unique<Session>();guest->join(testPin);
    assert(host->attach(7)&&!host->attach(7));
    assert(transfer(*guest,0,*host,7,1)==Fault::None);
    host->advance(0,{});
    assert(transfer(*host,7,*guest,0,1)==Fault::None);
    assert(guest->joined()&&guest->local==1&&guest->room.seats[1].team==1);
    assert(guest->command(Action::Start)==Error::Denied);
    assert(guest->command(Action::Ready,1)==Error::Ok);
    assert(host->command(Action::Ban,0)==Error::Ok);
    assert(transfer(*guest,0,*host,7)==Fault::None);
    assert(!host->room.seats[1].ready&&host->room.seats[1].weapon==1);
    host->advance(.1f,{});
    assert(transfer(*host,7,*guest,0,2)==Fault::None);
    assert(guest->notice==Error::NotReady&&guest->room.bans==1);
    assert(guest->command(Action::Weapon,0)==Error::Ok);
    assert(transfer(*guest,0,*host,7)==Fault::None);
    assert(transfer(*host,7,*guest,0)==Fault::None);
    assert(guest->notice==Error::Banned);
    assert(host->command(Action::Kick,1)==Error::Ok);
    assert(transfer(*host,7,*guest,0)==Fault::Kicked);
    assert(guest->failed==Fault::Kicked&&!host->room.seats[1].present);
    host->advance(.1f,{});
    assert(!host->links[7].open);
}
static void inputs(){
    using namespace Sand;
    Byte payload[Wire::InputBytes]{};
    Input in{};in.yaw=std::numeric_limits<float>::infinity();
    in.elevation=-3;in.line=BladeLine::FromRight;in.freeLook=true;
    in.keys=Forward|Heavy|Dodge|Restart|Four;
    Wire::writeInput(payload,in,3);Input out{};
    assert(Wire::readInput(payload,Wire::InputBytes,out));
    assert(out.keys==(Forward|Heavy|Dodge)&&fabsf(out.yaw)<.001f&&out.elevation==-1.5f);
    assert(out.line==in.line&&out.freeLook);
    in.firstPerson=true;in.cancel=true;Wire::writeInput(payload,in,3);
    assert(Wire::readInput(payload,Wire::InputBytes,out));
    assert(!out.keys&&!out.freeLook&&out.firstPerson&&out.cancel);
    payload[13]=3;assert(!Wire::readInput(payload,Wire::InputBytes,out));
    payload[13]=8;assert(!Wire::readInput(payload,Wire::InputBytes,out));
    payload[13]=0;
    payload[12]=222;assert(!Wire::readInput(payload,Wire::InputBytes,out));
    Wire::writeInput(payload,in,3);payload[7]=255;
    assert(!Wire::readInput(payload,Wire::InputBytes,out));
    Wire::Invite addr{};
    assert(Wire::Invite::parse("192.168.1.98:27816#654321",addr)&&addr.ip==0xc0a80162&&addr.pin==testPin);
    assert(Wire::Invite::parse("127.0.0.1",addr,false)&&addr.port==Wire::Port);
    for(const char* p:{"","@","10.0.0.7","1.2.3.256#123456","224.0.0.9#123456",
          "127.0.0.1:0#123456","127.0.0.1:65536#123456","127.0.0.1#12345","127.0.0.1#123456?exec"})
        assert(!Wire::Invite::parse(p,addr));
}
static void badPackets(){
    using Op=Wire::Op;
    auto host=std::make_unique<Session>();host->host(testPin);
    assert(host->attach(0));
    Byte head[]={'B','R',Wire::Version,1,0xff,0x7f};
    assert(host->receive(0,head,6)==Fault::Malformed);
    assert(host->attach(1));head[2]=0;assert(host->receive(1,head,6)==Fault::Version);
    auto guest=std::make_unique<Session>();guest->join(testPin+1);
    assert(host->attach(2));assert(transfer(*guest,0,*host,2)==Fault::WrongCode);
    assert(host->room.count(1)==0);
    host->advance(1.2f,{}); // rejection must survive a stalled render frame
    assert(host->links[2].ending&&host->links[2].tx.size()==Wire::Header+1);
    assert(transfer(*host,2,*guest,0)==Fault::WrongCode);
    host->advance(1,{});assert(!host->links[2].open);
    guest=std::make_unique<Session>();guest->join(testPin);host->attach(3);
    assert(transfer(*guest,0,*host,3)==Fault::None);
    Byte forged[]={Byte(Action::Kick),0,1,0,0,0};
    guest->links[0].send(Op::Action,forged,6);
    assert(transfer(*guest,0,*host,3)==Fault::None&&host->room.seats[0].present);
    guest->links[0].send(Op::Frame,head,6);
    assert(transfer(*guest,0,*host,3)==Fault::Malformed);
    assert(!host->room.seats[1].present);
    assert(host->attach(4));host->advance(9,{});assert(!host->links[4].open);
    Wire::Stream stream{};
    for(int i=0;i<180;++i)assert(stream.send(Op::Pulse));
    assert(stream.parse([](Op,const Byte*,int){return Fault::None;})==Fault::Malformed);
}
static void lateFrameAndDepartures(){
    using namespace Sand;
    auto host=std::make_unique<Session>();
    auto guest=std::make_unique<Session>();
    host->host(testPin);
    // A join coinciding with the heartbeat must receive its seat first.
    host->advance(.98f,{});
    guest->join(testPin);assert(host->attach(2));
    assert(transfer(*guest,0,*host,2)==Fault::None);
    host->advance(.04f,{});
    assert(transfer(*host,2,*guest,0,1)==Fault::None&&guest->joined());
    assert(guest->command(Action::Ready,1)==Error::Ok);
    assert(transfer(*guest,0,*host,2)==Fault::None);
    assert(host->command(Action::Start)==Error::Ok);
    for(int i=0;i<30;++i){
        host->advance(.1f,{});
        assert(transfer(*host,2,*guest,0)==Fault::None);
    }
    assert(guest->fighting()&&guest->room.round==1);
    const float first=host->battle.fighters[0].p.x;
    const float second=host->battle.fighters[1].p.x;
    guest->advance(.84f,{Forward,Tau*.5f});
    transfer(*guest,0,*host,2);
    host->advance(.84f,{Forward});
    assert(host->battle.fighters[0].p.x>first+.1f);
    assert(host->battle.fighters[1].p.x<second-.1f);
    // A stale round must never refresh the lease for a held key.
    Byte bytes[Wire::InputBytes];
    Wire::writeInput(bytes,{Forward,Tau*.5f},0);
    for(int i=0;i<15;++i){
        guest->links[0].send(Wire::Op::Input,bytes,Wire::InputBytes);
        assert(transfer(*guest,0,*host,2)==Fault::None);
        host->advance(.1f,{});
    }
    assert(host->battle.fighters[1].speed<.05f);
    const auto original=host->generations[1];
    assert(host->sameGuest(1,original));host->detach(2);
    assert(!host->sameGuest(1,original));
    host->advance(.1f,{});
    assert(host->room.winner==0&&host->room.stage==Stage::Results);
    assert(host->command(Action::Return)==Error::Ok);
    auto next=std::make_unique<Session>();
    next->join(testPin);assert(host->attach(4));
    transfer(*next,0,*host,4);host->advance(.05f,{});transfer(*host,4,*next,0);
    assert(next->local==1&&!host->room.seats[1].ready);
    assert(!host->sameGuest(1,original)&&host->sameGuest(1,host->generations[1]));
    next->command(Action::Ready,1);transfer(*next,0,*host,4);
    assert(host->command(Action::Start)==Error::Ok);
    for(int i=0;i<31;++i){
        host->advance(.1f,{});
        assert(transfer(*host,4,*next,0)==Fault::None);
    }
    assert(next->fighting()&&host->room.round==2&&next->room.round==2);
    assert(next->battle.fighters[1].hp==100.f&&next->battle.fighters[1].speed==0);
}
// A fully connected rematch must use a new readiness barrier and new input
// lease. A late packet from an abandoned load cannot release that barrier.
static void synchronizedRematch(){
    using namespace Sand;
    auto h=std::make_unique<Session>();h->host(testPin,true);
    auto g=std::make_unique<Session>();g->join(testPin);
    assert(h->attach(2));
    auto tick=[&](float dt=0.f){
        g->advance(dt,{});
        assert(transfer(*g,0,*h,2)==Fault::None);
        h->advance(dt,{});
        assert(transfer(*h,2,*g,0,13)==Fault::None);
        assert(g->failed==Fault::None&&h->failed==Fault::None);
        assert(h->room.stage==g->room.stage);
    };
    tick();
    auto load=[&](){
        assert(g->command(Action::Ready,1)==Error::Ok);
        tick();
        assert(h->command(Action::Start)==Error::Ok);
        tick();
        assert(g->room.stage==Stage::Loading&&!g->fighting()&&!h->fighting());
    };
    load();
    auto abandoned=g->revision;
    assert(g->command(Action::Cancel)==Error::Denied);
    assert(h->command(Action::Cancel)==Error::Ok);
    tick();
    load();
    assert(h->command(Action::Prepared)==Error::Ok);
    Byte stale[6]={Byte(Action::Prepared)};
    Wire::put32(stale+2,abandoned);
    assert(g->links[0].send(Wire::Op::Action,stale,6));
    tick();
    assert(g->notice==Error::NotReady&&g->room.seats[0].ready&&!g->room.seats[1].ready);
    for(int i=0;i<91;++i)tick(1);
    assert(g->room.stage==Stage::Lobby&&!g->room.seats[0].ready&&!g->room.seats[1].ready);
    for(unsigned round=1;round<=2;++round){
        if(round==2){assert(g->command(Action::Weapon,2)==Error::Ok);tick();}
        load();
        assert(g->command(Action::Prepared)==Error::Ok);tick();
        for(int i=0;i<60;++i)tick(.1f);
        assert(g->room.stage==Stage::Loading&&g->room.round==round-1&&!h->fighting());
        assert(h->command(Action::Prepared)==Error::Ok);tick();
        assert(g->room.stage==Stage::Countdown&&g->room.countdown==3);
        for(int i=0;i<29;++i)tick(.1f);
        assert(!g->fighting());
        tick(.1f);
        assert(g->fighting()&&h->fighting()&&g->room.round==round);
        assert((g->battle.fighters[1].school==School::Hoplomachus)==(round==2));
        assert(g->battle.fighters[1].hp==100&&g->battle.fighters[1].speed==0);
        g->advance(.05f,{Forward|Light,Tau*.5f});
        assert(transfer(*g,0,*h,2)==Fault::None);
        h->battle.fighters[1].hp=0;tick(.06f);
        assert(g->room.stage==Stage::Results&&g->room.winner==0);
        assert(h->command(Action::Return)==Error::Ok);tick();
        assert(g->joined()&&!g->fighting()&&!g->room.seats[1].ready);
    }
    load();
    h->detach(2);h->advance(.02f,{});
    assert(h->room.stage==Stage::Lobby&&!h->room.seats[1].present);
}
// A virtual ordered link. Normal one-way delay varies from 4 to 8 ticks.
// A short blackout holds bytes in order, just like a stalled reliable stream.
static void delayedControls(){
    using namespace Sand;
    struct Transit{
        struct Parcel{int due;Wire::Bytes data;};
        std::deque<Parcel> flight;
        int resume=0;
        void move(Session& a,int from,Session& b,int to,int now){
            auto& bytes=a.links[from].tx;
            if(bytes.size()){
                const int arrival=now+4+(now*7)%5;
                flight.push_back({arrival,{bytes.data(),bytes.data()+bytes.size()}});
                bytes.pop(bytes.size());
            }
            while(now>=resume&&!flight.empty()&&now>=flight.front().due){
                const auto& data=flight.front().data;
                assert(b.receive(to,data.data(),int(data.size()))==Fault::None);
                flight.pop_front();
            }
        }
    } up,down;
    auto h=std::make_unique<Session>();h->host(testPin,true);
    auto g=std::make_unique<Session>();g->join(testPin);
    assert(h->attach(8));
    int frame=0;
    auto run=[&](int count,int keys=0,bool cancel=false){
        while(count-->0){
            ++frame;
            Input input{keys,Tau*.5f};input.cancel=cancel;
            g->advance(Session::Step,input);
            up.move(*g,0,*h,8,frame);
            h->advance(Session::Step,{});
            down.move(*h,8,*g,0,frame);
            assert(g->failed==Fault::None&&h->failed==Fault::None);
        }
    };
    run(24);assert(g->joined());
    assert(g->command(Action::Ready,1)==Error::Ok);
    run(24);assert(h->command(Action::Start)==Error::Ok);
    run(24);assert(g->room.stage==Stage::Loading);
    assert(h->command(Action::Prepared)==Error::Ok);
    assert(g->command(Action::Prepared)==Error::Ok);
    run(212);assert(h->fighting()&&g->fighting());
    const auto& fighter=h->battle.fighters[1];
    run(22,Guard);assert(fighter.block);
    up.resume=frame+50;
    run(43,0,true);assert(!fighter.block);
    run(52);assert(!fighter.block&&!fighter.held);
    for(int i=0;i<15&&!fighter.held;++i)run(1,Light);
    assert(fighter.held==Light&&fighter.swingSerial==0);
    up.resume=frame+50;
    run(43,0,true);assert(!fighter.held&&fighter.swingSerial==0);
    run(34);assert(!fighter.held&&fighter.swingSerial==0);
    run(4,Light);run(80);
    assert(fighter.swingSerial==1&&g->battle.fighters[1].swingSerial==1);
    down.resume=frame+48;
    h->battle.fighters[1].hp=0;run(30);
    assert(g->room.stage==Stage::Playing&&h->room.stage==Stage::Results);
    run(32);assert(g->room.winner==0&&g->battle.fighters[1].hp==0);
    assert(h->command(Action::Return)==Error::Ok);
    run(18);assert(g->room.stage==Stage::Lobby&&!g->fighting());
}
static void coalescedAudio(){
    using namespace Sand;
    Session::RecentCues history;
    int one[MaxPlayers]{},two[MaxPlayers]{},mixed[MaxPlayers]{},silent[MaxPlayers]{};
    one[3]=Hit;one[12]=Clash;two[3]=StepDust;two[19]=Gasp;
    history.remember(one);
    history.merge(mixed,two,0);
    assert(mixed[3]==StepDust&&!mixed[12]&&mixed[19]==Gasp);
    history.merge(mixed,two,1);
    assert(mixed[3]==(Hit|StepDust)&&mixed[12]==Clash&&mixed[19]==Gasp);
    history.remember(two);
    history.merge(mixed,silent,1);
    assert(mixed[3]==StepDust&&!mixed[12]&&mixed[19]==Gasp);
    for(int i=0;i<Session::RecentCues::Size;++i)history.remember(silent);
    history.merge(mixed,silent,96);
    for(int cue:mixed)assert(!cue);
}
static void twenty(){
    using namespace Sand;
    auto h=std::make_unique<Session>();h->host(testPin);
    h->command(Action::Weather,1);h->command(Action::Ban,1);
    std::unique_ptr<Session> peers[MaxPlayers];
    auto sync=[&](float dt,int tick){
        for(int i=1;i<MaxPlayers;++i)if(peers[i]){
            const int team=h->room.seats[i].team;
            peers[i]->advance(dt,{Forward|((tick%40<19)?Light:0),team?Tau*.5f:0});
            assert(transfer(*peers[i],0,*h,i)==Fault::None);
        }
        h->advance(dt,{Forward|((tick%40<19)?Light:0)});
        assert(h->failed==Fault::None);
        for(int i=1;i<MaxPlayers;++i)if(peers[i]){
            assert(transfer(*h,i,*peers[i],0,i==1?37:0)==Fault::None);
            assert(peers[i]->failed==Fault::None&&peers[i]->local==i);
            assert(peers[i]->room.stage==h->room.stage);
            if(peers[i]->frames>0&&h->room.stage==Stage::Playing){
                assert(peers[i]->battle.time<=h->battle.time+.01f&&peers[i]->battle.time>=h->battle.time-.1f);
                assert(peers[i]->battle.climate.forced==1);
            }
        }
    };
    for(int i=1;i<MaxPlayers;++i){
        assert(h->attach(i));peers[i]=std::make_unique<Session>();peers[i]->join(testPin);
    }
    sync(0,0);
    assert(h->room.count(0)==10&&h->room.count(1)==10);
    auto extra=std::make_unique<Session>();extra->join(testPin);h->attach(0);
    assert(transfer(*extra,0,*h,0)==Fault::Full&&transfer(*h,0,*extra,0)==Fault::Full);
    for(int i=1;i<MaxPlayers;++i){
        if(i%3==0)peers[i]->command(Action::Weapon,2);
        peers[i]->command(Action::Ready,1);
    }
    sync(0,0);
    assert(h->command(Action::Start)==Error::Ok);
    for(int t=0;t<540;++t)sync(1.f/60,t);
    assert(h->fighting()&&h->room.round==1&&h->frames>100);
    bool hit=false;
    for(int i=0;i<MaxPlayers;++i)if(h->battle.fighters[i].hp<h->battle.fighters[i].maxHp)hit=true;
    assert(hit);
    for(int i=1;i<MaxPlayers;i+=2){h->detach(i);peers[i].reset();}
    sync(1.f/60,0);
    assert(h->room.stage==Stage::Results&&peers[2]->room.winner==0&&peers[2]->battle.winner==0);
    assert(h->command(Action::Return)==Error::Ok);sync(0,0);
    assert(!peers[2]->haveFrame&&!h->fighting()&&peers[2]->room.stage==Stage::Lobby);
    peers[2]->advance(0,{});
    peers[2]->advance(15,{});assert(peers[2]->failed==Fault::Timeout);
}
int main(){
    inputs();roundtrip();badPackets();lateFrameAndDepartures();synchronizedRematch();delayedControls();coalescedAudio();twenty();
    std::puts("private sessions: split streams, authority, limits, 20 players, combat, departure and results passed");
}
