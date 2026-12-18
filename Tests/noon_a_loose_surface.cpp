#define BBAEBIUS_GRIP_TEST
#include "../Source/BBAEBIUS/Armory.inl"
#undef BBAEBIUS_GRIP_TEST
#include "../Source/BBAEBIUS/PoleHookView.inl"
#define BBAEBIUS_TRIP_SECTIONS_ONLY
#include "../Source/BBAEBIUS/FootTripView.inl"
#undef BBAEBIUS_TRIP_SECTIONS_ONLY
#include <cassert>
#include <cstdio>
#include <initializer_list>

using namespace Sand;
namespace {
void observed(LooseFit plan,float mass){
    int lower=0,corners=0;
    for(int n=0;n<288;++n){
        const float yaw=Tau*n/17.f,pitch=Tau*(n%18)/18,roll=Tau*(n/18)/16;
        const V d=dir(yaw),z=d*cosf(pitch)+Up*sinf(pitch);
        const V x=d.right()*cosf(roll)+cross(z,d.right())*sinf(roll);
        plan.box={{3,-1,1},x,cross(z,x),z};
        const float floor=(n&1)?DeckZ:0;
        // A synthetic rest pose for the standalone geometry comparison.
        plan.box.origin.z+=floor-plan.bottom();
        const auto p=FTripSections::Read(plan,183,mass);
        assert(p.id==183&&p.mass==mass&&p.count==plan.count);
        assert(fabsf(p.bottom-floor)<.00001f);
        // The foot sensor is inscribed in the primary box. Its tight
        // low-section rule intentionally excludes an unsupported corner.
        if(!FootTrip::onFloor(p,floor)){
            assert(mass>5);
            for(int k=0;k<=p.count;++k){
                const auto& s=p.section(k);
                assert(fminf(s.a.z,s.b.z)-s.radius-floor>.085f);
            }
            ++corners;
        }
        const auto& b=plan.box;
        assert((p.axis.at(.5f)-b.origin).len()<.00001f);
        PoleHook::Part hook;hook.box=b;hook.half=plan.half;hook.count=p.count;
        const auto h=plan.half;
        float bottom=b.origin.z-h.x*fabsf(x.z)-h.y*fabsf(b.y.z)-h.z*fabsf(z.z);
        if(bottom>floor+.025f)++lower;
        for(int i=0;i<p.count;++i){
            hook.caps[i]=plan.caps[i];
            const auto& s=p.extra[i];
            assert((b.point(s.a)-plan.caps[i].a).len()<.00001f);
            assert((b.point(s.b)-plan.caps[i].b).len()<.00001f);
            assert(s.radius==plan.caps[i].radius);
            assert(hook.inside(b.point(s.at(.5f)),1+i));
            bottom=fminf(bottom,fminf(s.a.z,s.b.z)-s.radius);
        }
        assert(fabsf(p.bottom-bottom)<.00001f&&fabsf(p.bottom-hook.bottom())<.00001f);
    }
    assert(plan.count?lower>30:!lower);
    assert(mass>5?(corners>0&&corners<30):corners==0);
    std::printf("mass %.2f kg, 288 poses, distal support %d, corner only %d\n",mass,lower,corners);
}
}
int main(){
    using F=LooseFit;
    const F::Frame end{{.32f,0,-.31f}};
    auto arm=F::fit({},{0,0,-.31f},end,true,false,false);
    observed(arm,3.8f);
    for(bool right:{false,true}){
        const F::Frame ankle{{.11f,0,-.74f}};
        observed(F::fit({},{.03f,0,-.38f},ankle,false,false,right),8.8f);
        observed(F::fit(ankle,{},ankle,false,true,right),1.25f);
    }
    arm.count=5;
    assert(!FTripSections::Read(arm,5,3.8f).id);
    arm.count=4;arm.box.x=arm.box.y;
    assert(!FTripSections::Read(arm,5,3.8f).id);
}
