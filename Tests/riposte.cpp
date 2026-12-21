#include <initializer_list>
#include "Duel.h"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace Sand;
static Game attempt(float dt,bool defend){
    Game g;
    g.field=g.playerView=g.liveContacts=true;g.round();g.think=100;
    g.a.p={0,0};g.b.p={1.64f,0};g.a.face={1,0};g.b.face={-1,0};
    g.a.cool=0;
    g.tick(dt,Guard);assert(g.a.block&&g.a.parry>0);
    if(defend){
        g.b.start(Thrust,.14f,true);g.b.swing=.414f;
        Contact c;c.shield=true;c.time=.42f;c.velocity=9.f;c.zone=Arm;c.closing=8;
        g.resolve(g.b,g.a,&c);
        assert(g.parries==1&&g.a.hp==100&&g.deflections==1&&g.b.stun>.8f);
    }
    return g;
}
int main(int argc,char** argv){
    bool baseline=argc==2&&std::strcmp(argv[1],"--baseline")==0;
    for(float hz:{30.f,60.f,90.f,120.f,144.f}){
        float dt=1/hz;
        for(int key:{int(Light),int(Heavy)}){
            Game g=attempt(dt,true);
            g.tick(dt,key);
            for(int i=1;i<int(hz*.15);++i)g.tick(dt,0);
            printf("%.0f Hz key %d swing %.3f\n",hz,key,g.a.swing);
            if(baseline){assert(!g.a.swing);continue;}
            assert(g.a.swing>0&&g.a.move==(key==Light?Slash:Thrust));
            g=attempt(dt,true);g.tick(dt,0);g.tick(dt,Guard);
            assert(!g.a.parry&&g.a.block);
            for(int i=0;i<int(.36f*hz);++i)g.tick(dt,0);
            g.tick(dt,Guard);assert(g.a.parry>0);
            g=attempt(dt,true);g.tick(dt,key|Guard);g.tick(dt,0);
            for(int i=0;i<int(.4f*hz);++i)g.tick(dt,0);
            assert(!g.a.swing&&!g.a.held);
            g=attempt(dt,false);g.tick(dt,key);g.tick(dt,0);
            assert(!g.a.swing&&!g.pendingAttack);
            g=attempt(dt,true);g.a.stun=.13f;g.tick(dt,key);
            for(int i=0;i<int(.24f*hz);++i)g.tick(dt,0);
            assert(!g.a.swing&&!g.a.held);
        }
    }
}
