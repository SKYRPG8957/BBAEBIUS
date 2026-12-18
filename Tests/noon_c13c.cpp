// UE 5.9, bout 11. Issue 29 comments 7855688588 and 7855782197.
// The shield carries its hand socket with it. The elbow stays in place.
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
struct Frame {
    int forward,t;
    V shoulder,elbow,wrist; // mm in the displayed board frame
    float previous,shown,brace;
};
constexpr Frame recorded[]={
    {1,19,{333.80f,179.91f,-93.50f},{67.70f,335.57f,-58.00f},{76.19f,30.78f,26.12f},-63.89515f,-63.89515f,.0f},
    {1,26,{300.84f,193.15f,-67.57f},{21.23f,327.66f,-62.40f},{64.92f,33.63f,45.70f},-63.89515f,-63.89515f,.0f},
    {1,27,{303.77f,204.84f,-72.17f},{19.13f,328.06f,-62.31f},{64.71f,34.22f,45.55f},-63.89515f,-63.89515f,.0f},
    {1,71,{199.55f,348.61f,-125.13f},{-95.38f,337.75f,-29.23f},{56.10f,63.67f,15.28f},-54.50153f,-59.40602f,.2f},
    {1,150,{169.97f,274.23f,-80.89f},{-130.48f,330.70f,-27.58f},{45.99f,71.54f,14.17f},-49.20295f,-54.50153f,.3f},
    {1,152,{233.75f,305.48f,-86.73f},{-70.47f,333.07f,-32.03f},{58.25f,52.30f,36.13f},-59.40602f,-63.89515f,.1f},
    {1,211,{299.53f,178.33f,-63.96f},{27.98f,328.51f,-61.31f},{66.58f,32.74f,43.93f},-63.89515f,-63.89515f,.0f},
    {1,275,{231.66f,256.09f,-106.22f},{-51.72f,353.45f,-25.47f},{61.28f,60.01f,8.81f},-49.20295f,-54.50153f,.3f},
    {1,276,{263.76f,233.06f,-88.66f},{-16.91f,350.78f,-28.11f},{66.94f,49.87f,21.58f},-54.50153f,-59.40602f,.2f},
    {0,71,{144.22f,353.09f,-165.07f},{-132.23f,341.46f,-24.55f},{34.22f,72.59f,-31.52f},-43.56157f,-49.20295f,.4f},
    {0,99,{306.57f,195.82f,-67.97f},{25.90f,328.09f,-62.00f},{65.64f,33.11f,45.04f},-63.89515f,-63.89515f,.0f},
    {0,152,{-63.68f,264.42f,-448.04f},{-229.97f,247.81f,-186.57f},{-32.09f,27.65f,-75.10f},-8.53077f,-8.53077f,1.f},
    {0,171,{254.25f,223.77f,-80.37f},{-27.31f,344.60f,-31.12f},{65.61f,48.18f,28.44f},-59.40602f,-63.89515f,.1f},
    {0,221,{137.94f,251.60f,-69.89f},{-159.74f,327.47f,-25.93f},{34.63f,78.73f,-6.10f},-43.56157f,-49.20295f,.4f},
    {0,222,{174.77f,256.56f,-68.35f},{-122.80f,334.41f,-27.24f},{46.52f,70.78f,16.14f},-49.20295f,-54.50153f,.3f},
    {0,223,{211.28f,267.72f,-70.82f},{-89.59f,331.70f,-29.75f},{54.16f,57.41f,34.71f},-54.50153f,-59.40602f,.2f},
};
constexpr float Height=50.3787346f,Radius=18.9f;
V normal(float yaw){
    const float angle=yaw*Tau/360;
    return {cosf(angle),sinf(angle),0};
}
V position(V mm,V n){return (Up*mm.x+cross(n,Up)*mm.y+n*mm.z)*.1f;}
float gap(V shoulder,V pivot,V n){
    // Independent nearest point on each finite section of towerShield(false).
    // Include the 14 mm edge rods. The champion upper-arm mesh fits in 189 mm.
    const V d=shoulder-pivot;
    V center{dot(d,Up),dot(d,cross(n,Up)),dot(d,n)};
    float result=1000;
    auto point=[](int j){float u=j*.125f;return V{0,29.5f*u,14.4f-11.4f*u*u};};
    const float x=cap(center.x,-49,49);
    for(int j=-8;j<8;++j){
        const V start=point(j),edge=point(j+1)-start;
        const V near=start+edge*cap(dot(center-start,edge)/dot(edge,edge));
        result=fminf(result,(center-near-V{x,0,0}).len());
        for(float side:{-49.f,49.f})result=fminf(result,(center-near-V{side,0,0}).len()-1.4f);
    }
    for(int j:{-8,8})result=fminf(result,(center-point(j)-V{x,0,0}).len()-1.4f);
    return result;
}
GripAim read(float yaw,float brace,int clip=9,bool shield=true,int current=3,
             float height=Height,float dt=1.f/60,bool left=true,bool guard=false){
    PerformanceCue cue{};
    cue.clip=clip;cue.shield=shield;cue.guard.moving=guard;
    if(guard)cue.guard.take=7;
    V n=normal(yaw);
    auto aim=GripAim::read({1.3f,4.4f,-7.3f},cross(Up,n),left,cue,current,2,1,.48f);
    aim.normal=n;aim.halfHeight=height;
    auto before=aim;
    aim.trackRim(before,current,2,1,brace,dt);
    return aim;
}
V offset(const GripAim& aim,V shoulder,V elbow,V wrist,V grip){
    return aim.carry(shoulder,elbow,wrist,grip);
}
void measured(){
    int count=0,corrected=0,walk=0;
    float peak=0,minGap=1000;
    for(auto item:recorded){
        V n=normal(item.shown),p{13,-23,48};
        V a=p+position(item.shoulder,n),e=p+position(item.elbow,n),w=p+position(item.wrist,n);
        const bool held=item.brace==1;
        auto aim=read(item.previous,item.brace,held?7:9,true,held?2:3,Height,1.f/60,true,held);
        const V delta=offset(aim,a,e,w,p),next=w+delta,grip=p+delta;
        const float clearance=gap(a,grip,n);
        if(item.t==26)assert(fabsf(gap(a,p,n)-12.7044f)<.01f&&clearance>=Radius);
        assert(clearance>=Radius-.01f);
        assert(fabsf((next-e).len()-(w-e).len())<.0001f);
        assert(((next+(p-w))-grip).len()<.0001f);
        assert((next-a).len()<=(w-e).len()+(e-a).len()+.0001f);
        assert(dot(e-grip,n)<=-5.799f);
        assert(delta.len()<11&&dot(delta,n)>=-.0001f);
        if(held)assert(delta.len()==0);
        else assert(delta.len()>.01f);
        ++count;walk+=item.forward;corrected+=delta.len()>.01f;
        peak=fmaxf(peak,delta.len());minGap=fminf(minGap,clearance);
    }
    assert(count==16&&walk==9&&corrected==15);
    std::printf("C13c %d UE samples, %d movements, grip travel %.3f mm, shoulder gap %.3f mm\n",
        count,corrected,peak*10,minGap*10);
}
void gates(){
    const auto row=recorded[1];const V n=normal(row.shown);
    V a=position(row.shoulder,n),e=position(row.elbow,n),w=position(row.wrist,n);
    auto off=[&](GripAim aim){assert(offset(aim,a,e,w,{}).len()==0);};
    for(float h:{25.2f,35.f,48.9f,51.f,57.37873f})off(read(row.previous,0,9,true,3,h));
    for(float dt:{0.f,-.01f,.051f})off(read(row.previous,0,9,true,3,Height,dt));
    off(read(row.previous,0,7,false,1)); // authored entrance
    off(read(row.previous,0,-1,false,0));
    off(read(row.previous,0,9,true,3,Height,.01f,false));
    // 120 Hz, t479. A rising guard gains 0.15 during this step.
    auto rise=read(-57.00499f,.15f,7,true,2,Height,1.f/120,true,true);
    assert(dot(rise.carryFace,normal(-49.20294f))>.999999f);
    off(read(90,0)); // unrelated board axis
    for(int action:{0,4,5,6,7})off(read(row.previous,0,9,true,action));
    for(int clip:{-1,1,10,13,15,16})off(read(row.previous,0,clip));
    for(int hz:{24,30,60,120})for(int clip:{7,9}){
        auto aim=read(row.previous,0,clip,true,3,Height,1.f/hz);
        V moved=offset(aim,a,e,w,{});
        assert(moved.len()>1&&gap(a,moved,n)>=Radius-.01f);
        assert(offset(aim,a,e,e,{}).len()==0);
        assert(offset(aim,a,e,w,w).len()==0);
        assert(offset(aim,a-n*40,e-n*40,w,{}).len()==0);
    }
}
}
int main(){measured();gates();}
