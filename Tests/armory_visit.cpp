#include "../Source/BBAEBIUS/ArmoryVisit.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>

using namespace Sand;
using Visit=Shop::Visit;
struct Client {
    Game g;
    Visit v;
    float dt;
    explicit Client(int fps):dt(1.f/fps){
        g.selectSeries(Series::Story);
        g.restart();
    }
    void win(int carry=0){
        assert(g.phase==Fight);
        g.purse.gold=carry;
        g.b.hp=0;g.tick(dt,0);
        assert(g.phase==Reward);
        for(float t=0;t<=.95f;t+=dt)g.tick(dt,0);
        v.begin(g,Light|Shove);
    }
    void step(int keys=0,float dx=0,float dy=0,int wheel=0){
        bool leave=v.advance(g,dt,keys,dx,dy,wheel);
        g.tick(dt,0);
        assert(v.position.x>=-3.92f&&v.position.x<=-1.355f);
        assert(v.position.y>=-1.52f&&v.position.y<=2.105f);
        // The tray comes forward under a high insert only during handover.
        const float ceiling=v.push>0?2.384f:1.80f;
        assert(v.eye().z>1.45f&&v.eye().z<ceiling&&fabsf(v.direction().len()-1)<.001f);
        if(v.stage==Visit::Handover&&v.push>.99f)assert(v.direction().z<-.94f);
        if(leave)assert(g.leaveArmory());
    }
    void hold(float seconds,int keys=0){
        for(int n=0;n<int(seconds/dt+.5f);++n)step(keys);
    }
    void approach(){
        hold(.28f,Light|Shove|ContinueRun|Two);
        assert(!v.seen&&v.stage==Visit::Explore);
        hold(.88f,Forward);
        assert(v.atCounter());
        hold(1.2f,Shove);
        assert(v.stage==Visit::Inspect&&!v.sold);
        step();
    }
    void leave(){
        hold(.46f,Back);
        hold(1.04f,Right);
        assert(v.atDoor());
        step(Shove);
        for(int n=0;n<100&&g.phase!=Fight;++n)step(Shove|Light);
        assert(g.phase==Fight&&!g.leaveArmory());
    }
};
int main(){
    for(int hz:{10,30,60,120}){
        Client c(hz);
        c.win();c.approach();
        auto& g=c.g;
        assert(g.purse.gold==100&&c.v.display==0);
        c.step(Right);c.hold(.79f);
        assert(c.v.stage==Visit::Inspect&&c.v.display==1);
        c.step(Shove);
        assert(c.v.denial>0&&g.purse.denied>0&&!g.purse.boughtBout&&g.purse.gold==100);
        c.step(Left);c.hold(.84f,Light);
        assert(c.v.display==0&&g.purse.gold==100);
        c.step();c.step(Light);
        assert(c.v.sold&&g.upgrades[0]==1&&g.purse.gold==15);
        c.hold(3.25f,Light|Shove|Two);
        assert(c.v.stage==Visit::Explore&&!c.v.hasProduct());
        c.step();c.step(Shove);
        assert(c.v.stage==Visit::Explore&&g.purse.gold==15);
        c.leave();
        assert(g.level==2&&g.a.power>1&&!g.a.weapon&&g.purse.gold==15);
        c.win(15);c.approach();c.step(0,0,0,-1);c.hold(.8f);
        assert(c.v.display==2);
        c.step(ContinueRun);c.hold(2.8f);
        c.leave();
        assert(g.a.armor>.09f&&g.purse.gold==48&&g.level==3);
        c.win(48);c.approach();c.step(Two);c.hold(.86f);c.step(Shove);c.hold(2.8f);
        c.leave();
        assert(g.a.weapon==1&&g.purse.gold==19&&g.level==4);
        c.win(19);c.approach();c.step(Right);c.hold(.2f);
        float at=c.v.reach;
        c.step(Heavy);assert(fabsf(c.v.reach-at)<.001f);c.hold(.86f);
        c.leave();
        assert(g.level==5&&g.purse.gold==143&&g.a.weapon==1);
        Client free(hz);
        free.win();
        free.hold(.42f,Forward);free.step(0,Tau*.25f);
        free.hold(1.5f,Forward);
        assert(free.v.atDoor());
        free.step(ContinueRun);free.hold(.5f);
        assert(free.g.phase==Fight&&free.g.level==2&&free.g.purse.gold==100&&free.g.upgrades[0]==0);
        free.g.restart();assert(free.g.purse.gold==0);
        Client hit(hz);hit.win();
        for(int i=0;i<500;++i)hit.step((i/100)%2?Forward:Right,.10f,sinf(float(i)),0);
        assert(!hit.v.seen&&hit.g.purse.gold==100);
        std::printf("%dHz approach/hold/denial/sword/armor/mace/cancel/leave/purse/reset OK\n",hz);
    }
}
