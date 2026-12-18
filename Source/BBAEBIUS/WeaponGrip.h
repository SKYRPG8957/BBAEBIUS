#pragma once
#include "Duel.h"
#include <cmath>

namespace Sand {

class WeaponGrip {
public:
	struct Arm {
		V shoulder{}, elbow{}, wrist{}, palmOffset{};
		float width=.09f;
		bool available=true;
	};
	struct Handle {
		V butt{}, front{};
		float fore=.28f, rear=.08f;
		bool leftForward=true, twoHands=true;
	};
	struct Limits {
		float clavicle=.04f, shoulderTurn=1.72f;
		float minFlex=.12f, maxFlex=2.52f;
	};
	struct Hand {
		Arm pose{};
		V target{};
		float error=0;
		bool assigned=false;
	};
	struct Pose { Hand left, right; };

	static Pose solve(const Arm& left,const Arm& right,Handle handle,float weight) {
		return solve(left,right,handle,weight,Limits{});
	}
	static Pose solve(const Arm& left,const Arm& right,Handle handle,float weight,Limits limits) {
		Pose result{{left},{right}};
		V axis=handle.front-handle.butt;
		const float length=axis.len();
		weight=cap(weight);
		if(length<.001f || !weight) return result;
		axis=axis.unit();
		Hand& lead=handle.leftForward?result.left:result.right;
		Hand& rear=handle.leftForward?result.right:result.left;
		const Arm& first=handle.leftForward?left:right;
		const Arm& second=handle.leftForward?right:left;
		const float a=fmaxf(.01f,first.width*.5f), b=fmaxf(.01f,second.width*.5f);
		if(!valid(first) || length<2*a) return result;
		const float spacing=a+b+.012f;
		const bool pair=handle.twoHands && valid(second) && length>=a+spacing+b;
		float fore=cap(handle.fore,a,length-a), back=cap(handle.rear,b,fmaxf(b,length-b));
		if(pair && fore-back<spacing) {
			back=cap((fore+back-spacing)*.5f,b,length-a-spacing);
			fore=back+spacing;
		}
		lead=reach(first,handle.butt+axis*fore,weight,limits,handle.leftForward);
		if(pair) {
			const auto support=reach(second,handle.butt+axis*back,weight,limits,!handle.leftForward);
			const V p=lead.pose.wrist+first.palmOffset, q=support.pose.wrist+second.palmOffset;
			if((p-q).len()>=a+b) rear=support;
		}
		return result;
	}

private:
	static bool valid(const Arm& a) {
		return a.available && (a.elbow-a.shoulder).len()>.01f && (a.wrist-a.elbow).len()>.01f;
	}
	static V rotate(V v,V axis,float angle) {
		const float c=cosf(angle);
		return v*c+cross(axis,v)*sinf(angle)+axis*(dot(axis,v)*(1-c));
	}
	static Hand reach(const Arm& arm,V target,float weight,Limits limits,bool left) {
		const V upper=arm.elbow-arm.shoulder, lower=arm.wrist-arm.elbow;
		const float a=upper.len(), b=lower.len();
		const V goal=mix(arm.wrist,target-arm.palmOffset,weight);
		const V raw=goal-arm.shoulder;
		V aim=raw.len()>.0001f?raw.unit():(arm.wrist-arm.shoulder).unit();
		if(aim.len()<.5f) aim=upper.unit();
		const float flexMin=cap(limits.minFlex,.02f,3.f), flexMax=cap(limits.maxFlex,flexMin,3.1f);
		const auto extent=[&](float angle) { return sqrtf(a*a+b*b+2*a*b*cosf(angle)); };
		const float nearD=extent(flexMax), farD=extent(flexMin);
		const float shift=cap(raw.len()-cap(raw.len(),nearD,farD),
		                      -fabsf(limits.clavicle)*weight,fabsf(limits.clavicle)*weight);
		const V shoulder=arm.shoulder+aim*shift;
		const float d=cap(raw.len()-shift,nearD,farD);
		const float along=(a*a+d*d-b*b)/(2*d);
		V pole=upper-aim*dot(upper,aim);
		if(pole.len()<.0005f) {
			const V guide={0,left?-1.f:1.f,-1};
			pole=guide-aim*dot(guide,aim);
			if(pole.len()<.0005f) pole=V{1,0,0}-aim*aim.x;
		}
		V bend=aim*along+pole.unit()*sqrtf(fmaxf(0,a*a-along*along));
		V reachVector=aim*d;
		// Rotate both segments together to keep elbow flexion intact.
		const V original=upper.unit(), proposed=bend.unit();
		const V normal=cross(proposed,original);
		const float turn=atan2f(normal.len(),dot(original,proposed));
		const float extra=turn-cap(limits.shoulderTurn,0,3.141593f);
		if(extra>0) {
			V axis=normal.len()>.0001f?normal.unit():cross(proposed,fabsf(proposed.z)<.8f?Up:V{1,0,0}).unit();
			bend=rotate(bend,axis,extra);
			reachVector=rotate(reachVector,axis,extra);
		}
		Arm solved=arm;
		solved.shoulder=shoulder;
		solved.elbow=shoulder+bend;
		solved.wrist=shoulder+reachVector;
		return {solved,target,(solved.wrist+arm.palmOffset-target).len(),true};
	}
};

} // namespace Sand
