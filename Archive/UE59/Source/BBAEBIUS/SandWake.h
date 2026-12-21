#pragma once
#include "Duel.h"
#include <array>
#include <cmath>

namespace Sand {

// Keep a separate accumulator for each foot or hoof.
class SandWake {
public:
	enum Material { Dust, Mud, Powder, Chips };
	static constexpr int PerKind=24;
	struct Contact {
		V velocity{}, normal=Up;
		float pressure=0, water=0, snow=0, ice=0, distanceToEye=0;
		bool hoof=false;
	};
	struct Batch { int count=0; V velocity{}; };
	struct Spray {
		std::array<Batch,4> material{};
		bool landing=false;
		int total() const {
			int n=0;
			for(const auto& batch:material) n+=batch.count;
			return n;
		}
	};

	void reset() { *this=SandWake{}; }

	Spray step(float dt,const Contact& c) {
		Spray spray;
		if(!(dt>0)) return spray;
		if(!(c.pressure>0) || c.normal.len()<.001f) {
			onGround=false; previous={};
			return spray;
		}
		const V n=c.normal.unit();
		const float normalSpeed=dot(c.velocity,n);
		const V slide=c.velocity-n*normalSpeed;
		const float speed=slide.len();
		const float pressure=cap(c.pressure);
		const float impact=onGround?0:cap(-normalSpeed/5);
		const V old=previous-n*dot(previous,n);
		previous=slide; onGround=true;
		spray.landing=impact>.03f;
		if(speed<.025f && !spray.landing) return spray;

		const float far=cap((c.distanceToEye-6)/58);
		const float visibility=1-far*far*(3-2*far);
		if(visibility<=0) return spray;
		const float snow=cap(c.snow), ice=(1-snow)*cap(c.ice);
		const float bare=1-snow-ice, mud=bare*cap(c.water);
		const float parts[]={bare-mud,mud,snow,ice};
		const float density[]={9,6,11,4};
		const float lift[]={1.26f,.73f,1.54f,.52f};
		const float scatter[]={.44f,.69f,.31f,.8f};
		const double length=double(fminf(speed,30))*fminf(dt,.5f)+impact*.85;
		const double work=length*pressure*visibility*(c.hoof?1.55:1.);
		// Displaced material follows the slip, retaining part of its old
		// momentum on a turn. Braking redirects some of it into the air.
		const float stop=cap((old.len()-speed)/6);
		const V direction=(slide+old*.32f).unit();
		const float push=sqrtf(cap(speed,0,24));
		for(int i=0;i<4;++i) {
			if(!(parts[i]>0)) continue;
			const double wanted=residue[i]+work*density[i]*parts[i];
			const double whole=std::floor(wanted);
			residue[i]=wanted-whole;
			auto& batch=spray.material[i];
			batch.count=whole>PerKind?PerKind:int(whole);
			batch.velocity=direction*(scatter[i]*push)+
				n*(lift[i]*(.36f+.27f*push+impact+stop*.47f));
		}
		return spray;
	}

private:
	std::array<double,4> residue{};
	V previous{};
	bool onGround=false;
};

} // namespace Sand
