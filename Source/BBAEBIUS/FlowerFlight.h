#pragma once
#include "Duel.h"
#include <array>
#include <cmath>
#include <cstddef>

namespace Sand {

// Visual bouquets. No Fighter references, hit events or gameplay RNG.
class FlowerFlight {
public:
	static constexpr std::size_t Capacity=96;
	static constexpr float Radius=.06f;
	struct Wall { float radius=Game::FieldRadius, height=1.35f; };
	// A presentation-only exclusion area. No game references or contact events.
	struct DuelSpace {V player{},rival{};};
	struct Flower {
		V p{}, v{}, aim{};
		float spin=0, angle=0, age=0, rest=0;
		bool active=false, diverted=false, touched=false, landed=false;
	};

	explicit FlowerFlight(Wall fence) : wall(fence) {
		wall.radius=fmaxf(2,wall.radius);
		wall.height=fmaxf(0,wall.height);
	}
	FlowerFlight() : FlowerFlight(Wall{}) {}
	void reset() { flowers={}; }
	const Flower& at(std::size_t slot) const { return flowers[slot]; }

	int cast(V hand,V bout,V wind,unsigned eventId,const DuelSpace* duel=nullptr) {
		std::size_t slot=0;
		while(slot<Capacity && flowers[slot].active) ++slot;
		if(slot==Capacity || hand.z<=Radius) return -1;
		const V outward=horizontal(hand).unit();
		Flower f;
		f.p=hand; f.active=true;
		Dice rng{eventId*2654435761u+11u};
		const float theta=Tau*rng.roll();
		f.spin=(rng.roll()<.5f?-1:1)*(3+5*rng.roll());
		f.angle=theta;
		V target=horizontal(bout)+dir(theta)*(.45f+1.15f*rng.roll());
		if(target.len()>wall.radius-1) target=target.unit()*(wall.radius-1);
		wind=horizontal(wind);
		// The nearest seats fan out around the duel. Keep the same drag,
		// spin and seat positions as the ordinary crowd wave.
		const float pitch=duel?(.32f+.30f*rng.roll()):0;
		bool thrown=launch(f,target,wind,duel,pitch);
		if(!thrown&&duel){
			// Try alternatives on both sides of the original ray. Do not
			// lift or redirect the flower after it leaves a hand.
			for(float dx:{1.35f,-1.35f,2.7f,-2.7f}){
				V offset=target+outward.right()*dx+outward*(.45f*fabsf(dx));
				if(offset.len()>wall.radius-1)offset=offset.unit()*(wall.radius-1);
				if(launch(f,offset,wind,duel,pitch)){thrown=true;break;}
			}
		}
		if(!thrown) {
			f.diverted=true;
			// Try the infield skirt first, then the apron on the thrower's side.
			if(!launch(f,outward*(wall.radius-1.5f),wind,duel,pitch) &&
			   !launch(f,outward*(wall.radius+1.5f),wind,duel,pitch) &&
			   !launch(f,horizontal(hand)-outward,wind,duel,pitch)) return -1;
		}
		flowers[slot]=f;
		return int(slot);
	}

	void step(float dt,V wind) {
		if(!(dt>0)) return;
		wind=horizontal(wind);
		if(dt>=10) { reset(); return; }
		const int count=int(ceilf(dt*120));
		const float h=dt/count;
		const float integral=travel(h);
		for(auto& f:flowers) if(f.active) {
			for(int i=0;i<count && f.active;++i) {
				f.age+=h;
				if(f.landed) {
					f.rest+=h;
					if(f.rest>=2) f.active=false;
					continue;
				}
				const V last=f.p;
				const V change=terminal(wind)-f.v;
				f.p=f.p+f.v*h+change*(h-integral);
				f.v=f.v+change*(Drag*integral);
				f.angle+=f.spin*h;
				f.spin*=1-.38f*h;
				fenceHit(f,last);
				if(f.p.z<=Radius) {
					f.p.z=Radius;
					f.v={}; f.spin=0; f.landed=true;
				}
				if(f.age>=9.9f) f.active=false;
			}
		}
	}

private:
	static constexpr float Drag=.24f;
	Wall wall;
	std::array<Flower,Capacity> flowers{};
	static V horizontal(V v) { return {v.x,v.y,0}; }
	static V terminal(V wind) { return wind-Up*(9.81f/Drag); }
	static float travel(float t) { return -expm1f(-Drag*t)/Drag; }

