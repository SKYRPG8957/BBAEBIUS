#pragma once
#include "FallingBlade.h"

// Deterministic fixtures for A's contact consumer. No game state or damage math.
// One independent setup per row except for the explicit Repeat sequence.
namespace Sand::GearTrials {

enum class Tool { Sword, Mace, Net };
enum class Face { Air, Body, Wood, Metal, Boss, Rim };
enum class Setup { Issued, WornBlade, LastBoardJoint, Gone };
enum class Expect {
    NoChange, Deflect, Scrape, LocalWear, Indent, Support, SideLoad,
    Accumulate, BlockThenBreak, NoGuard, FreshGuard, BreakCandidate
};
enum class Id {
    Miss, Depart, CastNet, BareChest, Glance, Parry, Direct, Metal, Centre,
    Clean, TwistNear, TwistFar, Worn, WornGlance, OtherBoard,
    First, Duplicate, Repeat, Swap, LastBlock, Lost, Restart, Count
};

struct Row {
    Tool tool;
    Face face;
    Expect expect;
    unsigned swing;
    Setup setup = Setup::Issued;
};

inline constexpr Row rows[] = {
    {Tool::Sword, Face::Air,   Expect::NoChange,        1},
    {Tool::Sword, Face::Rim,   Expect::NoChange,        2},
    {Tool::Net,   Face::Wood,  Expect::NoChange,        3},
    {Tool::Sword, Face::Body,  Expect::NoChange,        4, Setup::WornBlade},
    {Tool::Mace,  Face::Wood,  Expect::Scrape,          5},
    {Tool::Mace,  Face::Wood,  Expect::Deflect,         6},
    {Tool::Mace,  Face::Wood,  Expect::LocalWear,       7},
    {Tool::Mace,  Face::Metal, Expect::Indent,          8},
    {Tool::Mace,  Face::Boss,  Expect::Support,         9},
    {Tool::Sword, Face::Rim,   Expect::LocalWear,      10},
    {Tool::Sword, Face::Rim,   Expect::SideLoad,       11},
    {Tool::Sword, Face::Rim,   Expect::SideLoad,       12},
    {Tool::Sword, Face::Rim,   Expect::BreakCandidate, 13, Setup::WornBlade},
    {Tool::Sword, Face::Rim,   Expect::Scrape,         14, Setup::WornBlade},
    {Tool::Mace,  Face::Wood,  Expect::LocalWear,      15},
    // Same actors and bout. Only LastBlock starts preconditioned at the limit.
    {Tool::Mace,  Face::Wood,  Expect::LocalWear,       1},
    {Tool::Mace,  Face::Wood,  Expect::NoChange,        1},
    {Tool::Mace,  Face::Wood,  Expect::Accumulate,      2},
    {Tool::Mace,  Face::Wood,  Expect::FreshGuard,      3},
    {Tool::Mace,  Face::Wood,  Expect::BlockThenBreak,  4, Setup::LastBoardJoint},
    {Tool::Mace,  Face::Body,  Expect::NoGuard,         5, Setup::Gone},
    {Tool::Mace,  Face::Wood,  Expect::FreshGuard,      1}
};
static_assert(sizeof rows / sizeof rows[0] == unsigned(Id::Count));

enum class Measure { ShieldLoad, BladeBending, BoardWear };
struct Order { Measure measure; Id lower, higher; };
inline constexpr Order orders[] = {
    {Measure::ShieldLoad, Id::Glance, Id::Direct},
    {Measure::ShieldLoad, Id::Parry, Id::Direct},
    {Measure::BladeBending, Id::Clean, Id::TwistFar},
    {Measure::BladeBending, Id::TwistNear, Id::TwistFar},
    {Measure::BladeBending, Id::WornGlance, Id::Worn},
    {Measure::BoardWear, Id::First, Id::Repeat}
};

struct Sample {
    Row row;
    unsigned bout, owner, victim, weapon, shield;
    bool parried;
    Contact touch;               // shield-local m and m/s, outward normal
    V grip, tip, edgeDirection;  // cutting direction, not the shaft axis
    V support;                   // midpoint of shield grip
    Segment target;              // isolated CP03 strip or bare torso capsule
};

// mirror exchanges stable actor IDs, with both poses in the receiver's frame.
inline Sample sample(Id id, bool mirror = false) {
    const unsigned index = unsigned(id);
    if (index >= unsigned(Id::Count)) return {};
    const auto row = rows[index];
    const bool board = row.face != Face::Body && row.face != Face::Air;
    const unsigned bout = id == Id::Restart ? 3u : id >= Id::First ? 2u : 1u;
    const bool replacement = id >= Id::Swap && id != Id::Restart;
    const unsigned shift = mirror ? 100u : 0u;
    Sample s{row, bout, mirror ? 1u : 0u, mirror ? 0u : 1u, 10u+shift+unsigned(row.tool),
             (row.face == Face::Body && id != Id::Lost) ? 0u : shift+(replacement ? 22u : 21u),
             id == Id::Parry, {}, {}, {}, {}, {}, {}};
    const bool rim = row.face == Face::Rim;
    const int strip = rim ? 8 : row.face == Face::Boss ? 4 : id == Id::OtherBoard ? 1 : 7;
    s.target = row.face != Face::Body ? FallingBlade::guard(School::Open, strip)
                     : Segment{{-.22f,0,0},{.22f,0,0},.16f};
    const V normal = rim ? V{0,.8f,.6f} : Up;
    const V axis{0,normal.z,-normal.y};
    const V tangent{1,0,0};
    const bool glance = id == Id::Glance || id == Id::WornGlance;
    const bool twisted = (id >= Id::TwistNear && id <= Id::WornGlance);
    const V surface = s.target.at(.5f) + normal*s.target.radius;
    Contact& c = s.touch;
    if (id == Id::Miss) {
        c.relative = normal*(-8.f); // a moving edge well clear of the raised shield
        c.velocity = c.relative.len();
    } else {
        // Depart starts at contact. Rewinding half a 30 Hz frame would place
        // the sword behind the far face and create an unrelated entry hit.
        c.time = id == Id::Depart ? 0.f : .5f;
        c.shield = board;
        c.bone = board ? strip : 2;
        c.point = surface;
        c.normal = normal;
        c.relative = glance ? tangent*sqrtf(63.75f)-normal*.5f : normal*(id == Id::Depart ? 8.f : -8.f);
        c.velocity = c.relative.len();
        c.closing = fmaxf(0.f,-dot(c.relative,normal));
    }
    if (row.tool == Tool::Net) return s;
    FallingBlade::Frame frame;
    const bool mace = row.tool == Tool::Mace;
    FallingBlade::weapon(frame,School::Open,mace);
    const auto edge = frame.blade;
    const float lever = mace ? .84f : id == Id::TwistNear ? .30f : 1.05f;
    s.grip = surface + normal*edge.radius - axis*lever;
    if (id == Id::Miss) s.grip = s.grip + normal;
    s.tip = s.grip + axis*edge.b.z;
    if (!mace) s.edgeDirection = twisted ? tangent*.8f-normal*.6f : normal*(-1);
    if (c.valid()) c.blade = (lever-edge.a.z)/(edge.b.z-edge.a.z);
    return s;
}

} // namespace Sand::GearTrials
