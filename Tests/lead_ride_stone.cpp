#include "../Source/BBAEBIUS/Fieldstone.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

using namespace Sand;

int main(){
    for(int hz:{30,60,120}){
        const float dt=1.f/hz;
        Game g;
        g.level=4;g.field=true;g.round();
        g.a.p={};g.a.face={1,0};g.horseYaw=0;
        g.b.p={-4,0};
        for(int i=0;i<3;++i)g.mountHit(g.a,{0,1},false,Slash);
        for(int i=0;i<hz;++i)g.advanceHorse(dt);
        assert(g.horseMoving()&&!g.a.mounted&&g.horseVisible());
        const V previous=g.parked+Up*.06f;
        g.advanceHorse(dt);
        const V current=g.parked+Up*.06f;
        Gravel::Field field;
        const V site=previous+(current-previous).unit()*.14f-Up*.008f;
        field.add(site,.052f);
        auto& rock=field.stones.front();
        assert(rock.strike(previous,current,dt,20,true));
        assert(!rock.strike(previous,current,dt,20,true)&&rock.kicks==1);
        assert(dot(rock.v,current-previous)>0&&rock.spin.len()>0);
        for(int i=0;i<18*hz;++i){
            field.advance(dt,{});
            g.advanceHorse(dt);
        }
        assert(!g.horseMoving()&&g.parkedHorse&&g.horseVisible());
        assert(!rock.awake&&(rock.p-site).len()>.15f&&rock.kicks==1);
        std::printf("Fleeing hoof %d Hz, one kick, travel %.2f m\n",hz,(rock.p-site).len());
    }
}
