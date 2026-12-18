#include "../Source/BBAEBIUS/RideDrive.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
#include <limits>

using namespace Sand;
namespace {
using Transfer=SaddleTransfer;
using Site=Transfer::Site;
using Pose=Transfer::Pose;
using Event=Transfer::Change;
using P=RiderOffset;
float dist(P a,P b){return std::sqrt(a.squaredDistance(b));}
P place(P o,float yaw,float x,float y,float z){
    return {o.forward+x*std::cos(yaw)-y*std::sin(yaw),
            o.right+x*std::sin(yaw)+y*std::cos(yaw),o.up+z};
}
Site fixture(bool raised,float yaw,float t=0,float slope=0){
    const P ground={4372,-2938,34};
    const P origin=place(ground,yaw,2*std::sin(2*t),.8f*std::sin(3*t),1.5f*std::sin(4*t));
    const float bar=SaddleFit::Tread+SaddleFit::lift(raised);
    Site site;
    site.yaw=yaw;site.pitch=SaddleFit::pitch(raised);
    site.seat=place(origin,yaw,0,0,SaddleFit::Origin+SaddleFit::hip(raised));
    site.grip=place(origin,yaw,21,-21,163);
    site.left=place(origin,yaw,SaddleMotion::leftRest.forward,SaddleMotion::leftRest.right,bar);
    site.right=place(origin,yaw,SaddleMotion::rightRest.forward,SaddleMotion::rightRest.right,bar);
    site.ground=place(ground,yaw,-12,-78,slope);
    return site;
}
float span(const Pose& p,bool right){
    const float sign=right?1.f:-1.f;
    const P hip=place(p.pelvis,p.yaw,-.4f,14.3f*sign,-1.6f);
    const auto foot=right?p.right:p.left;
    const float pitch=right?p.rightPitch:p.leftPitch;
    const float yaw=right?p.rightYaw:p.leftYaw;
    const float x=std::cos(pitch)*SaddleFit::Toe-std::sin(pitch)*SaddleFit::Depth;
    const float z=-std::sin(pitch)*SaddleFit::Toe-std::cos(pitch)*SaddleFit::Depth;
    return dist(hip,place(foot,yaw,-x,0,-z));
}
void near(const Pose& a,const Pose& b){
    assert(dist(a.pelvis,b.pelvis)<.002f&&dist(a.hand,b.hand)<.002f);
    assert(dist(a.left,b.left)<.002f&&dist(a.right,b.right)<.002f);
}
struct Stats {float reach=0,peak=0,latch=0,stepOff=0,arm=0;};
Stats path(int hz,bool raised,bool down,float yaw,float slope){
    Transfer s;auto site=fixture(raised,yaw,0,slope);
    auto start=down?Transfer::seated(site):Transfer::standing(site);
    assert(s.begin(down,site,start,0,true));
    assert(!s.begin(down,site,start,0,true));
    const float dt=1.f/hz;
    Stats out;
    int count=0;float mark=-1;
    for(int k=0;k<hz*4;++k){
        site=fixture(raised,yaw,(k+1)*dt,slope);
        const auto step=s.tick(site,dt);
        const auto& p=step.pose;
        assert(step.change!=Event::Fall&&step.owns);
        const float phase=step.progress;
        assert(phase>=0&&phase<=1&&p.pelvis.isFinite());
        if(phase>.30f)assert(dist(p.left,site.left)<.002f);
        if(phase>.14f&&phase<.88f)assert(dist(p.hand,site.grip)<.002f);
        if(phase<.30f)assert(dist(p.right,Transfer::standing(site).right)<.002f);
        if(phase>.935f)assert(dist(p.right,site.right)<.002f);
        if(phase>.635f&&phase<.715f){
            const P delta{p.right.forward-site.seat.forward,p.right.right-site.seat.right,0};
            const float f=std::cos(yaw)*delta.forward+std::sin(yaw)*delta.right;
            assert(f< -42&&p.right.up>site.seat.up+18);
        }
        if(phase>.85f&&phase<.90f){
            const float outside=std::cos(yaw)*(p.right.right-site.right.right)
                -std::sin(yaw)*(p.right.forward-site.right.forward);
            assert(outside>4.7f); // enter the stirrup from outside its leather
        }
        if(phase>.30f&&phase<.90f)assert(p.leftWeight>.999f&&p.handWeight>.88f);
        if(phase>.94f)assert(p.rightWeight>.99f&&p.seatWeight>.99f);
        const float speed=dist(start.pelvis,p.pelvis)/dt;
        out.peak=std::fmax(out.peak,speed);
        assert(speed<270&&dist(start.left,p.left)<dt*480&&dist(start.right,p.right)<dt*580);
        for(bool r:{true,false}){
            const float l=span(p,r);out.reach=std::fmax(out.reach,l);
            assert(l<75.60f&&l>11.f);
        }
        if(p.handWeight>.99f){
            const float lean=p.lean;
            const auto shoulder=place(p.pelvis,p.yaw,.4f+29.3f*std::sin(lean),-23.9f,
                                      17.4f+29.3f*std::cos(lean));
            const float length=dist(shoulder,p.hand);
            out.arm=std::fmax(out.arm,length);
            assert(length<62.7f);
        }
        if(step.change!=Event::None){
            assert(step.change==(down?Event::Ground:Event::Mount));++count;
            mark=k*dt+step.seconds;
            assert(step.seconds>=0&&step.seconds<=dt);
            if(down){assert(phase<=.061f&&p.leftWeight==0&&p.handWeight==0);}
            else assert(phase>=.94f&&p.seatWeight==1&&p.rightWeight==1);
        }
        assert(step.mounted==(count?!down:down));
        start=p;
        if(!s.active()){
            assert((k+1)*dt>=Transfer::Duration-1.e-5f&&k*dt<Transfer::Duration-1.e-5f);
            near(p,down?Transfer::standing(site):Transfer::seated(site));
            assert(!s.tick(site,dt).owns);
            break;
        }
    }
    assert(count==1&&!s.active());
    if(down)out.stepOff=mark;else out.latch=mark;
    assert(std::fabs(mark-.94f*Transfer::Duration)<.0001f);
    return out;
}
void cancellations(int hz,bool down,bool fall){
    for(float phase:{.04f,.15f,.29f,.38f,.52f,.65f,.80f,.92f}){
        Transfer s;auto site=fixture(true,2.99f);
        const auto start=down?Transfer::seated(site):Transfer::standing(site);
        assert(s.begin(down,site,start,0,true));
        const float dt=1.f/hz;
        Transfer::Step prev;
        for(int i=0;i<int(phase*Transfer::Duration*hz);++i)prev=s.tick(site,dt);
        assert(prev.owns&&prev.mounted==down);
        auto exit=s.tick(site,dt,!fall,fall);
        if(fall){
            assert(exit.change==Event::Fall&&!exit.mounted&&exit.owns&&!s.active());
            near(exit.pose,prev.pose);
            assert(dist(exit.velocity,prev.velocity)<.01f&&exit.pose.leftWeight==0);
            assert(!s.tick(site,dt,false,true).owns);
        }else{
            assert(dist(prev.pose.pelvis,exit.pose.pelvis)<=dt*270);
            for(int k=0;k<4*hz&&s.active();k++){
                prev=exit;exit=s.tick(site,dt,true);
                assert(dist(prev.pose.pelvis,exit.pose.pelvis)<=dt*270);
                assert(exit.change==Event::None&&exit.mounted==down);
            }
            assert(exit.cancelled&&!s.active());near(exit.pose,start);
        }
    }
}
void movingAbort(int hz,bool down){
    const float dt=1.f/hz;
    auto site=fixture(false,.27f);
    Transfer s;
    const auto from=down?Transfer::seated(site):Transfer::standing(site);
    assert(s.begin(down,site,from,.19f,true));
    auto last=from;
    int k=0;
    while(s.active()&&k<5*hz){
        site=fixture(false,.27f,dt*++k);
        auto step=s.tick(site,dt,k>=int(1.1f*hz));
        assert(step.mounted==down&&step.change==Event::None);
        assert(dist(last.pelvis,step.pose.pelvis)<=dt*270);
        if(!s.active()){
            assert(step.cancelled);
            near(step.pose,down?Transfer::seated(site):from);
        }
        last=step.pose;
    }
    assert(!s.active());
    assert(s.begin(down,site,last,0,true));
    int changes=0;
    for(k=0;k<3*hz&&s.active();++k){
        auto step=s.tick(site,dt,changes>0);
        if(step.change!=Event::None)++changes;
        assert(!step.cancelled);
    }
    assert(changes==1&&!s.active());
}
void failures(){
    auto site=fixture(false,.1f);
    auto foot=Transfer::standing(site);
    Transfer s;
    assert(!s.begin(false,site,foot,1,true));
    assert(!s.begin(false,site,foot,0,false));
    auto distant=foot;distant.pelvis.right+=240;
    assert(!s.begin(false,site,distant,0,true));
    auto invalid=site;invalid.left.up=std::numeric_limits<float>::quiet_NaN();
    assert(!s.begin(false,invalid,foot,0,true));
    foot.pelvis.right+=2;foot.left.forward-=3;foot.hand.right+=6;
    assert(s.begin(false,site,foot,.2f,true));
    const auto a=s.tick(site,0);
    near(a.pose,foot);
    assert(!a.progress&&a.owns);
    auto b=s.tick(site,.05f);
    site.seat.forward+=100;
    auto c=s.tick(site,.02f);
    assert(c.change==Event::Fall);near(b.pose,c.pose);
    s.reset();assert(!s.active());
    auto wrap=fixture(true,3.1414f);
    assert(s.begin(true,wrap,Transfer::seated(wrap),0,true));
    auto x=s.tick(wrap,.01f);
    auto y=s.tick(fixture(true,-3.1414f),.01f);
    assert(y.change==Event::None&&dist(x.pose.pelvis,y.pose.pelvis)<.03f);
    assert(std::fabs(y.pose.yaw-x.pose.yaw)<.01f);
    s.reset();assert(!s.tick(wrap,.01f).owns);
}
}
int main(){
    failures();
    for(int hz:{30,60,120}){
        Stats total;
        for(bool down:{false,true}){
            for(bool raised:{false,true})for(float yaw:{0.f,1.57f,-2.95f})
                for(float slope:{-6.f,0.f,6.f}){
                    auto a=path(hz,raised,down,yaw,slope);
                    total.peak=std::fmax(total.peak,a.peak);
                    total.reach=std::fmax(total.reach,a.reach);
                    total.arm=std::fmax(total.arm,a.arm);
                    total.latch=std::fmax(total.latch,a.latch);
                    total.stepOff=std::fmax(total.stepOff,a.stepOff);
                }
            for(bool fall:{false,true})cancellations(hz,down,fall);
            movingAbort(hz,down);
        }
        std::printf("C05 %d Hz 36 paths + 32 interrupts, handoff %.3f/%.3fs, peak pelvis %.2f cm/s, leg %.2f arm %.2f cm\n",
            hz,total.latch,total.stepOff,total.peak,total.reach,total.arm);
    }
}
