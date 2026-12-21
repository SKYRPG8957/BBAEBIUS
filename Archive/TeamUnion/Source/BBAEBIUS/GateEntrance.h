#pragma once
#include "Duel.h"
#include <cmath>

namespace Sand {

class GateEntrance {
public:
	enum class Stage { Playing, Opening, Introduction, Reaction, Entering, Closing };
	struct Frame {
		Stage stage=Stage::Playing;
		float gateA=0, gateB=0, cameraPhase=0;
		V a{}, b{};
		bool mountedA=false,mountedB=false;
		bool camera=false, controls=true, start=false, consumed=false;
		double playSeconds=0;
	};

	// Serial is a new, increasing attempt number even on a retry of the same level.
	bool begin(unsigned serial,const Game& g,V doorA,V doorB,bool skipHeld=false) {
		if(g.phase!=Fight || g.roundTime>0 || (known && serial<=attempt)) return false;
		known=true; attempt=serial;
		elapsed=0; held=skipHeld;
		fromA=doorA; fromB=doorB;
		toA=g.a.p; toB=g.b.p;
		frame={};
		frame.mountedA=g.a.mounted; frame.mountedB=g.b.mounted;
		// Smoothstep peaks at 1.5 times its average speed.
		travel=fmax(.96,fmax(1.5*(toA-fromA).len()/(frame.mountedA?6.:3.2),
		                     1.5*(toB-fromB).len()/(frame.mountedB?6.:3.2)));
		total=Entry+travel+Close;
		active=true;
		sample();
		return true;
	}

	const Frame& state() const { return frame; }
	double duration() const { return total; }
	void cancel() { active=false; frame={}; }

	Frame step(double dt,bool skip,bool paused=false) {
		frame.start=frame.consumed=false;
		frame.playSeconds=0;
		const bool pressed=skip && !held;
		held=skip;
		if(paused) return frame;
		if(!(dt>0)) dt=0;
		if(!active) { frame.playSeconds=dt; return frame; }
		frame.consumed=skip;
		if(pressed || elapsed+dt>=total-1.e-8) {
			frame.playSeconds=pressed?0:fmax(0.,elapsed+dt-total);
			elapsed=total; active=false;
			frame.stage=Stage::Playing;
			frame.gateA=frame.gateB=0;
			frame.a=toA; frame.b=toB;
			frame.controls=frame.start=true;
			frame.camera=false; frame.cameraPhase=1;
			return frame;
		}
		elapsed+=dt;
		sample();
		return frame;
	}

private:
	static constexpr double Open=.44, Intro=.77, Entry=.98, Close=.41;
	Frame frame{};
	unsigned attempt=0;
	bool known=false, active=false, held=false;
	V fromA{}, fromB{}, toA{}, toB{};
	double elapsed=0, travel=0, total=0;
	static float ease(double unit) {
		const float t=cap(float(unit));
		return t*t*(3-2*t);
	}
	void sample() {
		frame.stage=elapsed<Open?Stage::Opening:elapsed<Intro?Stage::Introduction:
		            elapsed<Entry?Stage::Reaction:elapsed<Entry+travel?Stage::Entering:Stage::Closing;
		const double closing=(elapsed-Entry-travel)/Close;
		frame.gateA=ease(elapsed/Open)*(1-ease(closing));
		frame.gateB=ease((elapsed-.04)/(Open-.04))*(1-ease(closing));
		const float u=ease((elapsed-Entry)/travel);
		frame.a=mix(fromA,toA,u); frame.b=mix(fromB,toB,u);
		frame.cameraPhase=float(elapsed/total);
		frame.camera=true; frame.controls=false;
	}
};

} // namespace Sand
