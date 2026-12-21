#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <cmath>

namespace Sand {

enum class MatchEventKind { Attack, Contact, Fall, Defence, Audience, Weather };

struct MatchEvent {
	double seconds=0;
	MatchEventKind kind=MatchEventKind::Attack;
	unsigned actor=0;
	int part=-1, value=0;
};

enum class MatchDifference { Equal, LostHistory, Time, Event, MissingLeft, MissingRight };
struct MatchComparison {
	MatchDifference difference=MatchDifference::Equal;
	std::size_t index=0;
	std::uint64_t sequence=0;
	bool truncated=false;
};

template<std::size_t Capacity=512>
class MatchTimeline {
	static_assert(Capacity>0);
	std::array<MatchEvent,Capacity> events{};
	std::size_t head=0, used=0;
	std::uint64_t lost=0;

	static bool valid(const double& t) {
		std::uint64_t bits;
		static_assert(sizeof(bits)==sizeof(t));
		std::memcpy(&bits,&t,sizeof(bits));
		return (bits&0x7ff0000000000000ULL)!=0x7ff0000000000000ULL && t>=0;
	}

public:
	void reset() { head=used=0; lost=0; }
	std::size_t size() const { return used; }
	std::uint64_t dropped() const { return lost; }
	const MatchEvent* at(std::size_t i) const {
		return i<used?&events[(head+i)%Capacity]:nullptr;
	}

	bool record(MatchEvent event) {
		if(!valid(event.seconds) || (used && event.seconds<at(used-1)->seconds)) return false;
		if(used==Capacity) {
			events[head]=event;
			head=(head+1)%Capacity;
			++lost;
		} else {
			events[(head+used)%Capacity]=event;
			++used;
		}
		return true;
	}

	// Replay a half-open interval without advancing the simulation or mutating the log.
	template<class Visitor>
	std::size_t replay(double begin,double end,Visitor visit) const {
		std::size_t count=0;
		if(!valid(begin) || !valid(end) || end<=begin) return count;
		for(std::size_t i=0;i<used;++i) {
			const auto& e=*at(i);
			if(e.seconds>=end) break;
			if(e.seconds>=begin) { visit(lost+i,e); ++count; }
		}
		return count;
	}

	template<std::size_t Other>
	MatchComparison compare(const MatchTimeline<Other>& right,double tolerance=0) const {
		using Why=MatchDifference;
		const bool truncated=lost || right.dropped();
		if(lost!=right.dropped()) return {Why::LostHistory,0,0,true};
		if(!valid(tolerance)) tolerance=0;
		std::size_t i=0;
		for(;i<used && i<right.size();++i) {
			const auto& a=*at(i); const auto& b=*right.at(i);
			if(std::fabs(a.seconds-b.seconds)>tolerance)
				return {Why::Time,i,lost+i,truncated};
			if(a.kind!=b.kind || a.actor!=b.actor || a.part!=b.part || a.value!=b.value)
				return {Why::Event,i,lost+i,truncated};
		}
		const Why reason=used==right.size()?Why::Equal:used>i?Why::MissingRight:Why::MissingLeft;
		return {reason,i,lost+i,truncated};
	}
};

} // namespace Sand
