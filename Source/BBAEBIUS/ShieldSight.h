#pragma once
#include "Duel.h"
#include <array>
#include <cmath>

namespace Sand {

class ShieldSight {
public:
	struct Capsule { V a{}, b{}; float radius=0; };
	struct Frame {
		V eye{}, forward{1,0,0}, up=Up;
		float horizontalFov=1.2f, aspect=16.f/9;
		V target{};
		float halfWidth=.25f, halfHeight=.67f;
		Capsule player{}, shield{}, horse{}, spear{};
		float leftRoom=.9f, rightRoom=.9f, liftRoom=.55f;
		bool rightShoulder=true, focus=true, manual=false, firstPerson=false;
	};
	enum class Mode { Tracking, Unlocked, Manual, FirstPerson, Behind, OffScreen };
	struct Result {
		Mode mode=Mode::Tracking;
		V offset{};
		float obscured=0, remaining=0, requested=0;
	};

	void reset() { side=rise=0; }
	Result step(const Frame& f,float dt) {
		Result out;
		if(f.firstPerson) {
			reset(); out.mode=Mode::FirstPerson; return out;
		}
		const Camera cam(f);
		const auto baseline=cam.measure(f,f.eye);
		out.obscured=baseline.ratio;
		const float left=cap(f.leftRoom,0,1), right=cap(f.rightRoom,0,1), high=cap(f.liftRoom,0,.7f);
		float x=0,z=0;
		if(!f.focus) out.mode=Mode::Unlocked;
		else if(f.manual) out.mode=Mode::Manual;
		else if(dot(f.target-f.eye,cam.front)<=.04f ||
		        (f.player.radius>0 && dot(f.target-mix(f.player.a,f.player.b,.5f),cam.front)<=0))
			out.mode=Mode::Behind;
		else if(!baseline.visible) out.mode=Mode::OffScreen;
		else if(baseline.ratio>.12f) {
			float best=baseline.ratio, distance=0;
			const float sign=f.rightShoulder?1.f:-1.f;
			// First prefer a clear view, then the shortest safe translation.
			for(int level=0;level<=7;++level) for(int k=0;k<=20;++k) {
				const float dx=sign*(k%2?1.f:-1.f)*float((k+1)/2)/10;
				const float dz=float(level)/10;
				if((k==0 && level==0) || dx< -left || dx>right || dz>high) continue;
				const float d2=dx*dx+dz*dz;
				if(best<=.12f && d2>=distance) continue;
				const auto test=cam.measure(f,f.eye+cam.right*dx+cam.up*dz);
				if(!test.visible) continue;
				const bool clear=test.ratio<=.12f;
				if(clear || (best>.12f && (test.ratio<best || (test.ratio==best && d2<distance)))) {
					best=test.ratio; distance=d2; x=dx; z=dz;
				}
			}
			out.requested=sqrtf(distance);
		}
		const float ease=1-expf(-cap(dt,0,1)*(out.requested>0?14.f:6.f));
		side=cap(side+(x-side)*ease,-left,right);
		rise=cap(rise+(z-rise)*ease,0,high);
		out.offset=cam.right*side+cam.up*rise;
		out.remaining=cam.measure(f,f.eye+out.offset).ratio;
		return out;
	}

private:
	float side=0,rise=0;
	struct View { bool visible; float ratio; };
	struct Camera {
		V front,right,up;
		float horizontal,vertical;
		explicit Camera(const Frame& f) {
			front=f.forward.len()>.001f?f.forward.unit():V{1,0,0};
			right=cross(f.up,front);
			if(right.len()<.001f) right=cross(fabsf(front.z)<.9f?Up:V{1,0,0},front);
			right=right.unit(); up=cross(front,right);
			horizontal=tanf(.5f*cap(f.horizontalFov,.2f,2.8f));
			vertical=horizontal/cap(f.aspect,.5f,4);
		}
		V project(V p,float depth) const { return {dot(p,right)/depth,dot(p,up)/depth,0}; }
		struct Shadow { V a{}, edge{}; float ra=0, rb=0, inverse=0; };
		Shadow shadow(Capsule c,V eye,float targetDepth) const {
			if(!(c.radius>0)) return {};
			V a=c.a-eye,b=c.b-eye;
			float x=dot(a,front), y=dot(b,front);
			if(x>y) { const V t=a; a=b; b=t; const float n=x; x=y; y=n; }
			if(y<.04f || x>=targetDepth) return {};
			if(x<.04f) { a=mix(a,b,(.04f-x)/(y-x)); x=.04f; }
			if(y>targetDepth) { b=mix(a,b,(targetDepth-x)/(y-x)); y=targetDepth; }
			V p=project(a,x),edge=project(b,y)-p;
			return {p,edge,c.radius/x,c.radius/y,1/fmaxf(1.e-10f,dot(edge,edge))};
		}
		View measure(const Frame& f,V eye) const {
			const V p=f.target-eye;
			const float depth=dot(p,front);
			if(depth<=.04f) return {false,0};
			const V center=project(p,depth);
			const float w=f.halfWidth/depth,h=f.halfHeight/depth;
			if(fabsf(center.x)+w>horizontal || fabsf(center.y)+h>vertical) return {false,0};
			const std::array<Shadow,4> shapes={shadow(f.player,eye,depth),shadow(f.shield,eye,depth),
				shadow(f.horse,eye,depth),shadow(f.spear,eye,depth)};
			int covered=0, total=0;
			for(int row=-5;row<=5;++row) for(int col=-3;col<=3;++col) {
				const float u=col/3.5f,v=row/5.5f;
				if(u*u+v*v>1) continue;
				++total;
				const V point=center+V{w*u,h*v,0};
				for(const auto& shape:shapes) if(shape.ra>0) {
					const V delta=point-shape.a;
					const float t=cap(dot(delta,shape.edge)*shape.inverse);
					const V gap=delta-shape.edge*t;
					if(dot(gap,gap)<=sq(shape.ra+(shape.rb-shape.ra)*t)) {
						++covered; break;
					}
				}
			}
			return {true,float(covered)/total};
		}
	};
};

} // namespace Sand
