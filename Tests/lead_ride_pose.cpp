#include "../Source/BBAEBIUS/Performance.h"
#include "../Source/BBAEBIUS/Footing.h"
#define BBAEBIUS_STRIDE_TEST
#include "../Source/BBAEBIUS/CastMotion.cpp"
#include <cassert>
#include <cmath>
#include <cstdio>
using namespace Sand;

static void throwOrFall(int hz,bool release){
    Game g;
    g.field=g.playerView=true;g.level=4;
    g.climate.forced=Climate::Clear;
    g.round();
    g.yaw=g.horseYaw=0;g.a.p={};g.a.face={1,0};
    g.b.p={1.8f,0};g.b.face={-1,0};g.b.root=g.think=99;
    Fighter& actor=release?g.a:g.b;
    SaddleAction pose;
    pose.step(BodyReaction::derive(actor,0,0),release?1.f:0.f,release?72.f:0.f,0,0,0,0,0);
    if(release){
        for(int i=0;i<3;++i)assert(g.mountHit(g.a,{-1,0},true,Thrust));
        assert(!g.a.mounted&&g.mount.fled);
    }else{
        g.a.speed=15;g.a.stride=g.a.face;g.travel=g.a.face*15;
        g.rideContact(g.b);
        assert(g.b.launch&&g.b.trauma.falling());
    }
    float fold=0,arm=0,spread=0,turn=0;
    int landed=0;
    for(int n=0;n<3*hz;++n){
        const auto& t=actor.trauma;
        const auto cue=PerformanceCue::actor(actor,0,false,0);
        const auto body=BodyReaction::derive(actor,g.time,.01f);
        const float root=release?72*g.saddleWeight():100*actor.launchHeight();
        pose.step(body,0,root,t.low*t.low*(3-2*t.low),9,.55f,0,cue.weight);
        const float diff=fabsf(pose.fold[0]-pose.fold[1]);
        if(t.descending()){
            fold=fmaxf(fold,diff);turn=fmaxf(turn,fabsf(pose.twist));
            arm=fmaxf(arm,fabsf(pose.reach[0]-pose.reach[1]));
            spread=fmaxf(spread,pose.peel);
        }else{
            if(t.falling())++landed;
            assert(!pose.peel&&!pose.fold[0]&&!pose.fold[1]&&!pose.reach[0]&&!pose.reach[1]);
        }
        if(n==0&&release)assert(pose.ejected&&pose.peel>.99f);
        g.tick(1.f/hz,0);
    }
    std::printf("saddle %dHz %s knee asymmetry=%.3f arm=%.3f peel=%.3f turn=%.3f\n",
        hz,release?"release":"charge",fold,arm,spread,turn);
    std::fflush(stdout);
    assert(fold>.18f&&arm>.16f&&turn>.3f&&landed>0&&!pose.landing());
    assert((spread>.95f)==release);
}
static void boot(){
    using S=Footing::Sole;
    int count=0;
    for(float side:{-1.f,1.f})for(int k=-10;k<=10;++k)for(int j=-9;j<=9;++j){
        const float slope=.12f*k,roll=.12f*j;
        const float x=sinf(slope),y=sinf(roll)*cosf(slope),z=cosf(roll)*cosf(slope);
        float minimum=1000;
        for(int row=0;row<S::Rows;++row)for(int col=0;col<S::Cols;++col){
            const float u=S::x(row),v=S::y(row,col,side);
            minimum=fminf(minimum,x*u+y*v+z*S::curve(u));
        }
        const float root=-minimum-7.4f;
        const float lift=SaddleAction::bootLift(root,x,y,z,side);
        assert(fabsf(root+lift+minimum-.25f)<.0001f);
        assert(SaddleAction::bootLift(root+9,x,y,z,side)==0);
        assert(SaddleAction::bootLift(root-90,x,y,z,side)==16);
        ++count;
    }
    std::printf("leather sole %d orientations\n",count);
}
int main(){
    for(int hz:{30,60,120}){throwOrFall(hz,true);throwOrFall(hz,false);}
    boot();
    Fighter f;
    SaddleAction p;
    f.mounted=true;
    const auto body=BodyReaction::derive(f,0,0);
    for(int i=0;i<=10;++i){
        p.step(body,1,72,0,i,i==6?11.f/24:8.f/17,0,0);
        assert(p.strike==(i>=4&&i<=6?1.f:0.f));
        p.step(body,1,72,0,i,0,0,0);assert(!p.strike);
        p.step(body,1,72,0,i,1,0,0);assert(!p.strike);
        p.step(body,1,72,0,i,.46f,1,0);assert(!p.strike);
    }
    f.mounted=false;f.severed=true;f.ankle=true;f.rightFoot=true;
    f.topple(.52f);f.trauma.step(.19f,false);
    auto a=BodyReaction::derive(f,.19f,0);
    p.step(a,0,38,.3f,9,.55f,0,.45f);
    assert(!p.reach[0]);
    a.support.usable[1].knee=false;
    p.step(a,0,33,.4f,9,.55f,0,.50f);assert(!p.fold[1]);
    p={};
    p.step(a,0,0,.4f,9,.55f,0,.50f);assert(!p.landing());
    p.step(a,0,360,.4f,9,.55f,0,.50f);assert(!p.landing());
    p.step({},0,0,0,0,0,0,0);assert(!p.landing()&&!p.strike);
}
