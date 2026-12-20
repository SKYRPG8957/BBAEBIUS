#pragma once
#include "ContactDrops.h"
#include "WoundResponse.h"

namespace Sand {

// Optional adapter between a resolved, bone-local hit and D02's one-shot
// socket lookup. No emission, world-space history, timers or damage here.
class BleedTrace {
    struct Track {
        WoundResponse history;
        WoundMark outlet;
    } tracks[ContactDrops::Owners];

    static int slot(const Game& game, const Fighter& f) {
        if (&f == &game.a) return 0;
        if (f.slot < 0 || f.slot >= ContactDrops::Owners - 1 || game.bySlot(f.slot) != &f)
            return -1;
        return f.slot + 1;
    }

public:
    void reset(unsigned bout) {
        for (auto& track : tracks) {
            track.history.reset(bout);
            track.outlet = WoundMark{};
        }
    }

    // Pass the pre-hit snapshot and the live victim immediately after receive.
    // Depth is the actual return value. Consume a block's serial without
    // opening a wound, even if a later callback names a body part.
    WoundMark record(const Game& game, unsigned bout, unsigned serial,
                     const Fighter& before, const Fighter& victim, Contact local,
                     Move move, float depth, float strength, float armor) {
        const int index = slot(game, victim);
        if (index < 0 || bout != game.boutId || game.phase != Fight ||
            before.slot != victim.slot || !(depth >= 0 && depth <= 1)) return {};
        auto& track = tracks[index];
        if (depth == 0) local.shield = true;
        const auto mark = track.history.record(bout, serial, before, local, move, strength, armor);
        // CP03 records the bleeding zone on a slash even at the intensity cap.
        // A bruise or a shallow non-bleeding graze must not steal this outlet.
        if (mark.valid() && move == Slash && depth > .56f && victim.bleed > 0 &&
            victim.bleedingZone == mark.zone) track.outlet = mark;
        return mark;
    }

    // An empty mark uses the existing ImpactLocation(zone, fighter, side).
    // Detached edges always use D02's explicit side and their live parent.
    WoundMark origin(const Game& game, const Fighter& f, int zone, bool right) const {
        WoundMark fallback;
        fallback.zone = zone;
        fallback.right = right;
        const int index = slot(game, f);
        if (index < 0 || f.hp <= 0 || f.bleed <= 0 || f.bleedingZone != zone ||
            (zone == Arm && (f.severed || f.rightArmLost)) || (zone == Leg && (f.ankle || f.legLost || f.bothLegsLost)))
            return fallback;
        const auto& track = tracks[index];
        const auto& mark = track.outlet;
        if (track.history.bout != game.boutId || !mark.valid() || mark.zone != zone ||
            !Game::fallPartPresent(f, zone, mark.right, mark.foot)) return fallback;
        return mark;
    }

    // Marks belong to the roster, not to the two camera targets. Lose a
    // mark immediately when its socket no longer exists, even after a KO
    // where the ordinary drip outlet was already turned off.
    template<class Visitor>
    void visible(const Game& game,const Fighter& f,Visitor&& draw) const {
        const int index=slot(game,f);
        if(index<0)return;
        const auto& history=tracks[index].history;
        if(history.bout!=game.boutId)return;
        for(int i=history.count-1;i>=0;--i){
            const auto& mark=history.marks[i];
            if(mark.valid()&&mark.bone>=1&&Game::fallPartPresent(f,mark.zone,mark.right,mark.foot))
                draw(mark);
        }
    }

    template<class Socket>
    void align(ContactDrops& drops, Game& game, float dt, float floor, Socket position) const {
        drops.align(game, dt, floor, [&](const Fighter& f, int zone, bool right) {
            return position(f, origin(game, f, zone, right));
        });
    }
};

} // namespace Sand
