#include "../Source/BBAEBIUS/ImpactFlow.h"
#include "../Source/BBAEBIUS/ContactDrops.h"
#include <cassert>
#include <cstdio>

using namespace Sand;
int main(){
    for(float ground:{0.f,DeckZ}){
        Game g;
        g.a.p=g.b.p={0,0,ground};
        g.a.hp=g.a.maxHp=300;
        g.a.receive(Slash,Arm,1.f,1.f,false,0);
        g.dripFrom(g.a,.02f);
        ContactDrops legacy;
        ImpactFlow flow;
        auto socket=[&](const Fighter& f,int z,bool r){
            assert(&f==&g.a&&z==Arm&&!r);
            return f.p+V{0,-.30f,1.3f};
        };
        Mesh merged;
        const int count=g.count;
        const auto damage=g.a.hp;
        bool extended=false;
        for(int i=0;i<90;++i){
            const float dt=1.f/60;
            legacy.align(g,dt,ground,socket);
            flow.step(g,dt,ground,socket);
            legacy.draw(merged,g);
            const int prefix=merged.size;
            const auto first=merged.data[0];
            flow.draw(merged);
            assert(merged.size>=prefix&&merged.size%3==0);
            assert(merged.data[0].color==first.color&&(merged.data[0].p-first.p).len()==0);
            extended|=merged.size>prefix+180;
            for(const auto& m:flow.marks)if(m.width>0)
                assert(m.point.z>ground&&m.point.z-ground<.007f);
        }
        assert(extended&&flow.events==1&&flow.landed>0);
        assert(damage==g.a.hp&&g.count==count&&g.a.touchSerial==1);
        g.round();
        auto ignore=[](const Fighter&,int,bool)->V{assert(false);return {};};
        flow.step(g,.01f,ground,ignore);
        legacy.align(g,.01f,ground,ignore);
        legacy.draw(merged,g);flow.draw(merged);
        assert(merged.size==3&&flow.events==0&&!flow.landed);
    }
    puts("merged impact geometry PASS: field/bridge, one touch, retained drips, new bout");
}
