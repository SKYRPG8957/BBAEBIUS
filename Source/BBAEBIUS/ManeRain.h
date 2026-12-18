#pragma once
#include "Duel.h"
#include <cmath>

namespace Sand {

// Rendering weights only. Air velocities use the horse's forward/right axes.
class ManeRain {
public:
	struct Air {
		float speed=0, windForward=0, windRight=0;
		float rain=0, snow=0, sun=0, cover=0, thaw=0;
	};
	struct Strand {
		float wet=0, powder=0, clump=0, sag=0, rebound=0;
		float trail=0, sway=0, trailRate=0, swayRate=0;
	};
	struct Coat { Strand root, tip, tail; };

	const Coat& state() const { return coat; }
	void reset() { coat={}; }

	const Coat& step(float dt,Air air) {
		if(!(dt>0)) return coat;
		// A long suspension cannot inject seconds of accumulated acceleration.
		dt=fminf(dt,.5f);
		const int slices=int(ceilf(dt*120.f-.00001f));
		const int steps=slices>0?slices:1;
		const float h=dt/steps;
		const float open=1-cap(air.cover);
		const float sun=cap(air.sun)*open;
		const float rain=cap(air.rain)*open, snow=cap(air.snow)*open;
		const float melt=.018f+.34f*cap(air.thaw)+.25f*sun+.15f*rain;
		const float windShield=.25f+.75f*open;
		const float trail=cap((cap(air.speed,0,30)-air.windForward*windShield)/19,-1,1);
		const float sway=cap(air.windRight*windShield/16,-1,1);
		const float flow=cap(sqrtf(sq(trail)+sq(sway)));
		const float dry=.034f+.145f*sun+.085f*flow;
		for(int i=0;i<steps;++i) {
			auto grow=[&](Strand& s,float exposure,float flexibility,float stiffness,float runoff) {
				float stored=s.powder+snow*h*.43f*exposure*(1-s.powder);
				const float melted=stored*melt*h;
				s.powder=cap(stored-melted-stored*.12f*flow*h);
				const float soak=(rain*.78f*exposure+runoff)*h+melted;
				s.wet=cap(s.wet+soak*(1-s.wet)-s.wet*dry*h*(.6f+.4f*exposure));
				const float weight=cap(.85f*s.wet+.56f*s.powder);
				s.clump+=(cap(.95f*s.wet+.28f*s.powder)-s.clump)*h*2.3f;
				s.sag+=(weight*(.42f+.58f*flexibility)-s.sag)*h*2;
				const float free=flexibility*(1-.63f*weight);
				s.rebound+=(free*(.27f+.73f*flow)-s.rebound)*h*4;
				const float damping=1.46f+.62f*weight;
				spring(s.trail,s.trailRate,trail*free*.78f,stiffness,damping,h);
				spring(s.sway,s.swayRate,sway*free*.78f,stiffness,damping,h);
			};
			grow(coat.root,.47f,.17f,15,0);
			grow(coat.tip,1,1,10,.08f*coat.root.wet);
			grow(coat.tail,.83f,.9f,7,0);
		}
		return coat;
	}

private:
	Coat coat{};
	static void spring(float& x,float& v,float target,float w,float damping,float dt) {
		const float a=cap(w*w*(target-x)-damping*w*v,-55,55);
		v=cap(v+dt*a,-6,6);
		x+=dt*v;
	}
};

} // namespace Sand
