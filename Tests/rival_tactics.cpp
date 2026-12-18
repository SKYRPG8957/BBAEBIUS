#include "../Source/BBAEBIUS/RivalRhythm.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>

using namespace Sand;
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"%d %s\n",__LINE__,#x);std::abort();}}while(false)

static Game arena(int n=6, Series series=Series::Story){
    Game g;
    g.series=series;g.level=n;g.round();
    g.a.p={0,0,0};g.b.p={1.6f,0,0};
    // Choose the reader's stream separately from the combat stream.
    g.study.reader.beginRound(1,g.equipmentKey(g.b),g.equipmentKey(g.a));
    return g;
}
static void consider(Game& g){
    g.choose(g.b,g.a,g.distance(),g.think,true);
}
static void cross(Game& g,Fighter& striker,Fighter& victim){
    striker.start(Slash,0,&striker!=&g.a);striker.target=Leg;
    striker.swing=.385f;
    g.strike(striker,victim,.01f);
    g.strike(striker,victim,.01f); // the lingering swing must not be observed twice
    striker.interrupt();striker.cool=0;
}
static Game attacks(int n=6,Series series=Series::Story){
    Game g=arena(n,series);
    for(int i=0;i<3;++i){
        g.roundTime+=.65f;
        // One facing miss and two range misses. All have actually swung.
        g.b.p.x=i==1?1.6f:7.f;g.a.face.x=i==1?-1:1;
        cross(g,g.a,g.b);
        if(i<2)CHECK(!g.study.reader.confidence(g.roundTime));
    }
    g.b.p.x=1.6f;g.a.face.x=1;
    return g;
}
static Game defenses(int mode){
    Game g=arena();
    for(int i=0;i<3;++i){
        g.roundTime+=1.6f;
        g.a.dodge=mode>=2?.27f:0;g.a.block=mode<2;g.a.parry=mode==1?.11f:0;
        if(mode==3)g.b.p.x=7;
        cross(g,g.b,g.a);
        if(i<2)CHECK(!g.study.reader.confidence(g.roundTime));
    }
    g.a.dodge=g.a.parry=0;g.a.block=false;
    return g;
}
static void eligibility(){
    for(Series series:{Series::Classic,Series::Story,Series::Infinite}){
        for(int n=1;n<=(series==Series::Classic?5:12);++n){
            Game g=attacks(n,series);
            const bool learn=series!=Series::Classic&&g.b.rank>=3;
            CHECK((g.study.reader.confidence(g.roundTime)>0)==learn);
            CHECK(g.study.events.opponentMissed==learn);
            RivalRhythm rhythm;
            rhythm.step(g,.02f);
            CHECK(!g.study.events.opponentMissed);
            CHECK(learn?g.study.tendency<0:!g.study.tendency);
        }
    }
    Game g=attacks(7);
    CHECK(g.study.reader.confidence(g.roundTime)>.69f);
    g.b.guardZone=Leg;g.lanes[0].rival.guardZone=Head;
    g.swapFocus(g.lanes[0]);
    CHECK(g.b.guardZone==Chest&&g.lanes[0].rival.guardZone==Chest);
    CHECK(!g.study.reader.confidence(g.roundTime)&&!g.study.events.opponentMissed);
    for(int i=0;i<3;++i){
        g.roundTime+=.65f;
        cross(g,g.lanes[1].ally,g.lanes[1].rival);
    }
    CHECK(!g.study.reader.confidence(g.roundTime)&&!g.study.events.missed&&!g.study.events.opponentMissed);
    g=attacks();
    g.a.weapon++;consider(g);
    CHECK(!g.study.reader.confidence(g.roundTime));
    g=attacks();g.round();
    CHECK(!g.study.reader.confidence(g.roundTime));
}
static void guard(){
    Game g=attacks();
    g.rng.seed=11; // ordinary guard roll 0.276 lies between baseline and adjusted chance
    g.b.cool=.5f;
    g.roundTime+=.12f;
    Game early=g;consider(early);
    CHECK(!early.b.block&&!early.b.parry&&early.b.guardZone==Chest);
    g.roundTime+=.26f;
    Game changed=g;
    changed.prev=Heavy;changed.pendingAttack=Heavy;changed.bufferTime=.15f;
    changed.a.held=Light;changed.a.charging=.73f;changed.a.target=Head;
    consider(g);consider(changed);
    CHECK(g.b.block&&g.b.guardZone==Leg&&!g.b.parry&&g.b.cool==.5f);
    CHECK(g.b.block==changed.b.block&&g.b.guardZone==changed.b.guardZone);
    CHECK(g.think==changed.think&&g.rng.seed==changed.rng.seed);
    g.rng.seed=11;consider(g);
    CHECK(!g.b.block&&g.b.guardZone==Chest); // no per-frame reroll
    for(int i=0;i<6;++i){
        Game h=attacks();
        h.roundTime+=.38f;h.b.cool=.5f;h.rng.seed=11;
        if(i==0)h.b.severed=true;
        if(i==1)h.b.guard=12;
        if(i==2)h.opening=1;
        if(i==3)h.b.shieldDelay=.8f;
        if(i==4)h.b.parry=.1f;
        if(i==5)h.b.p.x=4;
        consider(h);
        CHECK(h.b.guardZone==Chest&&!h.b.block);
    }
    Game miss=attacks();miss.roundTime+=.4f;miss.rng.seed=7;miss.b.cool=.5f;
    consider(miss);
    CHECK(miss.b.guardZone==Leg&&!miss.b.block&&!miss.b.parry); // no guaranteed block or instant counter
}
static void feint(){
    for(int mode=0;mode<4;++mode){
        Game g=defenses(mode);
        CHECK((g.study.reader.confidence(g.roundTime)>.69f)==(mode!=3));
        CHECK(g.study.events.blocked==(mode<2)&&g.study.events.missed==(mode>=2));
        if(mode==3)continue;
        g.roundTime+=.38f;
        // The actual parry window takes precedence over the learned feint.
        if(mode==1){
            CHECK(g.opening>0&&g.b.stun>0);
            g.b.stun=0;g.b.cool=.25f;
            consider(g);CHECK(!g.study.feint);
            g.opening=0;
        }
        g.b.cool=.18f;consider(g);
        CHECK(!g.study.feint&&g.b.cool==.18f);
        g.sounds=0;g.b.cool=0;g.rng.seed=11;
        const float hp=g.a.hp;
        Dice stream=g.rng;
        const float think=rankRules(g.b.rank).think+.18f*stream.roll();
        consider(g);
        CHECK(g.study.feint&&g.b.charging>0&&!g.b.swing&&!g.b.held&&!g.b.parry&&!g.b.cool);
        CHECK(g.rng.seed==stream.seed&&std::abs(g.think-think)<.00001f);
        g.strike(g.b,g.a,.1f);
        CHECK(g.a.hp==hp&&!g.sounds);
        g.roundTime+=g.think;consider(g);
        CHECK(!g.study.feint&&!g.b.charging);
    }
}
static void pacing(){
    Game g=arena();
    RivalRhythm rhythm;
    g.roundTime=.02f;g.b.p.x=3.f;
    cross(g,g.b,g.a);
    CHECK(g.study.events.missed);
    g.b.p.x=1.37f;
    const unsigned seed=g.rng.seed;
    const float before=g.think;
    rhythm.step(g,.02f);
    CHECK(g.rng.seed==seed&&g.think==before&&!g.b.cool&&!g.b.swing);
    CHECK(g.study.tendency>.07f&&!g.study.spacing&&!g.study.events.missed);
    const float tendency=g.study.tendency;
    rhythm.step(g,.02f);CHECK(tendency==g.study.tendency);
    CHECK(!g.pace(g.b,g.distance()));
    g.rng.seed=8;consider(g);
    CHECK(g.study.spacing==tendency&&g.b.block&&g.pace(g.b,g.distance())<0);
    g.b.cool=.1f;CHECK(!g.pace(g.b,g.distance()));
    g.b.cool=0;
    for(int i=0;i<450;++i){g.roundTime+=.02f;rhythm.step(g,.02f);}
    CHECK(g.study.tendency<-.1f&&g.study.spacing==tendency);
    g.b.p.x=1.63f;g.rng.seed=8;consider(g);
    CHECK(g.pace(g.b,g.distance())>0);
    g.b.block=false;g.b.p.x=1.54f;g.roundTime+=.02f;cross(g,g.a,g.b);
    CHECK(g.study.events.received&&!g.study.events.dealt);
    g.roundTime+=.02f;cross(g,g.b,g.a);CHECK(g.study.events.dealt);
    rhythm.step(g,.02f);CHECK(!g.study.events.received&&!g.study.events.dealt);
    g.phase=Defeat;rhythm.step(g,.02f);
    CHECK(!g.study.tendency&&!g.study.spacing);
    g.round();g.roundTime=.02f;g.b.p.x=g.a.p.x+1.6f;rhythm.step(g,.02f);
    CHECK(std::abs(g.study.tendency)<.01f);
}
static void live(int hz){
    const float dt=1.f/hz;
    Game g=arena();
    RivalRhythm rhythm;
    g.think=50;g.b.p.x=8;
    for(int i=0;i<hz*3;++i){
        const int keys=i%hz==0?Light:i%hz==1?Dodge:0;
        g.tick(dt,keys);rhythm.step(g,dt);
    }
    CHECK(!g.study.reader.confidence(g.roundTime));
    // Run three real NPC windups through Game::tick. Holding Guard alone
    // produces no evidence between blows, and the feint creates no fourth hit.
    g=arena();g.orbit=0;g.think=50;
    g.study.reader.beginRound(8,g.equipmentKey(g.b),g.equipmentKey(g.a));
    int clashes=0;
    for(int i=0;i<hz*7;++i){
        if(i%(2*hz)==hz)g.b.start(Slash,0,true);
        g.tick(dt,Guard);rhythm.step(g,dt);
        if(g.sounds&Clash)++clashes;
        CHECK((g.study.reader.confidence(g.roundTime)>0)==(clashes==3));
    }
    CHECK(clashes==3&&g.b.freeToAct()&&!g.b.cool&&!g.a.injury[Chest]);
    g.think=0;g.tick(dt,Guard);rhythm.step(g,dt);
    CHECK(g.study.feint&&g.b.charging>0&&!g.b.swing&&!(g.sounds&(Whoosh|Hit|Clash)));
    for(int n:{10,15,21}){
        Game master=arena(n,Series::Infinite);
        master.field=true;master.round();
        if(master.a.mounted){
            Game riding=master;RivalRhythm horseBrain;
            bool snared=false;
            for(int t=0;t<12*hz&&!riding.mount.fled;++t){
                riding.tick(dt,0);horseBrain.step(riding,dt);
                CHECK(riding.a.hp==riding.a.maxHp&&riding.a.root==0);
                snared|=riding.mount.snare>0;
                CHECK(horseBrain.mounted==riding.a.mounted);
            }
            CHECK(snared&&riding.mount.hits==3&&riding.mount.fled);
            CHECK(!riding.a.mounted&&riding.a.knock>0);
            CHECK(!riding.study.feet.closing&&!riding.study.feet.returnUntil);
            // Same seed and opponent, with the player on foot from the start.
            master.a.mounted=false;
        }
        bool caught=false,finish=false;
        for(int t=0;t<12*hz&&!master.a.knock;++t){
            master.tick(dt,0);rhythm.step(master,dt);
            if(master.a.root>0)caught=true;
            if(caught&&master.b.finisher&&master.b.swing>0&&master.b.move==Thrust)finish=true;
        }
        CHECK(caught&&finish&&master.a.knock>0&&master.a.hp<master.a.maxHp);
    }
    Game closer=attacks(9);
    closer.roundTime+=.4f;closer.a.root=1;closer.study.tendency=.18f;consider(closer);
    CHECK(closer.b.finisher&&closer.b.swing>0&&!closer.b.block&&!closer.study.spacing);
    std::printf("Rival tactics at %d Hz: cancellation, guard feint, net and finisher passed\n",hz);
}
static Game guardedDraw(){
    auto g=arena(10);
    g.a.block=true;g.roundTime=.86f;g.b.p.x=1.65f;consider(g);
    const auto& feet=g.study.feet;
    CHECK(feet.drawUntil>g.roundTime&&feet.returnUntil>feet.drawUntil&&feet.next>feet.returnUntil);
    CHECK(g.pace(g.b,g.distance())<0&&!g.b.swing);
    CHECK(g.pace(g.b,feet.limit+.3f)>0);
    return g;
}
static void footwork(){
    auto g=guardedDraw();
    const auto feet=g.study.feet;
    g.b.p.x=feet.limit;
    CHECK(!g.pace(g.b,g.distance()));
    g.roundTime=feet.drawUntil+.02f;
    CHECK(g.pace(g.b,g.distance())>0);
    Game noGap=g;consider(noGap);
    CHECK(!noGap.b.swing&&!noGap.b.finisher);
    // A recovery is visible at the normal decision. A point from the edge
    // of range still obeys the original sword's reach and windup.
    g.a.block=false;g.a.cool=.24f;consider(g);
    CHECK(g.b.swing>.38f&&g.b.move==Thrust&&g.b.finisher&&g.b.reach()>=g.distance());
    CHECK(!g.study.feet.drawUntil&&!g.study.feet.returnUntil);
    g=guardedDraw();g.roundTime=feet.returnUntil+.01f;
    CHECK(!g.pace(g.b,1.19f)); // hold after re-entry
    g=guardedDraw();g.a.block=false;g.a.cool=.1f;g.b.p.x=2.80f;consider(g);
    CHECK(!g.b.swing&&g.pace(g.b,g.distance())>0); // no artificial reach
    for(int n=0;n<12;++n){
        auto h=guardedDraw();
        switch(n){
            case 0:h.b.stun=.3f;break;
            case 1:h.b.root=1;break;
            case 2:h.b.locked=.4f;break;
            case 3:h.b.legLost=true;h.b.hop=.5f;break;
            case 4:h.b.ankle=true;break;
            case 5:h.b.trauma.limp=.60f;break;
            case 6:h.b.slow=.5f;break;
            case 7:h.b.breath=24;break;
            case 8:h.b.headLost=true;break;
            case 9:h.b.topple(.8f);break;
            case 10:h.opening=.7f;break;
            default:h.b.hp=0;break;
        }
        RivalRhythm beat;
        beat.bout=h.boutId;beat.focus=h.focusChanges;
        beat.step(h,.016f);
        CHECK(!h.study.feet.drawUntil&&!h.study.feet.returnUntil);
    }
    for(int n:{1,3,5,6,7}){
        auto novice=arena(n);
        novice.roundTime=.85f;novice.a.block=true;consider(novice);
        CHECK(!novice.study.feet.drawUntil);
    }
    auto bridge=arena(8);
    bridge.roundTime=.85f;bridge.a.block=true;bridge.b.cool=.17f; // inspect movement between strikes
    bridge.b.p={DeckX-.25f,0,DeckZ};bridge.a.p=bridge.b.p-V{1.72f,0,0};
    consider(bridge);
    CHECK(!bridge.study.feet.drawUntil&&bridge.pace(bridge.b,bridge.distance())>=0);
    auto fleeing=arena(10);fleeing.a.block=true;fleeing.roundTime=.76f;
    fleeing.study.feet.closing=-2;consider(fleeing);
    CHECK(!fleeing.study.feet.drawUntil);
    auto slinger=arena(11,Series::Infinite);slinger.a.block=true;slinger.roundTime=.75f;
    consider(slinger);CHECK(!slinger.study.feet.drawUntil);
    auto varied=arena(33,Series::Infinite);varied.a.block=true;varied.roundTime=.86f;
    varied.b.p.x=1.65f+weaponLength(varied.b.school);consider(varied);
    CHECK(varied.study.feet.drawUntil>varied.roundTime&&varied.study.feet.drawUntil<feet.drawUntil);
    auto fresh=guardedDraw();fresh.round();CHECK(!fresh.study.feet.drawUntil&&!fresh.study.feet.returnUntil);
    auto rested=arena(9);rested.a.cool=.18f;
    auto tired=rested;tired.b.breath=14;
    const float penalty=.17f*tired.b.exhaustion();
    consider(rested);consider(tired);
    CHECK(rested.b.finisher&&tired.b.finisher&&rested.b.move==tired.b.move);
    CHECK(fabsf(tired.b.wind-rested.b.wind-penalty)<.00001f);
    CHECK(fabsf(tired.b.cool-rested.b.cool-penalty*(.39f/.17f))<.00001f);
}
static void guardedExchange(int hz){
    for(int n:{9,10,14,15,33}){
        auto g=arena(n,n>10?Series::Infinite:Series::Story);
        g.field=g.playerView=true;
        g.b.p={1.65f+weaponLength(g.b.school),0,0};
        g.think=.1f;
        RivalRhythm rhythm;
        float high=g.distance(),low=high;
        int draws=0,returns=0;
        bool backing=false;
        for(int i=0;i<6*hz;++i){
            g.tick(1.f/hz,Guard);rhythm.step(g,1.f/hz);
            CHECK(!g.b.swing&&!g.b.finisher&&!g.missile.flying());
            const bool retreat=g.study.feet.drawUntil>g.roundTime;
            if(retreat&&!backing)++draws;
            if(!retreat&&backing)++returns;
            backing=retreat;
            low=fminf(low,g.distance());high=fmaxf(high,g.distance());
        }
        CHECK(draws>=2&&returns>=2&&high-low>.34f&&high<3.1f);
        for(int i=0;i<2*hz&&!g.b.swing;++i){g.tick(1.f/hz,0);rhythm.step(g,1.f/hz);}
        CHECK(g.b.swing>0&&g.b.finisher&&g.b.reach()>=g.distance());
    }
    std::printf("Rank-five draw, return and punish across five bouts at %d Hz passed\n",hz);
}
int main(){
    eligibility();guard();feint();pacing();footwork();
    for(int hz:{30,60,120}){live(hz);guardedExchange(hz);}
    std::puts("B1 and N2 integration passed");
}
