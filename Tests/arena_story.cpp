#include "../Source/BBAEBIUS/RivalRhythm.h"
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include <cmath>
using namespace Sand;
#define CHECK(x) do{ if(!(x)){std::fprintf(stderr,"%d %s\n",__LINE__,#x);std::abort();} } while(false)

static Game at(int level,Series series=Series::Story){
    Game g;
    g.field=true;g.selectSeries(series);
    g.level=level;g.round();
    return g;
}

static void schedule(){
    for(Series series:{Series::Classic,Series::Story,Series::Infinite}){
        for(int n=1;n<=(series==Series::Classic?FinalRound:StoryLength);++n){
            Game check=at(n,series);
            for(int pass=0;pass<2;++pass){
                CHECK(std::abs(check.a.p.x+check.b.p.x)<.0001f);
                CHECK(std::abs(check.a.p.y+check.b.p.y)<.0001f);
                CHECK(check.a.p.z==check.b.p.z);
                check.a.p.x=105;
                check.round();
            }
        }
    }
    Game g=at(1);
    for(int n=1;n<=StoryLength;++n){
        CHECK(g.phase==Fight&&g.level==n&&g.card.stage==(n+1)/2&&g.card.bout==2-(n%2));
        CHECK(g.b.school==StoryCard[n-1].school && g.b.rank==StoryCard[n-1].rank);
        CHECK(g.a.mounted==(n==7)&&g.horseUnlocked()==(n==7));
        CHECK(g.card.bridge()==(n==8));
        for(auto& lane:g.lanes)if(g.card.teams())lane.rival.finish(Condition::Incapacitated);
        g.b.finish(Condition::Incapacitated);
        g.tick(.01f,0);
        CHECK(g.phase==(n==StoryLength?Champion:Reward));
        CHECK(g.wins()==n);
        for(int j=0;j<10;++j)g.tick(.1f,0);
        if(n<StoryLength){
            g.tick(.02f,One);g.tick(.02f,ContinueRun);
            CHECK(g.upgrades[0]==n);
        }
    }
    g.tick(.02f,ContinueRun);
    CHECK(g.phase==Reward&&g.endless&&g.series==Series::Infinite);
    g.tick(.02f,Three);g.tick(.02f,ContinueRun);
    CHECK(g.level==11&&g.phase==Fight&&g.b.school==School::Slinger);
    g.selectSeries(Series::Infinite);
    CHECK(g.level==1&&g.endless&&g.a.hp==100&&g.b.rank==1);
    for(int level:{2,3,4,5,6,7,8,9,10,11,15,20,50,100,1000,1000000}){
        g.level=level;g.round();
        CHECK(g.b.rank==(level>=10?5:level>=7?4:level>=5?3:level>=3?2:1));
        CHECK(g.phase==Fight&&!g.finale()&&std::isfinite(g.b.hp)&&g.b.hp>0);
        g.b.finish(Condition::Incapacitated);
        g.tick(.01f,0);
        CHECK(g.phase==Reward&&g.wins()==level);
    }
    CHECK(at(100,Series::Infinite).b.power>at(10,Series::Infinite).b.power);
    CHECK(at(100,Series::Infinite).b.maxHp>at(20,Series::Infinite).b.maxHp);
}
static void rotation(){
    // Pin the schedule independently of StoryCard and check six distinct
    // classes in *each* late cycle, even far into a saved endless run.
    constexpr School story[]={School::Murmillo,School::Thraex,School::Hoplomachus,School::Secutor,
        School::Retiarius,School::Murmillo,School::Retiarius,School::Retiarius,
        School::Hoplomachus,School::Secutor};
    constexpr int ranks[]={1,1,2,2,3,3,3,4,5,5};
    constexpr School early[]={School::Murmillo,School::Thraex,School::Secutor,
                              School::Hoplomachus,School::Retiarius};
    for(int n=1;n<=10;++n){
        auto card=fixture(Series::Story,n);
        CHECK(card.school==story[n-1]&&card.rank==ranks[n-1]);
        CHECK(fixture(Series::Infinite,n).school==early[(n-1)%5]);
    }
    CHECK(fixture(Series::Infinite,11).school==School::Slinger);
    for(int start:{11,12,15,16,17,100,1000000,2147483642}){
        bool seen[7]{};
        for(int j=0;j<6;++j){
            const auto card=fixture(Series::Infinite,start+j);
            CHECK(card.rank==5&&card.bout==start+j&&card.prestige==start+j-10);
            CHECK(card.mounted()==(start+j>=15));
            CHECK(card.school!=School::Open&&!seen[int(card.school)]);
            seen[int(card.school)]=true;
        }
        for(int i=1;i<=6;++i)CHECK(seen[i]);
    }
}

