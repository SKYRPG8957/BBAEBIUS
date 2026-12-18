#pragma once
#include "Duel.h"
#include <algorithm>
#include <array>
#include <cstddef>
#include <cmath>

namespace Sand {

// One propagation clock per listener. Times are simulation seconds.
class ThunderCue {
public:
	static constexpr std::size_t Capacity=16;
	enum class Kind { Flash, Shadow, Thunder, Echo, Crowd };
	struct Event {
		unsigned id=0;
		Kind kind=Kind::Flash;
		V source{};
		double when=0;
		float gain=0, duration=0;
	};
	struct Batch {
		std::array<Event,Capacity*5> events{};
		std::size_t count=0;
	};

	void reset(V ear,double seconds=0) {
		queue={}; listener=ear; now=seconds;
	}
	double time() const { return now; }
	bool schedule(unsigned id,V source,double when) {
		if(!std::isfinite(when) || when<now) return false;
		Strike* freeSlot=nullptr;
		for(auto& q:queue) {
			if(q.active && q.id==id) return false;
			if(!q.active && !freeSlot) freeSlot=&q;
		}
		if(!freeSlot) return false;
		*freeSlot={id,source,when,0,0,0,true};
		return true;
	}

	Batch step(double dt,V ear,bool paused,bool reduced) {
		Batch out;
		if(paused || !(dt>0) || !std::isfinite(dt)) return out;
		const double end=now+dt;
		for(auto& q:queue) {
			if(!q.active || q.at>end) continue;
			auto emit=[&](Kind kind,double at,float gain,float duration) {
				out.events[out.count++]={q.id,kind,q.source,at,gain,duration};
			};
			if(q.stage==0) {
				// Reduced effects suppress both light impulses, including repeat strikes.
				if(!reduced) {
					emit(Kind::Flash,q.at,1,.075f);
					emit(Kind::Shadow,q.at,.72f,.11f);
				}
				q.stage=1;
			}
			if(q.stage==1) {
				// The acoustic wave is expanding relative to the moving ear.
				auto gap=[&](double t) {
					const float fraction=cap(float((t-now)/dt));
					return (mix(listener,ear,fraction)-q.source).len()-(t-q.at)*343.;
				};
				if(gap(end)>0) continue;
				double lo=fmax(now,q.at), hi=end;
				if(gap(lo)<=0) hi=lo;
				else for(int i=0;i<32;++i) {
					const double mid=(lo+hi)*.5;
					if(gap(mid)>0) lo=mid; else hi=mid;
				}
				q.arrival=hi;
				q.volume=1/(1+float(hi-q.at)*2.1f);
				emit(Kind::Thunder,hi,q.volume,.34f);
				q.stage=2;
			}
			if(q.stage==2 && end>=q.arrival+.11) {
				emit(Kind::Echo,q.arrival+.11,q.volume*.37f,1.3f);
				q.stage=3;
			}
			if(q.stage==3 && end>=q.arrival+.19) {
				emit(Kind::Crowd,q.arrival+.19,q.volume*.68f,.78f);
				q.active=false;
			}
		}
		std::sort(out.events.begin(),out.events.begin()+out.count,[](const Event& a,const Event& b) {
			if(a.when!=b.when) return a.when<b.when;
			if(a.kind!=b.kind) return a.kind<b.kind;
			return a.id<b.id;
		});
		listener=ear; now=end;
		return out;
	}

private:
	struct Strike {
		unsigned id=0;
		V source{};
		double at=0,arrival=0;
		float volume=0;
		int stage=0;
		bool active=false;
	};
	std::array<Strike,Capacity> queue{};
	V listener{};
	double now=0;
};

} // namespace Sand
