#pragma once
#include "Duel.h"
#include <cmath>

namespace Sand {

class CombatBreath {
public:
	struct Pose {
		float phase=0, frequency=0;
		float expansion=0, leftLift=0, rightLift=0;
		unsigned exhales=0;
		bool held=false, interrupted=false;
	};

	void reset() { *this=CombatBreath{}; }

	Pose step(const Fighter& f,double dt,float exchange,bool impact=false) {
		if(f.hp<=0 || f.headLost || (f.breath<=0 && f.lung>0) || f.trauma.ending!=Condition::Active) {
			reset();
			return {};
		}
		pose.exhales=0; pose.interrupted=false;
		if(f.severed) pose.leftLift=0;
		if(f.rightArmLost) pose.rightLift=0;
		if(!(dt>0 && dt<=60)) return pose;
		const bool brace=f.held!=0 || f.swing>0 || f.parry>0;
		const bool struck=impact || f.flash>flash+.0001f;
		if(struck) {
			hold=.17;
			pressure=.78;
			pose.interrupted=true;
		} else if(brace && !braced && !hold) hold=.105;
		braced=brace;
		flash=f.flash;
		const double pause=fmin(hold,dt);
		hold-=pause;
		pose.held=hold>0;

		const float run=cap(f.speed/(f.mounted?Game::Gallop:6.44f))*(f.mounted?.49f:1);
		const float fatigue=cap(.55f*f.trauma.fatigue+.72f*(1-f.breath*.01f));
		const float strain=cap(f.lung/9);
		const double target=cap(.87f*run+.36f*cap(exchange)+.19f*brace+.42f*fatigue+.21f*strain);
		const double rate=target>effort?1.35:.32;
		const double old=effort;
		const double atResume=target+(old-target)*std::exp(-rate*pause);
		effort=target+(old-target)*std::exp(-rate*dt);
		const double active=dt-pause;
		// Integrate the exponential exactly over the part outside a breath hold.
		const double integral=target*active+(atResume-effort)/rate;
		const double base=.225+.10*fatigue+.09*strain+.20*f.exhaustion();
		const double next=phase+base*active+.58*integral;
		constexpr double release=.42;
		pose.exhales=unsigned(std::floor(next-release)-std::floor(phase-release));
		phase=next-std::floor(next);
		pressure*=std::exp(-dt*6.5);
		pose.phase=float(phase);
		pose.frequency=float(base+.58*effort);
		const double t=phase<release?phase/release:(1-phase)/(1-release);
		const double wave=.5-.5*std::cos(t*3.141592653589793);
		const float scale=float((1-.55*strain)*(1-pressure));
		pose.expansion=float((.006+.019*effort)*wave)*scale;
		pose.rightLift=float((.002+.014*effort)*wave*wave)*scale;
		pose.leftLift=f.severed?0:pose.rightLift;
		if(f.rightArmLost) pose.rightLift=0;
		return pose;
	}

private:
	Pose pose{};
	double phase=0, effort=0, hold=0, pressure=0;
	float flash=0;
	bool braced=false;
};

} // namespace Sand
