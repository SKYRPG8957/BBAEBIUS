#include "../Source/BBAEBIUS/Saddle.h"
#include "../Source/BBAEBIUS/HorsePresentation.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

using namespace Sand;

static void exitTrial(int hz,int level,Series series,float x,float yaw){
    Game g;
    g.field=true;g.series=series;g.level=level;g.playerView=true;
    g.climate.forced=Climate::Clear;g.round();
    g.horseYaw=g.yaw=yaw;g.a.p={x,0};g.a.face=dir(yaw);
    g.b.p={0,30};g.think=g.b.root=99;
    if(g.card.teams())for(auto& lane:g.lanes){
        lane.ally.root=lane.rival.root=99;
        lane.allyThink=lane.rivalThink=99;
    }
    g.mountedContact=&resolveMounted;
    const float dt=1.f/hz;
    HorsePresentation rig;
    Saddle saddle;
    assert(g.a.mounted&&g.horseVisible()&&g.horseUnlocked());
    rig.advance(g.climate,g.a.face,0,dt);
    saddle.step(g,dt,0);
    assert(saddle.drive.mounted&&rig.clip(true,0)==0);
    for(int i=0;i<3;++i){
        assert(g.mountHit(g.a,g.a.face*(-1),true,Slash));
        if(i<2)assert(g.a.mounted&&rig.clip(true,g.mount.startled)==5);
    }
    assert(!g.a.mounted&&g.mount.fled&&!g.parkedHorse);
    assert(g.horseVisible()&&!g.horseObstacle()&&g.saddleWeight()==1);
    const float priorYaw=g.yaw;
    float peak=0;
    bool gallop=false,parked=false;
    for(int i=0;i<hz*27;++i){
        const V last=g.parked;
        g.tick(dt,i%2?Ride:0);
        assert(g.a.hp==100&&g.mount.hits==3&&!g.horseUnlocked()&&!g.a.mounted);
        assert(g.parked.len()<=g.radius()+.0005f&&g.horseVisible());
        peak=fmaxf(peak,(g.parked-last).len());
        const V front=dir(g.horseYaw);
        rig.advance(g.climate,front,g.horseSpeed(),dt);
        const int action=rig.clip(g.horseMoving(),0);
        const float cycle=rig.sample(action,dt,.5f);
        assert(cycle>=0&&cycle<1);
        saddle.step(g,dt,cycle);
        assert(!saddle.drive.mounted);
        if(g.mount.escapeAge>.55f)assert(g.horseObstacle());
        if(action==3)gallop=true;
        if(g.parkedHorse){
            assert(action==4&&g.horseSpeed()==0&&g.saddleWeight()==0);
            parked=true;
            break;
        }
    }
    assert(parked&&gallop&&g.yaw==priorYaw);
    assert(peak*hz<12.2f&&g.parked.len()>g.radius()-6);
    g.series=Series::Story;g.level=8;g.round();
    assert(!g.a.mounted&&!g.horseVisible()&&!g.horseUnlocked()&&!g.mount.fled);
}
int main(){
    for(int hz:{30,60,120}){
        exitTrial(hz,4,Series::Classic,0,0);
        exitTrial(hz,7,Series::Story,115.5f,0);
        exitTrial(hz,15,Series::Infinite,-115.5f,Tau*.5f);
        std::printf("Stable %d Hz, recoil, seat separation, rim escape, gallop and bridge reset passed\n",hz);
    }
}
