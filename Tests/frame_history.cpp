#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../Source/BBAEBIUS/FrameHistory.h"
#include "../Source/BBAEBIUS/Duel.h"
#include <cassert>
#include <cstdio>
#include <cmath>
#include <initializer_list>

using namespace Sand;

static constexpr auto human=FrameSource::Player, replay=FrameSource::Scripted;
static bool near(double a,double b) {return std::fabs(a-b)<1e-6;}

static void samples() {
	FrameHistory<200,2> log;
	assert(!log.frames(human).count && !log.frames(human).lowFps);
	for(int i=1;i<=200;++i) assert(log.frame(human,i));
	auto f=log.frames(human);
	assert(f.count==200 && f.p50==100 && f.p95==190 && f.p99==198 && f.worst==200);
	assert(f.hitches==151 && near(f.lowFps,1000./199.5) && near(f.mean,100.5));
	assert(log.frame(human,201));
	f=log.frames(human);
	assert(f.count==200 && f.p50==101 && f.worst==201 && near(f.lowFps,1000./200.5));
	log.reset();
	assert(!log.frame(human,0) && !log.frame(human,-1));
	for(std::uint64_t bits:{0x7ff8000000000000ULL,0x7ff0000000000000ULL,0xfff0000000000000ULL}) {
		double bad;
		std::memcpy(&bad,&bits,sizeof(bits));
		assert(!log.frame(human,bad) && !log.press(replay,InputKind::Mouse,bad));
	}
	assert(!log.frames(human).count && !log.press(human,InputKind::Count,0));
	auto a=log.press(human,InputKind::Move,1);
	auto b=log.press(human,InputKind::Move,2);
	auto c=log.press(replay,InputKind::Aim,3);
	auto d=log.press(human,InputKind::Move,4);
	assert(log.dropped(human)==1 && log.dropped(replay)==0);
	assert(!log.presented(a,5) && !log.presented(d,3));
	assert(log.presented(d,4) && log.presented(c,65) && log.presented(b,8));
	assert(!log.presented(b,9));
	assert(log.inputs(human,InputKind::Move).mean==3);
	assert(log.inputs(replay,InputKind::Aim).p99==62 && !log.inputs(replay,InputKind::Aim).hitches);
	auto stale=log.press(human,InputKind::Parry,9);
	log.pause(true);
	assert(!log.frame(human,12) && !log.press(human,InputKind::Move,10));
	log.pause(false);
	assert(!log.presented(stale,12) && log.dropped(human)==0 && !log.inputs(replay,InputKind::Aim).count);
	stale=log.press(human,InputKind::Focus,0);
	log.reset();
	auto fresh=log.press(human,InputKind::Focus,0);
	assert(fresh!=stale && !log.presented(stale,15) && log.presented(fresh,15));
}

static void controls(int hz) {
	FrameHistory<4,4> log;
	const double dt=1000./hz;
	for(auto kind:{InputKind::Move,InputKind::Mouse,InputKind::Focus,InputKind::Aim,InputKind::Parry}) {
		for(int i=0;i<10;++i) {
			Game g;
			const auto pos=g.a.p;
			const int aim=g.a.target;
			const double start=dt*i*4;
			const auto id=log.press(replay,kind,start);
			int keys=0;
			switch(kind) {
				case InputKind::Move: keys=Forward; break;
				case InputKind::Mouse: g.rotateView(.1f,0); break;
				case InputKind::Focus: keys=Focus; break;
				case InputKind::Aim: keys=Aim; break;
				case InputKind::Parry: keys=Guard; break;
				default: assert(false);
			}
			g.tick(1.f/hz,keys);
			assert((kind==InputKind::Move && (g.a.p-pos).len()>0) ||
			       (kind==InputKind::Mouse && g.yaw>0) || (kind==InputKind::Focus && g.focused) ||
			       (kind==InputKind::Aim && g.a.target!=aim) || (kind==InputKind::Parry && g.a.parry>0));
			// Scripted presentation timestamps, not measured display latency.
			assert(log.frame(replay,dt) && log.presented(id,start+dt*(1+i%3)));
		}
		auto s=log.inputs(replay,kind);
		assert(s.count==4 && near(s.p95,3*dt) && near(s.mean,1.75*dt));
		assert(!log.inputs(human,kind).count);
	}
	assert(!log.frames(human).count && near(log.frames(replay).lowFps,hz));
	std::printf("%d Hz five scripted actions, input p95 %.3f ms\n",hz,log.inputs(replay,InputKind::Move).p95);
}

int main() {
	samples();
	for(int hz:{30,60,120}) controls(hz);
}