static void team(int hz){
    Game g=at(7);
    CHECK(g.standing(true)==5&&g.standing(false)==5&&g.a.mounted);
    CHECK(g.b.rank==3&&g.b.school==School::Retiarius);
    for(int i=0;i<4;++i){
        CHECK(g.lanes[i].ally.rank==2&&g.lanes[i].rival.rank==3);
        CHECK(g.lanes[i].rival.school==(i<2?School::Secutor:School::Murmillo));
    }
    g.tick(1.f/hz,Ride);CHECK(!g.a.mounted);
    for(int i=0;i<hz;++i)g.tick(1.f/hz,0);
    g.tick(1.f/hz,Ride);CHECK(g.a.mounted);
    g.tick(1.f/hz,0);
    g.b.hp=23;
    g.b.start(Thrust,1,true);
    g.tick(1.f/hz,CycleRival);
    CHECK(g.b.slot!=0&&g.focusChanges==1&&!g.b.swing);
    bool kept=false;
    for(const auto& lane:g.lanes)if(!lane.rival.slot)kept=lane.rival.hp==23&&!lane.rival.swing;
    CHECK(kept);
    g=at(7);
    for(int i=0;i<hz*8;++i)g.tick(1.f/hz,0);
    bool fought=false;
    for(const auto& lane:g.lanes)
        fought|=lane.ally.hp<lane.ally.maxHp||lane.rival.hp<lane.rival.maxHp;
    CHECK(fought);
    g=at(7);
    for(auto& lane:g.lanes)lane.ally.finish(Condition::Incapacitated);
    g.think=100;g.b.p=g.a.p+V{2,0,0};
    for(int i=0;i<hz*14;++i){
        g.tick(1.f/hz,0);
        CHECK(g.a.hp==g.a.maxHp);
        for(const auto& lane:g.lanes)CHECK(!lane.rival.swing);
    }
    CHECK(g.standing(true)==1&&g.standing(false)==5);
    for(int n=4;n>=0;--n){
        g.b.finish(Condition::Incapacitated);
        g.tick(1.f/hz,0);
        CHECK(g.standing(false)==n);
        if(n>0)CHECK(g.b.hp>0&&g.phase==Fight&&g.handOver>.54f&&!g.b.swing);
        else CHECK(g.phase==Reward&&g.wins()==7);
    }
    for(int i=0;i<hz;++i)g.tick(1.f/hz,0);
    g.tick(1.f/hz,Three|ContinueRun);
    CHECK(g.level==8&&g.upgrades[1]==1&&g.card.bridge()&&!g.a.mounted&&!g.b.mounted);
    CHECK(g.standing(true)==1&&g.standing(false)==1);
    CHECK(g.b.school==School::Retiarius&&g.b.rank==4);
    CHECK(g.a.p.z==DeckZ && g.b.p.z==DeckZ);
    for(int k=0;k<3*hz;++k){
        g.tick(1.f/hz,Left|Back|Ride);
        CHECK(!g.a.mounted&&std::fabs(g.a.p.x)<=DeckX&&std::fabs(g.a.p.y)<=DeckY);
        CHECK(g.b.p.z==DeckZ&&g.a.p.z==DeckZ);
    }
}
static void riderLanes(int hz){
    auto g=at(7);
    const float dt=1.f/hz;
    g.b.p=g.a.p+V{9,0};g.b.root=60;g.think=60;
    auto& lane=g.lanes[0];
    lane.ally.finish(Condition::Incapacitated);
    lane.rival.p=g.a.p+V{1.76f,.5f};
    lane.rivalThink=0;
    const int slot=g.b.slot;
    for(int i=0;i<20*hz&&g.a.mounted;++i){
        g.tick(dt,0);
        CHECK(g.b.slot==slot&&g.a.hp==g.a.maxHp&&!g.a.trauma.evidence);
    }
    CHECK(g.mount.hits==3&&g.mount.fled&&!g.a.mounted);
    for(int i=0;i<3*hz;++i){
        g.tick(dt,i%2?Ride:0);
        CHECK(!lane.rival.swing&&!lane.challengesRider&&g.a.hp==g.a.maxHp);
    }
    CHECK(g.b.slot==slot&&g.standing(false)==5);

    // A committed strike is never retargeted mid-windup to the rider.
    g=at(7);g.think=60;g.b.root=60;
    lane.rival.p=g.a.p+V{1.8f,0};lane.rival.face={-1,0};
    lane.ally.p=g.a.p+V{4,0};
    lane.rival.start(Slash,.42f,true);lane.rival.swing=.385f;
    g.tick(dt,0);
    CHECK(!g.mount.hits&&!lane.challengesRider);
    // A manual dismount cancels an in-flight attack by an extra without
    // letting it land on either the player or the fighter in that lane.
    lane.rival.start(Slash,.42f,true);lane.rival.swing=.48f;
    lane.challengesRider=true;
    g.tick(dt,Ride);g.tick(dt,0);
    CHECK(!lane.rival.swing&&!g.mount.hits&&g.a.hp==g.a.maxHp);
}
static void master(){
    Game g=at(10);
    g.a.p={0,0,0};g.b.p={1.6f,0,0};
    g.choose(g.b,g.a,g.distance(),g.think,true);
    CHECK(!g.b.swing&&!g.hasOpening(g.a));
    g.a.cool=.3f;
    g.choose(g.b,g.a,g.distance(),g.think,true);
    CHECK(g.b.finisher&&g.b.swing>0);
    Game defended=g,dodge=g;
    defended.a.block=true;
    defended.b.swing=dodge.b.swing=g.b.swing=.385f;
    dodge.a.dodge=.3f;
    defended.strike(defended.b,defended.a,.01f);
    dodge.strike(dodge.b,dodge.a,.01f);
    g.strike(g.b,g.a,.01f);
    CHECK(g.a.trauma.falling()&&g.a.knock>0&&g.a.hp>0);
    g.exposedFor=3;
    CHECK(!g.hasOpening(g.a));
    g.a.knock=0;
    CHECK(!g.hasOpening(g.a));
    CHECK(defended.a.hp==100&&!defended.a.knock&&defended.a.guard<100);
    CHECK(dodge.a.hp==100&&!dodge.a.knock);
    g=at(3);
    CHECK(g.b.school==School::Hoplomachus);
    Fighter sword;g.b.move=sword.move=Thrust;
    CHECK(g.b.reach()>sword.reach()+.5f);
    Fighter little,large;little.school=School::Thraex;large.school=School::Murmillo;
    little.block=large.block=true;
    little.receive(Slash,Chest,1,1);large.receive(Slash,Chest,1,1);
    CHECK(large.guard>little.guard);
}
static void missiles(int hz){
    Game g=at(11,Series::Infinite);
    g.a.p={0,0,0};g.b.p={10,0,0};g.exposedFor=1;
    g.choose(g.b,g.a,g.distance(),g.think,true);
    CHECK(g.b.throwing==Throw::Stone&&!g.missile.flying()&&!g.b.canBlock());
    g.b.swing=.385f;g.strike(g.b,g.a,.01f);
    CHECK(g.missile.type==Throw::Stone&&g.missile.flight>.4f&&g.a.hp==100);
    Game moved=g,guarded=g;
    moved.a.p.y=2;guarded.a.block=true;
    for(int i=0;i<hz*2;++i){
        g.advanceMissile(1.f/hz);moved.advanceMissile(1.f/hz);guarded.advanceMissile(1.f/hz);
    }
    CHECK(!g.missile.flying()&&g.a.hp<100&&g.a.knock>0);
    CHECK(moved.a.hp==100&&guarded.a.hp==100&&guarded.a.guard<100);
    g=at(8);g.b.p=g.a.p+V{4,0,0};
    for(int k=0;k<25&&!g.b.swing;++k)g.choose(g.b,g.a,4,g.think,true);
    CHECK(!g.b.canBlock()&&g.b.throwing==Throw::CastNet);
    g.b.swing=.385f;g.strike(g.b,g.a,.01f);
    CHECK(g.missile.type==Throw::CastNet);
    for(int i=0;i<hz;++i)g.advanceMissile(1.f/hz);
    CHECK(g.a.root>0&&!g.missile.flying());
    g.restart();CHECK(!g.missile.flying()&&!g.a.root);
}

