#include "../Source/BBAEBIUS/GearTrials.h"
#include "../Source/BBAEBIUS/StrikePath.h"
#include "../Source/BBAEBIUS/ArmorResponse.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>

using namespace Sand;
namespace {
using namespace Sand::GearTrials;

bool close(V a,V b,float tolerance = .00001f) { return (a-b).len() < tolerance; }

void comparisons() {
    const auto normal = sample(Id::Direct);
    const auto shallow = sample(Id::Glance);
    assert(!normal.parried && sample(Id::Parry).parried);
    assert(normal.row.face == Face::Wood && sample(Id::Metal).row.face == Face::Metal);
    for (Id id : {Id::Glance,Id::Parry,Id::Metal}) {
        const auto s = sample(id);
        assert(close(normal.touch.point,s.touch.point) && close(normal.grip,s.grip));
        assert(close(normal.touch.normal,s.touch.normal) && close(normal.tip,s.tip));
        assert(fabsf(normal.touch.velocity-s.touch.velocity) < .00001f);
        if (id != Id::Glance) assert(close(normal.touch.relative,s.touch.relative));
    }
    assert(shallow.touch.closing == .5f && normal.touch.closing == 8);
    const auto centre = sample(Id::Centre);
    assert((centre.touch.point-centre.support).len() < (normal.touch.point-normal.support).len());
    const auto straight = sample(Id::Clean), nearCut = sample(Id::TwistNear), farCut = sample(Id::TwistFar);
    assert(close(straight.grip,farCut.grip) && close(straight.tip,farCut.tip));
    assert(close(straight.touch.relative,farCut.touch.relative));
    assert(!close(straight.edgeDirection,farCut.edgeDirection));
    assert(close(nearCut.edgeDirection,farCut.edgeDirection));
    assert(close(nearCut.touch.point,farCut.touch.point));
    assert((nearCut.grip-nearCut.touch.point).len() < (farCut.grip-farCut.touch.point).len());
    assert(farCut.row.setup == Setup::Issued && sample(Id::Worn).row.setup == Setup::WornBlade);
    assert(sample(Id::Worn).row.expect == Expect::BreakCandidate);
    assert(sample(Id::WornGlance).row.expect == Expect::Scrape);
    for (Id id : {Id::Miss,Id::Depart,Id::BareChest,Id::CastNet,Id::Duplicate})
        assert(sample(id).row.expect == Expect::NoChange);
    assert(!sample(Id::Miss).touch.valid() && sample(Id::Miss).touch.velocity == 8);
    assert(sample(Id::Depart).touch.closing == 0 && sample(Id::Depart).touch.time == 0);
    assert(!sample(Id::BareChest).touch.shield && sample(Id::BareChest).shield == 0);
    assert(sample(Id::CastNet).row.tool == Tool::Net && sample(Id::CastNet).tip.len() == 0);
    for (const auto& rule : orders) {
        const auto a = sample(rule.lower), b = sample(rule.higher);
        assert(rule.lower != rule.higher && a.row.tool == b.row.tool && a.row.face == b.row.face);
        assert(a.touch.valid() && b.touch.valid() && close(a.touch.point,b.touch.point));
        assert(a.shield == b.shield && a.weapon == b.weapon && a.bout == b.bout);
    }
}

// Construct the two moving poses either side of the fixture, then ask the
// production sweep for its first contact. The shield centre also translates.
StrikePath::Frame pose(const Sample& s,V drift,float t) {
    StrikePath::Frame f;
    f.hand = s.grip+(drift+s.touch.relative)*t;
    FallingBlade::weapon(f.rig,School::Open,s.row.tool == Tool::Mace);
    const V axis = (s.tip-s.grip).unit();
    auto& edge = f.rig.blade;
    edge.a = f.hand+axis*edge.a.z;
    edge.b = f.hand+axis*edge.b.z;
    const Segment body{s.target.a+drift*t,s.target.b+drift*t,s.target.radius};
    f.rig.body[0] = {body,s.touch.bone,Chest,false,false,s.row.face != Face::Body};
    f.rig.count = 1;
    return f;
}

int replay(int hz,bool mirrored) {
    int hits = 0;
    StrikePath path;
    const float dt = 1.f/hz;
    const V drift{.25f,-.4f,.3f};
    for (unsigned i=0;i<unsigned(Id::Count);++i) {
        const Id id = Id(i);
        const auto s = sample(id,mirrored);
        if (id <= Id::First) path.reset();
        assert(s.owner == unsigned(mirrored) && s.victim == unsigned(!mirrored));
        if (s.row.tool == Tool::Net) continue;
        if (s.row.tool == Tool::Sword) {
            assert(fabsf((s.grip-s.tip).len()-1.14f) < .00001f);
            assert(fabsf(dot(s.tip-s.grip,s.edgeDirection)) < .00001f);
            assert(fabsf(s.edgeDirection.len()-1) < .00001f);
        } else assert(fabsf((s.grip-s.tip).len()-.94f) < .00001f);
        StrikePath::Action act;
        act.active = true;
        act.bout = s.bout;
        act.swing = s.row.swing;
        act.owner = s.owner;
        act.victim = s.victim;
        act.guarding = s.row.face != Face::Body;
        act.parry = s.parried;
        const float start = s.touch.valid() ? -dt*s.touch.time : 0.f;
        const auto before = pose(s,drift,start), after = pose(s,drift,start+dt);
        StrikePath::Hit hit;
        const bool found = path.sample(act,before,after,dt,hit);
        const bool expected = id != Id::Miss && id != Id::Depart && id != Id::Duplicate;
        if (found != expected)
            std::fprintf(stderr,"Unexpected contact status at %d Hz, sample %u, time %.6f\n",hz,i,hit.touch.time);
        assert(found == expected);
        if (!found) continue;
        ++hits;
        const auto& t = hit.touch;
        assert(t.valid() && fabsf(t.time-.5f) < .005f);
        assert(t.shield == s.touch.shield && t.bone == s.touch.bone);
        assert((hit.kind == StrikePath::Kind::Parry) == s.parried);
        assert((hit.kind == StrikePath::Kind::Guard) == (t.shield && !s.parried));
        assert(close(t.point,s.touch.point,.0001f) && close(t.normal,s.touch.normal,.0001f));
        assert(close(hit.bladeVelocity-hit.bodyVelocity,s.touch.relative,.0001f));
        assert(fabsf(t.blade-s.touch.blade) < .0001f && fabsf(t.closing-s.touch.closing) < .0001f);
        assert(!path.sample(act,before,after,dt,hit));
    }
    return hits;
}

void sequence() {
    const auto first = sample(Id::First), copy = sample(Id::Duplicate), next = sample(Id::Repeat);
    const auto swap = sample(Id::Swap), last = sample(Id::LastBlock);
    const auto lost = sample(Id::Lost), fresh = sample(Id::Restart);
    assert(first.row.swing == copy.row.swing && first.shield == copy.shield && first.weapon == copy.weapon);
    assert(close(first.touch.point,copy.touch.point) && close(first.touch.relative,copy.touch.relative));
    assert(first.shield == next.shield && next.row.swing > first.row.swing);
    assert(swap.shield != next.shield && last.shield == swap.shield && lost.shield == last.shield);
    assert(last.touch.shield && last.row.expect == Expect::BlockThenBreak);
    assert(!lost.touch.shield && lost.row.expect == Expect::NoGuard && lost.row.swing > last.row.swing);
    assert(fresh.touch.shield && fresh.bout > lost.bout && fresh.shield == first.shield);
    assert(fresh.row.swing == first.row.swing && fresh.row.expect == Expect::FreshGuard);

    // D04's existing local dent and serial filter. No fracture rule here.
    ArmorResponse d;
    d.equip(first.bout,first.shield,ArmorPart::Shield);
    auto apply = [&](const Sample& s){return d.strike(s.bout,s.shield,s.row.swing,s.touch,1.f);};
    assert(apply(first));
    const auto initial = d.sample(first.touch.point,.005f).wear;
    assert(initial > 0 && !apply(copy) && d.sample(first.touch.point,.005f).wear == initial);
    assert(apply(next) && d.count == 1 && d.sample(first.touch.point,.005f).wear > initial);
    assert(d.sample(sample(Id::OtherBoard).touch.point,.005f).wear == 0);
    assert(!apply(swap));
    d.equip(swap.bout,swap.shield,ArmorPart::Shield);
    assert(d.count == 0 && apply(swap) && !apply(lost));
    ArmorResponse restarted;
    restarted.equip(fresh.bout,fresh.shield,ArmorPart::Shield);
    assert(restarted.count == 0 && restarted.strike(fresh.bout,fresh.shield,fresh.row.swing,fresh.touch,1));
}
} // namespace

int main() {
    comparisons();
    sequence();
    for (int hz : {30,60,120}) {
        const int player = replay(hz,false), opponent = replay(hz,true);
        assert(player == 18 && opponent == player);
        std::printf("D-Gear %d Hz: 22 fixtures per side, %d/%d distinct swept hits, no duplicate\n",
                    hz,player,opponent);
    }
}
