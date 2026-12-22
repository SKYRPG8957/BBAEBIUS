#define BBAEBIUS_GRIP_TEST
#include "../Source/BBAEBIUS/Armory.inl"
#include <cassert>
#include <cstdio>

using namespace Sand;
namespace {
// The chest coils, comes back to the captured lunge as the arm extends, and
// is at rest when the wrist is released.
void thrust(int hz,School kit,float charge){
    Fighter f;f.school=kit;f.face={1,0,0};f.chamber=cap(charge/.21f);
    f.start(Thrust,charge,false,BladeLine::Point);
    const float dt=1.f/hz,total=f.swing;
    float back=0,front=0,lean=0,last=0;
    bool first=true;
    for(int i=0;i*dt<total;++i){
        f.swing=total-i*dt;
        const auto p=SpearReach::read(f,AttackMotion::Line::Point,0);
        assert(p.weight>=0&&p.weight<=1);
        assert(fabsf(p.turn)<.45f&&p.lean<.03f&&p.lean>-.065f);
        if(!first)assert(fabsf(p.turn-last)<=16.f/hz+.001f);
        first=false;last=p.turn;
        back=fmaxf(back,p.turn);front=fminf(front,p.turn);lean=fmaxf(lean,p.lean);
        if(!p.weight)assert(fabsf(p.turn)<.001f&&fabsf(p.lean)<.001f);
    }
    assert(back>.3f&&front>-.001f&&lean>.01f);
    // Any more turn at extension brings the shoulder to the wrist goal.
    f.swing=AttackMotion::ContactAt-.045f;
    assert(fabsf(SpearReach::read(f,AttackMotion::Line::Point,0).turn)<.01f);
    f.swing=AttackMotion::ContactAt;
    const auto free=SpearReach::read(f,AttackMotion::Line::Point,0);
    const auto stopped=SpearReach::read(f,AttackMotion::Line::Point,1);
    assert(fabsf(stopped.turn)<=fabsf(free.turn));
}
}
int main(){
    for(int hz:{30,60,120,240})for(auto kit:{School::Hoplomachus,School::Retiarius})
        for(float charge:{.21f,.51f,1.f})thrust(hz,kit,charge);
    Fighter f;f.school=School::Hoplomachus;f.face={1,0,0};
    f.start(Slash,.5f,false,BladeLine::FromRight);
    const auto sweep=SpearReach::read(f,AttackMotion::Line::RightCut,0);
    assert(!sweep.turn&&!sweep.lean);
    f.start(Thrust,.5f,false,BladeLine::Point);f.mounted=true;
    assert(!SpearReach::read(f,AttackMotion::Line::Point,0).turn);
    std::puts("Spear torso wind-up, drive and return 30-240 Hz passed");
}
