#pragma once
#include "Climate.h"
#include <cmath>

namespace Sand {

// Local visual envelope over Climate's existing rain and snow channels.
class StormPath {
public:
	struct Eaves {
		float innerX=122, innerY=122, width=20, height=14, feather=1.5f;
	};
	struct Sample {
		float rain=0, sleet=0, snow=0, clear=1, cover=0;
	};

	explicit StormPath(unsigned seed,V direction={1,0,0}) { reset(seed,direction); }

	void reset(unsigned seed,V direction) {
		direction.z=0;
		forward=direction.len()>.001f?direction.unit():V{1,0,0};
		Dice d{seed*2654435761u+731u};
		x=-190+32*d.roll();
		y=30*d.roll()-15;
		width=72+28*d.roll();
		phase=Tau*d.roll();
	}

	// Aim a newly arriving storm at a point without changing its width or seed.
	void centre(V point,float lead=0) {
		y=wrap(dot(point,forward.right()));
		x=wrap(dot(point,forward)-9*std::sin(phase)-lead);
	}

	// Advect in a fixed coordinate frame. Turning wind moves the band without
	// rotating its accumulated displacement about the centre of the arena.
	void advance(double seconds,V wind) {
		if(!(seconds>0) || !std::isfinite(seconds)) return;
		x=wrap(x+wrap(seconds*dot(wind,forward)));
		y=wrap(y+wrap(seconds*dot(wind,forward.right())));
	}

	Sample sample(V position,const Climate& climate) const {
		return sample(position,climate,Eaves{});
	}
	Sample sample(V position,const Climate& climate,Eaves roof) const {
		const double u=wrap(dot(position,forward)-x);
		const double v=wrap(dot(position,forward.right())-y);
		const double bend=9*std::sin(v*.04+phase);
		const float along=float(std::fabs(u-bend));
		const float across=float(std::fabs(v));
		const float band=(1-smooth(width*.25f,width,along))*(1-smooth(55,210,across));
		const float cover=shelter(position,roof);
		const float rain=cap(climate.rain), snow=cap(climate.snow);
		const float total=rain+snow;
		const float amount=cap(total)*band*(1-cover);
		const float cold=total>0?snow/total:0;
		const float sleet=cap(4*cold*(1-cold));
		const float singlePhase=amount*(1-sleet);
		return {singlePhase*(1-cold),amount*sleet,singlePhase*cold,1-amount,cover};
	}

private:
	V forward{};
	double x=0, y=0;
	float width=0, phase=0;
	static double wrap(double v) { return std::remainder(v,640.); }
	static float smooth(float a,float b,float x) {
		const float t=cap((x-a)/(b-a));
		return t*t*(3-2*t);
	}
	static float shelter(V p,Eaves e) {
		if(e.width<=0 || e.innerX<=0 || e.innerY<=0) return 0;
		const float distance=sqrtf(sq(p.x/e.innerX)+sq(p.y/e.innerY));
		const float metres=(distance-1)*fminf(e.innerX,e.innerY);
		const float f=fmaxf(.01f,e.feather);
		return smooth(-f,f,metres)*(1-smooth(e.width-f,e.width+f,metres))*
		       (1-smooth(e.height-f,e.height,p.z));
	}
};

} // namespace Sand
