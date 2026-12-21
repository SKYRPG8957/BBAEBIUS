#pragma once
#include "Duel.h"
#include <array>
#include <cmath>
#include <cstddef>

namespace Sand {

class ReinTension {
public:
	static constexpr std::size_t Points=21;
	struct Line { V hand{}, bit{}; float length=1; bool held=true; };
	struct Neck { V base{}, poll{}; float radius=0; };
	struct Rope {
		std::array<V,Points> points{};
		float path=0,tension=0,shortfall=0;
		bool visible=false,obstructed=false;
	};
	struct Pair { Rope left{},right{}; float pull=0; };

	void reset() { last={}; }
	const Pair& step(const Line& left,const Line& right,const Neck& neck,
	                 float headYaw,bool mounted,bool paused=false) {
		if(!mounted) { reset(); return last; }
		if(paused) return last;
		V side=dir(headYaw).right();
		const V axis=(neck.poll-neck.base).unit();
		side=side-axis*dot(side,axis);
		if(side.len()<.01f) side=cross(axis,fabsf(axis.z)<.9f?Up:V{1,0,0});
		side=side.unit();
		last.left=solve(left,neck,side*(-1));
		last.right=solve(right,neck,side);
		last.pull=last.right.tension-last.left.tension;
		return last;
	}

private:
	Pair last{};
	static V radial(V p,const Neck& neck) {
		const V axis=neck.poll-neck.base;
		const float u=cap(dot(p-neck.base,axis)/fmaxf(dot(axis,axis),1.e-10f));
		return p-(neck.base+axis*u);
	}

	// Solve a common lateral bow. Using the same smooth basis along the
	// line avoids kinks from projecting neighbouring points independently.
	static float plot(Rope& out,const Line& line,const Neck& neck,V side,float sag) {
		float bow=0;
		const float safe=neck.radius+.012f;
		for(std::size_t i=1;i+1<Points;++i) {
			const float t=float(i)/(Points-1), weight=4*t*(1-t);
			const V p=mix(line.hand,line.bit,t)-Up*(sag*weight);
			out.points[i]=p;
			if(neck.radius<=0) continue;
			const V fromAxis=radial(p,neck);
			const float along=dot(fromAxis,side);
			const V across=fromAxis-side*along;
			const float disc=safe*safe-dot(across,across);
			if(disc>0 && fromAxis.len()<safe)
				bow=fmaxf(bow,(sqrtf(disc)-along)/weight);
		}
		out.points.front()=line.hand; out.points.back()=line.bit;
		float length=0;
		for(std::size_t i=1;i<Points;++i) {
			const float t=float(i)/(Points-1);
			if(i+1<Points) out.points[i]=out.points[i]+side*(bow*4*t*(1-t));
			length+=(out.points[i]-out.points[i-1]).len();
		}
		return length;
	}

	static Rope solve(const Line& line,const Neck& neck,V side) {
		Rope out;
		if(!line.held) return out;
		out.visible=true;
		// A sharp head turn can align the lateral with the whole rein.
		// Preserve a component perpendicular to both chord and neck.
		V across=cross(neck.poll-neck.base,line.bit-line.hand);
		if(across.len()>.001f) {
			across=across.unit();
			const float bias=dot(radial(mix(line.hand,line.bit,.5f),neck),across);
			if((fabsf(bias)>.005f?bias:dot(side,across))<0) across=across*(-1);
			side=(across+side*.16f).unit();
		}
		const float available=fmaxf(0,line.length);
		const float routed=plot(out,line,neck,side,0);
		out.shortfall=fmaxf(0,routed-available);
		const float slack=(available-routed)/fmaxf(.05f,available);
		out.tension=routed<.0001f?0:cap((.085f-slack)/.16f);
		out.path=routed;
		if(available>routed+.0001f) {
			float lo=0, hi=available;
			for(int i=0;i<15;++i) {
				const float mid=(lo+hi)*.5f;
				if(plot(out,line,neck,side,mid)>available) hi=mid; else lo=mid;
			}
			out.path=plot(out,line,neck,side,lo);
		}
		if(neck.radius>0) {
			for(std::size_t i=0;i<Points;++i) {
				if(radial(out.points[i],neck).len()<neck.radius ||
				   (i && radial(mix(out.points[i-1],out.points[i],.5f),neck).len()<neck.radius))
					out.obstructed=true;
			}
		}
		return out;
	}
};

} // namespace Sand
