#include "../Source/BBAEBIUS/Duel.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
using namespace Sand;
static float turn(V a,V b){return atan2f(dot(a.right(),b),dot(a,b));}
static Game match(bool first){
    Game g;
    g.field=g.playerView=true;
    g.round();
    g.firstView=first;
    g.b.stun=5;g.b.bareHead=true;
    g.a.p={0,0,0};g.b.p=dir(1.48f)*1.27f;g.b.face=dir(1.48f)*-1.f;
    g.tick(1.f/120,0);
    g.a.start(Slash,1,false,BladeLine::FromRight);
    return g;
}
int main(){
    for(int hz:{30,60,120,144})for(bool first:{false,true}){
        auto g=match(first);
        const float dt=1.f/hz;
        auto still=g;
        float total=0;
        for(int i=0;i<hz*.5f;++i){
            const V old=g.a.face;
            g.rotateView(4.0f*dt,0);g.tick(dt,0);still.tick(dt,0);
            const float angle=turn(old,g.a.face);
            assert(angle>=-.0001f&&angle<=5.56f*dt);
            total+=fabsf(angle);
            assert(total<=1.241f&&g.a.swingSerial==1);
        }
        assert(total>1.2f&&still.a.face.x>.999f);
        assert(g.b.hp<still.b.hp&&still.b.touchSerial==0&&g.b.touchSerial==1);
        std::printf("steer %d Hz view %d swept %.2f, redirected hits %u / fixed %u\n",hz,first,total,g.b.touchSerial,still.b.touchSerial);
    }
    auto g=match(false);
    const V forward=g.a.face;
    g.freeLook=true;
    for(int i=0;i<9;++i){g.rotateView(.25f,0);g.tick(1.f/90,0);}
    g.freeLook=false;g.tick(1.f/90,0);
    assert(dot(g.a.face,forward)>.9999f);
    g.rotateView(-.1f,0);g.tick(1.f/90,0);
    assert(turn(forward,g.a.face)<-.04f);
    const auto before=g.a.face;
    g.a.stun=.1f;g.rotateView(.2f,0);g.tick(1.f/90,0);
    assert(dot(before,g.a.face)>.9999f);
    g.round();
    assert(!g.footTurn.sight.len()&&!g.footTurn.arc);
    Game::FootTurn t;
    t.guide(g.a,dir(3.12f),.01f,false);
    g.a.start(Thrust,.8f,false,BladeLine::Point);
    t.guide(g.a,dir(3.16f),.01f,false);
    assert(fabsf(turn(forward,g.a.face)-.04f)<.001f);
    t.guide(g.a,dir(1.2f),.01f,true);
    t.guide(g.a,dir(-1.2f),.01f,false);
    assert(fabsf(t.arc-.04f)<.001f);
}
