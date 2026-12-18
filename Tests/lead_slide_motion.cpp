#define BBAEBIUS_SLIDE_TEST
#include "../Source/BBAEBIUS/GroundPose.inl"
#undef BBAEBIUS_SLIDE_TEST
#include <cassert>
#include <cstdio>
#include <limits>

namespace {
using Motion=FSlideMotion;
using Control=Sand::CombatStep;
using S=Sand::Footing::Sole;
int contacts=0;
void support(Motion m,int index,double length,double height){
    const auto a=m.leg(index,length,0);
    const double slope=std::sin(a.toes),normal=std::cos(a.toes);
    const double z=Motion::sole(slope,0,normal,index?1:-1);
    const auto p=m.leg(index,length,height-12.48*normal-z-.1);
    double bottom=100;
    for(int r=0;r<S::Rows;++r){
        const float x=S::x(r);
        bottom=std::fmin(bottom,z+x*slope+S::curve(x)*normal);
    }
    assert(std::fabs(bottom)<.00001);
    const double c=std::cos(m.angle),s=std::sin(m.angle);
    const double reach=p.x*c+p.y*s,y=-p.x*s+p.y*c;
    const double dz=height-12.48*normal-z-.1;
    const double d=std::sqrt(reach*reach+y*y+dz*dz);
    assert(d<length&&d>.25*length);
    assert((index?y:-y)>0&&(index?p.poleY:-p.poleY)>-.44);
    if(index==int(m.right)){
        assert(reach>.61*length&&d>.88*length&&p.toes>0);
    }else{
        assert(reach<-.23*length&&d<.77*length&&p.toes<0);
        assert(std::fabs(-p.poleX*s+p.poleY*c)>.99);
    }
    ++contacts;
}
Motion run(int hz,bool wet,bool right,float heading,bool hit){
    Control step;
    Control::A::Input input;
    input.control=true;input.grounded=true;
    input.rightLead=right;input.wetness=wet;
    const float speed=wet?5.397f:6.440f,dt=1.f/hz;
    input.wish={std::cos(heading),std::sin(heading),0};
    input.velocity=input.wish*speed;
    Motion m,mid;
    bool sawCarry=false,sawBrake=false,done=false;
    for(int frame=1;frame<=hz*2;++frame){
        const auto out=step.advance(input,dt,0,false,[&](auto start,auto end){
            Control::Hit h;
            if(hit&&end.planar()>1.20f){
                h.fraction=(1.2f-start.planar())/(end.planar()-start.planar());
                h.normal=input.wish*(-1);
            }
            return h;
        });
        const auto d=out.position-input.position;
        input.position=out.position;
        m.step(step.pose,true,d.planar()/dt,d.x*100,d.y*100,dt);
        assert(m.blend>=0&&m.blend<=step.pose.slide&&std::isfinite(m.lean()));
        if(frame==hz/5)mid=m;
        if(m.blend>=.999f){
            assert(std::fabs(m.angle-heading)<.0001f);
            assert(std::fabs(m.leg(0,80,20).load+m.leg(1,80,20).load-1)<.00001f);
            for(int leg:{0,1})for(double length:{74.,80.,88.})for(double height:{29.,35.,45.})
                support(m,leg,length,height);
            if(m.carry>.72f&&m.lean()<-.35)sawCarry=true;
        }
        if(m.brake>.28f&&m.blend>.25f)sawBrake=true;
        if(!step.busy()){
            assert(!m.blend&&!m.age&&!m.carry&&!m.brake);
            done=true;break;
        }
    }
    assert(sawCarry&&sawBrake&&done);
    return mid;
}
void hold(){
    Motion m;
    Control::Pose pose;pose.slide=1;
    for(int i=0;i<12;++i)m.step(pose,true,5,7,4,1.f/60);
    const float carry=m.carry,angle=m.angle;
    assert(m.blend==1&&angle>.45f);
    m.step(pose,true,0,0,0,0);
    assert(m.blend==1&&m.carry==carry);
    m.step(pose,true,0,0,0,1.f/60);
    assert(m.carry>0&&m.carry<carry&&m.angle==angle&&m.brake>0);
    m.step(pose,false,0,0,0,.016f);assert(!m.age);
    m.step(pose,true,2,150,0,.016f);assert(!m.age);
    m.step(pose,true,2,0,0,.24f);assert(!m.age);
    m.step(pose,true,std::numeric_limits<float>::quiet_NaN(),1,2,.016f);assert(!m.age);
    pose.slide=0;
    for(float* other:{&pose.land,&pose.duck,&pose.jump}){
        *other=1;m.step(pose,true,4,2,2,.016f);assert(!m.age&&!m.blend);*other=0;
    }
}
}
int main(){
    hold();
    for(bool wet:{false,true})for(bool right:{false,true})for(bool hit:{false,true})
    for(float heading:{-.45f,0.f,.45f}){
        const auto ref=run(120,wet,right,heading,hit);
        for(int hz:{30,60}){
            const auto m=run(hz,wet,right,heading,hit);
            assert(std::fabs(m.carry-ref.carry)<.055f);
            assert(std::fabs(m.lean()-ref.lean())<.045);
            assert(std::fabs(m.leg(right,80,19).x-ref.leg(right,80,19).x)<.65);
        }
    }
    std::printf("PASS 72 real CombatStep slides through %d bilateral leg contacts\n",contacts);
}
