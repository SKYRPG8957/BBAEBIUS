// Deterministic isolated fights. This tests the combat model, separate
// from UE's mesh-contact campaign and keyboard regression.
#include "FieldPilot.h"
#include <cstdio>
#include <cstdlib>
using namespace Sand;

int main(int argc,char** argv){
    int rounds=argc>1?std::atoi(argv[1]):36;
    for(int level=1;level<=10;level++){
        int wins=0,dead=0,timed=0,hits=0,guard=0;
        double duration=0,hero=0,enemy=0;
        for(int trial=0;trial<rounds;trial++){
            Game g;
            g.field=true;
            g.level=level;
            g.endless=level>5;
            g.upgrades[0]=level-1;
            g.rng.seed=3411u+trial*137731u;
            g.climate.forced=Climate::Clear;
            g.round();
            g.a.p=g.a.face*(-3.0f);
            g.b.p=g.a.face*3.0f;
            for(int n=0;n<60*40&&g.phase==Fight;++n){
                int keys=fieldButtons(g,false,argc>2?std::atoi(argv[2]):1);
                if(argc==2){
                    keys=g.focused?0:Focus;
                    if(g.a.target!=Head&&!(g.prev&Aim))keys|=Aim;
                    if(g.distance()>1.7f)keys|=Sand::Forward;
                    if(g.distance()<3.2f&&g.a.freeToAct()&&!g.a.cool)keys|=Light;
                }
                g.tick(1.f/60,keys);
            }
            wins+=g.phase==Reward||g.phase==Champion;
            dead+=g.phase==Defeat;
            timed+=g.phase==Fight;
            hits+=g.hits;
            duration+=g.roundTime;
            hero+=100*g.a.hp/g.a.maxHp;
            enemy+=100*g.b.hp/g.b.maxHp;
            guard+=g.parries;
        }
        std::printf("%2d W%3d L%3d T%2d avg=%5.1fs hp=%4.1f npc=%4.1f hits=%4.1f parry=%d\n",
            level,wins,dead,timed,duration/rounds,hero/rounds,enemy/rounds,double(hits)/rounds,guard);
    }
}
