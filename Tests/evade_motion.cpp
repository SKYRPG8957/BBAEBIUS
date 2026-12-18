#include "../Source/BBAEBIUS/Duel.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

using namespace Sand;
namespace {
Game arena(){
    Game g;
    g.field=g.playerView=true;
    g.climate.forced=Climate::Clear;
    g.round();
    return g;
}
void clip(int hz,int key){
    Game g=arena();
    const V origin=g.a.p;
    const bool roll=key==Forward;
    const V axis=roll?V{1,0}:key==Right?V{0,1}:V{-1,0};
    const float span=roll?.66f:.52f,dt=1.f/hz;
    float peak=0,last=0,phase=0;
    for(int i=0;i<hz;i++){
        // Keep Dodge down. A second action must require a fresh press.
        g.tick(dt,Dodge|(i?0:key));
        const float t=(i+1)*dt;
        const V path=g.a.p-origin;
        const float along=dot(axis,path);
        assert(along>=last-.0001f&&fabsf(dot(path,axis.right()))<.0001f);
        last=along;
        if(!i)assert(g.a.speed<1.9f);
        if(t<span-.0001f){
            assert(g.a.evading()&&!g.a.freeToAct()&&g.a.evade.roll==roll);
            assert(fabsf(g.a.evadePhase()-t/span)<.0001f&&g.a.evadePhase()>phase);
            assert(g.a.breath==86);
            phase=g.a.evadePhase();
            peak=fmaxf(peak,g.a.speed);
            Fighter victim=g.a;
            const float d=victim.receive(Thrust,Chest,.22f,.1f);
            if(t<.23999f)assert(d<0&&victim.hp==100&&victim.evading());
            if(t>.24001f)assert(d>0&&victim.hp<100&&!victim.evading());
            if(t>span-.05f)assert(g.a.speed<1.6f);
        }else if(t>span+.0001f)assert(!g.a.evading()&&g.a.freeToAct());
    }
    assert(fabsf(last-1.696f)<.0005f);
    assert(peak>3.85f&&peak<5.31f);
    std::printf("%d Hz %s duration %.2f, range %.4f, peak %.3f\n",
        hz,roll?"roll":key?"side":"back",span,last,peak);
}
void interruption(){
    for(int mode=0;mode<5;mode++){
        Game g=arena();
        g.tick(.1f,Dodge|Forward);
        g.tick(.1f,0);
        g.tick(.07f,0);
        assert(g.a.evading()&&!g.a.freeToAct()&&g.a.dodge<=.08f);
        if(!mode)g.a.receive(Net,Chest,1,0);
        if(mode==1)g.a.receive(Swing,Chest,.4f,0);
        if(mode==2)g.a.loseFoot(false);
        if(mode==3)g.a.topple(.82f);
        if(mode==4)g.a.finish(Condition::Immediate);
        assert(!g.a.evading()&&g.a.evade.duration==0);
        g.tick(.04f,Dodge|Forward);
        assert(!g.a.evading());
    }
    auto g=arena();
    for(int i=0;i<100;++i)g.tick(.01f,Forward);
    const auto arrival=g.a.speed;
    assert(arrival>6.2f);
    g.tick(.01f,Forward|Dodge);
    assert(fabsf(g.a.speed-arrival)<.3f);
    auto side=arena();
    for(int i=0;i<100;++i)side.tick(.01f,Forward);
    const V start=side.a.p;
    side.tick(.01f,Right|Dodge);
    assert(side.a.speed>5.f);
    for(int i=0;i<10;++i)side.tick(i%2?.079f:.046f,0);
    const V path=side.a.p-start;
    assert(path.x>.2f&&path.x<.32f&&fabsf(path.y-1.696f)<.0005f);
    assert(!side.a.evading());
}
void npc(){
    Game g;
    Fighter& f=g.b;
    f.dodge=.29f;f.dashDir=f.face.right();
    const V start=f.p;
    for(int i=0;i<58;++i){
        if(i)f.decay(.01f);
        g.walk(f,{},.01f);
        if(i==18)assert(f.dodge>.08f);
        if(i==23)assert(f.evading()&&f.dodge<=.08f&&!f.freeToAct());
    }
    assert(f.freeToAct()&&fabsf((f.p-start).len()-1.537f)<.0001f);
}
}
int main(){
    for(int hz:{30,60,90,120,144}){
        clip(hz,Forward);clip(hz,Right);clip(hz,0);
    }
    interruption();npc();
}
