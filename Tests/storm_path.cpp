#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../Source/BBAEBIUS/StormPath.h"
#include "../Source/BBAEBIUS/Duel.h"
#include <cassert>
#include <cstdio>
#include <cmath>
#include <initializer_list>

using namespace Sand;
static void valid(StormPath::Sample s) {
	for(float x:{s.rain,s.sleet,s.snow,s.clear,s.cover}) assert(x>=0 && x<=1.00001f);
	assert(fabsf(s.rain+s.sleet+s.snow+s.clear-1)<.00001f);
}

static void travel(V heading) {
	Climate c;
	c.forced=Climate::Storm; c.season(2); c.rain=1;
	StormPath path(71,heading), replay(71,heading), variant(82,heading);
	int first=-1,second=-1;
	float previous=0;
	bool differs=false;
	for(int i=0;i<4800;++i) {
		auto left=path.sample(heading*(-120),c), right=path.sample(heading*120,c);
		valid(left); valid(right);
		if(first<0 && left.rain>.5f) first=i;
		if(second<0 && right.rain>.5f) second=i;
		if(i) assert(fabsf(previous-left.rain)<.004f);
		previous=left.rain;
		assert(left.rain==replay.sample(heading*(-120),c).rain);
		differs|=left.rain!=variant.sample(heading*(-120),c).rain;
		for(auto* p:{&path,&replay,&variant}) p->advance(.01,heading*10);
	}
	assert(first>=0 && second-first==2400 && differs);
	assert(c.sky==Climate::Storm && c.rain==1 && c.snow==0 && c.forced==Climate::Storm);
}

int main() {
	travel({1,0,0}); travel({0,-1,0}); travel({-1,0,0});
	StormPath path(27);
	path.advance(17.5,{10,0,0});
	Climate c; c.rain=1;
	auto peak=path.sample({},c);
	assert(peak.rain>.8f);
	path.advance(40000,{});
	assert(peak.rain==path.sample({},c).rain);
	path.advance(640000000.,{10,0,0});
	assert(peak.rain==path.sample({},c).rain);
	for(int i=0;i<100000;++i) path.advance(.01,{6.4f,0,0});
	assert(fabsf(path.sample({},c).rain-peak.rain)<.0001f);
	StormPath::Eaves roof{10,12,10,7,1};
	assert(path.sample({15,0,0},c,roof).rain==0);
	assert(path.sample({15,0,9},c,roof).cover==0);
	assert(fabsf(path.sample({0,12,0},c,roof).cover-.5f)<.000002f);
	for(float x:{9.f,10.f,11.f,19.f,20.f,21.f}) {
		auto a=path.sample({x-.0001f,0,0},c,roof);
		auto b=path.sample({x+.0001f,0,0},c,roof);
		assert(fabsf(a.rain-b.rain)<.0003f);
	}
	auto prior=peak;
	for(int i=0;i<=1000;++i) {
		c.snow=i*.001f; c.rain=1-c.snow;
		auto s=path.sample({},c); valid(s);
		assert(fabsf(s.rain-prior.rain)<.006f && fabsf(s.sleet-prior.sleet)<.006f);
		if(i==500) assert(s.sleet>.8f && s.rain+s.snow<.001f);
		prior=s;
	}
	assert(prior.snow>.8f);
	c.snow=0;
	assert(path.sample({},c).clear==1);
	path.reset(27,{});
	c.rain=1;
	path.advance(17.5,{10,0,0});
	assert(path.sample({},c).rain==peak.rain);
	std::puts("StormPath: 24 s lag across 240 m, eaves, phase, replay and long drift passed");
}
