#include "../Source/BBAEBIUS/Duel.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

using namespace Sand;
namespace {
Game field(){
    Game g;
    g.playerView=g.field=true;
    g.climate.forced=Climate::Clear;
    g.round();
    return g;
}
float angle(V old,V now){return atan2f(dot(old.right(),now),dot(old,now));}
void turn(int hz){
    const float dt=1.f/hz;
    auto g=field();
    auto run=[&](int frames,int keys){
        for(int i=0;i<frames;++i){
            const V old=g.a.face;
            g.tick(dt,keys);
            assert(fabsf(g.a.face.len()-1)<.0001f);
            assert(fabsf(angle(old,g.a.face))<=10.61f*dt);
        }
    };
    g.freeLook=true;
    g.rotateView(1.2f,.24f);
    const V start=g.a.p;
    run(1,Right);
    assert(g.a.face.x>.99f&&g.a.face.y>0);
    for(int i=1;i<hz;++i){g.rotateView(.042f,0);run(1,Right);}
    assert(g.a.face.y>.9999f&&fabsf(g.a.p.x-start.x)<.001f&&g.a.p.y>3);
    const V sprint=g.a.p;
    run(1,Left);
    assert(g.a.face.y>.99f&&g.a.p.y>sprint.y);
    float peak=g.a.p.y,when=0;
    for(int i=1;i<hz;++i){
        run(1,Left);
        peak=fmaxf(peak,g.a.p.y);
        if(!when&&g.a.face.y<-.995f)when=(i+1)*dt;
    }
    assert(when>.28f&&when<.62f&&peak-sprint.y<.82f);
    assert(g.a.face.y<-.9999f&&g.a.p.y<sprint.y-1.f);
    run(hz/10,Forward);
    const float old=g.footTurn.rate;
    const V released=g.a.face;
    run(hz/3,0);
    assert(fabsf(old)>2&&g.footTurn.rate==0&&g.a.speed<.001f);
    assert(fabsf(angle(released,g.a.face))<.42f);
    g.freeLook=false;
    g.rotateView(-g.yaw,0);
    run(hz,Forward);
    assert(g.a.face.x>.999f);
    run(hz,Right);
    g.freeLook=true;
    g.rotateView(.96f,0);
    run(hz,Right);
    assert(g.a.face.y>.999f); // Alt entered mid-strafe
    g.freeLook=false;
    run(hz,Forward);
    assert(dot(g.a.face,g.forward())>.999f);
    std::printf("turn %d Hz, 180 deg in %.3f s, brake %.3f m\n",hz,when,peak-sprint.y);
}
void disturb(int hz){
    auto g=field();
    const float dt=1.f/hz;
    for(int i=0;i<hz*2;i++){
        const V old=g.a.face;
        g.tick(dt,(i&1)?Left:Right);
        assert(fabsf(angle(old,g.a.face))<10.61f*dt);
        assert(g.a.face.x>.80f);
    }
    g.round();
    g.yaw=-Tau*.5f+.02f;
    g.a.face=dir(Tau*.5f-.02f);
    for(int i=0;i<hz/6;++i)g.tick(dt,Forward);
    assert(dot(g.forward(),g.a.face)>.9999f);
    for(int i=0;i<hz/10;++i)g.tick(dt,Right);
    assert(g.footTurn.rate>0);
    g.a.receive(Swing,Chest,.2f,.1f);
    const V hit=g.a.face;
    g.tick(dt,Left);
    assert(g.a.stun&&g.footTurn.rate==0&&dot(hit,g.a.face)>.9999f);
    g.round();
    assert(!g.footTurn.rate&&!g.footTurn.basis.len());
    g.firstView=true;
    g.rotateView(1.4f,0);
    g.tick(dt,Right);
    assert(dot(g.forward(),g.a.face)>.9999f&&!g.footTurn.rate);
    g.firstView=false;
    g.tick(dt,Left|Dodge);
    assert(g.a.dodge&&!g.footTurn.rate&&dot(g.a.face,g.a.dashDir)<.01f);
}
}
int main(){
    for(int hz:{30,60,90,120,144}){turn(hz);disturb(hz);}
}
