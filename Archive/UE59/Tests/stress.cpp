#include "../Source/BBAEBIUS/Duel.h"
#include <cstdio>
#include <cassert>
using namespace Sand;
int main(){
for(int mode=0;mode<2;mode++)for(int hz=30;hz<=120;hz*=2){
    int ends[6]={},blocked=0;float duration=0;
    for(int seed=1;seed<=100;seed++){
        Game g;g.veteran=mode;g.rng.seed=seed;g.restart();
        for(int i=0;i<hz*180;i++){
            int buttons=0;
            if(g.phase==Fight){
                if(!g.focused)buttons|=Focus;
                if(g.a.target!=Head && !(g.prev&Aim))buttons|=Aim;
                if((g.b.p-g.a.p).len()>1.7f)buttons|=Forward;
                if(g.a.freeToAct()&&!g.a.cool)buttons|=Light;
            }else if(g.phase==Reward&&g.wait>.9f)buttons|=One;
            else if(g.phase==Defeat||g.phase==Champion)break;
            g.tick(1.f/hz,buttons);
            assert(g.a.p.len()<=10.001f&&g.b.p.len()<=10.001f);
            assert(g.a.hp>=0 && g.a.hp<=g.a.maxHp && g.b.hp>=0 && g.b.hp<=g.b.maxHp);
            assert(!g.a.severed||!g.a.block);
            assert(!g.b.severed||!g.b.block);
        }
        if(g.phase!=Champion && g.phase!=Defeat)blocked++;
        ends[g.wins()]++;duration+=g.elapsed;
    }
    assert(blocked==0);
    printf("mode=%d hz=%d first-fifth loss %d %d %d %d %d, wins %d, timeout %d, average %.2fs\n",
        mode,hz,ends[0],ends[1],ends[2],ends[3],ends[4],ends[5],blocked,duration/100);
}}
