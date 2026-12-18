#pragma once
#include "Scene.h"
#include "Audience.h"
#include "FlowerFlight.h"
#include "RoseGarland.h"
#include "StandStones.h"
#include "RailSalute.h"
namespace Sand {
struct Spectacle {
    using Reach=CrowdWave::Reach;
    using Seats=AudienceSeats;
    CrowdWave wave;
    // The podium crown is at 3.14 m. Throws originate at the rail. A distant
    // duel redirects flowers to the arena apron instead of spawning overhead.
    FlowerFlight flowers{FlowerFlight::Wall{Game::FieldRadius,3.14f}};
    struct Stem {unsigned dye=0;bool wreath=false;V hand{};};
    Stem stems[FlowerFlight::Capacity]{};
    // Immediate event meters remain available to the combat diagnostics.
    // Audio reads the delayed, weather-attenuated means of all 110 cells.
    float cheer=0,boo=0,waveCheer=0,waveBoo=0;
    float previous=0,since=0,storm=0,frameDt=0,credit=.5f;
    // The instant event budget and the number actually in flight differ. The
    // latter is bounded by the 96 slots, including flowers at rest on the sand.
    int thrown=0,launched=0,activeFlowers=0;
    unsigned bout=0,playerHits=0,rivalHits=0,parries=0;
    static constexpr int MaxFlowers=int(FlowerFlight::Capacity);
    bool decided=false,clash=false;
    int level=0;
    V observer{};

    enum class Reaction { None, Jeer, Stone, Landing, King, Counter, Streak, Victory, Defeat };
    struct Event {
        unsigned serial=0,bout=0;
        Reaction kind=Reaction::None;
        float at=0; // bout time in seconds
        int zone=-1,side=-1; // anatomical side, 0 left, 1 right, -1 unknown
        V point{}; // world metres
        const char* line=nullptr; // only King uses an immutable UTF-8 subtitle
        float strength=0;
    };
    static constexpr unsigned History=16;
    Event event{},events[History]{};
    unsigned sequence=0,available=0;
    StandStones stones;
    RailSalute salute;
    int activeStones=0;
    // Each consumer owns a cursor. Discard overwritten events and cut the
    // queue at scene boundaries without reusing a serial on a new bout.
    bool next(unsigned& cursor,Event& out)const{
        if(!available||cursor==sequence)return false;
        const unsigned pending=sequence-cursor;
        cursor=sequence-(pending<available?pending:available)+1;
        out=events[cursor%History];
        return out.bout==bout&&out.serial==cursor;
    }

private:
    bool engaged=false;
    int dealt=0,chain=0;
    unsigned calls=0;
    float jeerDelay=0,stoneDelay=0,kingDelay=0,counterTime=0,chainTime=0;
    void send(Reaction kind,V point,float strength,int zone=-1,int side=-1,const char* line=nullptr){
        if(!++sequence){++sequence;available=0;}
        event={sequence,bout,kind,previous,zone,side,point,line,cap(strength)};
        events[sequence%History]=event;
        if(available<History)++available;
    }
    void clearStage(){
        available=0;event={};stones.reset();salute={};activeStones=0;
        engaged=false;chain=0;calls=0;
        jeerDelay=stoneDelay=kingDelay=counterTime=chainTime=0;
    }
    void pressure(const Game& g,float dt,V middle,bool exchange,const Gravel::Surface* actual){
        const bool actors=g.a.hp>0&&g.b.hp>0&&!g.a.headLost&&!g.b.headLost;
        if(!actors){stones.reset();activeStones=0;since=0;return;}
        Gravel::Surface surface=actual?*actual:Gravel::Surface{};
        if(!actual&&g.posts){surface.posts=g.posts;surface.count=172;}
        surface.water=g.climate.water;surface.ice=g.climate.ice;surface.bridge=g.card.bridge();
        if(activeStones)stones.step(dt,surface,[&](const StandStones::Shot&,V p,float speed){
            send(Reaction::Landing,p,speed);
        });
        jeerDelay=fmaxf(0,jeerDelay-dt);
        stoneDelay=fmaxf(0,stoneDelay-dt);
        kingDelay=fmaxf(0,kingDelay-dt);
        engaged=engaged||exchange||g.distance()<7;
        if(!stones.act.held)stones.advanceAct(dt);
        if(exchange){since=0;jeerDelay=0;stones.cancel();return;}
        // An initial approach, a forced fall, a gate or a frozen replay clock
        // cannot make the player responsible for a stalled exchange.
        if(!engaged||!dt)return;
        if(g.a.knock||g.b.knock||g.a.stun||g.b.stun||g.a.root||g.a.broken||
           g.a.trauma.falling()||g.b.trauma.falling()||
           (g.a.prone()&&!g.a.crawling())||(g.b.prone()&&!g.b.crawling())){
            stones.cancel();return;
        }
        since+=dt;
        if(since>=7&&!jeerDelay){
            boo=1;cheer*=.3f;jeerDelay=17;
            wave.emit(CrowdWave::Boo,sector(middle),0,Reach::Local);
            send(Reaction::Jeer,middle,1);
        }
        const float lead=fmaxf(10.5f-since,stoneDelay);
        if(!g.field||g.card.bridge()||g.a.p.len()<104.f)stones.cancel();
        else if(stones.act.held){
            // Keep the committed aim on empty sand. If the player has left
            // the local row entirely, do not launch from an invisible arm.
            if((g.a.p-stones.act.shot.aim).len()>10.f){
                stones.cancel();stoneDelay=2;
            }else{
                stones.advanceAct(dt);
                if(lead<=0)if(const auto* shot=stones.release()){
                    activeStones=stones.count();
                    send(Reaction::Stone,shot->hand,shot->rock.v.len()/13.4f);
                    stoneDelay=28;
                }
            }
        }else if(lead<=RailAct::Lead&&!stones.prepare(g.a.p,bout*109u+stones.serial*37u,g.climate.ice,lead)){
            stoneDelay=2;
        }
        if(since>=14&&!kingDelay){
            static constexpr const char* lines[]={
                "배비우스, 어서 승부를 내라!",
                "구경꾼을 더 기다리게 할 셈이냐?",
                "물러서지 마라. 맞서 싸워라!",
                "그대의 용기를 보여라, 검투사여!"
            };
            send(Reaction::King,g.a.p,1,-1,-1,lines[(bout+calls++)%4]);
            kingDelay=39;
        }
    }
    bool bouquets(V target,Reach reach,int count){
        if(!wave.emit(CrowdWave::Flowers,sector(target),0,reach))return false;
        thrown+=count;return true;
    }
public:

