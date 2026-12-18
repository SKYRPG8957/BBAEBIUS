#pragma once
#include "DuelPacing.h"

namespace Sand {

// Own this beside Game. Sample once after tick, never inside the input loop
// or a presentation update. Only the next normal AI decision can use the result.
struct RivalRhythm {
    DuelPacing pacing;
    unsigned bout=0;
    int focus=-1;
    bool mounted=false;
    float last=-1;

    void step(Game& game,float dt){
        auto& study=game.study;
        if(!game.studying()||game.a.hp<=0||game.b.hp<=0){
            *this={};
            study.events={};study.tendency=study.spacing=0;study.feet={};
            return;
        }
        // Hoof speed is not footwork. A fall changes the engagement without
        // necessarily changing the opponent, the bout or its decision timer.
        const bool swap=mounted!=game.a.mounted;
        if(swap||bout!=game.boutId||focus!=game.focusChanges||game.roundTime<last){
            mounted=game.a.mounted;
            if(swap)study.events={};
            pacing.reset();bout=game.boutId;focus=game.focusChanges;last=-1;
            study.tendency=study.spacing=0;study.feet={};
        }
        if(!(dt>0)||game.roundTime<=0||last==game.roundTime)return;
        last=game.roundTime;
        const auto e=study.events;
        study.events={};
        const auto w=pacing.step(game,bout,cap(dt,0,.1f),
            {e.dealt,e.received,e.blocked,e.missed,e.opponentMissed});
        // Snapshot the completed change in range. Never inspect held buttons,
        // queued attacks or an opponent's future movement to schedule a draw.
        study.feet.closing=w.closing;
        if(!study.feet.mobile(game.b)||game.opening||game.a.trauma.falling())
            study.feet.cancel();
        // Neutral weights cancel at melee range. Adjust distance in metres,
        // never speed, reach, windup, recovery or the cooldown for another action.
        study.tendency=cap(.34f*w.space-.18f*w.pressure-.14f*w.reenter,-.14f,.18f);
    }
};

} // namespace Sand
