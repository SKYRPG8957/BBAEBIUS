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
    using Scenario=FFractureScenario;
    using Setup=Scenario::Setup;
    int attacks=0,conditions=0;
    constexpr float dt=1.f/60;
    for(bool sword:{false,true})for(bool first:{false,true}){
        for(auto preset:{Setup{2.43f,-.24f,12,2},Setup{2.3147f,0.f,9,2},
                         Setup{1.95f,.02f,16,1},Setup{1.64f,.14f,11,5}}){
            Scenario s;
            Game game;s.Begin(game,sword,2,first,&preset);
            DirectionLive input;CameraTuning tune;
            const auto rival=game.b.p,player=game.a.p;
            unsigned serial=0;
            int held=0;
            assert(!s.errors&&s.setup.valid()&&s.plan==6);
            while(!s.Complete()&&s.age<s.MaxTicks){
                int keys=s.Keys(game);
                if(keys&Light)++held;
                assert((player-game.a.p).len()<.0001f&&(rival-game.b.p).len()<.0001f);
                const auto mouse=tune.look(s.mouse.x*34,s.mouse.y*34,(keys&Focus)!=0);
                input.input(game,keys,dt,mouse.yaw,-mouse.pitch,true);
                game.tick(dt,keys);
                assert(std::abs(game.yaw-preset.yaw)<.0001f);
                if(serial!=game.a.swingSerial){
                    ++attacks;serial=game.a.swingSerial;
                    assert(s.plan==6&&held==preset.hold+1);
                    assert(game.a.cut==BladeLine(preset.cut)&&game.traceMelee&&game.a.edgeDriven&&game.b.block);
                    assert(game.a.move==(sword?Slash:Swing));
                    assert(std::abs(game.distance()-preset.range)<.0001f);
                    held=0;
                }
                s.Read(game,game.a.gear,game.b.gear,{});
            }
            assert(serial>=8&&s.Complete()&&!s.Passed()&&!s.breakAt&&!s.errors);
            assert(game.b.hp==game.b.maxHp&&!game.b.touchSerial&&!game.a.gear.weaponWear&&!game.b.gear.shieldWear);
            s.Begin(game,!sword,2,first);
            assert(!s.setup.valid()&&s.plan==2&&!s.errors&&game.yaw==0);
            ++conditions;
        }
    }
    for(bool sword:{false,true}){
        for(auto limit:{Setup{1.08f,-.35f,4,1},Setup{2.65f,.35f,36,5}}){
            Scenario s;Game game;
            s.Begin(game,sword,6,false,&limit);
            assert(!s.errors&&s.sword==sword&&s.setup.valid());
            assert(game.a.weapon==int(!sword)&&s.Range()==limit.range&&game.yaw==limit.yaw);
        }
    }
    for(auto invalid:{Setup{},Setup{1.07f,0,4,1},Setup{2.66f,0,4,1},Setup{2,.36f,4,1},
                     Setup{2,-.36f,4,1},Setup{2,0,3,1},Setup{2,0,37,1},Setup{2,0,4,0},Setup{2,0,4,6}}){
        Scenario s;Game game;
        s.Begin(game,false,2,false,&invalid);
        assert(!s.setup.valid()&&s.errors&&!s.Passed()&&s.plan==2);
    }
    std::printf("Fixed approach controls %d configurations %d swings, 9 bad setups rejected, no false verdicts\n",
        conditions,attacks);
}
