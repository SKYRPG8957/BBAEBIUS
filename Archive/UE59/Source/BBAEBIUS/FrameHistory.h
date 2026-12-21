#pragma once
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace Sand {

enum class FrameSource { Player, Scripted };
enum class InputKind { Move, Mouse, Focus, Aim, Parry, Count };

struct TimingStats {
	std::size_t count=0, hitches=0;
	double mean=0, p50=0, p95=0, p99=0, worst=0; // milliseconds
	double lowFps=0; // frames only
};

template<std::size_t Capacity=600, std::size_t Pending=32>
class FrameHistory {
	static_assert(Capacity>0 && Pending>0);
	static constexpr std::size_t kinds=std::size_t(InputKind::Count);
	struct Window {
		std::array<double,Capacity> samples{};
		std::size_t count=0, next=0;

		void add(double ms) {
			samples[next]=ms;
			next=(next+1)%Capacity;
			if (count<Capacity) ++count;
		}
		TimingStats read(bool frames) const {
			TimingStats s;
			if (!count) return s;
			auto sorted=samples;
			// Keep small fixed windows in bounds on GCC/MinGW, whose
			// std::sort fast path instantiates a 16-element insertion pass.
			if constexpr (Capacity<16) {
				for(std::size_t i=1;i<count;++i) {
					double v=sorted[i];
					std::size_t j=i;
					while(j && sorted[j-1]>v){sorted[j]=sorted[j-1];--j;}
					sorted[j]=v;
				}
			} else std::sort(sorted.begin(),sorted.begin()+count);
			auto rank=[&](std::size_t percent){return sorted[(percent*count+99)/100-1];};
			s.count=count;
			s.p50=rank(50); s.p95=rank(95); s.p99=rank(99);
			s.worst=sorted[count-1];
			for(std::size_t i=0;i<count;++i) {
				s.mean+=(sorted[i]-s.mean)/double(i+1);
				if(frames && sorted[i]>=50.) ++s.hitches;
			}
			if(frames) {
				const std::size_t n=(count+99)/100;
				double mean=0;
				for(std::size_t i=0;i<n;++i) mean+=(sorted[count-1-i]-mean)/double(i+1);
				s.lowFps=1000./mean;
			}
			return s;
		}
	};
	struct Press {
		std::uint64_t id=0;
		double stamp=0;
		InputKind kind=InputKind::Move;
	};
	struct Channel {
		Window frames;
		std::array<Window,kinds> latency;
		std::array<Press,Pending> pending{};
		std::uint64_t dropped=0;
	};
	std::array<Channel,2> data{};
	std::uint64_t serial=0;
	bool paused=false;

	static bool valid(const double& ms) {
		std::uint64_t bits;
		static_assert(sizeof(bits)==sizeof(ms));
		std::memcpy(&bits,&ms,sizeof(bits));
		return (bits & 0x7ff0000000000000ULL)!=0x7ff0000000000000ULL && ms>=0;
	}

public:
	void reset() {
		// Keep serial monotone so a stale response cannot consume a new press.
		for(auto& c:data) {
			c.frames.count=c.frames.next=0;
			for(auto& w:c.latency) w.count=w.next=0;
			for(auto& p:c.pending) p.id=0;
			c.dropped=0;
		}
	}
	void pause(bool on) {
		if(on!=paused) reset();
		paused=on;
	}
	bool frame(FrameSource src,const double& durationMs) {
		if(paused || std::size_t(src)>=data.size() || !valid(durationMs) || durationMs==0) return false;
		data[std::size_t(src)].frames.add(durationMs);
		return true;
	}
	std::uint64_t press(FrameSource src,InputKind kind,const double& timeMs) {
		if(paused || std::size_t(src)>=data.size() || std::size_t(kind)>=kinds || !valid(timeMs)) return 0;
		auto& c=data[std::size_t(src)];
		Press* slot=&c.pending[0];
		for(auto& p:c.pending) {
			if(!p.id) {slot=&p; break;}
			if(p.id<slot->id) slot=&p;
		}
		if(slot->id) ++c.dropped;
		if(++serial==0) ++serial;
		*slot={serial,timeMs,kind};
		return serial;
	}
	bool presented(std::uint64_t id,const double& timeMs) {
		if(paused || !id || !valid(timeMs)) return false;
		for(auto& c:data) for(auto& p:c.pending) if(p.id==id) {
			if(timeMs<p.stamp) return false;
			c.latency[std::size_t(p.kind)].add(timeMs-p.stamp);
			p.id=0;
			return true;
		}
		return false;
	}
	TimingStats frames(FrameSource src) const {
		return std::size_t(src)<data.size() ? data[std::size_t(src)].frames.read(true) : TimingStats{};
	}
	TimingStats inputs(FrameSource src,InputKind kind) const {
		if(std::size_t(src)>=data.size() || std::size_t(kind)>=kinds) return {};
		return data[std::size_t(src)].latency[std::size_t(kind)].read(false);
	}
	std::uint64_t dropped(FrameSource src) const {
		return std::size_t(src)<data.size() ? data[std::size_t(src)].dropped : 0;
	}
};

} // namespace Sand
