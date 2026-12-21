#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../Source/BBAEBIUS/SteelContact.h"
#include "../Source/BBAEBIUS/Duel.h"
#include <cassert>
#include <cstdio>
#include <cmath>
#include <initializer_list>

using namespace Sand;
using Pair=SteelContact;
using Part=Pair::Part;
using Surface=Pair::Surface;

static void integration() {
	Game g;
	g.a.p={0,0,0}; g.b.p={1,0,0}; g.b.block=true;
	g.a.move=Slash; g.a.swing=.39f;
	Game control=g;
	g.strike(g.a,g.b,.02f);
	control.strike(control.a,control.b,.02f);
	assert((g.sounds&Clash) && g.b.guard<100);
	Pair model;
	auto response=model.touch(.02f,g.b.p,{-1,0,0},{Part::Sword,Surface::Steel,{6,0,0}},
	                          {Part::Rim,Surface::Wood,{}},g.climate.rain);
	assert(response.onset && !response.sparks);
	assert(g.b.hp==control.b.hp && g.b.guard==control.b.guard && g.sounds==control.sounds);
}

int main() {
	const V n={0,0,1}, p={5,-1,2};
	Pair::Side sword{Part::Sword,Surface::Steel,{0,0,-9}};
	Pair::Side rim{Part::Rim,Surface::Bronze,{}};
	auto direct=Pair{}.touch(.01f,p,n,sword,rim,0);
	assert(direct.onset && direct.bounce>.75f && !direct.slide && direct.hitSound>.5f);
	assert(direct.sparks>0 && direct.vibration>0 && (direct.point-p).len()==0);
	sword.velocity={8,0,-1};
	auto glancing=Pair{}.touch(.01f,p,n,sword,rim,0);
	assert(glancing.slide>.65f && glancing.bounce<.12f && glancing.scrapeSound>.3f);
	assert(fabsf(dot(glancing.slideDirection,n))<.0001f);
	auto reverse=Pair{}.touch(.01f,p,n*(-4),rim,sword,0);
	assert(glancing.sparks==reverse.sparks && glancing.hitSound==reverse.hitSound);
	assert((glancing.deflection+reverse.deflection).len()<.0001f);
	assert((glancing.slideDirection+reverse.slideDirection).len()<.0001f);
	auto wet=Pair{}.touch(.01f,p,n,sword,rim,1);
	assert(wet.sparks<glancing.sparks && wet.hitSound<glancing.hitSound);
	assert(wet.scrapeSound<glancing.scrapeSound && wet.slide>glancing.slide);
	rim.surface=Surface::Wood;
	auto wood=Pair{}.touch(.01f,p,n,sword,rim,0);
	assert(!wood.sparks && wood.bounce<glancing.bounce && wood.vibration<glancing.vibration);
	sword.part=Part::Spear;
	rim={Part::Armour,Surface::Steel,{}};
	for(int hz:{30,60,120}) {
		Pair pair;
		float dt=1.f/hz;
		auto first=pair.touch(dt,p,n,sword,rim,0);
		assert(first.onset && first.sparks>0);
		for(int k=0;k<hz;++k) {
			auto held=pair.touch(dt,p,n,sword,rim,0);
			assert(!held.onset && !held.hitSound && !held.sparks && held.slide>0);
			assert(held.vibration<first.vibration);
		}
		assert(pair.separated(.012f).vibration==0);
		assert(!pair.touch(dt,p,n,sword,rim,0).onset);
		pair.separated(.06f);
		assert(pair.touch(dt,p,n,sword,rim,0).onset);
		pair.reset();
		assert(!pair.touch(dt,p,{},sword,rim,0).onset);
		assert(!pair.touch(dt,p,n,rim,sword,0).onset);
	}
	integration();
	std::puts("SteelContact: impact, slide, suppression, materials, reversal and guard parity passed");
}
