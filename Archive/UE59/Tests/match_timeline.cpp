#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../Source/BBAEBIUS/MatchTimeline.h"
#include "../Source/BBAEBIUS/Duel.h"
#include <cassert>
#include <cstdio>
#include <cmath>
#include <initializer_list>

using namespace Sand;
#include "../Source/BBAEBIUS/Terraces.h"

using Kind=MatchEventKind;
using Why=MatchDifference;
using Log=MatchTimeline<128>;

static Log scenario(unsigned seed) {
	Game g;
	g.rng.seed=seed;
	g.a.p={}; g.b.p={1.5f,0,0};
	g.a.face={1,0,0}; g.b.face={-1,0,0};
	// Fixture records confirmed events. Playback never calls this function.
	Log log;
	Spectacle crowd;
	g.climate.forced=Climate::Storm; g.climate.season(2);
	log.record({0,Kind::Weather,0,-1,g.climate.sky});
	for(int i=0;i<4;++i) {
		const double t=i*.5;
		g.a.target=int(g.rng.roll()*4);
		g.a.start(Slash,.05f,false);
		log.record({t,Kind::Attack,1,g.a.target,g.a.move});
		g.b.block=i%2==0;
		g.a.swing=.39f; g.sounds=0;
		g.strike(g.a,g.b,.02f);
		if(g.sounds&Clash) log.record({t+.2,Kind::Defence,2,g.a.target,int(g.b.guard)});
		if(g.sounds&Hit) log.record({t+.2,Kind::Contact,2,g.b.lastZone,int(g.b.hp)});
		// Terraces propagate the confirmed hit from the first row to
		// neighbouring tiers. Advance the audience over the exchange.
		for(int tick=0;tick<15;tick++){
			g.roundTime=float(t+.2+tick*.02);
			crowd.step(g,.02f,false);
			g.sounds=0;
			if(tick==14 && crowd.cheer>0)
				log.record({g.roundTime,Kind::Audience,0,-1,int(crowd.cheer*100)});
		}
	}
	g.b.topple(.92f);
	assert(g.b.trauma.falling());
	log.record({2.5,Kind::Fall,2,-1,g.b.trauma.sequence});
	return log;
}

int main() {
	Log empty;
	assert(empty.compare(Log{}).difference==Why::Equal && !empty.at(0));
	auto a=scenario(3411), b=scenario(3411);
	assert(a.size()>9 && a.compare(b).difference==Why::Equal);
	assert(a.compare(scenario(849)).difference==Why::Event);
	unsigned kinds=0;
	Log copy;
	const auto n=a.replay(0,3,[&](std::uint64_t i,const MatchEvent& e) {
		assert(i==copy.size()); kinds|=1u<<unsigned(e.kind);
		assert(copy.record(e));
	});
	assert(kinds==63 && n==a.size() && a.compare(copy).difference==Why::Equal);
	assert(!copy.record({.11,Kind::Contact}));
	assert(a.compare(empty).difference==Why::MissingRight);
	assert(empty.compare(a).difference==Why::MissingLeft);
	MatchTimeline<3> x,y;
	for(int i=0;i<11;++i) {
		assert(x.record({double(i),Kind::Attack,1,Arm,i}));
		assert(y.record({double(i),Kind::Attack,1,Arm,i>=9?99:i}));
	}
	auto diff=x.compare(y);
	assert(diff.truncated && diff.difference==Why::Event && diff.index==1 && diff.sequence==9);
	assert(x.at(0)->seconds==8 && !x.at(3) && x.dropped()==8);
	assert(x.replay(8,10,[](auto,auto){})==2);
	assert(x.compare(empty).difference==Why::LostHistory);
	x.reset(); y.reset();
	assert(!x.dropped() && !x.size());
	x.record({1,Kind::Attack}); x.record({1,Kind::Defence});
	y.record({1,Kind::Defence}); y.record({1,Kind::Attack});
	assert(x.compare(y,1).difference==Why::Event && x.compare(y).index==0);
	y.reset();
	y.record({1,Kind::Attack}); y.record({1+1./128,Kind::Defence});
	assert(x.compare(y,1./128).difference==Why::Equal);
	assert(x.compare(y,1./256).difference==Why::Time && x.compare(y).index==1);
	assert(!y.record({-1,Kind::Weather}));
	assert(x.replay(1,1,[](auto,auto){})==0);
	std::puts("MatchTimeline: six event types, fixed seed, order, truncation and first difference passed");
}
