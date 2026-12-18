#pragma once
#include "Duel.h"
#include <cmath>

namespace Sand {

enum class WoundKind { None, Graze, Cut, Puncture, Bruise };

enum class WoundLayer { Automatic, Exposed, Leather, Plate };

struct WoundMark {
    WoundKind kind = WoundKind::None;
    int bone = -1, zone = Chest;
    bool right = false, foot = false, reopened = false;
    V point{}, normal{}, tangent{};
    float severity = 0, swelling = 0;

    // Signed tangential motion locates the leading lip of an oblique mark.
    // All source data is copied while the correct bone frame is available.
    unsigned serial = 0;
    Move action = Slash;
    WoundLayer layer = WoundLayer::Automatic;
    V relative{};
    float incidence = 1, depth = 0;

    float pressure() const {
        return cap((.62f*severity+.38f*depth)*(.42f+.58f*cap(incidence)));
    }

    // Snapshot the resolved depth only for the exact contact. After the
    // combat ring wraps, the frozen display mark keeps its original value.
    WoundMark resolved(const Fighter& victim) const {
        WoundMark result=*this;
        if(!serial)return result;
        const auto& hit=victim.touch(serial);
        if(hit.serial==serial&&hit.zone==zone&&hit.action==action&&hit.right==right&&
           hit.foot==foot&&!hit.guarded&&!hit.parried&&hit.depth>0&&hit.depth<=1)
            result.depth=hit.depth;
        return result;
    }

    bool valid() const { return kind != WoundKind::None; }
};

// Visual history per fighter. Point, outward normal and relative velocity
// share the struck bone's local frame (metres, metres/second).
struct WoundResponse {
    static constexpr int Capacity = 12;
    WoundMark marks[Capacity]{};
    int count = 0;
    unsigned bout = 0, lastContact = 0;

    void reset(unsigned newBout) {
        // Use a named object for the array aggregate on GCC 13.
        WoundResponse fresh;
        fresh.bout = newBout;
        *this = fresh;
    }

    // Reuse a nearby mark only on the same face of the same body part.
    int nearest(const Contact& hit, V normal) const {
        int found = -1;
        float best = .045f;
        for (int i = 0; i < count; ++i) {
            const auto& old = marks[i];
            if (hit.zone != old.zone || hit.bone != old.bone || hit.right != old.right ||
                hit.foot != old.foot || dot(old.normal, normal) < .5f) continue;
            const float distance = (hit.point - old.point).len();
            if (distance < best) {
                found = i;
                best = distance;
            }
        }
        return found;
    }

    // Feed the resolved first contact once. A shield consumes its serial too.
    // Strength is the pre-armour gameplay weight. No health or audio ownership.
    WoundMark record(unsigned currentBout, unsigned serial, const Fighter& before,
                     const Contact& hit, Move move, float strength, float armor) {
        if (currentBout != bout || serial <= lastContact) return {};
        lastContact = serial;
        if (!hit.valid() || hit.shield || move == Net || before.hp <= 0 ||
            before.trauma.ending != Condition::Active || before.headLost ||
            !Game::fallPartPresent(before, hit.zone, hit.right, hit.foot)) return {};

        const float speed = hit.relative.len();
        const float length = hit.normal.len();
        if (!std::isfinite(hit.point.len()) || !std::isfinite(length) || length < .0001f ||
            !std::isfinite(speed) || speed < .0001f || !std::isfinite(armor) ||
            !std::isfinite(strength) || strength <= 0) return {};

        const V normal = hit.normal.unit();
        const float closing = -dot(hit.relative, normal);
        if (closing <= 0) return {};
        V slide = hit.relative + normal * closing;
        if (slide.len() < .0001f)
            slide = cross(normal, fabsf(normal.z) < .9f ? Up : V{1,0,0});

        WoundMark mark;
        mark.zone = hit.zone;
        mark.bone = hit.bone;
        mark.right = hit.right;
        mark.foot = hit.foot;
        mark.point = hit.point;
        mark.normal = normal;
        mark.tangent = slide.unit();

        const float alignment = cap(closing / speed);
        const float load = cap(strength) * (.3f + .7f * cap(speed / 7.f)) *
                           (.27f + .73f * alignment) * (1 - .8f * cap(armor));
        mark.serial = serial;
        mark.action = move;
        mark.relative = hit.relative;
        mark.incidence = alignment;
        const int previous = nearest(hit, normal);
        mark.reopened = previous >= 0;
        const float prior = mark.reopened ? marks[previous].severity : 0;
        mark.severity = cap(prior + (1 - prior) * load);
        mark.depth = mark.severity;
        if (move != Slash && move != Thrust) {
            mark.kind = WoundKind::Bruise;
            mark.swelling = mark.severity * (move == Smash ? 1.f : .65f);
        } else if (load < .32f || alignment < .18f) {
            mark.kind = WoundKind::Graze;
        } else {
            mark.kind = move == Thrust ? WoundKind::Puncture : WoundKind::Cut;
        }

        // Most recently touched first. Eviction never allocates during combat.
        if (!mark.reopened && count < Capacity) ++count;
        const int last = mark.reopened ? previous : count - 1;
        for (int i = last; i > 0; --i) marks[i] = marks[i-1];
        marks[0] = mark;
        return mark;
    }
};

} // namespace Sand
