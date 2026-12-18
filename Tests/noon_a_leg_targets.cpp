#include "../Source/BBAEBIUS/CombatStep.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>

// Typical component-space reference leg. A pelvis low enough for the leading
// heel must still leave room to fold the rear knee without stretching a thigh.
int main(){
    using P=Sand::CombatStep::Pose;
    for(int right:{0,1})for(int n=0;n<=100;++n){
        float t=n*.01f;
        P p{};p.slide=t;p.right=right;
        float forward=0,behind=0;
        for(int i=0;i<2;++i){
            const float x=(1-t)*(i?7.f:-7.f)+p.reach(i)-p.back();
            const float z=98.f-12.48f-p.drop();
            const float d=std::sqrt(x*x+z*z+6.f*6.f);
            assert(d>26.f&&d<88.f);
            if(i==right)forward=x;
            else behind=x;
        }
        if(n==100)assert(forward>60.f&&behind<5.f);
        p.slide=0;p.duck=t;assert(p.drop()==32.f*t&&p.lean()<.3f&&p.lift(right)==0);
        p.duck=0;p.jump=t;
        assert(p.lift(right)>=p.lift(!right)&&p.reach(right)>=p.reach(!right));
        p.jump=0;p.land=t;assert(p.drop()<=15&&p.back()>=-4);
    }
    puts("PASS mirrored targets through 101 slide, crouch, air and landing weights");
}
