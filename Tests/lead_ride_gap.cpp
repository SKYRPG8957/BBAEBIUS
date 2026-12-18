#include "../Source/BBAEBIUS/MountedContact.h"
#include <cassert>
#include <cstdio>
#include <cmath>
using namespace Sand;

static Game field(){
    Game g;
    g.mountedContact=&resolveMounted;
    g.field=g.playerView=true;
    g.series=Series::Classic;g.level=4;g.climate.forced=Climate::Clear;
    g.round();g.yaw=g.horseYaw=0;
    g.a.face={1,0};g.a.p={};g.b.face={-1,0};g.b.p={1.94f,0};
    g.think=g.b.root=95;
    return g;
}
static float brace(int hz){
    Game g=field();
    const float dt=1.f/hz;
    g.tick(dt,0);
    assert(g.distance()>=2.049f&&g.distance()<2.06f);
    g.b.start(Thrust,.48f,true);
    float smallest=10;
    for(int k=0;k<hz;++k){
        g.tick(dt,0);
        if(g.b.swing>=.265f&&g.b.swing<.48f)smallest=fminf(smallest,g.distance());
        assert(g.a.p.len()<.001f&&g.a.hp==g.a.maxHp);
    }
    assert(g.mount.hits==1&&smallest>2.27f&&smallest<2.31f);
    return smallest;
}
static float follow(int hz){
    Game g=field();
    g.b.p={13,0};
    const float dt=1.f/hz;
    float since=0,contact=0;
    for(int k=0;k<3*hz;++k){
        g.tick(dt,contact?0:Forward);
        if(!contact&&g.hurtRival){contact=g.a.p.x;continue;}
        if(!contact)continue;
        since+=dt;
        if(since<.25f)assert(g.a.speed>1.f);
        if(g.a.speed<.01f)break;
    }
    const float runout=g.a.p.x-contact;
    assert(g.hurtRival==1&&g.b.trauma.sequence==1&&g.a.hp==g.a.maxHp);
    assert(since>.31f&&since<.45f&&runout>1.30f&&runout<1.9f);
    return since;
}
int main(){
    for(const int hz:{30,60,120})
        std::printf("ride clearance hz=%d shield_m=%.3f runout_s=%.3f\n",hz,brace(hz),follow(hz));
    Game g=field();
    g.a.start(Slash,.34f,false);
    g.a.swing=.39f;
    const float hp=g.b.hp;
    g.b.p={2.78f,0};
    g.strike(g.a,g.b,.02f);
    assert(g.b.hp==hp&&g.hits==0);
    g.a.start(Slash,.34f,false);
    g.a.swing=.39f;g.b.p={2.08f,.3f};
    g.strike(g.a,g.b,.02f);
    assert(g.b.hp<hp&&g.a.saddleAim.lateral==.3f&&!g.a.saddleAim.high);
    g.b.p.y=-.27f;
    g.strike(g.a,g.b,.02f);
    assert(g.a.saddleAim.lateral==.3f);
    g.b.mounted=true;g.b.p={2.75f,0};
    g.a.start(Thrust,.44f,false);g.a.swing=.39f;
    std::printf("mounted pair reach %.8f vs %.8f\n",g.a.strikeReach(g.b),g.a.reach());
    std::fflush(stdout);
    assert(fabsf(g.a.strikeReach(g.b)-g.a.reach())<.00001f);
    g.strike(g.a,g.b,.02f);
    assert(g.a.saddleAim.high&&g.hits==2);
    g=field();
    assert(g.saddleGap(g.b,{-1,0})==0&&g.saddleGap(g.b,{.1f,1.1f})==0);
    g.b.severed=true;g.b.start(Thrust,.6f,true);g.b.swing=.38f;
    assert(g.saddleGap(g.b,{1.8f,0})<1.91f);
    g.b.severed=false;g.b.school=School::Thraex;
    assert(g.saddleGap(g.b,{1.8f,0})<=g.b.reach());
    g.a.mounted=false;
    assert(g.saddleGap(g.b,{1.8f,0})==0&&fabsf(g.a.reach()-g.a.strikeReach(g.b))<.00001f);
}