static void eliteNet(int hz){
    const float dt=1.f/hz;
    auto ready=[](float dist){
        auto g=at(10,Series::Infinite);
        CHECK(g.b.school==School::Retiarius&&g.b.rank==5);
        g.a.p={};g.b.p={dist,0,0};g.exposedFor=1;
        return g;
    };
    auto decide=[](Game& g){g.choose(g.b,g.a,g.distance(),g.think,true);};
    for(int blocked=0;blocked<8;++blocked){
        Game g=ready(4.4f);
        if(blocked==0)g.exposedFor=0;
        if(blocked==1)g.a.block=true;
        if(blocked==2)g.a.dodge=.2f;
        if(blocked==3)g.b.severed=true;
        if(blocked==4)g.b.throwWait=1.f;
        if(blocked==5)g.a.root=1.f;
        if(blocked==6)g.missile.type=Throw::CastNet;
        if(blocked==7)g.b.p.x=6.4f;
        decide(g);
        CHECK(g.b.throwing==Throw::None&&!g.b.swing);
    }
    // An exposed target already within reach gets the trident, not a setup.
    for(float gap:{1.6f,2.58f,3.f}){
        auto g=ready(gap);
        decide(g);
        CHECK(g.b.move==Thrust&&g.b.finisher&&g.b.throwing==Throw::None&&g.b.reach()>=gap);
        g.b.swing=.385f;g.strike(g.b,g.a,.01f);
        CHECK(g.a.knock>0&&g.a.hp<100);
    }
    auto g=ready(4.4f);
    decide(g);
    CHECK(g.b.throwing==Throw::CastNet&&!g.b.finisher&&g.b.move==Net);
    Game lost=g;
    lost.b.severed=true;lost.b.swing=.385f;
    lost.strike(lost.b,lost.a,.01f);
    CHECK(!lost.missile.flying()&&lost.b.throwing==Throw::None);
    g.b.swing=.385f;g.strike(g.b,g.a,.01f);
    CHECK(g.missile.type==Throw::CastNet&&!g.missile.finisher);
    Game guard=g,evade=g;
    guard.a.block=true;evade.a.p.y=2;
    for(int i=0;i<hz;++i){
        g.advanceMissile(dt);guard.advanceMissile(dt);evade.advanceMissile(dt);
    }
    CHECK(!guard.a.root&&!evade.a.root&&!guard.a.knock&&!evade.a.knock);
    CHECK(g.a.root>0&&!g.a.knock&&g.a.hp==g.a.maxHp);
    g.exposedFor=0;
    CHECK(g.hasOpening(g.a));
    g.a.block=true;
    CHECK(!g.hasOpening(g.a));

    // Observe a natural approach, net, bind, then finishing strike with
    // no forced attack timers, projectile or target state.
    for(int bout:{10,15,21}){
        auto live=at(bout,Series::Infinite);
        CHECK(live.b.school==School::Retiarius&&live.a.mounted==(bout>=15));
        const bool mounted=live.a.mounted;
        bool thrown=false,bound=false,finish=false,ejected=false;
        for(int i=0;i<hz*(mounted?25:12)&&live.a.hp>=live.a.maxHp;++i){
            live.tick(dt,0);
            if(live.missile.type==Throw::CastNet)thrown=true;
            if(live.a.root>0||live.mount.snare>0){CHECK(thrown);bound=true;}
            if(bound&&live.b.finisher&&live.b.move==Thrust&&live.b.swing>0)finish=true;
            if(mounted&&!ejected){
                CHECK(live.a.hp==live.a.maxHp&&!live.a.root);
                if(live.mount.fled){
                    CHECK(!live.a.mounted&&live.mount.hits==3&&live.a.knock>0);
                    ejected=true;
                }
            }
        }
        CHECK(thrown&&bound&&finish&&live.a.knock>0&&live.a.hp<live.a.maxHp);
        CHECK(!live.a.mounted&&ejected==mounted);
    }
    std::printf("Elite net, guard, evade, lost hand and trident finish passed at %d Hz\n",hz);
}

