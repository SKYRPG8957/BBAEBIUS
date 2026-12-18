#pragma once
#include "Duel.h"
#include "RideDrive.h"

namespace Sand {
// Actual velocity and facing are independent under lock-on. The animation
// thread receives a value snapshot without references into the game.
struct Saddle {
    RideDrive drive;
    int lastRound=-1;
    float lastClock=0;

    void step(const Game& game,float dt,float phase){
        const Fighter& rider=game.a;
        if(!rider.mounted||!game.horseUnlocked()||!rider.hp){
            *this=Saddle{};
            return;
        }
        if(dt<=0||!riderFinite(dt)||!riderFinite(phase)){
            drive.dt=0;drive.reset=false;
            return;
        }
        const bool continuous=lastRound==game.level&&game.roundTime>=lastClock&&dt<=.15f;
        lastRound=game.level;lastClock=game.roundTime;
        drive={{rider.face.x,rider.face.y},{rider.stride.x,rider.stride.y},
               rider.hp,dt,rider.speed,phase,true,!continuous};
    }
};
}
