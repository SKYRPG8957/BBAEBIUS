#include "../Source/BBAEBIUS/ImpactRoute.h"
#include <cassert>
#include <cstdio>
#include <limits>

using namespace Sand;
using S=ImpactRoute::Surface;
int main(){
    Game g;g.field=g.playerView=true;g.restart();
    ImpactRoute route;
    ImpactRoute::Panels panels;
    (void)route.read(g,panels);
    int count=0;
    for(int i=0;i<72;++i){
        auto& b=(i&1)?g.b:g.a;
        auto& t=b.note(Arm,Slash,false,false,.5f);
        const auto serial=t.serial;
        const bool metal=(i&2)!=0;
        t.measured.time=.62f;t.measured.shield=true;t.guarded=true;
        t.measured.point=b.p+Up;t.measured.relative=b.face*(-8);
        t.measured.normal=b.face;
        GearStress::Result gear;gear.accepted=true;gear.rim=metal?.04f:.95f;
        const V at=t.measured.point+b.face*.045f;
        const auto wear=b.gear.shieldWear;
        assert(panels.set(g,b,S::Wood,gear));
        assert(!panels.fit(g,b,serial-1,at,b.face,metal));
        assert(!panels.fit(g,b,serial,at+Up,b.face,metal));
        assert(!panels.fit(g,b,serial,at,{},metal));
        assert(!panels.fit(g,b,serial,at,{std::numeric_limits<float>::infinity(),0,0},metal));
        assert(panels.fit(g,b,serial,at,b.face,metal));
        assert(!panels.fit(g,b,serial,at,b.face,!metal));
        const auto batch=route.read(g,panels);
        assert(batch.size==1&&batch.block);
        const auto& p=batch.events[0];
        assert(p.surface==(metal?S::Metal:S::Wood)&&(p.point-at).len()<1.e-6f);
        assert(dot(p.normal,p.relative)<-7.99f);
        assert((p.point-t.measured.point).len()>.044f&&b.gear.shieldWear==wear);
        assert(!route.read(g,panels).size);
        ++count;
    }
    g.round();
    assert(!panels.get(0,g.boutId,36).fitted);
    std::printf("Visible guard: %d material overrides, both sides, no wear or duplicates\n",count);
}
