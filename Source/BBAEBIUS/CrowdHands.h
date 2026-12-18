#pragma once
#include "Duel.h"
#include <cmath>

namespace Sand {

class CrowdHands {
public:
	enum class Gesture { Rest, Clap, Jeer };
	struct Arm {
		V shoulder{},wrist{};
		float length=.58f, width=.09f;
		bool occupied=false;
	};
	struct Input {
		Arm left{},right{};
		V forward{1,0,0}, mouth{};
		float ceiling=1000;
		Gesture gesture=Gesture::Rest;
	};
	struct Pose {
		V left{},right{};
		float phase=0, gap=0;
		bool paired=false, atMouth=false;
		unsigned sounds=0;
	};

	explicit CrowdHands(unsigned seat) { reset(seat); }
	void reset(unsigned seat) {
		Dice d{seat*2654435761u+293u};
		phase=d.roll(); cadence=1.82+.88*d.roll();
	}

	Pose step(const Input& in,float dt,float enthusiasm) {
		const double cycles=dt>0 && dt<=10 && in.gesture==Gesture::Clap?
			dt*cadence*(.65+.45*cap(enthusiasm)):0;
		const double next=phase+cycles;
		const auto contacts=unsigned(std::floor(next));
		phase=next-contacts;
		Pose pose=sample(in,float(phase));
		if(contacts && pose.paired && sample(in,0).paired) pose.sounds=contacts;
		return pose;
	}

	// Wrist targets in model space. The inside face of each palm is half a
	// hand width toward the opposite wrist.
	static Pose sample(const Input& in,float phase) {
		const Arm& l=in.left; const Arm& r=in.right;
		Pose out{l.wrist,r.wrist};
		out.phase=phase-std::floor(phase);
		const V span=r.shoulder-l.shoulder;
		V side={span.x,span.y,0};
		side=side.len()>.001f?side.unit():V{0,1,0};
		const V front=cross(side,Up)*(dot(cross(side,Up),in.forward)<0?-1.f:1.f);
		const float a=fmaxf(.01f,l.width*.5f), b=fmaxf(.01f,r.width*.5f);
		const float ceiling=in.ceiling-fmaxf(a,b);
		if(in.gesture==Gesture::Jeer) {
			auto cup=[&](const Arm& arm,float sign,float radius) {
				if(arm.occupied) return arm.wrist;
				V target=in.mouth+side*(sign*(.064f+radius))+front*.032f;
				target.z=fminf(ceiling,target.z);
				return within(arm.shoulder,target,fmaxf(0,arm.length));
			};
			out.left=cup(l,-1,a); out.right=cup(r,1,b);
			out.atMouth=(!l.occupied && (out.left-in.mouth).len()<.18f) ||
			            (!r.occupied && (out.right-in.mouth).len()<.18f);
		} else if(in.gesture==Gesture::Clap && !l.occupied && !r.occupied &&
		          l.length>.01f && r.length>.01f) {
			const float open=.16f*sq(sinf(out.phase*Tau*.5f));
			const V dl=side*(a+open), dr=side*(b+open);
			// Intersect both reach spheres in the shared palm-contact frame.
			const V left=l.shoulder+dl, right=r.shoulder-dr;
			const float armA=l.length*.99f, armB=r.length*.99f;
			V center=mix(l.wrist,r.wrist,.5f);
			center=mix(center,mix(l.shoulder,r.shoulder,.5f)+front*.42f+Up*.04f,.7f);
			for(int k=0;k<12;++k) {
				center=within(left,center,armA);
				center=within(right,center,armB);
				center.z=fminf(ceiling,center.z);
			}
			if((center-left).len()<=armA+.0001f && (center-right).len()<=armB+.0001f) {
				out.left=center-dl; out.right=center+dr;
				out.paired=true;
			}
		}
		out.gap=(out.right-out.left).len()-a-b;
		return out;
	}

private:
	double phase=0,cadence=0;
	static V within(V root,V target,float length) {
		V d=target-root;
		return d.len()>length?root+d.unit()*length:target;
	}
};

} // namespace Sand
