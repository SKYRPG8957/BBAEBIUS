#include "../Source/BBAEBIUS/RivalRhythm.h"
#include <cassert>
#include <cstdio>

using namespace Sand;

// Repeatable input scripts, not player telemetry. Use the same seed, gear and
// analog-facing commands on both revisions. No direct damage or forced outcome.
struct Result {
    int wins=0,losses=0,timeout=0,attacks=0,blocks=0,dodges=0,parries=0;
    float seconds=0,hurt=0;
};
static void fight(Result& r,Series series,int level,int tactic,int seed,bool trace=false,int hz=60){
    Game g;
    g.playerView=g.field=g.extendedStory=true;
    g.series=series;g.endless=series==Series::Infinite;g.level=level;
    g.rng.seed=unsigned(seed)*113u;g.climate.random.seed=unsigned(seed)*91u;
    g.climate.forced=Climate::Clear;
    // The power-test profile buys one sword tier per completed round.
    g.upgrades[0]=tactic==2?level-1:0;
    g.round();
    RivalRhythm rhythm;
    for(int k=0;k<hz*60&&g.phase==Fight;++k){
        g.trackEnemy();
        int keys=0;
        if(!k&&g.a.mounted&&tactic!=2)keys|=Ride;
        const float d=g.distance();
        if(d>(g.a.mounted?2.63f:1.72f))keys|=Forward;
        if(d<(g.a.mounted?3.37f:2.29f)){
            if(tactic==1&&g.b.swing>.38f&&g.b.swing<.515f)keys|=Guard;
            else if(tactic==1&&g.missile.flying()&&g.missile.flight-g.missile.time<.15f)keys|=Guard;
            else if(g.a.freeToAct()&&!g.a.cool&&g.a.charging<(tactic==1?.16f:.72f))keys|=Light;
        }
        const bool dodging=g.b.evading();
        const bool guarding=g.b.block;
        const auto mine=g.a.swingSerial,theirs=g.b.swingSerial;
        g.tick(1.f/hz,keys);rhythm.step(g,1.f/hz);
        if(trace&&(g.a.swingSerial!=mine||g.b.swingSerial!=theirs||g.contacts||g.b.block!=guarding))
            std::printf("seed %d t %.2f d %.2f A hp %.0f blade %.2f B hp %.0f blade %.2f guard %d cd %.2f move %d zone %d nerve %d contact %d\n",
                seed,g.roundTime,g.distance(),g.a.hp,g.a.swing,g.b.hp,g.b.swing,int(g.b.block),g.b.cool,
                g.b.move,g.b.target,int(g.nerve.move),g.contacts);
        r.blocks+=bool(g.blocks&2);
        r.parries+=bool(g.deflections&2);
        r.dodges+=g.b.evading()&&!dodging;
        assert(g.a.hp>=0&&g.b.hp>=0&&g.b.hp<=g.b.maxHp);
        assert(!g.b.block||g.b.canBlock());
    }
    r.hurt+=g.a.maxHp-g.a.hp;r.seconds+=g.roundTime;
    r.attacks+=int(g.b.swingSerial);
    if(g.phase==Defeat)++r.losses;
    else if(g.phase==Fight)++r.timeout;
    else ++r.wins;
}
int main(int argc,char** argv){
    if(argc>1&&argv[1][0]=='c'){
        // Unseen seeds, at native input rates. Avoid mistaking one 24-seed
        // sample or a specific refresh rate for general player difficulty.
        for(int hz:{30,60,120})for(int tactic:{0,1}){
            Result r;
            for(int seed=25;seed<=120;++seed)fight(r,Series::Story,1,tactic,seed,false,hz);
            std::printf("story opener %d Hz tactic=%d wins=%d losses=%d timeout=%d hurt=%.2f\n",
                hz,tactic,r.wins,r.losses,r.timeout,r.hurt/96);
        }
        return 0;
    }
    if(argc>1){
        Result opening;
        for(int seed=1;seed<=4;++seed)fight(opening,Series::Story,1,0,seed,true);
        return 0;
    }
    struct Bout {Series kind;int level;};
    constexpr Bout bouts[]={{Series::Classic,1},{Series::Classic,3},{Series::Story,1},
        {Series::Story,4},{Series::Story,11},{Series::Story,18},
        {Series::Infinite,10},{Series::Infinite,14},{Series::Infinite,20},
        {Series::Infinite,40},{Series::Infinite,100}};
    constexpr int samples=24;
    for(const auto& bout:bouts){
        for(int tactic=0;tactic<(bout.kind==Series::Infinite?3:2);++tactic){
            Result r;
            for(int i=1;i<=samples;++i)fight(r,bout.kind,bout.level,tactic,i);
            std::printf("mode=%d level=%d tactic=%d wins=%d losses=%d timeout=%d seconds=%.2f hurt=%.2f attacks=%d blocks=%d parries=%d dodges=%d\n",
                int(bout.kind),bout.level,tactic,r.wins,r.losses,r.timeout,r.seconds/samples,
                r.hurt/samples,r.attacks,r.blocks,r.parries,r.dodges);
        }
    }
}
