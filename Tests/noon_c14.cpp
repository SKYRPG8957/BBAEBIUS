// C14: the real arena displacement and the production lower-body controller.
// No Unreal assets required. Sole probes below are a flat-floor IK fixture.
#include "../Source/BBAEBIUS/Performance.h"
#include "../Source/BBAEBIUS/Footing.h"
#include "../Source/BBAEBIUS/DirectionLive.h"
#define BBAEBIUS_STRIDE_TEST
#include "../Source/BBAEBIUS/CastMotion.cpp"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <memory>
using namespace Sand;
namespace {
constexpr V Facing{1,0,0};
BodyReaction standing(){return BodyReaction::derive(Fighter{},0,0);}
float wrapped(float d){return d-floorf(d+.5f);}
int take(const Fighter& f){
    if(f.swing||f.charging)return f.move==Thrust?5:f.force>.48f?6:4;
    return f.speed>.12f?(f.speed<1.6f?1:f.speed<3.6f?2:3):0;
}
struct Viewer {
    AttackSteps legs;
    StrideWarp gait;
    int previous=0;
    void frame(const Fighter& f,float dt,int style){
        int now=take(f);
        auto cue=PerformanceCue::actor(f,style,now>=1&&now<=3,0);
        const auto before=cue;
        gait.step(!f.swing&&!f.held&&!f.stun&&!f.broken&&now<=3,f.p*100,f.face,cue,f.speed,dt);
        legs.step(true,BodyReaction::derive(f,0,0),now,previous,1,gait,f.p*100,f.face,dt);
        if(AttackSteps::strike(now)){
            assert(!gait.live&&cue.clip==before.clip&&cue.phase==before.phase);
            assert(cue.weight==before.weight&&cue.attack==before.attack);
        }
        previous=now;
    }
};
// Keep the stride inherited from the outgoing walk, including reverse and
// both strafes. The impulse clock can change 4 -> 6 -> 5 without reseeding.
void distance(int hz,float scale,V face,V along){
    const float dt=scale/hz;
    Fighter f;f.face=face;f.stride=along;f.speed=2.2f;
    Viewer v;
    float cycles=0,metres=0;
    for(int i=0;i<2.4f/dt;i++){
        const float t=i*dt;
        const bool hit=t>=.32f&&t<1.98f;
        f.held=hit&&t<.61f?Light:0;
        f.charging=f.held?.28f:0;
        f.move=t<1.4f?Slash:Thrust;
        f.force=t>.98f?.8f:.26f;
        f.wind=.24f;f.swing=hit&&!f.held?.45f:0.f;
        const float start=v.legs.travel.cycle;
        f.p=f.p+along*(dt*f.speed);
        v.frame(f,dt,dot(face,Facing)<0?2:0);
        auto& s=v.legs;
        assert(s.weight>=0&&s.weight<=1);
        if(!hit)continue;
        assert(s.travel.live&&s.weight>.99f);
        const float dc=wrapped(s.travel.cycle-start);
        assert((dc<0)==(dot(face,along)<-.2f));
        assert(fabsf(fabsf(dc)*s.travel.stride-dt*f.speed)<.0001f);
        cycles+=fabsf(dc);metres+=fabsf(dc)*s.travel.stride;
        for(int k=1;k<=3;k++)assert(s.sample(k)>=0&&s.sample(k)<1);
        for(int k=0;k<2;k++){
            float sign=k?1.f:-1.f;
            V raw=f.p*100+face*(24*cosf(Tau*s.travel.cycle))+face.right()*(sign*13);
            float gap=18*Footing::smooth((fabsf(s.supportPhase(k))-.19f)/.18f);
            V delta=s.steer(k,raw,gap-s.settle(k,gap));
            assert(std::isfinite(delta.len())&&sign*dot(raw+delta-f.p*100,face.right())>5.98f);
        }
    }
    assert(cycles>1.95f&&metres>3.50f);
}
// Execute the actual W + left-button input used by A's case 4. The
// simulation substeps at 90 Hz, while the proxy samples at render rate.
void field(int hz,int direction,int attack,bool wall){
    auto game=std::make_unique<Game>();
    Game& g=*game;g.field=g.playerView=true;g.round();
    g.a.p={wall?119.75f:-4.15f,0,0};g.a.face=Facing;
    g.b.p={wall?90.f:0.f,0,0};g.b.face=Facing*(-1);
    g.b.root=30;g.b.hp=g.b.maxHp=600;g.b.armor=.35f;
    g.yaw=g.elevation=g.orbit=0;g.think=90;g.travel=g.drift={};
    g.climate.forced=Climate::Clear;g.climate.season(g.level);g.climate.water=0;
    DirectionLive live;
    Viewer view;
    float dt=1.f/hz,metres=0,x57=0,x69=0;
    int held=0,released=0,blocked=0,guard=0;
    for(int i=0;i<3*hz;i++){
        int n=i*60/hz;
        int key=n>=14&&n<94?direction:0;
        if(n>=31&&n<(attack==Smash?70:44))key|=attack==Thrust?Heavy:Light;
        if(n>=110&&n<140)key|=Guard;
        auto last=g.a.p;
        live.input(g,key,dt,0,0,true);g.tick(dt,key);
        float travel=(g.a.p-last).len();
        const float phase=view.legs.travel.cycle;
        view.frame(g.a,dt,0);
        if(n==57)x57=g.a.p.x;
        if(n==69)x69=g.a.p.x;
        if(g.a.block)guard++;
        if(!g.a.swing&&!g.a.held)continue;
        if(g.a.held)held++;else released++;
        if(g.a.swing){
            assert(g.a.move==(attack==Thrust?Thrust:Slash));
            assert((g.a.force>.48f)==(attack==Smash));
        }
        if(direction==Back){
            assert(dot(g.a.face,Facing)>.99f&&dot(g.a.p-last,Facing)<=.0001f);
            if(g.a.swing&&n<86)assert(travel>.001f);
        }
        metres+=travel;
        if(travel>.002f&&view.legs.travel.live)assert(view.legs.weight>0);
        if(travel<.000001f&&g.a.speed>.2f){
            assert(fabsf(wrapped(view.legs.travel.cycle-phase))<.0001f);
            blocked++;
        }
    }
    assert(held&&released&&guard&&view.legs.weight==0);
    if(wall)assert(blocked>hz/5);
    else if(!direction)assert(metres==0);
    else assert(metres>.42f);
    if(!wall&&hz==60&&direction==Forward&&attack==Slash){
        assert(fabsf((x69-x57)-.374f)<.015f);
        std::printf("case 4 F57-69 %.2f cm\n",(x69-x57)*100);
    }
}
void pin(int hz){
    AttackSteps s;StrideWarp ordinary;
    float dt=1.f/hz;
    auto body=standing();
    V p{};
    s.step(true,body,0,0,1,ordinary,p,Facing,dt);
    // NPCs can wind up in place and move only in the last .15 s.
    for(int i=0;i<hz/3;i++)s.step(true,body,4,0,1,ordinary,p,Facing,dt);
    assert(s.weight==0);
    p.x=270*dt;s.step(true,body,4,4,1,ordinary,p,Facing,dt);
    assert(s.launch&&s.fresh);
    s.observe({-18,-13,5},{18,13,0});
    const V contact=s.travel.feet[1].pin;
    assert(s.travel.feet[1].down);
    for(int i=0;i<hz/10;i++){
        if(i){p.x+=270*dt;s.step(true,body,4,4,1,ordinary,p,Facing,dt);}
        V origin=p+V{12,13,0};
        assert((origin+s.steer(1,origin,.4f)-contact).len()<.01f);
    }
    float frozen=s.travel.cycle;
    for(int i=0;i<hz/3;i++){
        s.step(true,body,4,4,1,ordinary,p,Facing,dt);
        assert(s.travel.cycle==frozen);
    }
    assert(s.weight==0);
    s.step(true,body,5,4,1,ordinary,p+Facing*300,Facing,dt);
    assert(s.weight==0&&!s.travel.live);
}
void treads(){
    AttackSteps steps;
    steps.weight=1;
    for(int side:{0,1})for(float rise:{-.37f,.04f,.27f})for(float bank:{-.14f,.12f}){
        steps.travel.cycle=side?.21f:.71f;
        for(float h:{-.9f,4.f,9.f}){
            float low=1000;
            using Sole=Footing::Sole;
            for(int i=0;i<Sole::Rows;i++)for(int j=0;j<Sole::Cols;j++){
                const float x=Sole::x(i),y=Sole::y(i,j,side?1.f:-1.f);
                low=fminf(low,h+x*rise+y*bank+Sole::curve(x));
            }
            const float flat=steps.soleAdjust(side,h,rise,bank,true);
            assert(low+flat>=-.321f);
            if(low>1.25f)assert(flat<0&&flat>=-3.f);
            assert(steps.soleAdjust(side,h,rise,bank,false)>=0);
        }
    }
}
void priority(){
    struct Legacy{};struct Frame{struct Pose{float jump=0,slide=0;float drop()const{return slide;}}Stance;bool InAir=false;};
    Frame a{};
    assert(!AttackSteps::reserved(Legacy{},0)&&!AttackSteps::reserved(a,0));
    a.InAir=true;assert(AttackSteps::reserved(a,0));
    a.InAir=false;a.Stance.slide=.2f;assert(AttackSteps::reserved(a,0));
    a.Stance.slide=0;a.Stance.jump=.1f;assert(AttackSteps::reserved(a,0));
    for(int k=0;k<12;k++){
        auto body=standing();AttackSteps step;
        step.step(true,body,0,0,1,{},{},Facing,.02f);
        step.step(true,body,5,0,1,{},Facing*4,Facing,.02f);assert(step.weight>0);
        if(k==0)body.reaction.active=true;
        if(k==1)body.low=true;
        if(k==2)body.oneLeg=true;
        if(k==3)body.support.usable[0].sole=false;
        if(k==4)body.support.usable[1].sole=false;
        if(k==5)body.active=false;
        step.step(k!=6,body,k>=7&&k<=9?k+1:5,k==10?8:5,.25f,{},Facing*8,Facing,k==11?.2f:.02f);
        assert(step.weight==0&&!step.travel.live&&!step.travel.seeded);
    }
}
}
int main(){
    priority();treads();
    for(int hz:{30,60,120}){
        pin(hz);
        for(float scale:{1.f,.25f})for(V face:{Facing,Facing*(-1)})
            for(V v:{face,face*(-1),face.right(),face.right()*(-1)})distance(hz,scale,face,v);
        for(int move:{Slash,Smash,Thrust}){
            for(int dir:{int(Forward),int(Back),int(Left),int(Right),0})field(hz,dir,move,false);
            field(hz,Forward,move,true);
        }
        std::printf("C14 %d Hz: distance / support / attacks / wall / guard OK\n",hz);
    }
}
