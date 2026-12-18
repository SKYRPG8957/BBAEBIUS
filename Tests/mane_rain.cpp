#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../Source/BBAEBIUS/ManeRain.h"
#include "../Source/BBAEBIUS/Duel.h"
#include <cassert>
#include <cstdio>
#include <cmath>
#include <initializer_list>

using namespace Sand;
using Strand=ManeRain::Strand;
using Air=ManeRain::Air;

static void bounds(Strand now,Strand prev,float dt) {
	for(float x:{now.wet,now.powder,now.clump,now.sag,now.rebound})
		assert(x>=0 && x<=1);
	assert(fabsf(now.sway)<1 && fabsf(now.trail)<1);
	assert(fabsf(now.sway-prev.sway)<=6*dt+.0001f);
	assert(fabsf(now.trail-prev.trail)<=6*dt+.0001f);
	assert(fabsf(now.swayRate-prev.swayRate)<=55*dt+.001f);
	assert(fabsf(now.trailRate-prev.trailRate)<=55*dt+.001f);
	assert(fabsf(now.wet-prev.wet)<2*dt);
}

static ManeRain::Coat ride(int hz) {
	ManeRain model;
	for(int i=0;i<10*hz;++i) {
		Air air;
		air.speed=i<6*hz?16:0;
		air.windRight=i<4*hz?-30:i<7*hz?32:0;
		air.windForward=i<3*hz?0:24;
		air.rain=i<5*hz;
		air.snow=i>=5*hz && i<8*hz;
		air.sun=i>=8*hz;
		const auto old=model.state();
		const float dt=1.f/hz;
		const auto& now=model.step(dt,air);
		bounds(now.root,old.root,dt);
		bounds(now.tip,old.tip,dt);
		bounds(now.tail,old.tail,dt);
	}
	return model.state();
}

static void compare(Strand a,Strand b) {
	for(float diff:{a.wet-b.wet,a.clump-b.clump,a.sag-b.sag,a.powder-b.powder,
		a.rebound-b.rebound,a.trail-b.trail,a.sway-b.sway,a.swayRate-b.swayRate,a.trailRate-b.trailRate})
		assert(fabsf(diff)<.0002f);
}

int main() {
	const auto reference=ride(120);
	for(int hz:{30,60}) {
		auto test=ride(hz);
		compare(test.tip,reference.tip); compare(test.root,reference.root); compare(test.tail,reference.tail);
	}
	ManeRain rain,shade,covered;
	Air storm;
	storm.rain=1;
	for(int i=0;i<180;++i) rain.step(1.f/60,storm);
	auto w=rain.state();
	assert(w.tip.wet>w.tail.wet && w.tail.wet>w.root.wet);
	assert(w.tip.sag>w.root.sag && w.tip.clump>.6f);
	shade=rain;
	storm.cover=1; storm.sun=1;
	Air sunlight;
	sunlight.sun=1;
	for(int i=0;i<240;++i) {
		shade.step(1.f/60,storm); rain.step(1.f/60,sunlight); covered.step(1.f/60,storm);
	}
	assert(covered.state().tip.wet==0 && shade.state().tip.wet<w.tip.wet);
	assert(rain.state().tip.wet+.2f<shade.state().tip.wet);
	ManeRain frost;
	Air winter;
	winter.snow=1;
	for(int i=0;i<240;++i) frost.step(1.f/60,winter);
	auto snow=frost.state().tip;
	assert(snow.powder>.75f && snow.wet<.08f);
	sunlight.thaw=1;
	auto melt=frost.step(.5f,sunlight).tip;
	assert(melt.powder<snow.powder && melt.wet>snow.wet+.1f);
	compare(frost.step(0,{}).tip,melt);
	frost.reset();
	compare(frost.state().tip,{}); compare(frost.state().root,{}); compare(frost.state().tail,{});
	std::puts("ManeRain: gust, stop, melt, drying and 30/60/120 Hz passed");
}