	// Invert the same linear-drag trajectory used by step, selecting the
	// lowest-speed feasible arc that clears the rail at the predicted wind.
	bool launch(Flower& f,V target,V wind,const DuelSpace* duel,float pitch) const {
		target.z=Radius;
		float best=duel?100.f:19.5f;
		if(duel&&(target-f.p).len()>26)return false;
		bool ok=false;
		const V end=terminal(wind);
		for(int k=8;k<=84;++k) {
			const float time=.05f*k, integral=travel(time);
			const V v=(target-f.p-end*(time-integral))*(1/integral);
			const float speed=v.len();
			if(v.z<1||speed>=19.5f)continue;
			float cost=speed;
			if(duel){
				const float angle=atan2f(v.z,horizontal(v).len());
				if(angle<.14f||angle>1.1f)continue;
				cost+=12.f*sq(angle-pitch);
			}
			if(cost>=best)continue;
			Flower probe;
			probe.p=f.p;
			for(int j=1;j<=k && !probe.touched;++j) {
				const float t=.05f*j;
				const V before=probe.p;
				probe.p=f.p+end*t+(v-end)*travel(t);
				fenceHit(probe,before);
				if(duel&&(intersects(before,probe.p,duel->player)||
				          intersects(before,probe.p,duel->rival)))probe.touched=true;
			}
			if(probe.touched) continue;
			best=cost; f.v=v; f.aim=target; ok=true;
		}
		return ok;
	}

	// Sweep the entire segment below helmet height, including the final
	// approach to a downed fighter. The headroom also covers the wreath.
	static bool intersects(V a,V b,V actor){
		const float top=actor.z+2.26f;
		if(fminf(a.z,b.z)>top)return false;
		if(a.z>top)a=mix(a,b,(top-a.z)/(b.z-a.z));
		if(b.z>top)b=mix(b,a,(top-b.z)/(a.z-b.z));
		const V d=horizontal(b-a),v=horizontal(actor-a);
		const float t=cap(dot(v,d)/fmaxf(.000001f,dot(d,d)));
		return (v-d*t).len()<.88f;
	}

	// Sweep the horizontal chord against both sides of a thin cylindrical wall.
	void fenceHit(Flower& f,V last) const {
		if(fminf(f.p.z,last.z)>wall.height+Radius) return;
		const V a=horizontal(last), d=horizontal(f.p-last);
		const float r=a.len(), outer=wall.radius+Radius, inner=wall.radius-Radius;
		const float length2=dot(d,d);
		const float side=r>=wall.radius?1.f:-1.f;
		const float edge=side>0?outer:inner;
		if(r>=inner && r<=outer && last.z>wall.height+Radius) {
			f.p=last; f.p.z=wall.height+Radius;
			f.v={}; f.landed=true; f.touched=true; f.spin=0;
			return;
		}
		if(length2<1.e-12f) return;
		const float u=-dot(a,d)/length2;
		const V closest=a+d*u;
		const float depth=edge*edge-dot(closest,closest);
		if(depth<0) return;
		const float t=u-side*sqrtf(depth/length2);
		if(t<0 || t>1) return;
		const V hit=mix(last,f.p,t);
		if(hit.z>wall.height+Radius) return;
		const V normal=horizontal(hit).unit()*side;
		f.p=hit+normal*.002f;
		f.v=(f.v-normal*(1.22f*dot(f.v,normal)))*.68f;
		f.touched=true;
		f.spin*=.51f;
	}
};

} // namespace Sand
