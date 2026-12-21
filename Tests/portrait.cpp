#include "../Source/BBAEBIUS/FaceAnatomy.h"
#include <cassert>
#include <cstdio>
#include <cmath>

using namespace Sand;

static FacePoint rest(int i){
    switch(i){
    case 33:return {8.4,5.1,5.30};
    case 263:return {8.4,-5.1,5.30};
    case 133:return {8.9,1.7,5.21};
    case 362:return {8.9,-1.7,5.21};
    case 468:return {9.3,3.7,5.48};
    case 473:return {9.3,-3.7,5.48};
    case 159:case 386:return {9.7,3.4,5.85};
    case 145:case 374:return {9.5,3.4,4.87};
    case 4:return {13.4,0,.7};
    case 13:return {10.4,0,-2.93};
    case 14:return {10.4,0,-2.98};
    default:return {};
    }
}

static void run(int hz){
    FaceAnatomy face;
    face.fit(rest);
    for(int n=0;n<=96;n++){
        double u=n/96.;
        for(auto& eye:face.eyes){
            auto bottom=eye.surface(u,0),top=eye.surface(u,1);
            auto shut=eye.surface(u,Orbit::line(u));
            assert(shut.z>=bottom.z-.0001&&shut.z<=top.z+.0001);
            assert(std::isfinite(shut.x)&&shut.x>=eye.outer.x);
        }
        auto a=face.eyes[0].surface(u,.5),b=face.eyes[1].surface(u,.5);
        assert(std::fabs(a.y+b.y)<1e-5&&std::fabs(a.z-b.z)<1e-5);
    }
    FacePerformance acting(1);
    FaceInput input;
    input.impact=1;input.lookUp=-1;input.lookRight=.9f;
    float dt=1.f/hz;
    float most=0;
    for(int n=0;n<hz/3;++n){
        auto p=acting.update(dt,input);input.impact=0;
        most=std::max(most,p.blinkR);
        assert(p.pupilUp<=.01f&&p.pupilRight>=0);
        auto upper=face.weights(rest(13),13).drive(rest(13),p);
        auto lower=face.weights(rest(14),14).drive(rest(14),p);
        assert(lower.z<upper.z&&lower.z>rest(14).z-1.75);
    }
    assert(most>.20f);
    input.state=FaceState::Unconscious;
    for(int n=0;n<hz/2;++n)acting.update(dt,input);
    input.state=FaceState::Dead;
    auto asleep=acting.update(dt,input);
    assert(asleep.blinkL>.99f&&asleep.blinkR>.99f&&asleep.pupilVisibility==0);
    acting.reset(1);
    input={};
    assert(acting.update(dt,input).blinkL<.1f);
}

int main(){
    for(int fps:{30,60,120,144})run(fps);
    std::puts("Portrait: lid closure, jaw travel, reaction and recovery passed");
}
