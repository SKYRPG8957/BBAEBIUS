#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../Source/BBAEBIUS/SpectatorFocus.h"
#include "../Source/BBAEBIUS/Duel.h"
#include <cassert>
#include <cstdio>
#include <cmath>
#include <initializer_list>

using namespace Sand;
#include <chrono>
#include <vector>

using FocusModel=SpectatorFocus;
using Watch=FocusModel::Watch;
using Runner=FocusModel::Runner;

static int latency(unsigned seed,float x) {
	FocusModel f({{}, {1,0,0}},seed);
	for(int frame=1;frame<=120;++frame) {
		auto p=f.step(1.f/120,{{x,-1,0},{}},{{x,1,0},{}});
		if(p.watch==Watch::Exchange) return frame;
	}
	return 121;
}

static void turns() {
	auto s=FocusModel::ellipse(Tau/8,150,123,2);
	assert(fabsf(dot(s.inward,{-150,123,0}))<.0001f);
	FocusModel f({{0,0,1},{1,0,0}},21);
	Runner a{{7,-1,1},{}}, b{{7,1,1},{}};
	auto pose=f.step(1,a,b);
	assert(pose.watch==Watch::Exchange);
	for(int i=-20;i<=20;++i) {
		a.chest.y=.1f*i; b.chest.y=-a.chest.y;
		pose=f.step(.016f,a,b);
		assert(pose.watch==Watch::Exchange && fabsf(pose.headYaw)<.001f);
	}
	b={{200,40,1},{-16,0,0}};
	assert(f.step(.04f,a,b).watch==Watch::Exchange);
	assert(f.step(1,a,b).watch==Watch::Second);
	b.velocity={};
	assert(f.step(1,a,b).watch==Watch::First);
	a.chest=b.chest={-7,.01f,1};
	pose=f.step(2,a,b);
	assert(pose.behind && fabsf(pose.torsoYaw)>.8f);
	for(int i=0;i<240;++i) {
		a.chest.y=b.chest.y=(i%2?.01f:-.01f);
		auto next=f.step(1.f/60,a,b);
		assert(next.headYaw*pose.headYaw>0 && fabsf(next.headYaw-pose.headYaw)<.063f);
		assert(fabsf(next.torsoYaw)<=.931f && fabsf(next.eyeYaw)<=.341f);
		pose=next;
	}
	auto held=f.step(0,{},{}); assert(held.headYaw==pose.headYaw);
	f.reset();
	assert(f.step(.01f,a,b).watch==Watch::Rest);
	FocusModel low(FocusModel::ellipse(0,123,123,1.6f),1);
	FocusModel high(FocusModel::ellipse(0,153,148,21),1);
	a.chest=b.chest={115,0,1.25f};
	assert(high.step(2,a,b).headPitch<low.step(2,a,b).headPitch-.3f);
	assert(latency(88,5)==latency(88,5) && latency(88,220)>latency(88,5)+15);
	int differences=0;
	for(unsigned i=0;i<128;++i) differences+=latency(i,5)!=latency(88,5);
	assert(differences>100);
}

int main() {
	turns();
	std::vector<FocusModel> seats;
	for(int row=0;row<42;++row) for(int i=0;i<836;++i)
		seats.emplace_back(FocusModel::ellipse(i*Tau/836,128+row*.74f,123+row*.74f,1.65f+row*.46f),row*836+i);
	const auto start=std::chrono::steady_clock::now();
	double sum=0;
	for(int tick=0;tick<16;++tick) for(auto& seat:seats) {
		const auto& p=seat.step(.05f,{{82,float(tick)*.8f,1},{0,16,0}},{{-40,0,1},{}});
		sum+=p.torsoYaw*p.torsoYaw;
	}
	const auto ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
	assert(sum>100 && std::isfinite(sum) && sizeof(FocusModel)<=96);
	std::printf("SpectatorFocus: %zu seats x 16, %zu B/seat, %.2f ms total\n",seats.size(),sizeof(FocusModel),ms);
}
