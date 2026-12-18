#pragma once
#include "Duel.h"
#include <array>
#include <cmath>
#include <cstddef>

namespace Sand {

class CapeShelter {
public:
	static constexpr std::size_t Rows=7, Columns=5, Count=Rows*Columns;
	using Samples=std::array<V,Count>;
	struct Capsule { V a{}, b{}; float radius=0; };
	struct Input {
		V left{},right{},back{-1,0,0};
		Samples authored{};
		Capsule torso{},shield{},saddle{};
		bool mounted=false;
		float wet=0;
	};
	struct Result {
		Samples points{},delta{};
		float damping=0,initialDepth=0,finalDepth=0,pinDepth=0;
	};

	void reset() { *this=CapeShelter{}; }
	const Result& step(float dt,const Input& in) {
		if(ready && !(dt>0)) return last;
		const float wet=cap(in.wet);
		const V center=mix(in.left,in.right,.5f);
		V back={in.back.x,in.back.y,0};
		back=back.len()>.001f?back.unit():V{-1,0,0};
		const bool snap=!ready || dt>.25f || (center-previous).len()>2;
		const std::array<Capsule,3> bodies={in.torso,in.shield,in.mounted?in.saddle:Capsule{}};
		last.damping=7+14*wet;
		last.initialDepth=last.finalDepth=last.pinDepth=0;
		for(std::size_t i=0;i<Count;++i) {
			const float u=float(i%Columns)/(Columns-1), v=float(i/Columns)/(Rows-1);
			V p=in.authored[i];
			if(i<Columns) {
				p=mix(in.left,in.right,u);
				last.pinDepth=fmaxf(last.pinDepth,depth(p,bodies));
			} else {
				// Transport the previous correction in the shoulder yaw frame.
				const float retain=snap?0:expf(-last.damping*dt);
				p=p+back*(memory[i]*retain)-Up*(.055f*wet*v*v);
				last.initialDepth=fmaxf(last.initialDepth,depth(p,bodies));
				// Moving along one ray can exit each convex body at most once.
				for(int pass=0;pass<3;++pass) {
					bool moved=false;
					for(const auto& shape:bodies) {
						if(shape.radius<=0 || gap(p,shape)>=0) continue;
						float lo=0, hi=(shape.b-shape.a).len()+2*shape.radius+.06f;
						for(int j=0;j<16;++j) {
							const float t=(lo+hi)*.5f;
							if(gap(p+back*t,shape)<0) lo=t; else hi=t;
						}
						p=p+back*(hi+.0001f);
						moved=true;
					}
					if(!moved) break;
				}
				last.finalDepth=fmaxf(last.finalDepth,depth(p,bodies));
			}
			last.points[i]=p;
			last.delta[i]=p-in.authored[i];
			// Only persistent collision clearance is carried, not the wet sag.
			memory[i]=cap(dot(last.delta[i],back),0,.65f);
		}
		previous=center; ready=true;
		return last;
	}

private:
	Result last{};
	std::array<float,Count> memory{};
	V previous{};
	bool ready=false;

	static float gap(V p,const Capsule& body) {
		const V axis=body.b-body.a;
		const float t=cap(dot(p-body.a,axis)/fmaxf(dot(axis,axis),1.e-10f));
		return (p-(body.a+axis*t)).len()-body.radius-.012f;
	}
	static float depth(V p,const std::array<Capsule,3>& bodies) {
		float d=0;
		for(const auto& shape:bodies) if(shape.radius>0) d=fmaxf(d,-gap(p,shape));
		return d;
	}
};

} // namespace Sand
