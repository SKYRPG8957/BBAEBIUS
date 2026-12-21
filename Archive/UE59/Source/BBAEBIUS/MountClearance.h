#pragma once
#include "Duel.h"
#include <array>
#include <cmath>

namespace Sand {

class MountClearance {
public:
	struct Wall {
		float x=122, y=122;
		float gateAngle=0, gateHalfAngle=0;
		bool open=false;
	};
	struct Mount {
		float halfLength=1.08f, halfWidth=.41f;
		float headOffset=1.31f, headRadius=.23f;
		float riderSide=.19f, riderRadius=.32f;
	};
	struct Pose { V center{}; float yaw=0; };
	enum class Part { None, Body, Head, Rider };
	struct Move {
		Part part=Part::None;
		float fraction=1, seconds=0, safeTurn=0;
		V displacement{}, slide{}, normal{};
	};

	explicit MountClearance(Wall wall) {
		rx=fmaxf(2,wall.x); ry=fmaxf(2,wall.y);
		const float gap=wall.open?cap(wall.gateHalfAngle,0,Tau*.24f):0;
		const float step=(Tau-2*gap)/Segments;
		for(int i=0;i<=Segments;++i) {
			const V p=dir(wall.gateAngle+gap+i*step);
			nodes[i]={p.x*rx,p.y*ry,0};
		}
		if(!gap) nodes[Segments]=nodes[0];
		// A conservative chord error for the parametric ellipse.
		padding=fmaxf(rx,ry)*step*step*.125f+.0001f;
	}

	Move sweep(Pose pose,V motion,float turn,float dt,const Mount& horse) const {
		Move out;
		if(!(dt>0)) return out;
		motion.z=pose.center.z=0;
		const float reach=fmaxf(fmaxf(horse.halfLength,horse.halfWidth),
			fmaxf(fabsf(horse.headOffset)+horse.headRadius,fabsf(horse.riderSide)+horse.riderRadius));
		const auto hit=trace(pose,motion,turn,horse,reach);
		out.part=hit.part; out.normal=hit.normal;
		out.fraction=hit.time; out.seconds=dt*hit.time;
		out.safeTurn=hit.time*turn;
		out.displacement=motion*hit.time;
		if(hit.part==Part::None || hit.gap<-.001f) return out;
		const V rest=motion*(1-hit.time);
		const V tangent=rest-hit.normal*fmaxf(0,dot(rest,hit.normal));
		if(tangent.len()>.001f) {
			// Leave a small skin and sweep the residual again. No unswept
			// displacement around a jamb or through the next chord.
			pose.center=pose.center+out.displacement;
			pose.yaw+=out.safeTurn;
			const float skin=fminf(.012f,tangent.len()*.04f);
			const V slide=tangent-hit.normal*skin;
			const auto second=trace(pose,slide,0,horse,reach);
			out.slide=slide*second.time;
			out.displacement=out.displacement+out.slide;
		}
		return out;
	}

private:
	static constexpr int Segments=384;
	struct Contact { float gap=1.e9f, time=1; V normal{}; Part part=Part::None; };
	std::array<V,Segments+1> nodes{};
	float rx=0,ry=0,padding=0;

	Contact closest(Pose pose,const Mount& m,float reach) const {
		Contact best;
		const V p=pose.center;
		const float lower=fabsf(sqrtf(sq(p.x/rx)+sq(p.y/ry))-1)*fminf(rx,ry)-reach-2*padding;
		if(lower>.05f) { best.gap=lower; return best; }
		const V f=dir(pose.yaw), side=f.right();
		for(int i=0;i<Segments;++i) {
			const V a=nodes[i], d=nodes[i+1]-a;
			const V nearPoint=a+d*cap(dot(p-a,d)/fmaxf(dot(d,d),1.e-10f));
			if((nearPoint-p).len()>reach+padding+fminf(best.gap,1.f)) {
				best.gap=fminf(best.gap,(nearPoint-p).len()-reach-padding);
				continue;
			}
			auto test=[&](V center,float x,float y,Part part) {
				if(x<=0 || y<=0) return;
				const V start={dot(a-center,f)/x,dot(a-center,side)/y,0};
				const V ray={dot(d,f)/x,dot(d,side)/y,0};
				const float t=cap(-dot(start,ray)/fmaxf(dot(ray,ray),1.e-12f));
				const V q=start+ray*t;
				const float gap=(q.len()-1)*fminf(x,y)-padding;
				if(gap<best.gap) {
					best.gap=gap; best.part=part;
					best.normal=(f*(q.x/x)+side*(q.y/y)).unit();
				}
			};
			test(p,m.halfLength,m.halfWidth,Part::Body);
			test(p+f*m.headOffset,m.headRadius,m.headRadius,Part::Head);
			test(p+side*m.riderSide,m.riderRadius,m.riderRadius,Part::Rider);
		}
		return best;
	}

	Contact trace(Pose start,V motion,float turn,const Mount& horse,float reach) const {
		const float bound=motion.len()+fabsf(turn)*reach;
		if(bound<.000001f) return {};
		float t=0;
		Contact hit;
		for(int i=0;i<256;++i) {
			hit=closest({start.center+motion*t,start.yaw+turn*t},horse,reach);
			hit.time=t;
			if(hit.gap<=.00015f) {
				if(hit.gap<-.001f) return hit;
				// A reversal can clear a head or rider even at zero translation.
				// Probe inside the chord margin before accepting that motion.
				const float ahead=fminf(1,t+.0008f/bound);
				if(ahead<=t) return hit;
				const auto trial=closest({start.center+motion*ahead,start.yaw+turn*ahead},horse,reach);
				if(trial.gap<=hit.gap && (turn!=0 || dot(motion,hit.normal)>=0)) return hit;
				if(ahead==1) return {};
				t=ahead;
				continue;
			}
			if(hit.gap>bound*(1-t)) return {};
			t=fminf(1,t+hit.gap/bound);
		}
		return hit;
	}
};

} // namespace Sand
