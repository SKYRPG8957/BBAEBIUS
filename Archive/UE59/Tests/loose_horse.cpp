#include "../Source/BBAEBIUS/Duel.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

using namespace Sand;
static Game field(float x=0){
    Game g;
    g.field=true;g.level=4;g.climate.forced=Climate::Clear;g.round();
    g.a.p={x,0};g.b.p={0,62};g.a.face=g.a.stride={1,0};
    g.horseYaw=g.yaw=0;g.think=90;g.b.root=90;
    return g;
}
int main(){
    for(int hz:{30,60,120}){
        float dt=1.f/hz;
        for(int side:{-1,1}){
            auto g=field();
            g.a.speed=Game::Gallop;
            g.a.push={.18f,float(side)};
            g.a.finish(Condition::Incapacitated);
            g.tick(dt,0);
            assert(!g.a.mounted&&g.parkedHorse&&g.loose.unseated&&g.phase==Defeat);
            assert((g.a.p-g.parked).len()<.56f);
            for(int i=0;i<hz*4;++i){
                V last=g.parked;
                g.tick(dt,0);
                assert((g.parked-last).len()<dt*16.3f);
                assert(g.loose.speed>=0&&g.loose.speed<=Game::Gallop);
                assert(g.parked.len()<=g.radius()+.01f);
            }
            assert(g.loose.speed==0&&g.parked.x>8.f&&g.parked.y*side<-2);
            if(side==1)std::printf("Runout %d Hz x %.2f y %.2f m\n",hz,g.parked.x,g.parked.y);
            g.tick(dt,Restart);
            assert(!g.parkedHorse&&!g.loose.called&&!g.loose.unseated);
        }
        auto g=field();
        g.tick(dt,Ride);
        assert(!g.a.mounted&&g.parkedHorse);
        for(int i=0;i<hz;++i)g.tick(dt,0);
        g.a.p={-28,4};
        V initial=g.parked;
        g.tick(dt,Ride);
        assert(!g.a.mounted&&g.loose.called);
        assert((initial-g.parked).len()<.02f);
        for(int i=0;i<hz*9&&g.loose.called;++i){
            V start=g.parked;g.tick(dt,0);
            assert((g.parked-start).len()<=13.7f*dt);
        }
        assert(!g.loose.called&&g.loose.speed==0&&!g.a.mounted);
        assert((g.parked-g.a.p).len()<1.7f);
        g.tick(dt,Ride);
        assert(g.a.mounted&&!g.parkedHorse);
        auto edge=field(119.96f);
        edge.a.speed=15;edge.a.push={0,1};
        edge.a.finish(Condition::Immediate);
        for(int i=0;i<hz;++i)edge.tick(dt,0);
        assert(edge.parked.len()<=120.001f&&edge.loose.speed==0);
    }
}
