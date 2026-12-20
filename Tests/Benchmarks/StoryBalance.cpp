#include "../../Source/BBAEBIUS/RivalRhythm.h"
#include "../../Source/BBAEBIUS/ArmorerGoods.h"
#include "../../Source/BBAEBIUS/RideDrive.h"
#include <cassert>
#include <cstdio>
#include <cstring>

using namespace Sand;

// Repeatable input scripts, not player telemetry. Use the same seed, gear and
// analog-facing commands on both revisions. No direct damage or forced outcome.
struct Result {
    int wins=0,timeout=0,blocks=0;
    float seconds=0;
};
static void fight(Result& r,int level,int tactic,int seed){
    constexpr int hz=60;
    Game g;
    g.playerView=g.field=g.extendedStory=true;
    g.series=Series::Story;g.level=level;
    g.rng.seed=unsigned(seed)*113u;g.climate.random.seed=unsigned(seed)*91u;
    g.climate.forced=Climate::Clear;
    // Spend the previous rounds' purses under the original prices.
    g.horsePairContact=&RidePair::clearance;g.mountedContact=&resolveMounted;
    if(tactic!=0){
        g.level=1;
        g.round();
        for(int k=1;k<level;++k){
            g.purse.settle(g.boutId,k,g.card.teams());
            int slot=k==1?Armorer::Cuirass:k==2?Armorer::Shield:k==3?(tactic!=2?Armorer::Sword:Armorer::Spear):
                k%2==1?(tactic!=2?Armorer::Sword:Armorer::Spear):k%4==0?Armorer::Cuirass:Armorer::Shield;
            int shape=slot==Armorer::Cuirass&&k>3?2:slot==Armorer::Shield?0:tactic!=2?0:1;
            if(g.purse.gold>=g.purse.quote(slot,shape))g.purse.order(g.boutId,slot,g.purse.tier(slot)+1,g.upgrades,shape);
            g.nextBout();
        }
        Shop::fitPlayer(g);
    }else g.round();
    RivalRhythm rhythm;
    for(int k=0;k<hz*150&&g.phase==Fight;++k){
        g.trackEnemy();
        int keys=0;
        const float d=g.distance();
        if(d>(g.a.mounted?(g.b.mounted?2.59f:1.88f):tactic==2?1.91f:1.47f))keys|=Forward;
        if(d<(g.a.mounted?(g.b.mounted?3.45f:2.58f):tactic==2?2.70f:2.09f)){
            if(tactic!=3&&tactic&&g.b.swing>.38f&&g.b.swing<.502f)keys|=Guard;
            else if(tactic==1&&g.missile.flying()&&g.missile.flight-g.missile.time<.15f)keys|=Guard;
            else if(tactic==4){
                const int turn=int(g.a.swingSerial%4);
                constexpr float pace[]={.18f,.57f,.38f,.31f};
                if(g.a.freeToAct()&&!g.a.cool&&g.a.charging<pace[turn])keys|=turn==3?Heavy:Light;
            }
            else if(g.a.freeToAct()&&!g.a.cool&&g.a.charging<(tactic==1?.44f:tactic==2?.23f:tactic==3?.185f:.72f))keys|=tactic==2?Heavy:Light;
        }
        g.tick(1.f/hz,keys);rhythm.step(g,1.f/hz);
        r.blocks+=bool(g.blocks&2);
        assert(g.a.hp>=0&&g.b.hp>=0&&g.b.hp<=g.b.maxHp);
        assert(!g.b.block||g.b.canBlock());
    }
    r.seconds+=g.roundTime;
    if(g.phase==Fight)++r.timeout;
    else if(g.phase!=Defeat)++r.wins;
}
int main(int argc,char** argv){
    if(argc>2||(argc==2&&std::strcmp(argv[1],"--quick")!=0))return 2;
    const int n=argc==2?8:32;
    int wins[5]={},timeout=0;
    std::printf("per bout and style: %d seeds, 60 Hz, clear. w wins, t timeouts, s seconds, b blocks\n",n);
    puts("    no gear                sword + guard          spear + guard          rush                   mixed + guard");
    for(int i=1;i<=18;++i){
        printf("%2d",i);
        for(int tactic=0;tactic<=4;++tactic){Result r;
            for(int seed=1;seed<=n;++seed)fight(r,i,tactic,seed);
            wins[tactic]+=r.wins;timeout+=r.timeout;
            printf(" %2dw %2dt %4.1fs %3.1fb",r.wins,r.timeout,r.seconds/n,float(r.blocks)/n);
        }
        puts("");fflush(stdout);
    }
    std::printf("wins by style of %d:",18*n);
    int total=0;
    for(int w:wins){total+=w;std::printf(" %d",w);}
    std::printf("  total %d/%d, timeout %d\n",total,n*18*5,timeout);
    return timeout?1:0;
}
