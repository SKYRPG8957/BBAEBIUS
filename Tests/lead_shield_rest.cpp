#define BBAEBIUS_SLIDE_TEST
#include "../Source/BBAEBIUS/GroundPose.inl"
#undef BBAEBIUS_SLIDE_TEST
#include <cassert>
#include <cstdio>
#include <limits>

namespace {
using Rest=FBoardLegSupport;
using P=Rest::Stop;
int checks=0;
void fixture(double side,double yaw,double top,int mask){
    const P hip{0,0,13},knee{34*std::cos(yaw),34*std::sin(yaw),8};
    const P foot{knee.x-side*38*std::sin(yaw),knee.y+side*38*std::cos(yaw),10};
    Rest pad;
    pad.begin(1,true);
    for(int j=0;j<Rest::Samples;++j)if(mask&(1<<j)){
        const double t=.25*j;
        const double x=knee.x*(1-t)+foot.x*t,y=knee.y*(1-t)+foot.y*t;
        const double stop=top+Rest::radius(j);
        pad.record(j,x,y,stop);
        pad.record(j,x,y,stop-1);
        assert(pad.stops[j].z==stop);
    }
    const auto dz=pad.solve(knee,foot,0,1./60);
    assert(dz.count>0&&dz.knee>=0&&dz.ankle>=0);
    const double thigh=std::hypot(34.,hip.z-knee.z),shin=std::hypot(38.,knee.z-foot.z);
    const auto a=Rest::direction(thigh,knee.z+dz.knee-hip.z);
    const auto b=Rest::direction(shin,foot.z+dz.ankle-knee.z-dz.knee);
    assert(std::fabs(std::hypot(a.horizontal,a.vertical)-thigh)<1.e-7);
    assert(std::fabs(std::hypot(b.horizontal,b.vertical)-shin)<1.e-7);
    for(int j=0;j<Rest::Samples;++j)if(mask&(1<<j)){
        const double z=hip.z+a.vertical+.25*j*b.vertical;
        assert(z>=pad.stops[j].z+.399);
        ++checks;
    }
    // A repeated pose must not integrate the previous height twice.
    for(int i=0;i<180;++i){
        const auto next=pad.solve(knee,foot,0,1./60);
        assert(next.knee==dz.knee&&next.ankle==dz.ankle);
    }
}
double leave(int hz){
    Rest pad;
    pad.begin(3,true);
    pad.record(0,0,0,18);
    const P knee{0,0,7},foot{32,0,9};
    const double dt=1./hz;
    auto first=pad.solve(knee,foot,0,dt);
    assert(first.knee>11&&first.ankle==0);
    pad.begin(3,true);
    double last=first.knee,mid=0;
    for(int i=1;i<=hz;++i){
        const auto next=pad.solve(knee,foot,0,dt);
        assert(!next.count&&next.knee<=last&&next.knee>=0);
        last=next.knee;
        if(i==hz/10)mid=next.knee;
    }
    assert(!last);
    return mid;
}
void exclusions(){
    const double bad=std::numeric_limits<double>::quiet_NaN();
    assert(Rest::board(true,true,true,true,12,.92,-1.,-.7));
    assert(!Rest::board(false,true,true,true,12,1,1,0));
    assert(!Rest::board(true,false,true,true,12,1,1,0));
    assert(!Rest::board(true,true,false,true,12,1,1,0));
    assert(!Rest::board(true,true,true,false,12,1,1,0));
    assert(!Rest::board(true,true,true,true,0,1,1,0));
    assert(!Rest::board(true,true,true,true,27,1,1,0));
    assert(!Rest::board(true,true,true,true,12,.1,1,0));
    assert(!Rest::board(true,true,true,true,12,1,.2,0));
    assert(!Rest::board(true,true,true,true,12,1,1,-300));
    assert(!Rest::board(true,true,true,true,12,1,1,bad));
    Rest p;
    const P knee{0,0,10},foot{35,0,11};
    p.begin(1,true);p.record(0,22,0,19);p.record(3,bad,0,11);
    assert(!p.solve(knee,foot,9,.01).knee);
    p.record(1,8.75,0,16);assert(p.solve(knee,foot,9,.01).ankle>=9);
    p.begin(2,true);assert(!p.solve(knee,foot,9,.01).knee);
    p.begin(2,false);p.record(0,0,0,15);assert(!p.solve(knee,foot,9,.01).ankle);
    p.begin(2,true);p.record(0,0,0,19);assert(!p.solve(knee,foot,0,.21).knee);
    p.begin(0,true);assert(!p.sequence);
}
}
int main(){
    for(double side:{-1.,1.})for(double yaw:{-.7,0.,.7,1.5})
    for(double top:{5.,9.,13.,16.})for(int mask=1;mask<32;++mask)
        fixture(side,yaw,top,mask);
    exclusions();
    const double mid=leave(60);
    assert(std::fabs(leave(30)-mid)<1.e-7&&std::fabs(leave(120)-mid)<1.e-7);
    std::printf("PASS 992 floor-board poses, %d surface constraints, release at 30/60/120 Hz\n",checks);
}
