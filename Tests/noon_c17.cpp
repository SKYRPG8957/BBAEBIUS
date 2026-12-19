// Issue 29, CP06. One-handed round shield at the first run after backing up.
// Coordinates in shield centimetres, grip at the origin. No private clip data.
#define BBAEBIUS_GRIP_TEST
#include "../Source/BBAEBIUS/Armory.inl"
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
struct Sample { int hz; V shoulder,elbow,wrist,fingers; };
constexpr Sample cases[]={
    {24,{26.8360f,26.1862f,-8.5968f},{-3.1098f,33.3977f,-4.8210f},{6.1169f,4.4871f,4.0975f},{.31649f,-.92259f,.22059f}},
    {30,{26.7163f,26.4459f,-8.4792f},{-3.3264f,33.3207f,-4.8474f},{6.0848f,4.4913f,4.1405f},{.31569f,-.92238f,.22262f}},
    {60,{26.5713f,26.5517f,-7.8717f},{-3.6450f,33.0228f,-5.0218f},{5.9490f,4.4010f,4.4250f},{.29519f,-.92701f,.23134f}},
    {120,{26.6509f,24.1421f,-7.3605f},{-3.0057f,32.9967f,-5.1023f},{5.9641f,4.2436f,4.5564f},{.27225f,-.93463f,.22880f}}
};
// An actual point on the handle axis must not be inside the 26-sided cuff.
bool through(V e,V w){
    const V u=(w-e).unit();
    for(int k=-107;k<=107;k++){
        const V r=V{0,k*.1f,0}-e;
        const float d=dot(r,u),t=d/(w-e).len();
        if(t>.36f&&t<.87f&&(r-u*d).len()<(7.4f-1.7f*(t-.36f)/.51f)*cosf(Tau/52))return true;
    }
    return false;
}
constexpr V along{0,-1,0};
constexpr V socket{1.3f,4.4f,-7.3f};
GripAim read(const PerformanceCue& cue,const GripAim& previous,float dt,float height=35){
    auto a=GripAim::read(socket,along,true,cue,3,2,.8f,.4f);
    a.normal=Up;a.halfHeight=height;
    a.trackRim(previous,3,2,.8f,cue.guard.brace,dt);
    return a;
}
GripAim run(int hz){
    Fighter actor;actor.school=School::Open;actor.gear.equip(1,2,3,4);
    actor.speed=1.45f;actor.block=true;
    const float dt=1.f/hz;
    GuardStride guard;
    for(int i=0;i<hz/2;i++)guard.update(actor,dt,1,7,true,0);
    assert(guard.moving&&guard.board&&guard.brace==1);
    auto cue=PerformanceCue::actor(actor,0,true,.4f);cue.guard=guard;
    auto a=read(cue,{},dt);
    assert(a.walkingShield&&a.raising&&a.unbrace==0);
    actor.block=false;
    for(int i=1;i<=hz/6;i++){
        actor.speed=i==hz/6?3.8f:3.52f;
        guard.update(actor,dt,1,7,guard.weight>0,0);
        cue=PerformanceCue::actor(actor,0,true,.4f);cue.guard=guard;
        a=read(cue,a,dt);
    }
    assert(a.unbrace>.999f&&cue.clip==9&&!a.raising);
    return a;
}
// Project every generated cuff vertex onto the board normal, allowing
// *any* rotation about the forearm. A separating plane covers the entire
// triangles, including the gilded rims and both fasteners on the grip.
float separation(const Mesh& cuff,const Mesh& shield,V joint,V tip){
    const V bind=V{Harness::Forearm.x,-Harness::Forearm.y,Harness::Forearm.z}.unit();
    const float z=(tip-joint).unit().z,s=sqrtf(fmaxf(0,1-z*z));
    float front=-100,back=100;
    for(int i=0;i<cuff.size;i++){
        const V p=cuff.data[i].p*100;
        const float u=dot(p,bind);
        front=fmaxf(front,joint.z+z*u+s*(p-bind*u).len());
    }
    for(int i=0;i<shield.size;i++)back=fminf(back,100*shield.data[i].p.z);
    return back-front;
}
// Re-press F on displayed t11. A rapid drop of the correction lets the
// handle pass back through the cuff before the rising board has cleared it.
void reGuard(){
    constexpr Sample lifted[]={
        {60,{23.9073f,26.7314f,-13.9905f},{-3.6510f,35.7666f,-2.9489f},
            {6.1451f,5.9573f,1.0430f},{.55672f,-.81791f,.14523f}},
        {60,{12.3292f,33.1382f,-25.7438f},{-12.3335f,33.8749f,-6.9231f},
            {3.9954f,7.0956f,-2.8335f},{.77476f,-.63153f,-.03021f}}
    };
    auto a=run(60);
    PerformanceCue cue;
    cue.clip=7;cue.shield=true;cue.guard.board=a.board;cue.guard.moving=true;
    for(const auto& s:lifted){
        cue.guard.brace+=.3f;
        a=read(cue,a,1.f/60);
        const auto fit=a.cuff(s.shoulder,s.elbow,s.wrist,{},s.fingers);
        const V origin=fit.end-fit.apply(s.wrist);
        assert(fit.ready&&through(s.elbow,s.wrist)&&!through(fit.joint-origin,fit.end-origin));
    }
    cue.guard.brace=1;
    for(int i=0;i<4;i++)a=read(cue,a,1.f/60);
    assert(a.unbrace==0);
}
void limits(GripAim a,const Sample& s){
    const auto solve=[&](const GripAim& g){return g.cuff(s.shoulder,s.elbow,s.wrist,{},s.fingers);};
    PerformanceCue cue;
    cue.clip=9;cue.shield=true;cue.running=1;cue.guard.board=a.board;
    cue.guard.lowering=GuardStride::TurnSpan+GuardStride::ArmSpan;
    const float dt=1.f/60;
    assert(!solve(read(cue,{},dt)).ready);
    assert(!solve(read(cue,a,0)).ready&&!solve(read(cue,a,.06f)).ready);
    for(float height:{0.f,25.2f,33.f,37.f,50.38f,56.f}){
        GripAim other=a;other.halfHeight=height;
        assert(!solve(other).ready&&!solve(read(cue,other,dt,height)).ready);
    }
    auto changed=cue;changed.guard.board++;
    assert(!solve(read(changed,a,dt)).ready);
    changed=cue;changed.guard.brokenBoard=a.board;
    assert(!solve(read(changed,a,dt)).ready);
    changed=cue;changed.attack=AttackMotion::Line::RightCut;
    assert(!solve(read(changed,a,dt)).ready);
    auto weapon=GripAim::read(socket,along,false,cue,3,2,.8f,.4f);
    assert(weapon.unbrace==0);
    changed=cue;changed.running=0;
    auto held=a;held.raising=true;held.unbrace=0;
    assert(!solve(read(changed,held,dt)).ready);
    changed=cue;changed.lostShieldArm=true;
    assert(!solve(read(changed,a,dt)).ready);
    // Previous displayed normal is one tick behind the brace clock.
    auto stale=GripAim::read(socket,along,true,cue,3,2,.8f,.4f);
    stale.halfHeight=35;
    stale.normal=V{.541f,-.915f,0}.unit();
    stale.axis=cross(Up,stale.normal).unit();
    stale.trackRim(a,3,2,.8f,0,dt);
    assert((stale.releaseFace-V{.49f,-1,0}.unit()).len()<.001f);
    assert(stale.unbrace>.99f);
    auto invalid=a;invalid.axis=invalid.normal;
    assert(!solve(invalid).ready);
    assert(!a.cuff(s.shoulder,s.elbow,{},{},s.fingers).ready);
    assert(!a.cuff(s.shoulder,s.elbow,s.wrist,{},{}).ready);
    assert(!a.cuff(s.shoulder,s.shoulder,s.wrist,{},s.fingers).ready);
    // A stop or a second guard must not drop the full roll in one frame.
    for(bool block:{false,true}){
        auto prev=a;
        changed=cue;changed.running=0;changed.guard.moving=block;
        changed.guard.lowering=0;changed.guard.brace=block?1.f:0.f;
        for(int i=0;i<18;i++){
            const auto next=read(changed,prev,dt);
            const float rate=block?18.f:6.f;
            assert(next.unbrace<=prev.unbrace&&next.unbrace>=prev.unbrace-rate*dt-.0001f);
            prev=next;
        }
        assert(prev.unbrace==0&&!solve(prev).ready);
    }
}
}
int main(){
    reGuard();
    Mesh shield,cuff;
    secondaryGear(shield,School::Open,-1);
    Harness::shieldArm(cuff,false);
    assert(shield.size==12404*3&&cuff.size==312*3);
    for(const Sample& s:cases){
        const auto a=run(s.hz);
        assert(through(s.elbow,s.wrist));
        const auto fit=a.cuff(s.shoulder,s.elbow,s.wrist,{},s.fingers);
        assert(fit.ready&&(fit.joint-s.elbow).len()<.001f&&(fit.end-s.wrist).len()<.001f);
        const V origin=fit.end-fit.apply(s.wrist);
        assert(!through(fit.joint-origin,fit.end-origin));
        const float gap=separation(cuff,shield,fit.joint-origin,fit.end-origin);
        std::printf("%d Hz gap >= %.2f mm, pivot %.2f mm\n",s.hz,10*gap,10*origin.len());
        assert(gap>.9f&&origin.len()<13.f);
        assert(fabsf((fit.joint-s.shoulder).len()-(s.elbow-s.shoulder).len())<.001f);
        assert(fabsf((fit.end-fit.joint).len()-(s.wrist-s.elbow).len())<.001f);
        assert((fit.end+fit.palm*s.wrist.len()-origin).len()<.001f);
        assert(dot(fit.apply(s.fingers),along)>.96f);
        assert(dot(fit.palm,(fit.end-fit.joint).unit())>.42f);
        const V v{41,-27,119};
        const auto moved=a.cuff(s.shoulder+v,s.elbow+v,s.wrist+v,v,s.fingers);
        assert(moved.ready&&(moved.joint-fit.joint-v).len()<.001f&&(moved.end-fit.end-v).len()<.001f);
        const auto rotate=[](V p){return GripFit::turn(p,V{1,-3,2}.unit(),.82f);};
        auto tilted=a;
        tilted.axis=rotate(a.axis);tilted.normal=rotate(a.normal);
        const auto off=tilted.cuff(rotate(s.shoulder),rotate(s.elbow),rotate(s.wrist),{},rotate(s.fingers));
        assert(off.ready&&(rotate(origin)-off.end+off.apply(rotate(s.wrist))).len()<.001f);
        limits(a,s);
    }
}
