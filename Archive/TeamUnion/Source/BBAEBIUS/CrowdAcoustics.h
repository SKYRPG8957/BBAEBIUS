#pragma once
#include "Duel.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace Sand {

class CrowdAcoustics {
public:
	static constexpr std::size_t Zones=110;
	static constexpr float Budget=.90f;
	struct Zone {
		V base{};
		float seatHeight=0, level=0, blocked=0;
		unsigned priority=0;
	};
	struct Listener { V ear{}, forward{1,0,0}, up{0,0,1}; };
	struct Tap { float seconds=0, left=0, right=0, alpha=0; };
	struct Voice {
		std::size_t zone=0;
		unsigned priority=0;
		Tap direct{}, reflection{};
		float sum() const { return direct.left+direct.right+reflection.left+reflection.right; }
	};
	struct Mix { std::array<Voice,Zones> voices{}; std::size_t count=0; };

	void reset() { memory={}; }
	// Keep zone indices stable between calls, including currently quiet zones.
	Mix evaluate(const Zone* zones,std::size_t count,Listener listener,float dt,
	             std::size_t limit=Zones,float rate=24000,float outerWall=160) {
		Mix result;
		if(!zones || !limit) return result;
		rate=cap(rate,8000,192000);
		V right=cross(listener.up,listener.forward);
		right=right.len()>.001f?right.unit():V{0,1,0};
		const float ease=1-expf(-cap(dt,0,1)*24);
		for(std::size_t i=0;i<count && i<Zones;++i) {
			const auto& z=zones[i];
			auto& prev=memory[i];
			if(!(z.level>0)) { prev={}; continue; }
			const V source=z.base+Up*z.seatHeight;
			const V radial={source.x,source.y,0};
			const float r=radial.len();
			const V out=r>.001f?radial.unit():V{1,0,0};
			// Local tangent wall. Its virtual image lies beyond the source and ear.
			const float wall=fmaxf(outerWall,fmaxf(r,dot(listener.ear,out))+1);
			const V image=source+out*(2*(wall-r));
			const float blocked=cap(z.blocked);
			const float gain=cap(z.level)*(.72f+.14f*cap(float(z.priority),0,2));
			auto tap=[&](V position,bool bounce,float& lastPan) {
				const V path=position-listener.ear;
				const float distance=path.len();
				const float side=cap(dot(path,right)/fmaxf(.1f,distance),-1,1);
				lastPan=prev.ready?lastPan+(side-lastPan)*ease:side;
				const float clear=1-blocked*(bounce?.48f:.81f);
				const float volume=gain*clear*(bounce?.36f:1.f)/sqrtf(1+sq(distance/18));
				const float cutoff=(bounce?6300.f:10400.f)*clear/(1+.004f*distance);
				return Tap{distance/343,volume*sqrtf(cap(.5f-.47f*lastPan)),
				           volume*sqrtf(cap(.5f+.47f*lastPan)),1-expf(-Tau*cutoff/rate)};
			};
			auto& voice=result.voices[result.count++];
			voice.zone=i;
			voice.priority=z.priority;
			voice.direct=tap(source,false,prev.pan);
			voice.reflection=tap(image,true,prev.echo);
			prev.ready=true;
		}
		std::sort(result.voices.begin(),result.voices.begin()+result.count,[](const Voice& a,const Voice& b) {
			if(a.priority!=b.priority) return a.priority>b.priority;
			if(a.sum()!=b.sum()) return a.sum()>b.sum();
			return a.zone<b.zone;
		});
		if(result.count>limit) result.count=limit;
		double total=0;
		for(std::size_t i=0;i<result.count;++i) total+=result.voices[i].sum();
		if(total>Budget) {
			const float ratio=float(Budget/total);
			for(std::size_t i=0;i<result.count;++i) {
				auto& voice=result.voices[i];
				voice.direct.left*=ratio; voice.direct.right*=ratio;
				voice.reflection.left*=ratio; voice.reflection.right*=ratio;
			}
		}
		return result;
	}
private:
	struct Pan { float pan=0,echo=0; bool ready=false; };
	std::array<Pan,Zones> memory{};
};

} // namespace Sand