// Drive the same inputs as a player. Do not set health, timers or the outcome here.
static bool play(int hz,int seed){
    auto g=at(1);
    RivalRhythm rhythm;
    g.rng.seed=seed;
    g.climate.random.seed=1000+seed;
    int reached=0,kills=0;
    for(int frame=0;frame<420*hz&&g.phase!=Champion&&g.phase!=Defeat;++frame){
        int keys=0;
        if(g.phase==Reward){
            if(g.wait>.94f)keys=((g.level==3||g.level==6)?Three:One)|ContinueRun;
        }else{
            if(!g.focused)keys|=Focus;
            if(g.a.target!=Head&&!(g.prev&Aim))keys|=Aim;
            if(g.distance()>(g.a.mounted?2.48f:1.71f))keys|=Forward;
            if(g.b.swing>.38f&&g.b.swing<.52f&&g.distance()<g.b.reach()+.3f)keys|=Guard;
            else if(g.missile.flying()&&g.missile.flight-g.missile.time<.18f)keys|=Guard;
            else if(g.a.freeToAct()&&!g.a.cool&&g.distance()<(g.a.mounted?3.56f:2.55f)){
                // Against a master, present an opening and commit only after a parry.
                if(g.b.rank<5||((g.b.stun>.1f||g.b.broken||g.opening>.78f)&&g.a.charging<.38f))keys|=Light;
            }
        }
        int before=g.standing(false);
        g.tick(1.f/hz,keys);
        rhythm.step(g,1.f/hz);
        if(g.card.teams()&&g.standing(false)<before)kills+=before-g.standing(false);
        if(g.level>reached)reached=g.level;
        CHECK(g.a.hp>=0&&g.b.hp>=0&&(!g.b.block||g.b.canBlock()));
        if(g.card.bridge())CHECK(!g.a.mounted&&g.b.p.z==DeckZ);
    }
    std::printf("%d Hz seed %d reached %d, phase %d, team KOs %d, time %.1f, gap %.1f\n",
        hz,seed,reached,g.phase,kills,g.elapsed,g.distance());
    std::fflush(stdout);
    CHECK(g.phase==Champion||g.phase==Defeat);
    return g.phase==Champion;
}

int main(){
    schedule();rotation();master();
    for(int hz:{30,60,120}){
        team(hz);missiles(hz);eliteNet(hz);riderLanes(hz);
        int crowns=0;
        for(int seed:{18,42,186,87,649,201})crowns+=play(hz,seed);
        std::printf("Champions %d at %d Hz\n",crowns,hz);
        CHECK(crowns>0);
    }
    std::puts("Story, 5v5 engagement, bridge, elite openings, infinite scaling and missiles passed");
}