    static int sector(V point){return Seats::sector(atan2f(point.y,point.x));}
    // D2 is the only owner of applause, including the two development tour
    // cues. A held parry or the transition from Champion to Reward cannot
    // emit another copy of the same throw.
    void applaud(V target,Reach reach){
        const int start=sector(target);
        wave.emit(CrowdWave::Cheer,start,0,reach);
        if(!bouquets(target,reach,reach==Reach::Whole?76:23))return;
        cheer=1;boo=0;since=0;
    }
    bool rose(int index,V target,V wind){
        if(launched>=thrown)return false;
        const V out=dir(Seats::angle(index));
        const V hand=out*(Seats::Rail-.31f)+Up*(Seats::Floor+1.46f+.08f*(index%4));
        const unsigned seed=bout*3411u+unsigned(index)+unsigned(thrown)*1031u+unsigned(launched);
        const V aim=target.len()>105&&(target-hand).len()>21?out*115.f:target;
        const int slot=flowers.cast(hand,aim,wind,seed);
        if(slot<0)return false;
        stems[slot]={seed%5u,decided&&launched%16==0,hand};
        salute.used(index);++launched;
        return true;
    }
    void launch(int zone,int tier,int requested,V target,V wind){
        // The wave reaches all five tiers. Release its bouquets from real rail
        // positions in that same sector, never from thin air over the duel.
        int seats[(Seats::Front+Sectors-1)/Sectors],openSeats=0;
        const int begin=(zone*Seats::Front+Sectors-1)/Sectors;
        const int end=((zone+1)*Seats::Front+Sectors-1)/Sectors;
        for(int seat=begin;seat<end;++seat)if(Seats::open(seat)&&salute.free(seat))seats[openSeats++]=seat;
        const int count=requested<openSeats?requested:openSeats;
        for(int i=0;i<count&&salute.room(launched);++i){
            const int index=seats[((2*i+1)*openSeats/(2*count)+7*tier)%openSeats];
            if(!rose(index,target,wind))break;
        }
    }
    void step(const Game& g,float dt,bool title,bool live=true,const Gravel::Surface* surface=nullptr){
        const bool hidden=title||!live||(g.phase==Fight&&g.entry.holding());
        if(hidden||bout!=g.boutId||g.roundTime<previous||level!=g.level||(decided&&g.phase==Fight)){
            wave.reset();flowers.reset();
            boo=cheer=waveBoo=waveCheer=previous=since=storm=0;
            thrown=launched=activeFlowers=0;credit=.5f;
            playerHits=rivalHits=parries=0;
            decided=clash=false;bout=g.boutId;level=g.level;
            clearStage();dealt=g.hits;
            if(hidden){
                playerHits=g.hurtHero;rivalHits=g.hurtRival;parries=g.roundParries;
                previous=g.roundTime;decided=g.phase!=Fight;
            }
        }
        frameDt=hidden||!std::isfinite(dt)||!std::isfinite(g.roundTime)?0:cap(dt,0,.1f);
        if(!frameDt)return;
        const bool advancing=dt<=.25f&&(!g.playerView||(g.roundTime>previous&&g.roundTime-previous<=.25f));
        dt=frameDt;
        observer=g.a.p;
        previous=g.roundTime;
        cheer=fmaxf(0,cheer-dt*.51f);boo=fmaxf(0,boo-dt*.44f);
        if(g.climate.bolt>storm)wave.emit(CrowdWave::Rise,sector(g.climate.impact),0,Reach::Local);
        storm=g.climate.bolt;
        const V middle=mix(g.a.p,g.b.p,.5f);
        if(g.phase==Fight){
            const bool freshParry=parries!=g.roundParries;
            const bool realBlock=(g.sounds&Clash)&&!clash&&(!g.playerView||g.blocks||g.deflections);
            const bool hurt=playerHits!=g.hurtHero;
            const bool landed=rivalHits!=g.hurtRival;
            const bool exchange=realBlock||freshParry||hurt||landed;
            if(advancing){
                counterTime=fmaxf(0,counterTime-dt);chainTime=fmaxf(0,chainTime-dt);
            }
            if(hurt||!chainTime)chain=0;
            if(hurt)counterTime=0;
            const bool scoring=landed&&g.hits>dealt&&!hurt&&g.a.hp>0&&g.b.hp>0;
            const bool answer=scoring&&counterTime>0;
            if(scoring){++chain;chainTime=2.4f;}
            const bool streak=scoring&&chain>=3&&!answer&&!freshParry;
            dealt=g.hits;
            // Round-local contacts are authoritative. The older Hit/flash
            // heuristic can mistake an earlier flash for the new victim.
            // Team fighters may swap slots or move before rendering. Read
            // each new contact exactly once at its original location; D2
            // handles overlapping pulses and suppression in adjacent seats.
            auto react=[&](bool friendly,unsigned before,unsigned total,float strength){
                const unsigned fresh=total-before;
                const unsigned available=fresh<Game::ImpactHistory?fresh:Game::ImpactHistory;
                for(unsigned n=available;n>0;--n){
                    const auto hit=g.impactPoint(friendly,total-n+1);
                    const int start=sector(hit.point);
                    if(hit.strength>.46f)wave.emit(CrowdWave::Rise,start,0,Reach::Local,.83f);
                    wave.emit(friendly?CrowdWave::Boo:CrowdWave::Cheer,start,0,Reach::Local,strength);
                }
            };
            if(playerHits!=g.hurtHero){
                boo=fmaxf(boo,.84f);cheer*=.34f;since=0;
                react(true,playerHits,g.hurtHero,boo);
            }
            if(landed){
                cheer=fmaxf(cheer,answer?1.f:streak?.97f:.78f);boo*=.34f;since=0;
                react(false,rivalHits,g.hurtRival,cheer);
                if(answer||streak){
                    const auto site=g.impactPoint(false,g.hurtRival);
                    if(site.strength<=.46f)
                        wave.emit(CrowdWave::Rise,sector(site.point),0,Reach::Local,.9f);
                    // The parry has already sent its 23 flowers. Reward a
                    // genuine follow-up with a rise, never a duplicate toss.
                    if(streak){bouquets(site.point,Reach::Local,12);chain=0;}
                    send(answer?Reaction::Counter:Reaction::Streak,site.point,cheer,g.b.lastZone,g.b.lastSide);
                    counterTime=0;
                }
            }
            clash=(g.sounds&Clash)!=0;
            playerHits=g.hurtHero;rivalHits=g.hurtRival;
            if(freshParry){
                parries=g.roundParries;
                counterTime=1.4f;
                applaud(g.a.p,Reach::Local);
            }
            pressure(g,advancing?dt:0,middle,exchange,surface);
        }else if(!decided){
            clearStage();since=0;decided=true;
            if(g.phase==Defeat){
                boo=1;cheer=0;
                wave.emit(CrowdWave::Boo,sector(g.a.p),0,Reach::Whole);
                send(Reaction::Defeat,g.a.p,1,g.a.lastZone,g.a.lastSide);
            }else{
                const int before=thrown;
                applaud(middle,Reach::Whole);
                salute.begin(g,middle,launched,thrown-before);
                send(Reaction::Victory,middle,1,g.b.lastZone,g.b.lastSide);
            }
        }
        wave.step(dt,g.climate.rain,g.climate.snow);
        const V wind=V{1,.45f,0}*(.35f+3.f*g.climate.rain+.4f*g.climate.snow);
        flowers.step(dt,wind);
        if(salute.active){
            salute.elapsed+=dt;
            while(salute.next<salute.count&&salute.first[salute.next].when<=salute.elapsed+1.e-6f){
                const auto& order=salute.first[salute.next++];
                if(!rose(order.seat,order.towards,wind))salute.used(order.seat);
            }
        }
        waveCheer=waveBoo=0;
        for(int zone=0;zone<Sectors;++zone)for(int tier=0;tier<CrowdWave::Tiers;++tier){
            const auto cell=wave.at(zone,tier);
            waveCheer+=cell.level[CrowdWave::Cheer];
            waveBoo+=cell.level[CrowdWave::Boo];
            const float toss=cell.arrival[CrowdWave::Flowers];
            if(toss<=0)continue;
            // D2's fractional release count consumes an arrival once. Drop
            // overflow immediately rather than replacing a live F1 trajectory.
            credit+=toss*(g.phase==Fight?2.4f:.9f);
            const int count=int(credit);
            credit-=count;
            if(count)launch(zone,tier,count,g.phase==Fight?g.a.p:middle,wind);
        }
        constexpr int cells=Sectors*CrowdWave::Tiers;
        waveCheer/=cells;waveBoo/=cells;
        activeFlowers=0;
        for(std::size_t i=0;i<FlowerFlight::Capacity;++i)activeFlowers+=flowers.at(i).active;
    }

