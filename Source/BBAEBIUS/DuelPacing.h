#pragma once
#include "Fighter.h"
#include <cmath>

namespace Sand {

// Estimates options for the opponent (Game::b) from completed simulation ticks.
class DuelPacing {
public:
	struct Exchange {
		bool dealt=false, received=false, blocked=false;
		bool missed=false, opponentMissed=false;
	};
	struct Weights {
		float pressure=0, space=0, reenter=0;
		float closing=0, lull=0;
	};

	void reset() { *this=DuelPacing{}; }
	template<class Match> Weights step(const Match& g,unsigned attempt,float dt,Exchange events) {
		if(g.phase!=Fight || g.a.hp<=0 || g.b.hp<=0 || g.b.headLost) {
			reset(); return {};
		}
		if(!started || run!=attempt || level!=g.level || g.roundTime<lastTime) {
			reset(); started=true;
			run=attempt; level=g.level; previous=g.distance();
		}
		lastTime=g.roundTime;
		if(!(dt>0)) return result;
		const float range=g.distance();
		const float slope=cap((previous-range)/dt,-18,18);
		previous=range;
		closing+=(slope-closing)*(1-expf(-dt*6));
		const float fade=expf(-dt*.86f);
		advantage=cap(advantage*fade+.45f*(float(events.dealt)-float(events.received)),-1,1);
		miss=cap(miss*fade+.48f*events.missed);
		open=cap(open*fade+.52f*events.opponentMissed);
		guards=cap(guards*expf(-dt*.52f)+.32f*events.blocked);
		// Blocking or swinging at empty space must not reset the standoff.
		if(events.dealt || events.received) quiet=0;
		else quiet=fminf(12,quiet+dt);
		const float difficulty=g.veteran?1.f:0.f;
		const float stalled=cap((quiet-(3.2f-difficulty))/(4-difficulty));
		const float tired=fatigue(g.b), theirFatigue=fatigue(g.a);
		const float edge=cap(.48f*advantage+.45f*(health(g.b)-health(g.a))+
		                     .37f*(theirFatigue-tired)+.2f*(g.b.guard-g.a.guard)*.01f,-1,1);
		const float distant=cap((range-2.15f)/4.5f);
		const float approach=cap(closing/4), escaping=cap(-closing/4);
		float pressure=.44f+.42f*edge+.32f*theirFatigue+.47f*open+.22f*difficulty+
		               .46f*guards+.51f*stalled-.28f*miss;
		pressure=fmaxf(.06f,pressure)*(1-.76f*distant);
		float space=.29f-.33f*edge+.44f*tired+.56f*miss+.19f*approach;
		space=fmaxf(.04f,space)*(1-.8f*distant)*(1-.84f*stalled)*(1-.45f*guards);
		const float reenter=.12f+distant*(1+.17f*difficulty)+.38f*escaping+
		                    (.39f+.25f*difficulty)*stalled+.22f*guards;
		const float sum=pressure+space+reenter;
		result={pressure/sum,space/sum,reenter/sum,closing,quiet};
		return result;
	}

private:
	Weights result{};
	bool started=false;
	unsigned run=0;
	int level=0;
	float previous=0,lastTime=0,closing=0,advantage=0,miss=0,open=0,guards=0,quiet=0;
	static float health(const Fighter& f) { return cap(f.hp/fmaxf(1,f.maxHp)); }
	static float fatigue(const Fighter& f) {
		return cap(.55f*f.trauma.fatigue+.65f*(1-cap(f.breath*.01f))+.12f*(f.winded>0));
	}
};

} // namespace Sand
