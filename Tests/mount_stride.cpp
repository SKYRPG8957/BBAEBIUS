#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../Source/BBAEBIUS/MountStride.h"
#include "../Source/BBAEBIUS/Duel.h"
#include <cassert>
#include <cstdio>
#include <cmath>
#include <initializer_list>

using namespace Sand;
#include <vector>

using Stride=MountStride;
using Event=Stride::Event;
using Track=std::array<std::vector<double>,4>;

static Track ride(int hz) {
	Stride model;
	Track events;
	bool supported[]={true,true,true,true};
	double clock=0;
	auto run=[&](double dt,double speed,bool right) {
		double prior=-1;
		auto emit=[&](Event e) {
			assert(e.landing!=supported[e.hoof]);
			assert(e.seconds>=prior && e.seconds>=0 && e.seconds<=dt+1.e-9);
			supported[e.hoof]=e.landing;
			prior=e.seconds;
			events[e.hoof].push_back(clock+e.seconds);
		};
		const auto before=model.state();
		const auto& p=model.step(dt,speed,right,emit);
		for(int i=0;i<4;++i) {
			const auto& foot=p.feet[i];
			assert(foot.planted==supported[i]);
			assert(foot.phase>=0 && foot.phase<1);
			if(speed==0) assert(foot.planted && foot.phase==before.feet[i].phase);
			if(dt<.05) assert(fabs(std::remainder(foot.phase-before.feet[i].phase,1.))<=4.4*dt);
		}
		clock+=dt;
	};
	const double speeds[]={2,6,10,16,16,0,16,6,0};
	for(int stage=0;stage<9;++stage) {
		for(int i=0;i<hz*2;++i) run(1./hz,speeds[stage],stage>=4);
		const auto& p=model.state();
		if(stage==1) {
			assert(p.gait==Stride::Gait::Trot);
			assert(fabs(std::remainder(p.feet[0].phase-p.feet[3].phase,1.))<.0001);
		}
		if(stage==2) assert(p.gait==Stride::Gait::Canter);
		if(stage==3 || stage==4) {
			const double diff=std::remainder(p.feet[0].phase-p.feet[1].phase,1.);
			assert(fabs(diff-(stage==3?-.18:.18))<.0001);
		}
	}
	assert(model.state().gait==Stride::Gait::Halt);
	for(auto& stream:events) assert(stream.size()>42 && stream.size()%2==0);
	return events;
}

static void crossing(int hz) {
	Game g;
	g.level=4; g.field=true; g.climate.forced=Climate::Clear; g.round();
	g.yaw=g.horseYaw=0; g.a.p={-120,0}; g.a.face={1,0};
	g.b.p={-57,68}; g.b.root=99; g.think=99;
	Game baseline=g;
	Stride model;
	int frames=0, landings=0;
	while(g.a.p.x<119.99f && frames<hz*20) {
		g.tick(1.f/hz,Forward); baseline.tick(1.f/hz,Forward);
		model.step(1./hz,g.a.speed,false,[&](Event e){ landings+=e.landing; });
		assert(g.a.p.x==baseline.a.p.x && g.a.speed==baseline.a.speed);
		++frames;
	}
	assert(fabs(double(frames)/hz-15)<.065 && g.a.mounted && landings>100);
	std::printf("MountStride: 240 m at %d Hz %.4f s, %d landings\n",hz,double(frames)/hz,landings);
}

int main() {
	const auto ref=ride(120);
	for(int hz:{1,30,60}) {
		const auto result=ride(hz);
		for(int i=0;i<4;++i) {
			assert(result[i].size()==ref[i].size());
			for(std::size_t k=0;k<ref[i].size();++k)
				assert(fabs(result[i][k]-ref[i][k])<.00001);
		}
	}
	for(int hz:{30,60,120}) crossing(hz);
	Stride s;
	int count=0;
	s.step(4,16,false,[&](Event){++count;});
	assert(count>64);
	s.reset();
	assert(s.state().cycle==0 && s.state().feet[1].planted);
}
