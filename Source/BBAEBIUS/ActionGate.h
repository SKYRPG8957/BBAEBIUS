#pragma once
#include "BodyReaction.h"

namespace Sand {

// D10: re-read the actual attached items after a hit and before contact.
// IDs are supplied by the equipment owner. Zero means an empty grip.
// No HP, injury thresholds, wear, timers or animation state are integrated here.
struct ActionGate {
    struct Hands {
        unsigned weapon = 0, shield = 0, net = 0;
        unsigned item(int move) const {
            return move == Bash ? shield : move == Net ? net : weapon;
        }
    };
    struct Windup {
        unsigned bout = 0, swing = 0, item = 0;
        int owner = -1, move = -1;
        Throw throwing = Throw::None;
    };

    // Game::a and Game::b can both have slot 0. A copy is not a live fighter.
    static int owner(const Game& game, const Fighter& f) {
        if (&f == &game.a) return 0;
        if (f.slot < 0 || f.slot >= int(sizeof game.squadShields / sizeof game.squadShields[0]) ||
            game.bySlot(f.slot) != &f) return -1;
        return f.slot + 1;
    }

    // CP03 has one shield per slot. Once new items have their own IDs, pass
    // current attachments directly so an older relic cannot hide a replacement.
    static Hands legacy(Game& game, const Fighter& f, Hands equipped) {
        if (owner(game,f) < 0) return {};
        if (game.shieldFor(f).active) equipped.shield = 0;
        return equipped;
    }

    static BodyUse available(const Game& game, const Fighter& f, Hands held) {
        if (game.phase != Fight || owner(game,f) < 0 || f.stun || f.broken || f.dodge) return {};
        auto use = BodyUse::from(f);
        use.guard = use.guard && held.shield;
        use.weapon = use.weapon && held.weapon;
        use.net = use.net && held.net && f.school == School::Retiarius && f.shieldDelay <= 0;
        return use;
    }

    static bool guard(const Game& game, const Fighter& f, Hands held) {
        return f.freeToAct() && !f.held && available(game,f,held).guard;
    }

    // Check before reserving an attack, before start() spends breath.
    // The caller still owns skill, range, charge, parry and throw cooldowns.
    static bool ready(const Game& game, const Fighter& f, Hands held, int move) {
        return f.freeToAct() && !f.cool && !f.block && !f.held && available(game,f,held).allows(move);
    }

    // Called on the same game-thread step as the resolved injury or equipment
    // transition. stopWeapon is A's one-shot right-arm interruption decision.
    // A charge uses the weapon even when f.move still names a previous bash.
    static void refresh(Game& game, Fighter& f, Hands before, Hands now, bool stopWeapon = false) {
        if (owner(game,f) < 0) return;
        auto use = available(game,f,now);
        use.guard = use.guard && before.shield == now.shield;
        use.net = use.net && before.net == now.net;
        use.weapon = use.weapon && !stopWeapon && before.weapon == now.weapon;
        if (!use.guard) {
            f.block = false;
            f.parry = 0;
        }
        if (!use.weapon) {
            f.held = 0;
            f.charging = 0;
            if (&f == &game.a) {
                game.pendingAttack = 0;
                game.bufferTime = 0;
            }
        }
        if ((f.swing && !use.allows(f.move)) ||
            (f.throwing == Throw::CastNet && !use.net) ||
            (f.throwing == Throw::Stone && !use.weapon)) {
            f.swing = 0;
            f.finisher = false;
            f.throwing = Throw::None;
        }
    }

    // Bind just after start(). C09a owns the serial and one-hit consumption.
    static Windup bind(const Game& game, const Fighter& f, Hands held, unsigned swing) {
        if (!swing || !(f.swing > 0) || !available(game,f,held).allows(f.move)) return {};
        return {game.boutId,swing,held.item(f.move),owner(game,f),f.move,f.throwing};
    }

    // During a swing freeToAct() is false. Test the remaining physical
    // requirements rather than applying the input cooldown a second time.
    static bool permits(const Game& game, const Fighter& f, Hands held, unsigned swing, Windup start) {
        if (!start.item || start.swing != swing || start.bout != game.boutId ||
            start.owner != owner(game,f) || start.move != f.move || start.item != held.item(f.move))
            return false;
        if (f.throwing != start.throwing || (f.throwing == Throw::CastNet) != (f.move == Net)) return false;
        if (f.throwing == Throw::Stone && f.move != Swing) return false;
        return f.swing > 0 && available(game,f,held).allows(f.move);
    }
};

} // namespace Sand
