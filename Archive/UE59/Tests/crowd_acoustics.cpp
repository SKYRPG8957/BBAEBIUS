#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../Source/BBAEBIUS/CrowdAcoustics.h"
#include "../Source/BBAEBIUS/Duel.h"
#include <cassert>
#include <cstdio>
#include <cmath>
#include <initializer_list>

using namespace Sand;
#include "../Source/BBAEBIUS/ArenaAudio.h"

using SoundModel=CrowdAcoustics;
using ZoneSound=SoundModel::Zone;
using Ears=SoundModel::Listener;
using Tap=SoundModel::Tap;

static void mirror(Tap a,Tap b) {
	assert(fabsf(a.left-b.right)<1.e-6f && fabsf(a.right-b.left)<1.e-6f);
	assert(fabsf(a.seconds-b.seconds)<1.e-6f && a.alpha==b.alpha);
}

static SoundModel::Voice sample(ZoneSound z,Ears l={}) {
	SoundModel model;
	auto mixdown=model.evaluate(&z,1,l,0,1,ArenaAudio::Rate);
	assert(mixdown.count==1);
	return mixdown.voices[0];
}

int main() {
	ZoneSound z{{0,120,0},5,.4f,0,1};
	auto right=sample(z);
	z.base.y=-120;
	auto left=sample(z);
	mirror(left.direct,right.direct);
	mirror(left.reflection,right.reflection);
	assert(left.direct.left>left.direct.right);
	assert(fabsf(left.direct.seconds*343-sqrtf(120*120+25))<.0001f);
	assert(left.reflection.seconds>left.direct.seconds);
	const auto close=sample(z,{{0,-119,5}});
	assert(close.direct.left>left.direct.left && close.direct.seconds<left.direct.seconds);
	const auto above=sample(z,{{0,-120,0}});
	assert(above.direct.left==above.direct.right && above.direct.seconds>close.direct.seconds);
	z.blocked=1;
	const auto arch=sample(z);
	assert(arch.direct.alpha<left.direct.alpha && arch.sum()<left.sum());
	z.blocked=0;
	SoundModel model;
	Ears listener;
	auto start=model.evaluate(&z,1,listener,0).voices[0];
	listener.forward={-1,0,0};
	auto turn=model.evaluate(&z,1,listener,.01f).voices[0];
	assert(turn.direct.left<start.direct.left && turn.direct.left>turn.direct.right);
	for(int i=0;i<60;++i) turn=model.evaluate(&z,1,listener,1.f/60).voices[0];
	assert(turn.direct.right>turn.direct.left);
	assert(fabsf(turn.direct.right-start.direct.left)<.00001f);
	model.reset();
	std::array<ZoneSound,110> zones{};
	for(int i=0;i<110;++i) {
		zones[i]={dir(Tau*(i%22)/22)*(123.f+i/22*6),2.f+4*(i/22),1,.1f*(i%6),unsigned(i==109)};
	}
	for(V ear:{V{},V{119,0,2},V{0,-117,3}}) {
		listener.ear=ear;
		auto full=model.evaluate(zones.data(),zones.size(),listener,.02f);
		assert(full.count==110 && full.voices[0].zone==109);
		double total=0;
		for(auto v:full.voices) {
			assert(v.reflection.seconds>v.direct.seconds);
			for(Tap tap:{v.direct,v.reflection}) {
				assert(tap.left>=0 && tap.right>=0 && tap.alpha>0 && tap.alpha<=1);
			}
			total+=v.sum();
		}
		assert(fabs(total-SoundModel::Budget)<1.e-5);
		auto single=model.evaluate(zones.data(),zones.size(),listener,.02f,1);
		assert(single.count==1 && single.voices[0].zone==109);
	}
	ZoneSound silent;
	assert(model.evaluate(&silent,1,listener,0).count==0);
	std::puts("CrowdAcoustics: stereo, camera turn, direct/echo delay, 110-zone budget passed");
}
