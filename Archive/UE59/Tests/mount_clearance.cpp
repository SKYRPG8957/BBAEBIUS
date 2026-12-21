#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../Source/BBAEBIUS/MountClearance.h"
#include "../Source/BBAEBIUS/Duel.h"
#include <cassert>
#include <cstdio>
#include <cmath>
#include <initializer_list>

using namespace Sand;
using Rig=MountClearance;
using Part=Rig::Part;

static void gallop(int hz) {
	Game g;
	g.field=true; g.level=4; g.climate.forced=Climate::Clear; g.round();
	g.yaw=g.horseYaw=0; g.a.p={-120,0}; g.a.face={1,0};
	g.b.p={-57,68}; g.b.root=99; g.think=99;
	Rig field({122,122});
	int ticks=0;
	while(g.a.p.x<119.99f && ticks<hz*20) {
		const V p=g.a.p;
		g.tick(1.f/hz,Forward);
		auto move=field.sweep({p,0},g.a.p-p,0,1.f/hz,{});
		assert(move.part==Part::None && move.fraction==1);
		assert((move.displacement-(g.a.p-p)).len()<.00001f);
		++ticks;
	}
	assert(fabsf(float(ticks)/hz-15)<.065f);
}

int main() {
	Rig closed({120,98,0,.021f,false}), gate({120,98,0,.021f,true});
	Rig::Mount mount;
	auto hit=closed.sweep({{114,0,0},0},{9,0,0},0,.5f,mount);
	assert(hit.part==Part::Head && fabsf(hit.displacement.x-4.46f)<.01f);
	assert(fabsf(hit.seconds-hit.fraction*.5f)<.00001f);
	auto back=closed.sweep({{125,0,0},Tau/2},{-10,0,0},0,.5f,mount);
	assert(back.part==Part::Head && back.normal.x<-.99f);
	auto open=gate.sweep({{114,0,0},0},{12,0,0},0,.75f,mount);
	assert(open.part==Part::None && open.displacement.x==12);
	assert(gate.sweep({{126,0,0},Tau/2},{-12,0,0},0,.75f,mount).part==Part::None);
	assert(gate.sweep({{114,1.95f,0},0},{12,0,0},0,1,mount).part!=Part::None);
	auto glance=closed.sweep({{117,0,0},0},{3,2,0},0,.25f,mount);
	assert(glance.fraction<1 && glance.slide.y>.05f && glance.displacement.x<1.5f);
	const V end=V{117,0,0}+glance.displacement;
	assert(closed.sweep({end,0},{-1,0,0},0,.1f,mount).part==Part::None);
	auto turn=closed.sweep({{119,0,0},Tau*.25f},{},-Tau*.5f,.3f,mount);
	assert(turn.part==Part::Head && turn.fraction>0 && turn.fraction<.5f);
	assert(turn.safeTurn<0 && turn.safeTurn>-Tau*.25f);
	const auto reverse=closed.sweep({{119,0,0},Tau*.25f+turn.safeTurn},{},.1f,.1f,mount);
	assert(reverse.part==Part::None && fabsf(reverse.safeTurn-.1f)<.00001f);
	auto lag=closed.sweep({{0,0,0},0},{0,160,0},0,2,mount);
	assert(lag.part==Part::Rider && fabsf(lag.displacement.y-97.49f)<.03f);
	mount.riderRadius=0; mount.headRadius=0;
	auto torso=closed.sweep({{0,0,0},0},{160,0,0},0,2,mount);
	assert(torso.part==Part::Body && fabsf(torso.displacement.x-118.92f)<.015f);
	for(int hz:{30,60,120}) gallop(hz);
	std::puts("MountClearance: wall, gate both directions, slide, rotating head and 240 m passed");
}
