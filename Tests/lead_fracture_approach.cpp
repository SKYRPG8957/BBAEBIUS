// Exercise actual controls only. No injected geometry, defense result or damage.
#include "../Source/BBAEBIUS/DirectionLive.h"
#include "../Source/BBAEBIUS/CameraTuning.h"
#define BBAEBIUS_FRACTURE_SCENARIO_ONLY
#include "../Source/BBAEBIUS/FractureCheck.inl"
#undef BBAEBIUS_FRACTURE_SCENARIO_ONLY
#include <cassert>
#include <cstdio>
using namespace Sand;

int main(){
    int attacks=0,conditions=0;
    constexpr float dt=1.f/60;
    for(int plan=6;plan<12;++plan)for(bool sword:{false,true})for(bool first:{false,true}){
        FFractureScenario s;
        Game game;s.Begin(game,sword,plan,first);
        DirectionLive input;CameraTuning tune;
        const auto rival=game.b.p;
        unsigned serial=0,visited=0;
        while(!s.Complete()&&s.age<s.MaxTicks){
            const auto player=game.a.p;
            int keys=s.Keys(game);
            assert((player-game.a.p).len()==0&&(rival-game.b.p).len()<.0001f);
            const auto mouse=tune.look(s.mouse.x*34,s.mouse.y*34,(keys&Focus)!=0);
            input.input(game,keys,dt,mouse.yaw,-mouse.pitch,true);
            game.tick(dt,keys);
            if(serial!=game.a.swingSerial){
                ++attacks;serial=game.a.swingSerial;
                assert(s.plan>=6&&s.plan<12);
                assert(game.a.cut==s.line&&game.traceMelee&&game.a.edgeDriven&&game.b.block);
                assert(game.a.move==(sword?Slash:Swing));
                assert(std::abs(game.distance()-s.Range())<.032f);
                visited|=1u<<(s.plan-6);
            }
            s.Read(game,game.a.gear,game.b.gear,{});
        }
        assert(visited==63&&serial>=6&&s.Complete()&&!s.Passed()&&!s.breakAt&&!s.errors);
        assert(game.b.hp==game.b.maxHp&&!game.b.touchSerial&&!game.a.gear.weaponWear&&!game.b.gear.shieldWear);
        ++conditions;
    }
    std::printf("Measured approach controls %d configurations %d swings, no false verdicts\n",
        conditions,attacks);
}
