// C13a. UE 5.9 samples from issue 29, comments 7853869926 and 7854062627.
// Surface intersections are checked separately with the team meshes.
#define BBAEBIUS_GRIP_TEST
#include "../Source/BBAEBIUS/Armory.inl"
#define BBAEBIUS_EDGE_TEST
#include "../Source/BBAEBIUS/EdgeRig.inl"
#include "../Source/BBAEBIUS/Harness.h"
#include "../Source/BBAEBIUS/Footing.h"
#include "../Source/BBAEBIUS/LandingPose.h"
#include "../Source/BBAEBIUS/StrikePath.h"
#define BBAEBIUS_STRIDE_TEST
#include "../Source/BBAEBIUS/CastMotion.cpp"
#include <cassert>
#include <cstdio>
using namespace Sand;
namespace {
struct Sample {
    V wrist,elbow,shoulder; // millimetres in the displayed shield's frame
    float previous,delta;   // successive normal turns in degrees from the entrance replay
};
constexpr Sample release[]={
    {{46.768f,72.014f,-7.793f},{-114.533f,343.109f,-30.995f},{155.247f,355.312f,-183.889f},4.774f,4.530f},
    {{54.002f,66.273f,11.215f},{-89.816f,344.474f,-33.161f},{191.215f,346.201f,-164.784f},4.530f,4.150f},
    {{56.773f,60.630f,23.126f},{-69.088f,344.727f,-36.013f},{219.464f,336.868f,-149.948f},4.150f,3.669f},
    {{58.081f,55.763f,30.839f},{-53.745f,343.195f,-39.354f},{239.694f,328.764f,-139.302f},3.669f,3.124f},
    {{58.174f,52.500f,35.966f},{-44.048f,341.251f,-42.916f},{252.532f,322.830f,-132.385f},3.124f,2.540f}
};
V direction(float degrees){
    return GripFit::turn(Up,{1,0,0},degrees*Tau/360);
}
void measured(){
    int count=0;
    for(const auto& row:release){
        const V a=row.shoulder*.1f,e=row.elbow*.1f,w=row.wrist*.1f;
        const V n=direction(row.delta);
        GripAim before,now;
        before.normal=direction(row.previous+row.delta);
        now.normal=n;
        now.weight=before.weight=1;
        now.halfHeight=before.halfHeight=56;
        now.trackRim(before,BossEntrance::Idle,BossEntrance::Guard,.7f,.3f,1.f/60);
        GripFit fit;
        fit.shelter(a,e,w,w*(-1),n,56,now.rimTravel);
        const V joint=fit.ready?fit.joint:e;
        const V tip=fit.ready?fit.end:w;
        // Only a 5.9 cm local envelope at the moving rim. Check the
        // original static plane separately in its own frame below.
        const float clearance=1.6f-joint.z-5.9f;
        if(count>=1&&count<=3)assert(e.z+5.9f>1.6f);
        std::printf("F%d elbow Z %.2f -> %.2f mm, envelope clearance %.2f mm\n",
                    187+count,e.z*10,joint.z*10,clearance*10);
        assert(clearance>=-.001f);
        assert(dot(joint,n)<=dot(e,n)+.001f);
        assert(fabsf((joint-a).len()-(e-a).len())<.0003f);
        assert(fabsf((joint-w).len()-(e-w).len())<.0003f);
        assert((tip-w).len()<.0001f);
        ++count;
    }
    assert(count==5);
}
void exclusion(){
    using B=BossEntrance;
    GripAim a,b;
    a.halfHeight=b.halfHeight=56;
    a.weight=b.weight=1;
    a.normal=direction(5);b.normal=Up;
    const float dt=1.f/60;
    for(float guard:{0.f,.3f,1.f}){
        b.trackRim(a,B::Idle,B::Guard,.5f,guard,dt);
        assert(b.rimTravel.len()==0);
    }
    b.trackRim(a,B::Idle,B::Guard,.5f,.5f,dt);
    assert(b.rimTravel.len()>.08f);
    auto off=[&](GripAim past,GripAim now,int take,int previous,float time){
        now.trackRim(past,take,previous,.5f,.5f,time);
        assert(now.rimTravel.len()==0);
    };
    for(float h:{0.f,25.2f,35.f,49.f}){
        auto prior=a,board=b;prior.halfHeight=board.halfHeight=h;
        off(prior,board,B::Idle,B::Guard,dt);
        off(prior,b,B::Idle,B::Guard,dt);
    }
    off({},b,B::Idle,B::Guard,dt);
    off(a,b,B::Guard,B::Idle,dt);
    off(a,b,B::Idle,B::Walk,dt);
    off(a,b,B::Cut,B::Guard,dt);
    for(float t:{-.01f,0.f,.2f})off(a,b,B::Idle,B::Guard,t);
    auto hit=a;hit.weight=0;
    off(hit,b,B::Idle,B::Guard,dt);
    hit=b;hit.weight=0;
    off(a,hit,B::Idle,B::Guard,dt);
    for(V v:{V{},Up,Up*(-1),direction(50)}){
        auto prior=a;prior.normal=v;
        off(prior,b,B::Idle,B::Guard,dt);
    }
}
// A rigid turn of the same board. The wrist, palm and both links are
// already seated. Smaller advances fit inside the current clearance.
void motion(){
    int total=0,adjusted=0;
    for(int hz:{30,60,120})for(float speed:{1.f,.25f})for(float side:{-1.f,1.f}){
        const float dt=speed/hz;
        for(int rate=20;rate<=280;rate+=10){
            const float delta=rate*dt*side;
            GripAim old,aim;old.halfHeight=aim.halfHeight=56;old.weight=aim.weight=1;
            old.normal=direction(delta);aim.normal=Up;
            aim.trackRim(old,BossEntrance::Idle,BossEntrance::Guard,.6f,.4f,dt);
            const V ahead=direction(-delta);
            assert((aim.normal+aim.rimTravel-ahead).len()<.00001f);
            const V a{21,33*side,-17},e{-8,34*side,-5.8f},w{5.5f,6.4f*side,1.1f};
            GripFit base;
            base.joint=e;base.end=w;base.axis=Up;base.palm=(w*(-1)).unit();
            base.sweep=.2f;base.roll=-.31f;base.ready=true;
            GripFit still=base,fit=base;
            still.shelter(a,e,w,w*(-1),Up,56);
            fit.shelter(a,e,w,w*(-1),Up,56,aim.rimTravel);
            assert(fabsf((fit.joint-a).len()-(e-a).len())<.0003f);
            assert(fabsf((fit.joint-w).len()-(e-w).len())<.0003f);
            assert((fit.end-w).len()<.0001f);
            for(V v:{w,V{1,0,0},V{0,1,0},Up})assert((fit.apply(v)-base.apply(v)).len()<.0001f);
            assert(fit.joint.z<=still.joint.z+.0001f);
            assert(still.joint.z-fit.joint.z<=2.601f);
            const float advance=dot(e,ahead-Up);
            if(advance<=1.5f)assert((fit.joint-still.joint).len()<.0001f);
            else {
                assert(dot(fit.joint,ahead)<dot(e,ahead));
                ++adjusted;
            }
            // A lip moving away cannot loosen or tighten the old constraint.
            auto reverse=base;
            reverse.shelter(a,e,w,w*(-1),Up,56,old.normal-Up);
            assert((reverse.joint-still.joint).len()<.0001f);
            ++total;
        }
    }
    assert(adjusted>0&&adjusted<total);
    std::printf("C13a %d turns, %d adjusted, exclusions and fixed wrist OK\n",total,adjusted);
}
} // namespace
int main(){
    measured();exclusion();motion();
}
