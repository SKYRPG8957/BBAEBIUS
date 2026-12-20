// Player input regression with no rendering or engine dependencies.
#include "../Source/BBAEBIUS/Duel.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>
using namespace Sand;

static Game enter(){
    Game g;
    g.field=g.playerView=true;
    g.climate.forced=Climate::Clear;
    g.round();
    return g;
}

int main(){
    for(int hz:{30,60,90,120,144}){
        const float dt=1.f/hz;
        {
            Game g=enter();
            g.rotateView(.9f,-.35f);
            g.tick(dt,Guard);
            assert(g.a.block&&g.a.parry>0&&g.a.guardZone==Head);
            for(int i=0;i<hz/3;++i)g.tick(dt,Guard);
            assert(g.a.block&&g.a.parry==0&&!g.focused);
            g.rotateView(0,1.f);
            g.tick(dt,Guard);
            assert(g.a.guardZone==Leg);
            g.tick(dt,0);
            assert(!g.a.block);
            g.a.severed=true;
            g.tick(dt,Guard);
            assert(!g.a.block&&!g.a.parry);
        }
        {
            Game g=enter();
            g.tick(dt,Focus);
            assert(!g.focused);
            g.rotateView(1.2f,.73f);
            g.firstView=true;
            V start=g.a.p;
            for(int i=0;i<hz/3;i++)g.tick(dt,Right);
            assert(std::abs(g.yaw-1.2f)<.001f&&std::abs(g.elevation-.73f)<.001f);
            assert(dot(g.a.face,g.forward())>.99f);
            assert(dot((g.a.p-start).unit(),g.forward().right())>.99f);
            g.rotateView(-1.2f,8.f);
            assert(g.elevation>1.3f&&g.elevation<1.5f);
            g.rotateView(0,-8.f);
            assert(g.elevation<-1.2f&&g.elevation>-1.5f);
        }
        {
            Game g=enter();
            g.freeLook=true;
            g.rotateView(1.38f,.4f);
            V start=g.a.p;
            for(int i=0;i<hz/2;i++)g.tick(dt,Forward);
            assert((g.a.p-start).x>1&&std::abs((g.a.p-start).y)<.02f);
            g.freeLook=false;
            g.rotateView(-1.38f,0.f);
            for(int i=0;i<hz/3;i++)g.tick(dt,0);
            g.tick(dt,Light);
            g.tick(dt,Back);
            start=g.a.p;
            for(int i=0;i<hz/4;i++)g.tick(dt,Back);
            assert(g.a.swing>0&&g.a.p.x>=start.x-.001f);
            assert(dot(g.a.face,g.forward())>.98f);
            for(int i=0;i<hz;++i)g.tick(dt,Back);
            assert(!g.a.swing&&g.a.p.x<start.x-.50f&&dot(g.a.face,g.forward())>.99f);
        }
        for(int lateral:{0,int(Left),int(Right)}){
            auto g=enter();
            g.scriptedOpponent=true;
            g.rotateView(.91f,0);
            const V front=g.forward(),start=g.a.p;
            const V path=(front*(-1)+front.right()*float((lateral==Right)-(lateral==Left))).unit();
            for(int k=0;k<hz;++k)g.tick(dt,Back|lateral);
            assert(dot(g.a.face,front)>.999f&&dot(g.a.stride,path)>.999f);
            assert(dot(g.a.p-start,path)>3.f&&g.a.speed>5.f);
            g.freeLook=true;
            for(int k=0;k<hz/2;++k){g.rotateView(.95f*dt,0);g.tick(dt,Back|lateral);}
            assert(dot(g.a.face,front)>.999f&&dot(g.a.stride,path)>.999f);
            g.freeLook=false;
            for(int k=0;k<hz/2;++k){
                g.tick(dt,Back|Creep);
                assert(!g.a.sliding());
            }
            assert(dot(g.a.face,g.forward())>.999f&&dot(g.a.stride,g.forward())<-.99f&&g.a.speed<1.3f);
        }
        std::printf("player controls at %d Hz passed\n",hz);
    }
}
