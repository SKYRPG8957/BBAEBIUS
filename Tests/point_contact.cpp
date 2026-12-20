#define BBAEBIUS_EDGE_TEST
#define BBAEBIUS_GRIP_TEST
#include "../Source/BBAEBIUS/Armory.inl"
#include "../Source/BBAEBIUS/EdgeRig.inl"
#include "../Source/BBAEBIUS/Pell.h"
#include <cassert>
#include <cstdio>

using namespace Sand;
namespace {
// Feed the actual pole/trident axis, training prop and animation clock into
// the same swept test as the arena. The wrist path here is a rig target. A
// native ArenaRackTest additionally measures the attached UE component.
int trial(int hz,int form,bool npc,float crossTrack){
    Fighter f;
    f.face={1,0,0};f.p={};f.school=School::Hoplomachus;f.fittings.hand=form;
    f.start(Thrust,.45f,npc,BladeLine::Point);
    const float dt=1.f/hz;
    MeasuredStrike stroke;
    StrikePath::Action a{};
    a.bout=a.swing=a.owner=1;a.victim=2;a.active=a.thrust=true;a.power=f.force;
    int contacts=0;
    for(int tick=1;f.swing>.18f;f.swing-=dt,++tick){
        const auto cue=PerformanceCue::actor(f,0,false,0);
        const auto arm=cue.spear;
        assert(arm.weight>=0&&arm.weight<=1);
        if(arm.weight<.5f)continue;
        MeasuredStrike::Pose pose;
        pose.remaining=f.swing;pose.motion=AttackMotion::pose(f,0);
        const V hand=arm.wrist*.01f;
        pose.frame.hand=hand;
        const V pivot=hand+V{.024f,0,-.08f};
        pose.motion=BladeMount::fromPalm(f,pose.motion,pivot);
        const auto weapon=BladeMount::solve(f,pose.motion,false,pivot,{.15f,-.40f,1.2f});
        assert(weapon.ready);
        auto& rig=pose.frame.rig;
        FallingBlade::weapon(rig,f.edgeSchool(),false);
        for(int i=0;i<=rig.extras;++i){
            auto& segment=i?rig.extra[i-1]:rig.blade;
            segment.a=weapon.world(segment.a);segment.b=weapon.world(segment.b);
        }
        Pell::collect(rig,V{2.36f,crossTrack,0});
        StrikePath::Hit hit;
        if(stroke.sample(a,tick,pose,dt,hit)){
            assert(hit.touch.valid()&&!hit.touch.shield&&hit.touch.closing>0);
            assert(hit.touch.relative.x>0&&hit.touch.zone==Chest);
            ++contacts;
        }
    }
    return contacts;
}
void controls(){
    Fighter f;
    f.school=School::Hoplomachus;f.start(Thrust,.48f,false,BladeLine::Point);
    auto cue=[&](){return PerformanceCue::actor(f,0,false,0).spear;};
    f.swing=.46f;const auto drawn=cue();
    f.swing=.355f;const auto extended=cue();
    assert(drawn.weight>.98f&&extended.weight>.98f&&extended.wrist.x>drawn.wrist.x+52);
    f.swing=.14f;assert(cue().wrist.x<extended.wrist.x-25);
    f.swing=.055f;assert(!cue().weight);
    f.swing=.38f;f.mounted=true;assert(!cue().weight);f.mounted=false;
    f.posture.pose.duck=1;assert(!cue().weight);f.posture.pose.duck=0;
    f.gear.weaponBroken=true;assert(!cue().weight);f.gear.weaponBroken=false;
    f.rightArmLost=true;assert(!cue().weight);f.rightArmLost=false;
    f.school=School::Open;assert(!cue().weight);
}
}
int main(){
    controls();
    for(int hz:{24,30,60,90,120,144,240})for(int form:{0,1,2})for(bool npc:{false,true}){
        const auto hit=trial(hz,form,npc,0),miss=trial(hz,form,npc,1.35f);
        if(hit!=1||miss)std::fprintf(stderr,"Hz %d, form %d, npc %d, hit %d miss %d\n",hz,form,int(npc),hit,miss);
        assert(hit==1&&!miss);
    }
    std::puts("42 forward thrusts and lateral misses, no recovery hits");
}
