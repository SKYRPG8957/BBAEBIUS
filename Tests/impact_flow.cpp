#include "../Source/BBAEBIUS/ImpactFlow.h"
#include <cassert>
#include <cstdio>
#include <algorithm>
#include <limits>

using namespace Sand;
static V locate(const Fighter& f,int zone,bool right){
    return f.p+Up*(zone==Head?1.71f:zone==Leg?.59f:1.24f)+
           f.face.right()*((right?1:-1)*(zone==Chest?.02f:.29f));
}
static unsigned sequence(int hz,bool player){
    Game g;
    auto& f=player?g.a:g.b;
    f.maxHp=f.hp=600;
    f.face={1,0,0};
    f.push={-1,0,0};
    const auto rng=g.rng.seed,fx=g.effects.seed;
    ImpactFlow flow;
    Mesh mesh;
    const float dt=1.f/hz;
    f.receive(Slash,Arm,1,1,false,0);
    auto& edge=f.touches[1].measured;
    edge.time=.6f;edge.point=locate(f,Arm,false)+V{.02f,-.03f,0};
    edge.normal={0,-1,0};edge.relative={3,6,0};
    flow.step(g,dt,0,locate);
    assert(flow.events==1&&flow.emitted>=20);
    auto& arc=flow.arcs[0];
    assert((arc.origin-edge.point).len()<.00001f&&arc.speed.y<0);
    const V start=arc.origin;
    const unsigned first=flow.emitted;
    flow.step(g,0,0,locate);
    assert(flow.emitted==first);
    float span=0;
    for(int i=1;i<=hz;++i){
        f.p.x+=.61f*dt;
        flow.step(g,dt,0,locate);
        if(i==1)assert((arc.origin-start).len()==0);
        if(i<hz/4)for(auto& a:flow.arcs)if(a.width>0&&a.age>0)
            span=fmaxf(span,(a.point(a.age)-a.origin).len());
    }
    assert(span>.52f&&flow.landed>1);
    f.receive(Slash,Arm,1,1,false,0);
    assert(f.severed);
    flow.step(g,0,0,locate);
    const auto split=flow.emitted;
    assert(flow.events==2&&split>first+30);
    const auto hp=f.hp,bleed=f.bleed;
    int peak=0;
    bool followed=false;
    for(int i=1;i<=4*hz;++i){
        f.p.x+=.34f*dt;
        flow.step(g,dt,0,locate);
        if(i==hz){
            assert(flow.emitted>split);
            followed=(flow.arcs[(flow.emitted-1)%ImpactFlow::Capacity].origin-locate(f,Arm,false)).len()<.1f;
        }
        mesh.size=0;
        flow.draw(mesh);
        peak=std::max(peak,mesh.size);
        assert(mesh.size%3==0);
        for(int j=0;j<mesh.size;++j){
            assert(ImpactFlow::finitePoint(mesh.data[j].p));
            assert(ImpactFlow::finitePoint(mesh.data[j].n));
        }
    }
    assert(followed&&peak>1200&&peak<23500);
    for(auto& a:flow.arcs)assert(a.width==0);
    assert(rng==g.rng.seed&&fx==g.effects.seed&&f.hp==hp&&f.bleed==bleed);
    const auto total=flow.emitted;
    g.round();flow.step(g,dt,0,locate);
    assert(!flow.emitted&&!flow.events&&!flow.landed);
    std::printf("owner=%d hz=%d jets=%u peak=%d range=%.2f\n",player,hz,total,peak,span);
    return total;
}
int main(){
    const unsigned count=sequence(30,true);
    for(int hz:{30,60,120})for(bool hero:{false,true})assert(sequence(hz,hero)==count);
    Game g;
    ImpactFlow flow;
    auto& f=g.a;
    f.block=true;
    f.receive(Slash,Arm,1,1);
    f.block=false;
    f.receive(Smash,Chest,1,1);
    f.receive(Trip,Leg,1,1);
    f.receive(Net,Chest,1,1);
    flow.step(g,.01f,0,locate);
    assert(!flow.events&&!flow.emitted);
    g.round();
    for(auto& p:{&g.a,&g.b}){
        p->hp=1000;
        for(int i=0;i<7;++i)p->receive(Thrust,i%4,1,.5f,false,1);
    }
    flow.step(g,.01f,0,locate);
    assert(flow.events==8);
    flow.step(g,.01f,0,locate);
    assert(flow.events==8);
    g.series=Series::Story;g.level=7;
    for(int i=1;i<20&&!g.card.teams();++i){g.level=i;g.round();}
    assert(g.card.teams());
    auto& ally=g.lanes[3].ally;
    ally.receive(Thrust,Leg,1,1,false,1);
    flow.step(g,.01f,0,locate);
    assert(flow.events==1&&flow.arcs[0].owner==9&&flow.roster[9].seen==1);
    g.b.receive(Slash,Chest,1,1,false);
    std::swap(g.b,g.lanes[0].rival);
    flow.step(g,.01f,0,locate);
    assert(flow.events==2&&flow.roster[1].seen==1);
    std::swap(g.b,g.lanes[0].rival);
    flow.step(g,.01f,0,locate);
    assert(flow.events==2);
    g.round();g.a.receive(Slash,Chest,1,1,false);
    flow.step(g,.01f,0,[](const Fighter&,int,bool){return V{NAN,0,0};});
    assert(flow.events==0);
    g.round();
    g.a.hp=1;
    g.a.receive(Slash,Head,1,1,false);
    flow.step(g,.01f,0,locate);
    assert(g.a.hp==0&&flow.events==1);
    puts("ImpactFlow PASS");
}
