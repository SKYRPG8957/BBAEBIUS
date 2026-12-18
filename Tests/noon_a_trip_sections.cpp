#include "../Source/BBAEBIUS/FootTrip.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
#include <limits>

using namespace Sand;
namespace {
using T=FootTrip;
T::Piece bent(float floor=0){
    T::Piece p{52,{{-.46f,.28f,.08f},{0,.28f,.08f},.08f},floor,3.8f};
    p.extra[0]={{0,.28f,.078f},{0,-.19f,.078f},.078f};
    p.extra[1]={{.008f,-.20f,.04f},{.05f,-.20f,.04f},.038f};
    p.extra[2]={{-.005f,-.27f,.035f},{.04f,-.27f,.035f},.034f};
    p.extra[3]={{.035f,-.19f,.03f},{.075f,-.20f,.03f},.021f};
    p.count=4;
    p.axis.a.z+=floor;p.axis.b.z+=floor;
    for(auto& a:p.extra){a.a.z+=floor;a.b.z+=floor;}
    return p;
}
struct Run {
    T solver;
    T::Frame scene;
    Game g;
    int n=0;
    T::Event hit;
    T::Piece& item(){return scene.pieces[T::Parts];}
    void frame(float x,float y,float dt){
        auto& p=scene.poses[0];
        const float floor=g.card.bridge()?DeckZ:0;
        p.root={x,y,floor};p.id=2;p.balance=p.root+V{.09f,0,.95f};
        for(int i=0;i<2;++i){
            const V base=p.root+V{i?-.19f:.1f,i?.117f:-.117f,.044f};
            p.sole[i]={base,base+V{.15f,0,0},.045f};
            p.load[i]=i?.44f:.18f;
        }
        g.roundTime+=dt;
        solver.step(g,scene,dt,[&](const T::Event& e){++n;hit=e;});
    }
    void sweep(float end,int hz,float y=0){
        g.b.severed=true;
        for(int nstep=0;nstep<2*hz;++nstep){
            float x=fminf(end,-1.3f+4.9f*nstep/hz);
            frame(x,y,1.f/hz);
            if(x==end)break;
        }
    }
};
void route(int hz,bool bridge){
    const float z=bridge?DeckZ:0;
    Run w;
    if(bridge)w.g.card.venue=Venue::Bridge;
    w.item()=bent(z);
    w.sweep(.55f,hz);
    assert(w.n==1&&w.hit.part==T::Parts&&w.hit.foot==0&&w.hit.walker==0);
    assert(w.hit.point.y<0&&w.hit.reaction==T::Reaction::Fall);
    assert(w.hit.momentum.len()<=3.8f*2.65f+.001f&&w.g.a.trauma.falling());
    Run empty;
    empty.item()=bent();empty.sweep(-.39f,hz);
    assert(!empty.n);
    Run chord;
    chord.item()=bent();chord.item().count=0;
    chord.item().axis.b=chord.item().extra[0].b;
    chord.sweep(-.39f,hz);
    assert(chord.n==1); // deliberately wrong collider across the void
    Run high;
    high.item()=bent();high.item().axis.a.z=high.item().axis.b.z=.45f;
    high.sweep(.6f,hz);
    assert(high.n==1);
    Run stacked;
    stacked.item()=bent();
    for(auto& a:stacked.item().extra)a=stacked.item().extra[0];
    stacked.sweep(.6f,hz);
    assert(stacked.n==1&&fabsf(stacked.hit.loss-w.hit.loss)<.001f);
}
void continuity(){
    Run w;w.item()=bent();w.g.b.severed=true;
    const auto& r=w.solver.objects[T::Parts];
    for(int i=0;i<8;++i)w.frame(-1,0,1.f/60);
    assert(r.age>.064f);
    w.item().extra[3].b.x+=.4f;w.frame(-1,0,1.f/60);
    assert(!r.age);
    w.frame(-1,0,1.f/60);assert(r.age>0);
    w.item().count=3;w.frame(-1,0,1.f/60);assert(!r.age);
    w.item().count=5;w.frame(-1,0,1.f/60);assert(!r.before.id);
    w.item()=bent();w.item().extra[1].a.x=std::numeric_limits<float>::quiet_NaN();
    assert(!T::onFloor(w.item(),0));
    w.item()=bent();w.item().extra[3].radius=0;
    assert(!T::onFloor(w.item(),0));
    w.item()=bent();w.item().bottom=.034f;
    assert(!T::onFloor(w.item(),0));
}
}
int main(){
    for(int hz:{30,60,90,120,144}){
        route(hz,false);route(hz,true);
    }
    continuity();
    std::puts("compound foot trip, empty bend, one response per body and invalidation passed");
}
