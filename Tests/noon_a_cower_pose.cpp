#include "../Source/BBAEBIUS/CombatStep.h"
#include "../Source/BBAEBIUS/DuelNerve.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
#include <type_traits>
using namespace Sand;

int main(){
    using Pose=CombatStep::Pose;
    static_assert(std::is_trivially_copyable<Pose>::value);
    // Previous five-field aggregate and every ordinary crouch keep their meaning.
    Pose old{0,1,0,0,true};
    assert(old.right&&!old.cower&&old.drop()==53&&old.reach(1)==52);
    for(int i=0;i<=100;++i){
        const float t=i*.01f;
        Pose p{};p.duck=t;
        assert(p.drop()==32*t&&p.lean()==.26f*t&&p.back()==-9*t);
        p={};p.jump=t;assert(p.drop()==0&&p.lift(0)==25*t&&p.lift(1)==12*t);
        p={};p.land=t;assert(p.drop()==15*t&&p.bend()==t);
    }
    for(int hz:{30,60,120}){
        DuelNerve n;
        n.enter(DuelNerve::Move::Fold,4.35f);
        float lo=100,hi=0,previous=0,peak=0;
        for(int i=0;i<=5*hz;++i){
            n.age=float(i)/hz;
            Pose pose;pose.fold(n.sink(),n.age);
            const float d=pose.drop();
            peak=std::fmax(peak,std::fabs(previous-d)*hz);
            previous=d;
            assert(d>=0&&d<=54.001f&&pose.back()>=-17&&pose.lean()<=.491f);
            assert(pose.cower<=pose.duck&&pose.bend()==n.sink());
            if(pose.duck==1){
                lo=std::fmin(lo,d);hi=std::fmax(hi,d);
                assert(pose.lean()>.47f&&pose.back()<-16.f);
            }
            // Sample the two planted ankles against the 85 cm reference pelvis.
            for(int foot:{0,1}){
                assert(pose.lift(foot)==0&&pose.reach(foot)==0);
                const float x=(foot?7.f:-7.f)-pose.back(),z=85.f-d-10.f;
                const float length=std::sqrt(x*x+z*z+6*6);
                assert(length>22.f&&length<86.f);
            }
        }
        assert(previous==0&&lo>=52.67f&&hi>53.98f&&hi-lo>1.25f&&peak<176.f);
        printf("%d Hz hold %.3f..%.3f cm, peak %.2f cm/s\n",hz,lo,hi,peak);
    }
    CombatStep player;
    player.pose.fold(1,.7f);
    ActionTravel::Input in;in.grounded=true;
    player.advance(in,.03f,0,false,[](auto,auto){return ActionTravel::Contact{};});
    assert(!player.pose.cower&&!player.pose.duck&&!player.pose.drop());
}
