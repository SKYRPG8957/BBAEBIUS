#pragma once
#include "Fighter.h"
#include <cmath>

namespace Sand {

// One instance per unordered pair of touching colliders.
class SteelContact {
public:
	enum class Part { Sword, Spear, Rim, Armour };
	enum class Surface { Steel, Bronze, Wood, Hide };
	struct Side { Part part; Surface surface; V velocity; };
	struct Response {
		bool onset=false;
		V point{}, slideDirection{}, deflection{};
		float slide=0, bounce=0, vibration=0, sparks=0, hitSound=0, scrapeSound=0;
	};

	void reset() { *this=SteelContact{}; }

	// Also tick gaps between contacts, so brief solver jitter cannot retrigger a hit.
	Response separated(float dt) {
		elapse(dt);
		gap+=cap(dt,0,1);
		Response out;
		out.vibration=ring;
		return out;
	}

	// Normal points from B towards A. Each velocity is evaluated at the contact.
	Response touch(float dt,V point,V normal,Side a,Side b,float rain) {
		if(normal.len()<.0001f) return separated(dt);
		elapse(dt);
		Response out;
		out.vibration=ring;
		out.point=point;
		const V n=normal.unit(), relative=a.velocity-b.velocity;
		const float along=dot(relative,n);
		if(along>.02f) {
			gap+=cap(dt,0,1);
			return out;
		}
		const V tangent=relative-n*along;
		const float wet=cap(rain), closing=cap(-along/10), speed=cap(tangent.len()/9);
		const float hard=sqrtf(hardness(a.surface)*hardness(b.surface));
		const float edge=.5f*(shape(a.part)+shape(b.part));
		const bool metal=metallic(a.surface) && metallic(b.surface);
		out.slideDirection=tangent.unit();
		out.slide=cap(speed*(.62f+.26f*hard+.12f*wet)*(1-.42f*closing));
		out.scrapeSound=out.slide*(.28f+.52f*hard)*(1-.6f*wet);
		const float load=cap(.93f*closing+.27f*speed);
		const bool strike=closing>.018f || (speed>.06f && along<-.005f);
		if(strike && gap>=.045f) {
			out.onset=true;
			out.bounce=closing*hard*(1-.31f*speed)*(1-.12f*wet);
			out.deflection=n*out.bounce;
			out.hitSound=load*(.46f+.54f*hard)*(1-.29f*wet);
			if(metal) out.sparks=cap((load-.1f)*edge*(.43f+speed))*(1-.88f*wet);
			ring=fmaxf(ring,load*hard*edge*(1-.24f*wet));
			out.vibration=ring;
			gap=0;
		} else if(gap<.045f) gap=0;
		return out;
	}

private:
	float gap=1, ring=0;
	void elapse(float dt) {
		ring*=expf(-cap(dt,0,1)*24);
		if(ring<.0001f) ring=0;
	}
	static bool metallic(Surface s) { return s==Surface::Steel || s==Surface::Bronze; }
	static float hardness(Surface s) {
		switch(s) {
			case Surface::Steel: return 1;
			case Surface::Bronze: return .81f;
			case Surface::Wood: return .32f;
			case Surface::Hide: return .12f;
		}
		return 0;
	}
	static float shape(Part p) {
		switch(p) {
			case Part::Sword: return 1;
			case Part::Spear: return .91f;
			case Part::Rim: return .84f;
			case Part::Armour: return .67f;
		}
		return 0;
	}
};

} // namespace Sand
