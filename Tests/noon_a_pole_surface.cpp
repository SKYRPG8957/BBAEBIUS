#include "../Source/BBAEBIUS/PoleHookView.inl"
#define BBAEBIUS_GRIP_TEST
#include "../Source/BBAEBIUS/Armory.inl"
#undef BBAEBIUS_GRIP_TEST
#define BBAEBIUS_POLE_SCENARIO_ONLY
#include "../Source/BBAEBIUS/PoleCheck.inl"
#undef BBAEBIUS_POLE_SCENARIO_ONLY
#include <cassert>
#include <cstdio>

int main(){
    using namespace Sand;
    using Sensor=FPoleScenario::Surface;
    LooseFit p;
    p.half={.086f,.086f,.198f};
    p.box={{1,2,.126f},{1,0,0},{0,0,-1},{0,1,0}};
    auto b=Sensor::measure(p,0);
    assert(b.count==1&&b.lowest==0&&fabsf(b.mm[0]-40)<.001f);
    p.count=4;
    for(int i=0;i<4;++i)p.caps[i]={{0,.02f,0},{0,.03f,i*.021f},.017f};
    for(int i=0;i<4;++i){
        p.caps[i].a.y=.145f;
        const auto q=Sensor::measure(p,0);
        assert(q.count==5&&q.lowest==i+1&&fabsf(q.mm[i+1]+36)<.001f);
        assert(fabsf(q.mm[0]-40)<.001f&&fabsf(q.mm[i+1]-1000*p.bottom())<.001f);
        p.caps[i].a.y=.02f;
    }
    auto arm=LooseFit::fit({},{0,0,-.31f},{{.29f,0,-.19f}},true,false,false);
    for(int i=0;i<360;++i){
        const V z=(dir(i*.037f)+Up*sinf(i*.17f)).unit();
        const V x=cross(z,Up).unit();
        const float floor=i%2?DeckZ:0;
        arm.box={{1.03f,.19f,floor+.12f},x,cross(z,x),z};
        const auto before=arm.box;
        const auto s=Sensor::measure(arm,floor);
        assert(s.count==5&&fabsf(s.mm[s.lowest]-(arm.bottom()-floor)*1000)<.001f);
        assert((arm.box.origin-before.origin).len()==0&&(arm.box.x-before.x).len()==0);
        assert((arm.box.y-before.y).len()==0&&(arm.box.z-before.z).len()==0);
    }
    arm.count=5;
    assert(Sensor::measure(arm,0).count==0);
    std::puts("separate hull heights, all four distal minima and 360 orientations passed");
}