    void petals(Mesh& m,float)const{
        m.size=0;
        struct Model {
            Mesh mesh; V pivot{};
            float support=0;
        };
        // Build W1 geometry once on the game thread. Reuse each dye at a
        // distance appropriate to the player's location. Near detail is capped
        // so an entire celebration cannot switch to full geometry at once.
        static Model models[3][2][5];
        int nearCount=0,midCount=0;
        for(std::size_t slot=0;slot<FlowerFlight::Capacity;++slot){
            const auto& f=flowers.at(slot);
            if(!f.active)continue;
            const float distance=(f.p-observer).len();
            int lod=2;
            if(distance<4&&nearCount<1){lod=0;++nearCount;}
            else if(distance<14&&midCount<5){lod=1;++midCount;}
            const auto stem=stems[slot];
            auto& model=models[lod][stem.wreath][stem.dye];
            // A cut rose lies on its side while the ring lies flat.
            const float rest=stem.wreath?0:Tau*.25f-.17f;
            if(!model.mesh.size){
                model.pivot=roseGarland(model.mesh,stem.wreath,lod,stem.dye).pivot;
                model.support=-roseLowest(model.mesh,model.pivot,{-sinf(rest),0,cosf(rest)});
            }
            const float clearance=f.p.z-FlowerFlight::Radius;
            const float tilt=rest+(f.landed?0:cap(clearance*2)*sinf(f.angle)*.85f);
            const V forward=dir(f.angle),x=forward*cosf(tilt)-Up*sinf(tilt);
            const V y=forward.right(),z=forward*sinf(tilt)+Up*cosf(tilt);
            const V centre=f.p+Up*(model.support-FlowerFlight::Radius);
            const auto turn=[&](V v){return x*v.x+y*v.y+z*v.z;};
            for(int i=0;i<model.mesh.size;++i){
                const auto& v=model.mesh.data[i];
                m.put(centre+turn(v.p-model.pivot),turn(v.n),v.color);
            }
        }
    }
};
// Teams carry different standards. Each is visible on the approach and in peripheral vision.
inline void battlefield(Mesh& mesh,V* posts=nullptr){
    Dice d;
    for(int i=0;i<172;i++){
        // Four open processional approaches. Shift both props and their collision shapes.
        constexpr float clear=.108f;
        float angle=(i/43)*(Tau*.25f)+clear+(i%43+.5f)*(Tau*.25f-2*clear)/43;
        V e=dir(angle),s=e.right();
        V p=e*(117.7f+d.roll()*1.7f);
        float h=2.76f+d.roll()*1.08f;
        if(posts)posts[i]=p+Up*h;
        mesh.rod(p,p+Up*h,.066f,.049f,Leather,8,s);
        mesh.rod(p+Up*h,p+Up*(h+.43f),.11f,.002f,Brass,8,s);
        if(i%8)continue;
        mesh.rod(p+Up*h-s*.81f,p+Up*h+s*.81f,.05f,.05f,Brass,6,Up);
        V q=p+Up*h;
        for(int j=0;j<12;j++){
            V top=q-Up*(j*.18f)-e*(.15f*sinf(i+j*.87f)),low=q-Up*((j+1)*.18f)-e*(.15f*sinf(i+(j+1)*.87f));
            mesh.quad(top-s*.68f,top+s*.68f,low+s*.68f,low-s*.68f,j==10?0xae8d53:i%2?0x711921:0x18343f);
        }
    }
    // The sand starts clear. Only equipment lost in the current fight belongs here.
}
}
