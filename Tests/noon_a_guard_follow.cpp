#include "../Source/BBAEBIUS/DirectionLive.h"
#include "../Source/BBAEBIUS/CameraTuning.h"
#define BBAEBIUS_FRACTURE_SCENARIO_ONLY
#include "../Source/BBAEBIUS/FractureCheck.inl"
#include <cassert>
#include <cstdio>
using namespace Sand;
int main(){
    for(bool eyes:{false,true}){
        Game g; FFractureScenario s;
        s.Begin(g,false,6,eyes);
        // Feed only the local scenario clock. The gameplay ledger is
        // intentionally intact, so it must never pass a fracture.
        s.breakAt=80;s.age=80;
        DirectionLive motion;CameraTuning tune;
        const V rival=g.b.p;
        int tries=0;
        while(!s.Complete()){
            const auto old=g.a.p;
            const auto target=s.Range();
            int keys=s.Keys(g);
            assert((g.a.p-old).len()==0&&g.b.p.x==rival.x);
            if(s.followTries>tries){
                assert((keys&Light)&&fabsf(g.distance()-target)<.024f);
                const BladeLine routes[]={BladeLine::High,BladeLine::FromLeft,BladeLine::LowRight};
                assert(tries<3&&s.line==routes[tries]);
                ++tries;
            }
            const auto delta=tune.look(s.mouse.x*34,s.mouse.y*34,(keys&Focus)!=0);
            motion.input(g,keys,1.f/60,delta.yaw,-delta.pitch,true);
            g.tick(1.f/60,keys);
        }
        assert(tries>=2&&!s.Passed()&&!s.followAt&&!g.b.touchSerial);
        std::printf("view %d: %d distinct approaches, no synthetic contact\n",int(eyes),tries);
    }
}
