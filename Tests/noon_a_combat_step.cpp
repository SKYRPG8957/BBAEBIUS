#include "../Source/BBAEBIUS/CombatStep.h"
#include <cassert>
#include <initializer_list>
#include <cstdio>
using namespace Sand;
using Step=CombatStep;
using A=ActionTravel;
int main(){
    Step::Sweep rail{{0,1.7f,0},{0,2.7f,0}};
    rail.wall({0,-1,0},2);
    assert(std::fabs(rail.hit.fraction-.3f)<.0001f&&rail.hit.normal.y==-1);
    Step::Sweep wall{{1,0,0},{5,0,0}};
    wall.circle({},3,true);
    assert(wall.hit.fraction==.5f&&wall.hit.normal.x==-1);
    Step::Sweep foe{{1,2,0},{9,2,0}};
    foe.circle({4,2,0},1);
    assert(foe.hit.fraction==.25f&&foe.hit.normal.x==-1);
    Step::Sweep free{{1,0,0},{2,0,0}};
    free.circle({},1.1f);
    assert(free.hit.fraction==1);
    for(int hz:{30,60,120}){
        float distance[2]{};
        const float dt=1.f/hz;
        auto plane=[](auto,auto){return A::Contact{};};
        for(int wet=0;wet<2;++wet){
            Step a;
            A::Input in;in.grounded=true;in.velocity.x=6;in.wish.x=1;in.rightLead=true;
            in.wetness=wet*.9f;in.control=true;
            float drop=0;int starts=0;
            for(int n=0;n<hz*2;++n){
                auto v=a.advance(in,dt,0,false,plane);
                starts+=v.started;
                in.position=v.position;
                drop=std::fmax(drop,a.pose.drop());
                assert(a.pose.drop()<=53.01f&&a.pose.reach(1)>=a.pose.reach(0));
            }
            assert(starts==1&&drop>52.99f&&a.abrasions==1-wet&&!a.busy());
            distance[wet]=in.position.x;
        }
        assert(distance[1]>distance[0]*1.75f);
        Step a;
        A::Input in;in.grounded=true;
        for(int n=0;n<hz/3;++n)a.advance(in,dt,0,true,plane);
        assert(a.low()&&!a.busy()&&a.pose.drop()==32);
        in.jump=true;
        float apex=0;int lands=0;
        for(int n=0;n<hz*2;++n){
            auto v=a.advance(in,dt,0,false,plane);
            apex=std::fmax(apex,a.height);lands+=v.landed;
            assert(a.pose.drop()<=32.01f);
        }
        assert(lands==1&&apex>.68f&&apex<.72f&&!a.busy()&&!a.low());
        std::printf("%d Hz, dry %.3f m wet %.3f m, apex %.3f m, release and rearm OK\n",hz,distance[0],distance[1],apex);
    }
}
