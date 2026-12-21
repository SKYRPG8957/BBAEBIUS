#pragma once
#include "Fighter.h"
#include <cstddef>
#include <cmath>

namespace Sand {

class FallMomentum {
public:
	struct Blade { V grip, tip; };
	struct Axis { V a, b; };
	struct Capsule {
		Axis from, to;
		float radius;
		unsigned actor, part;
		bool alreadyTouched=false;
	};
	struct Hit {
		bool found=false;
		unsigned actor=0, part=0;
		float seconds=0, speed=0;
		V point{}, relative{}, normal{};
		float along=0;
	};
	struct Result { Hit other{}, self{}, repeated{}; };

	static Result first(Blade from,Blade to,float thickness,float dt,unsigned owner,
	                    const Capsule* bodies,std::size_t count) {
		Result result;
		if(!bodies || !(dt>0 && dt<=.25f) || !(thickness>=0)) return result;
		const Arc arc(from,to);
		if(arc.length<=.0001f || arc.length+arc.stretch<=.0001f ||
		   arc.shift.len()+arc.curve<dt*.01f) return result;
		for(std::size_t i=0;i<count;++i) {
			const auto& body=bodies[i];
			if(!(body.radius>0)) continue;
			Hit h=contact(arc,thickness,dt,body);
			if(!h.found) continue;
			Hit& best=body.alreadyTouched?result.repeated:body.actor==owner?result.self:result.other;
			const bool tie=best.found && fabsf(h.seconds-best.seconds)<=.000001f;
			if(!best.found || (!tie && h.seconds<best.seconds) ||
			   (tie && (h.actor<best.actor || (h.actor==best.actor && h.part<best.part)))) best=h;
		}
		return result;
	}

private:
	struct Arc {
		V start, shift, forward, tangent;
		float length, stretch, angle, curve;
		Arc(Blade a,Blade b) {
			start=a.grip; shift=b.grip-start;
			V left=a.tip-a.grip, right=b.tip-b.grip;
			length=left.len(); stretch=right.len()-length;
			forward=left.unit();
			V end=right.unit();
			V axis=cross(forward,end);
			angle=atan2f(axis.len(),dot(forward,end));
			if(axis.len()<.00001f) axis=cross(forward,fabsf(forward.z)<.8f?Up:V{1,0,0});
			tangent=cross(axis*(1/fmaxf(axis.len(),.000001f)),forward);
			curve=fabsf(stretch)+angle*fmaxf(length,right.len());
		}
	};

	// Closest points on finite segments, including parallel and point capsules.
	static void nearest(V edge,V body,V offset,float& u,float& v) {
		const float a=dot(edge,edge), e=dot(body,body), b=dot(edge,body);
		const float c=dot(edge,offset), f=dot(body,offset);
		const float det=a*e-b*b;
		if(e<1.e-12f) {
			u=cap(-c/a); v=0; return;
		}
		u=det>1.e-6f*a*e?cap((b*f-c*e)/det):0;
		v=cap((b*u+f)/e);
		u=cap((b*v-c)/a);
	}

	static Hit contact(const Arc& arc,float radius,float dt,const Capsule& body) {
		const V da=body.to.a-body.from.a, db=body.to.b-body.from.b;
		// Every point pair closes by at most this much per unit frame time.
		const float bound=fmaxf((arc.shift-da).len(),(arc.shift-db).len())+arc.curve;
		float t=0;
		for(int i=0;i<256;++i) {
			const V base=arc.start+arc.shift*t;
			const float s=sinf(arc.angle*t), c=cosf(arc.angle*t);
			const V direction=arc.forward*c+arc.tangent*s;
			const float length=arc.length+arc.stretch*t;
			const V edge=direction*length;
			const V a=body.from.a+da*t, axis=body.from.b+db*t-a;
			float u=0,v=0;
			nearest(edge,axis,base-a,u,v);
			const V onEdge=base+edge*u, delta=onEdge-(a+axis*v);
			const float gap=delta.len()-body.radius-radius;
			if(gap<=.00002f) {
				const V turn=(arc.tangent*c-arc.forward*s)*(arc.angle*length);
				const V relative=(arc.shift+(direction*arc.stretch+turn)*u-mix(da,db,v))*(1/dt);
				if(relative.len()<.01f) return {};
				return {true,body.actor,body.part,t*dt,relative.len(),onEdge-delta.unit()*radius,relative,delta.unit(),u};
			}
			if(bound<=0 || gap>bound*(1-t)+.00002f || t>=1) break;
			// A nearly tangential pass can have a large total displacement
			// but close the separating plane very slowly. Bound that motion too.
			const V n=delta.unit();
			const float plane=dot(base-a,n)+fminf(0,dot(edge,n))-fmaxf(0,dot(axis,n))
				-body.radius-radius;
			const V rate=(arc.tangent*c-arc.forward*s)*(arc.angle*length)+direction*arc.stretch;
			const float closing=fmaxf(0,fmaxf(dot(da-arc.shift,n),dot(db-arc.shift,n))
				-fminf(0,dot(rate,n)));
			const float acceleration=arc.angle*(arc.curve+fabsf(arc.stretch));
			float step=gap/bound;
			if(plane>0) {
				const float denom=closing+sqrtf(closing*closing+2*acceleration*plane);
				if(denom<=0) break;
				step=fmaxf(step,2*plane/denom);
			}
			t=fminf(1,t+step);
		}
		return {};
	}
};

} // namespace Sand
