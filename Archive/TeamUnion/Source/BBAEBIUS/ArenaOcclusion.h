#pragma once
#include "Duel.h"
#include <array>
#include <cstddef>
#include <cmath>

namespace Sand {

class ArenaOcclusion {
public:
	static constexpr std::size_t Capacity=110;
	struct Block { V center{}, half{}; };
	struct Facade {
		V center{}, normal{1,0,0};
		float halfWidth=0, halfHeight=0;
		// Conservative rectangular bounds around the complete arch opening.
		float openingHalfWidth=0, openingHeight=0;
	};
	struct Camera {
		V eye{}, forward{1,0,0}, up=Up;
		float verticalFov=1.05f, aspect=16.f/9, farPlane=400;
	};
	enum class Lod { Hidden, Far, Medium, Close };
	struct Selection {
		std::array<Lod,Capacity> level{};
		std::size_t visible=0, planeTests=0;
	};

	// Conservative arc bound from the tangent and the second derivative.
	// angle is the centre of the sector; it may straddle zero.
	static Block ellipse(float rx,float ry,float angle,float halfAngle,
	                     float depth,float bottom,float top,float padding=.6f) {
		const V radial=dir(angle);
		const float a=fabsf(halfAngle), x=fabsf(radial.x), y=fabsf(radial.y);
		const float spread=fabsf(depth)+fmaxf(0,padding);
		return {{rx*radial.x,ry*radial.y,(bottom+top)*.5f},
		        {rx*(y*a+.5f*a*a)+spread,ry*(x*a+.5f*a*a)+spread,
		         fabsf(top-bottom)*.5f+fmaxf(0,padding)}};
	}

	void reset() { previous={}; }
	Selection select(const Camera& camera,const Block* blocks,std::size_t count,
	                 const Facade* faces=nullptr,std::size_t faceCount=0) {
		Selection out;
		const V front=camera.forward.len()>.001f?camera.forward.unit():V{1,0,0};
		V right=cross(camera.up,front);
		if(right.len()<.001f) right=cross(fabsf(front.z)<.9f?Up:V{1,0,0},front);
		right=right.unit();
		const V up=cross(front,right);
		const float y=tanf(cap(camera.verticalFov,.15f,2.9f)*.5f), x=y*cap(camera.aspect,.5f,4);
		const V planes[]={front,front*x+right,front*x-right,front*y+up,front*y-up};
		for(std::size_t i=0;blocks && i<count && i<Capacity;++i) {
			const auto& b=blocks[i];
			const V p=b.center-camera.eye;
			const float distance=V{fmaxf(0,fabsf(p.x)-b.half.x),fmaxf(0,fabsf(p.y)-b.half.y),
			                       fmaxf(0,fabsf(p.z)-b.half.z)}.len();
			if(distance>6) {
				bool skip=dot(p,front)-extent(b,front)>camera.farPlane;
				for(auto n:planes) if(dot(n,p)+extent(b,n)<-.05f) { skip=true; break; }
				if(skip) continue;
				for(std::size_t j=0;faces && j<faceCount;++j) {
					++out.planeTests;
					if(hidden(camera.eye,b,faces[j])) { skip=true; break; }
				}
				if(skip) continue;
			}
			const auto last=previous[i];
			const float close=last==Lod::Close?22:18;
			const float medium=last==Lod::Close || last==Lod::Medium?79:69;
			out.level[i]=distance<=close?Lod::Close:distance<=medium?Lod::Medium:Lod::Far;
			++out.visible;
		}
		previous=out.level;
		return out;
	}

private:
	std::array<Lod,Capacity> previous{};
	static float extent(const Block& b,V n) {
		return fabsf(n.x)*b.half.x+fabsf(n.y)*b.half.y+fabsf(n.z)*b.half.z;
	}
	static bool hidden(V eye,const Block& b,const Facade& wall) {
		V n={wall.normal.x,wall.normal.y,0};
		if(n.len()<.001f || wall.halfWidth<=0 || wall.halfHeight<=0) return false;
		n=n.unit();
		const V origin=eye-wall.center;
		if(dot(origin,n)>0) n=n*(-1);
		const float depth=-dot(origin,n);
		if(depth<.05f || dot(b.center-wall.center,n)<=extent(b,n)+.05f) return false;
		const V side=n.right();
		float lo=wall.halfWidth,hi=-lo,base=wall.halfHeight;
		for(int k=0;k<8;++k) {
			const V corner=b.center+V{(k&1)?b.half.x:-b.half.x,(k&2)?b.half.y:-b.half.y,
			                          (k&4)?b.half.z:-b.half.z};
			const V ray=corner-eye;
			const V hit=origin+ray*(depth/dot(ray,n));
			const float x=dot(hit,side);
			if(fabsf(x)>=wall.halfWidth-.05f || fabsf(hit.z)>=wall.halfHeight-.05f) return false;
			lo=fminf(lo,x); hi=fmaxf(hi,x); base=fminf(base,hit.z);
		}
		return wall.openingHalfWidth<=0 || wall.openingHeight<=0 ||
		       lo>wall.openingHalfWidth+.05f || hi< -wall.openingHalfWidth-.05f ||
		       base>wall.openingHeight-wall.halfHeight+.05f;
	}
};

} // namespace Sand
