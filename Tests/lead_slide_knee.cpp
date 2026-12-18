#define BBAEBIUS_SLIDE_TEST
#include "../Source/BBAEBIUS/GroundPose.inl"
#undef BBAEBIUS_SLIDE_TEST
#include <cassert>
#include <cstdio>
#include <limits>

namespace {
using Motion=FSlideMotion;
int touched=0;
double square(double x){return x*x;}
void leg(const Motion& m,int index,double upper,double lower,double height,double ground){
    const auto aim=m.leg(index,upper+lower,0);
    const double slope=std::sin(aim.toes),n=std::cos(aim.toes);
    const double ankle=12.48*n+Motion::sole(slope,0,n,index?1:-1)+.1;
    const auto pose=m.leg(index,upper+lower,height-ankle);
    const auto p=m.support(index,upper,lower,height,pose.x,pose.y,ankle,ground);
    if(index==int(m.right)){
        assert(!p.weight&&slope>0);
        return;
    }
    assert(p.weight>.999&&slope<-.60);
    assert(std::fabs(p.z+height-ground-9.35)<1.e-6);
    const double a=square(p.x)+square(p.y)+square(p.z);
    const double b=square(pose.x-p.x)+square(pose.y-p.y)+square(ankle-height-p.z);
    assert(std::fabs(a-upper*upper)<1.e-6&&std::fabs(b-lower*lower)<1.e-6);
    const double outside=-std::sin(m.angle)*p.x+std::cos(m.angle)*p.y;
    assert((index?outside:-outside)>10);
    ++touched;
}
void passage(int hz,bool right,bool wet,double angle){
    Sand::CombatStep step;
    Sand::ActionTravel::Input in;
    in.control=true;in.grounded=true;in.wetness=wet;in.rightLead=right;
    in.wish={float(std::cos(angle)),float(std::sin(angle)),0};
    in.velocity=in.wish*(wet?5.397f:6.44f);
    const float dt=1.f/hz;
    Motion m;
    int held=0;
    for(int frame=0;frame<2*hz;++frame){
        auto out=step.advance(in,dt,0,false,[](auto,auto){return Sand::ActionTravel::Contact{};});
        const auto d=out.position-in.position;
        in.position=out.position;
        m.step(step.pose,true,d.planar()/dt,d.x*100,d.y*100,dt);
        if(m.blend<.999f)continue;
        for(int i:{0,1})for(double size:{.92,1.,1.08})for(double z:{29.,31.,34.})
            for(double floor:{0.,3.4,6.1})leg(m,i,39.*size,40.*size,z,floor);
        ++held;
    }
    assert(held&&m.blend==0);
}
void invalid(){
    Motion m;m.blend=1;
    const double bad=std::numeric_limits<double>::quiet_NaN();
    assert(!m.support(1,38,40,54,-30,20,20,0).weight);
    assert(!m.support(1,38,40,25,0,0,16,0).weight);
    assert(!m.support(1,38,40,25,-90,0,16,0).weight);
    assert(!m.support(1,0,40,25,-32,21,16,0).weight);
    assert(!m.support(1,38,40,25,bad,21,16,0).weight);
    assert(!m.support(1,38,40,25,-32,21,16,25).weight);
    double old=0;
    for(int i=0;i<=100;++i){
        m.blend=i*.01f;
        const auto p=m.support(1,38,40,30,-32,21,16,0);
        assert(p.weight>=old&&p.weight-old<.031);
        old=p.weight;
    }
    assert(old>.999);
}
}
int main(){
    invalid();
    for(int hz:{30,60,120})for(bool right:{false,true})for(bool wet:{false,true})
        for(double yaw:{-.50,0.,.50})passage(hz,right,wet,yaw);
    std::printf("PASS 36 slide passages, %d trailing knee contacts, mirrored legs and no bone stretch\n",touched);
}
