#include "../Source/BBAEBIUS/ActionTravel.h"
#include <cassert>
#include <cstdio>
#include <cmath>
#include <initializer_list>
#include <limits>

namespace {
using Motion=Sand::ActionTravel;
using Point=Motion::Point;
using Phase=Motion::Phase;
struct Floor {
    float wall=100,ceiling=8,slope=0,edge=200;
    int calls=0;
    Motion::Contact operator()(Point a,Point b){
        ++calls;
        Motion::Contact result;
        if(b.x>wall&&b.x>a.x){
            result.fraction=(wall-a.x)/(b.x-a.x);
            result.normal={-1,0,0};
        }
        if(b.z>ceiling&&b.z>a.z&&(ceiling-a.z)/(b.z-a.z)<result.fraction){
            result.fraction=(ceiling-a.z)/(b.z-a.z);
            result.normal={0,0,-1};
        }
        const float x=a.x+(b.x-a.x)*result.fraction;
        result.floor=x*slope-(x>edge?.52f:0);
        return result;
    }
};
Motion::Input ready(){
    Motion::Input in;
    in.velocity={6,0,0};in.wish={1,0,0};in.stamina=100;in.grounded=true;
    return in;
}
struct Run {
    float distance=0,peak=0,time=0,penalty=0,cost=0;
    int starts=0,scrapes=0,contacts=0,lands=0,leg=0;
};
Run trial(int hz,bool jump,float wet,Floor world={},float wound=0,float sand=1,float energy=100){
    Motion motion;
    auto in=ready();
    in.jump=jump;in.control=!jump;
    in.wetness=wet;in.injury=wound;in.friction=sand;in.stamina=energy;in.rightLead=true;
    Run r;
    const float dt=1.f/hz;
    bool released=false;
    for(int i=0;i<hz*3;++i){
        if(jump&&i==hz/6)in.jump=false;
        if(jump&&i==hz/4)in.jump=true; // a second airborne press cannot queue a jump
        auto out=motion.tick(in,dt,world);
        assert(std::isfinite(out.position.x+out.position.y+out.position.z));
        assert(out.position.x<=world.wall+.0001f&&out.position.z<=world.ceiling+.0001f);
        assert(out.low>=0&&out.low<=1);
        if(out.started)++r.starts;
        if(out.scrape>0){++r.scrapes;r.penalty+=out.scrape;r.leg=out.leg;}
        if(out.blocked){
            ++r.contacts;
            assert(out.impact.seconds>=-.00001f&&out.impact.seconds<=dt+.00001f);
            assert(out.impact.before!=Phase::Free&&out.impact.remaining.finite());
            if(out.impact.before==Phase::Slide)assert(out.impact.after==Phase::Recover);
        }
        if(out.landed)++r.lands;
        if(out.owns){
            assert(!released);
            r.time+=dt;r.peak=std::fmax(r.peak,out.position.z);
            r.distance=out.position.x;
            in.position=out.position;in.velocity=out.velocity;
            in.grounded=out.phase!=Phase::Air;
        }else released=true;
        r.cost+=out.cost;in.stamina-=out.cost;
        assert(in.stamina>=0);
    }
    assert(r.starts==1&&released&&r.time<2&&r.cost>0&&world.calls>0);
    return r;
}
void restrictions(){
    Floor floor;
    for(int n=0;n<10;n++){
        Motion m;auto in=ready();
        in.jump=true;
        switch(n){
            case 0:in.grounded=false;break;
            case 1:in.leftFoot=false;break;
            case 2:in.rightFoot=false;break;
            case 3:in.stamina=1;break;
            case 4:in.mounted=true;break;
            case 5:in.enabled=false;break;
            case 6:in.alive=false;break;
            case 7:in.injury=1;break;
            case 8:in.wetness=std::numeric_limits<float>::quiet_NaN();break;
            case 9:in.velocity.x=std::numeric_limits<float>::infinity();break;
        }
        auto s=m.tick(in,1.f/60,floor);
        assert(!s.started&&!s.owns&&!s.cost&&!s.scrape);
    }
    Motion m;
    auto in=ready();in.control=true;in.velocity.x=1.28f;
    assert(!m.tick(in,.02f,floor).owns); // ordinary Ctrl walk
    in.velocity.x=6;
    assert(!m.tick(in,.02f,floor).owns); // held through threshold
    in.control=false;m.tick(in,.02f,floor);
    in.control=true;in.wish={-1,0,0};
    assert(!m.tick(in,.02f,floor).owns);
    m.reset();in.wish={1,0,0};
    assert(!m.tick(in,0,floor).owns);
    auto slide=m.tick(in,.04f,floor);
    assert(slide.started&&slide.scrape>0&&slide.leg==-1);
    in.position=slide.position;in.leftFoot=false;
    auto interrupt=m.tick(in,.02f,floor);
    assert(!interrupt.started&&!interrupt.scrape&&interrupt.phase!=Phase::Slide);
    m.reset();in=ready();in.jump=true;in.control=true;
    auto both=m.tick(in,.03f,floor);
    assert(both.phase==Phase::Air&&both.started&&both.scrape==0);
    in.position=both.position;in.alive=false;
    auto dead=m.tick(in,.02f,floor);
    assert(!dead.owns&&dead.position.z==in.position.z);
    m.reset();in=ready();in.control=true;
    Floor thin;thin.wall=.03f;
    auto hit=m.tick(in,.2f,thin);
    assert(hit.blocked&&hit.position.x<=thin.wall+.0001f&&hit.scrape==0);
    assert(hit.impact.before==Phase::Slide&&hit.impact.after==Phase::Recover);
    assert(hit.impact.incoming.x>5&&hit.impact.remaining.planar()==0);
    m.reset();in=ready();in.jump=true;in.velocity.y=1;
    auto airborne=m.tick(in,.05f,thin);
    assert(airborne.blocked&&airborne.impact.before==Phase::Air&&airborne.impact.after==Phase::Air);
    assert(airborne.impact.remaining.x==0&&airborne.impact.remaining.y>0&&airborne.impact.remaining.z>0);
    assert(airborne.position.x<=thin.wall+.0001f&&airborne.position.y>0);
    assert(std::fabs(airborne.impact.seconds-.005f)<.00001f);
    assert(std::fabs(airborne.impact.remaining.z-(3.72f-9.81f*.005f))<.0001f);
    assert(airborne.impact.remaining.z>airborne.velocity.z);
    m.reset();in=ready();in.control=true;
    auto ledge=m.tick(in,.03f,[](Point,Point){Motion::Contact c;c.floor=1;return c;});
    assert(ledge.blocked&&ledge.position.x==0&&ledge.impact.after==Phase::Recover);
    m.reset();in=ready();in.velocity={0,5,0};in.control=true;in.wish={0,1,0};
    auto side=m.tick(in,.1f,floor);
    assert(side.position.y>.3f&&std::fabs(side.position.x)<.001f);
    m.reset();in=ready();in.jump=true;
    auto blocked=m.tick(in,.05f,[](Point,Point){
        Motion::Contact wall;wall.fraction=std::numeric_limits<float>::quiet_NaN();return wall;
    });
    assert(blocked.blocked&&blocked.position.x==0);
}
}
int main(){
    restrictions();
    for(int hz:{30,60,120}){
        const auto dry=trial(hz,false,0),wet=trial(hz,false,.9f),jump=trial(hz,true,0);
        const auto weak=trial(hz,true,0,{},.74f),tired=trial(hz,true,0,{},0,1,30);
        assert(dry.scrapes==1&&dry.leg==1&&dry.penalty>0&&wet.scrapes==0);
        assert(wet.distance>dry.distance*1.3f&&dry.distance>1&&wet.distance<6);
        assert(trial(hz,false,0,{},0,1.2f).distance<dry.distance);
        assert(trial(hz,false,0,{},.7f).distance<dry.distance);
        assert(jump.peak>.36f&&jump.peak<1.1f&&jump.lands==1&&jump.scrapes==0);
        assert(weak.peak<jump.peak&&tired.peak<jump.peak&&weak.time>0);
        Floor wall;wall.wall=.71f;
        for(bool air:{false,true}){
            auto hit=trial(hz,air,.7f,wall);
            assert(hit.contacts&&hit.distance<=wall.wall+.0001f);
            if(air)assert(hit.lands==1);
        }
        Floor low;low.ceiling=.26f;
        assert(trial(hz,true,0,low).peak<=.2601f);
        Floor slope;slope.slope=.13f;
        assert(trial(hz,false,0,slope).peak>.12f);
        Floor edge;edge.edge=.4f;
        assert(trial(hz,false,.7f,edge).lands==1);
        const auto ref=trial(120,false,.9f),hop=trial(120,true,0);
        assert(std::fabs(ref.distance-wet.distance)<.012f&&std::fabs(hop.peak-jump.peak)<.003f);
        std::printf("C02 %d Hz dry/wet %.3f/%.3f m, jump %.3f m, tired %.3f, injured %.3f, scrape %d/%d\n",
            hz,dry.distance,wet.distance,jump.peak,tired.peak,weak.peak,dry.scrapes,wet.scrapes);
    }
}
