#pragma once
#include "Duel.h"
#include "RideDrive.h"

namespace Sand {
// Actual velocity and facing are independent under lock-on. The animation
// thread receives a value snapshot without references into the game.
struct Saddle {
    RideDrive drive;
    unsigned lastBout=0;
    float lastClock=0;

    void step(const Game& game,float dt,float phase,bool other=false){
        const Fighter& rider=other?game.b:game.a;
        if(!rider.mounted||(other?!game.enemyHorseVisible():!game.horseUnlocked())||rider.hp<=0||rider.ankle||rider.legLost||rider.bothLegsLost){
            *this=Saddle{};
            return;
        }
        if(dt<=0||!riderFinite(dt)||!riderFinite(phase)){
            drive.dt=0;drive.reset=false;
            return;
        }
        const bool continuous=lastBout==game.boutId&&game.roundTime>=lastClock&&dt<=.15f;
        lastBout=game.boutId;lastClock=game.roundTime;
        drive={{rider.face.x,rider.face.y},{rider.stride.x,rider.stride.y},
               rider.hp,dt,rider.speed,phase,true,!continuous};
    }
};
}
