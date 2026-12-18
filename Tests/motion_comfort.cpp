#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../Source/BBAEBIUS/MotionComfort.h"
#include "../Source/BBAEBIUS/Duel.h"
#include <cassert>
#include <cstdio>
#include <cmath>
#include <initializer_list>

using namespace Sand;
using Filter=MotionComfort;
using View=Filter::View;

static void limits(View a,View b,float h) {
	assert(b.localShift.len()<=Filter::MaxShift+.00001f);
	assert(fabsf(b.roll)<=Filter::MaxRoll+.00001f && fabsf(b.fovDelta)<=Filter::MaxLens+.00001f);
	assert((b.localShift-a.localShift).len()<=Filter::ShiftRate*h+.00001f);
	assert(fabsf(b.roll-a.roll)<=Filter::RollRate*h+.00002f);
	assert(fabsf(b.fovDelta-a.fovDelta)<=Filter::LensRate*h+.00002f);
}

static float run(int hz,float reduction) {
	Filter filter;
	View before;
	Filter::Input in;
	in.reduction=reduction;
	const float dt=1.f/hz;
	float total=0;
	Game game;
	for(int i=0;i<8*hz;++i) {
		game.rotateView(.01f,.002f*sinf(i*.1f));
		in.yaw=game.yaw; in.pitch=game.elevation;
		in.phase=Tau*2*i/hz;
		in.sprint=i<6*hz; in.mounted=i>hz;
		in.hit=i%4==0?4:0; in.thunder=i%hz==0;
		in.sideways=i%hz<hz/2?1:-1;
		auto next=filter.step(dt,in);
		assert(next.yaw==game.yaw && next.pitch==game.elevation);
		limits(before,next,dt);
		total+=next.localShift.len()*dt;
		if(i==hz) {
			Filter::Input held;
			held.yaw=4; held.pitch=-.25f;
			auto stop=filter.step(0,held);
			assert(stop.yaw==4 && stop.pitch==-.25f);
			limits(next,stop,0);
			assert(stop.roll==next.roll && (stop.localShift-next.localShift).len()==0);
		}
		before=next;
	}
	for(int i=0;i<hz*5;++i) {
		auto current=filter.step(dt,{});
		limits(before,current,dt);
		before=current;
	}
	assert(!before.localShift.len() && !before.roll && !before.fovDelta);
	return total;
}

int main() {
	for(int hz:{30,60,120}) {
		float full=run(hz,0), low=run(hz,.65f), none=run(hz,1);
		assert(full>low && low>0 && !none);
	}
	Filter filter;
	Filter::Input strong;
	strong.hit=strong.thunder=strong.mounted=strong.sprint=1;
	strong.yaw=2.9f; strong.pitch=-.72f;
	const auto kick=filter.step(.03f,strong);
	assert(kick.localShift.len()>0);
	auto resumed=filter.step(2,strong);
	limits(kick,resumed,.1f);
	strong.enabled=false;
	auto off=filter.step(.02f,strong);
	assert(!off.localShift.len() && !off.fovDelta && !off.roll && off.yaw==strong.yaw);
	assert(!filter.step(.02f,{}).localShift.len());
	std::puts("MotionComfort: camera input intact, caps, peak rates, freeze, decay and off passed");
}
