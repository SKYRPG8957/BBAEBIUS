#include "../Source/BBAEBIUS/PrivateBattle.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

using namespace Sand;
using namespace Sand::Custom;
namespace {
constexpr float tick=1.f/60.f;
struct Run {
    Room room{};
    Battle battle{};
    Input input[MaxPlayers]{};
    explicit Run(int weapon,float protection,int target=0){
        room.open();
        int second=-1;
        assert(room.join(second)==Error::Ok&&second==1);
        // Keep this damage comparison on the same two helmeted fighters
        // across changes to the default roster selection.
        assert(room.apply(0,Action::Character,0)==Error::Ok);
        assert(room.apply(1,Action::Character,target)==Error::Ok);
        assert(room.apply(0,Action::Weapon,weapon)==Error::Ok);
        assert(room.apply(1,Action::Ready,1)==Error::Ok);
        assert(room.apply(0,Action::Start)==Error::Ok);
        room.tick(3.f);
        battle.start(room);
        input[1].yaw=.5f*Tau;
        battle.fighters[0].p={};
        battle.fighters[1].p={1.73f,0,0};
        battle.fighters[1].armor=protection;
    }
    void step(int n){while(n-->0)battle.step(room,input,tick);}
    Fighter& victim(){return battle.fighters[1];}
    void swing(int ticks,BladeLine line,bool mace){
        input[0].line=line;
        input[0].keys=mace?Heavy:Light;
        step(ticks);input[0].keys=0;step(92-ticks);
    }
};

void comparison(){
    Run helmet(0,0),uncovered(0,0,Minwoo);
    helmet.swing(17,BladeLine::High,false);uncovered.swing(17,BladeLine::High,false);
    assert(helmet.victim().lastZone==Head&&uncovered.victim().lastZone==Head);
    assert(helmet.victim().armorWear(Head)>0&&!uncovered.victim().armorWear(Head));
    assert(uncovered.victim().hp<helmet.victim().hp);
    int arms=0,legs=0,heads=0,guards=0,plates=0;
    for(int hold:{12,17,21,26})for(float protection:{0.f,.18f,.32f}){
        for(auto line:{BladeLine::FromRight,BladeLine::LowRight,BladeLine::High}){
            Run g(0,protection);
            for(int k=0;k<4&&g.battle.winner<0;++k)g.swing(hold,line,false);
            const auto& v=g.victim();
            arms+=int(v.severed);legs+=int(v.legLost);heads+=int(v.headLost);
            plates+=int(v.armorBroken(v.lastZone));
            assert(v.touchSerial>0&&!v.touch(v.touchSerial).measured.valid());
            if(hold==12)assert(!v.severed&&!v.legLost&&!v.headLost);
            if(hold==26&&protection==0)assert(v.severed||v.legLost||v.headLost);
        }
    }
    for(int hold:{12,17,21,26}){
        Run g(1,0);
        g.input[1].keys=Guard;g.step(25);
        for(int k=0;k<5&&!g.victim().gear.shieldBroken;++k)g.swing(hold,BladeLine::High,true);
        guards+=int(g.victim().gear.shieldBroken);
        const auto& victim=g.victim();
        assert(victim.touchSerial>=3&&victim.touchSerial<=5&&victim.hp==victim.maxHp);
        assert(!victim.canBlock()&&victim.gear.shieldWear==1&&!victim.armorWear(Head));
        const auto& touch=victim.touch(victim.touchSerial);
        assert(touch.guarded&&!touch.parried&&!touch.measured.valid());
        std::printf("mace hold %d contacts %u board %.4f broken %d hp %.2f\n",hold,
                    g.victim().touchSerial,g.victim().gear.shieldWear,int(g.victim().gear.shieldBroken),g.victim().hp);
    }
    std::printf("60Hz private battles, four aimed cuts: arm=%d/12 leg=%d/12 head=%d/12 plates=%d/36 | board=%d/4\n",
                arms,legs,heads,plates,guards);
    assert(arms>=6&&legs>=6&&heads>=2&&heads<arms&&plates>=18&&guards==4);
}
}
int main(){comparison();}
