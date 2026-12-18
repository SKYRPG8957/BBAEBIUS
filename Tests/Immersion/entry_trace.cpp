// #11. Diagnostic replay of the existing player simulation, without UE or a movie.
// Use "entered" only as the west gate trigger. It is not #15's return of control.
#include "Duel.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
using namespace Sand;

static Game start(bool walk){
    Game g;
    g.liveContacts=g.field=g.playerView=true;
    g.requestEntry=walk;
    g.climate.forced=Climate::Clear;
    g.restart();
    return g;
}
static float midpoint(const Game& g){return ((g.a.p+g.b.p)*.5f).len();}
static void positions(const Game& g, const char* run){
    std::printf("%s  first=(%.6f,%.6f) other=(%.6f,%.6f) midpoint=%.6fm\n",
        run,g.a.p.x,g.a.p.y,g.b.p.x,g.b.p.y,midpoint(g));
}
static int cross(int hz,int press,int key){
    Game g=start(true);
    int entered=-1,held=-1,attack=-1;
    for(int n=1;n<=hz*8;++n){
        int keys=Forward;
        if(press>0 && n>=press && (entered<0 || n<=entered+1))keys|=key;
        g.tick(1.f/hz,keys);
        if(g.a.held && held<0)held=n;
        if(g.a.swing>0 && attack<0)attack=n;
        if(g.entry.entered && entered<0)entered=n;
        if(entered>0 && n>entered+hz/2)break;
    }
    assert(entered>0);
    if(press>0){
        // Pin the observed behaviour on the reference snapshot so a change
        // in the reproduced sequence cannot silently report the old finding.
        assert(held==press && held<entered && attack==entered+2);
        const char* label=key==Light?"light":"heavy";
        std::printf("%d Hz %s down=%d held=%d threshold=%d up=%d swing=%d\n",
                    hz,label,press,held,entered,entered+2,attack);
    } else assert(held<0 && attack<0);
    return entered;
}
int main(){
    for(bool walk:{false,true}){
        Game g=start(walk);
        const float first=midpoint(g);
        positions(g,walk?"gate":"field");
        g.phase=Defeat;
        g.wait=1;
        // Compare immediately after the restart substep, then log the remaining
        // 60 Hz frame separately. tick() uses substeps of at most 1/90 s.
        Game retry=g;
        g.tick(1.f/90,Restart);
        assert(g.phase==Fight && g.level==1 && g.entry.enabled==walk);
        assert(fabsf(midpoint(g)-first)<.0001f);
        positions(g,walk?"gate retry":"field retry");
        retry.tick(1.f/60,Restart);
        positions(retry,walk?"gate retry 60Hz":"field retry 60Hz");
    }
    for(int hz:{30,60,120}){
        for(int key:{int(Light),int(Heavy)}){
            // State on Enter in FArenaRuntime::Play. Never reinterpret
            // a button already held at menu close as a new attack.
            Game g=start(true);
            g.prev=key;
            for(int n=0;n<hz;++n)g.tick(1.f/hz,n<hz/2?key:0);
            assert(!g.pendingAttack && !g.a.swing && !g.a.held);
        }
        const int gate=cross(hz,0,0);
        cross(hz,gate-2,Light);
        cross(hz,gate-2,Heavy);
    }
}
