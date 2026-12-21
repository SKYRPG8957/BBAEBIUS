#pragma once
#include "Duel.h"

// Deterministic test inputs only. No access to damage, random draws or game state writes.
namespace Sand {
inline int fieldButtons(const Game& game,bool physical=false,int style=0){
    int keys=game.focused?0:Focus;
    if(game.a.target!=Head&&!(game.prev&Aim))keys|=Aim;
    if(game.distance()>1.7f)keys|=Sand::Forward;
    bool attack=game.distance()<3.2f&&game.a.freeToAct()&&!game.a.cool;
    if(physical&&game.level==FinalRound&&style>=1&&style<=12){
        int action=(style-1)%6;
        bool ground=style>6;
        keys=game.focused?0:Focus;
        if(ground&&game.a.mounted&&game.distance()<8.4f)keys|=Ride;
        int target=game.b.prone()||action==2||action==3?Leg:Head;
        if(game.a.target!=target&&!(game.prev&Aim))keys|=Aim;
        if(game.distance()>(action==1?1.48f:1.11f))keys|=Sand::Forward;
        if(action==4&&!game.a.held&&game.b.swing>.205f&&game.b.swing<.512f)return keys|Guard;
        if(action==5&&!game.a.mounted&&!game.a.held&&game.b.swing>.44f&&game.b.swing<.55f)return keys|Dodge|Right;
        if(game.a.freeToAct()&&!game.a.cool&&game.distance()<(action==1?3.8f:2.75f)){
            float delay=action==1?.41f:action==3?.60f:0.f;
            if(!game.a.held||game.a.charging<delay)keys|=action==1||action==2?Heavy:Light;
        }
        return keys;
    }
    if(physical&&game.level==FinalRound){
        // Make a committed descending cut before the mace can settle.
        // Use normal attack presses and release as the next blow begins.
        if(game.distance()>1.16f)keys|=Sand::Forward;
        if(game.a.freeToAct()&&!game.a.cool&&game.distance()<4.75f){
            float limit=game.b.swing>.53f?.52f:.79f;
            if(game.a.charging<limit)keys|=Light;
        }
        return keys;
    }
    if(game.level==FinalRound){
        // Let the mace fall into a late guard, then release the thrust on recovery.
        float untilHit=game.b.swing-.38f;
        if(untilHit>0&&untilHit<.14f&&!game.a.held)keys|=Guard;
        // Starting a thrust before the first hit can leave guard locked in recovery.
        else if(game.parries>0&&attack&&untilHit<0&&game.a.charging<.32f)keys|=Heavy;
    }else if(attack)keys|=Light;
    return keys;
}
}
