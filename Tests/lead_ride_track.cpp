#include "../Source/BBAEBIUS/SurfaceContact.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

using namespace Sand;

int main(){
    for(int hz:{30,60,120}){
        const float dt=1.f/hz;
        Game g;g.level=4;g.field=true;g.round();
        g.a.p={};g.a.face={1,0};g.horseYaw=0;g.b.p={-4,0};
        for(int i=0;i<3;++i)g.mountHit(g.a,{0,1},false,Slash);
        for(int i=0;i<hz;++i)g.advanceHorse(dt);
        assert(g.horseMoving()&&!g.a.mounted);
        SurfaceContact trace;
        const int id=SurfaceContact::HoofStart;
        const V front=dir(g.horseYaw);
        assert(dot(front,g.a.face)<.95f);
        trace.begin(g.climate,dt);
        auto mark=trace.step(id,g.parked,front,g.horseMoving(),true,1);
        assert(mark&&mark->landing&&mark->print.kind==SandTrace::Hoof);
        assert(fabsf(mark->print.c-front.x)<.001f&&fabsf(mark->print.s-front.y)<.001f);
        assert(trace.surface(g.parked).hoofMm>0);
        assert(!trace.step(id,g.parked,front,true,true,1));
        trace.begin(g.climate,dt);
        assert(!trace.step(id,g.parked,front,true,true,1));
        for(int i=0;i<18*hz;++i)g.advanceHorse(dt);
        trace.begin(g.climate,dt);
        assert(!g.horseMoving()&&!trace.step(id,g.parked,dir(g.horseYaw),g.horseMoving(),true,1));
        std::printf("Hoofprint %d Hz follows escaping nose %.2f,%.2f\n",hz,front.x,front.y);
    }
}
