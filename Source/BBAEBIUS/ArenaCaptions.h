#pragma once
#include "Duel.h"
#include <array>
#include <cmath>
#include <cstddef>

namespace Sand {

enum class CaptionKind { Hooves, Jeer, Lightning, Break, GuardRisk, Injury, Equipment, Crown, Endless, Defeat };
struct ArenaCaption {
	CaptionKind kind{};
	unsigned source=0;
	V origin{};
	bool positional=false;
	unsigned repeats=1;
	double remaining=0;

	const char* direction(V listener,V forward) const {
		if(!positional) return "";
		V delta=origin-listener;
		float x=delta.x*forward.x+delta.y*forward.y, y=dot(delta,forward.right());
		if(x*x+y*y<.0001f) return "";
		constexpr float diagonal=.414213562f;
		if(std::fabs(y)<=std::fabs(x)*diagonal) return x>0 ? "앞" : "뒤";
		if(std::fabs(x)<=std::fabs(y)*diagonal) return y>0 ? "오른쪽" : "왼쪽";
		if(x>0) return y>0 ? "오른쪽 앞" : "왼쪽 앞";
		return y>0 ? "오른쪽 뒤" : "왼쪽 뒤";
	}
};

class ArenaCaptions {
	struct Style { const char* text; int priority; double seconds; };
	static constexpr Style style(CaptionKind kind) {
		switch(kind) {
			case CaptionKind::Hooves: return {"말발굽 소리",2,1.2};
			case CaptionKind::Jeer: return {"관중의 야유",1,1.5};
			case CaptionKind::Lightning: return {"번개가 내리쳤다",3,1.8};
			case CaptionKind::Break: return {"무기 파손",5,2.0};
			case CaptionKind::GuardRisk: return {"방어 위기",6,1.6};
			case CaptionKind::Injury: return {"부상",4,1.5};
			case CaptionKind::Equipment: return {"승리 · 장비를 선택하세요",7,3.0};
			case CaptionKind::Crown: return {"콜로세움의 챔피언",7,3.0};
			case CaptionKind::Endless: return {"무한 도전 시작",7,2.5};
			case CaptionKind::Defeat: return {"패배",7,2.5};
		}
		return {"",0,0};
	}

	std::array<ArenaCaption,3> lines{};
	std::size_t used=0;
	int phase=-1, level=-1;
	bool endless=false, guard=false, bolt=false;
	float injury=0, roundTime=0;

	bool insert(CaptionKind kind,unsigned source,V origin,bool positional) {
		const Style s=style(kind);
		if(!s.priority) return false;
		for(std::size_t i=0;i<used;++i) {
			auto& line=lines[i];
			if(line.kind!=kind || line.source!=source || line.positional!=positional) continue;
			line.origin=origin;
			line.remaining=s.seconds;
			if(line.repeats<99) ++line.repeats;
			const auto latest=line;
			while(i && style(lines[i-1].kind).priority==s.priority) {
				lines[i]=lines[i-1];
				--i;
			}
			lines[i]=latest;
			return true;
		}
		// Highest priority first, newest first on ties. An evicted sound never resurfaces.
		std::size_t at=0;
		while(at<used && style(lines[at].kind).priority>s.priority) ++at;
		if(at==lines.size()) return false;
		if(used<lines.size()) ++used;
		for(auto i=used-1;i>at;--i) lines[i]=lines[i-1];
		lines[at]={kind,source,origin,positional,1,s.seconds};
		return true;
	}

public:
	static const char* text(CaptionKind kind) { return style(kind).text; }
	std::size_t count() const { return used; }
	const ArenaCaption* line(std::size_t i) const { return i<used ? &lines[i] : nullptr; }
	void reset() { *this=ArenaCaptions{}; }

	bool sound(CaptionKind kind,unsigned source,V origin) {
		return insert(kind,source,origin,true);
	}

	void advance(double dt) {
		if(!(dt>0) || !std::isfinite(dt)) return;
		std::size_t n=0;
		for(std::size_t i=0;i<used;++i) {
			lines[i].remaining-=dt;
			if(lines[i].remaining>1.e-7) lines[n++]=lines[i];
		}
		used=n;
	}

	// Consume confirmed simulation state once per frame, independently of audio gain.
	void update(const Game& g,double dt) {
		advance(dt);
		const bool changed=level!=g.level || phase!=g.phase || g.roundTime<roundTime;
		const bool startEndless=phase==Champion && !endless && g.endless;
		if(changed) {
			used=0;
			injury=0; guard=bolt=false;
			if(g.phase==Reward) {
				if(startEndless) insert(CaptionKind::Endless,0,{},false);
				insert(CaptionKind::Equipment,0,{},false);
			} else if(g.phase==Champion) insert(CaptionKind::Crown,0,{},false);
			else if(g.phase==Defeat) insert(CaptionKind::Defeat,0,{},false);
		}
		level=g.level; phase=g.phase; endless=g.endless; roundTime=g.roundTime;
		if(phase!=Fight) return;
		float total=g.a.remainingLegInjury;
		for(float v:g.a.injury) total+=v;
		if(total>injury) insert(CaptionKind::Injury,0,{},false);
		injury=total;
		const bool danger=!g.a.severed && (g.a.broken>0 || g.a.guard<15);
		if(danger && !guard) sound(CaptionKind::GuardRisk,0,g.b.p);
		guard=danger;
		if(!bolt && g.climate.bolt>0) sound(CaptionKind::Lightning,0,g.climate.impact);
		bolt=g.climate.bolt>0;
	}
};

} // namespace Sand
