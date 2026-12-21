#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../Source/BBAEBIUS/ArenaCaptions.h"
#include "../Source/BBAEBIUS/Duel.h"
#include <cassert>
#include <cstdio>
#include <cmath>
#include <initializer_list>

using namespace Sand;
#include "../Source/BBAEBIUS/ArenaAudio.h"
#include <cstring>

using K=CaptionKind;

static void directionsAndPriority() {
	ArenaCaptions q;
	V eye={8,3,1}, front={1,0,0};
	auto label=[&](V offset,const char* expected) {
		assert(q.sound(K::Hooves,2,eye+offset));
		assert(std::strcmp(q.line(0)->direction(eye,front),expected)==0);
	};
	label({0,0,1},""); label({0,3,0},"오른쪽"); label({0,-3,0},"왼쪽");
	label({3,0,0},"앞"); label({-3,0,0},"뒤"); label({-2,2,3},"오른쪽 뒤");
	assert(!std::strcmp(q.line(0)->direction(eye,{0,1,0}),"오른쪽 앞"));
	assert(q.count()==1 && q.line(0)->repeats==6);
	q.sound(K::Hooves,3,eye);
	q.sound(K::Hooves,2,front);
	assert(q.line(0)->source==2 && q.line(1)->source==3);
	assert(q.sound(K::Jeer,2,eye) && q.count()==3);
	assert(q.sound(K::Lightning,1,front));
	assert(q.line(0)->kind==K::Lightning && q.line(2)->kind==K::Hooves);
	assert(q.sound(K::Break,2,eye) && q.sound(K::GuardRisk,3,front));
	assert(!q.sound(K::Jeer,1,eye));
	assert(q.count()==3 && !q.line(3) && q.line(0)->kind==K::GuardRisk);
	assert(q.line(1)->kind==K::Break && !std::strcmp(q.text(K::Break),"무기 파손"));
	q.advance(1.6);
	assert(q.count()==2 && q.line(0)->kind==K::Break);
	q.advance(.4);
	assert(!q.count());
}

static void timing(int hz) {
	ArenaCaptions q;
	q.sound(K::Hooves,1,{});
	q.advance(1);
	for(int i=0;i<120;++i) q.sound(K::Hooves,1,{});
	assert(q.line(0)->repeats==99);
	q.advance(0); q.advance(-.3);
	for(int i=0;i<hz*6/5;++i) {
		assert(q.count()==1);
		q.advance(1./hz);
	}
	assert(!q.count());
}

static void match() {
	ArenaCaptions q;
	Game g;
	q.update(g,0);
	g.a.receive(Slash,Leg,.5f,0);
	q.update(g,.01);
	assert(q.count()==1 && q.line(0)->kind==K::Injury);
	g.a.guard=1; g.a.block=true;
	g.a.receive(Slash,Chest,1,0);
	q.update(g,.01);
	assert(g.a.broken && q.line(0)->kind==K::GuardRisk && q.line(0)->positional);
	g.climate.impact={-4,0,0}; g.climate.bolt=1;
	q.update(g,.01); q.update(g,.01);
	assert(q.line(2)->kind==K::Lightning && q.line(2)->repeats==1);
	ArenaAudio audio;
	int16_t block[512];
	audio.trigger(Clash|Whoosh,1,true);
	for(int i=0;i<12;++i) {
		audio.render(block,512,0,false,Fight,false,true);
		for(auto sample:block) assert(sample==0);
	}
	assert(q.count()==3 && q.line(0)->repeats==1);
	g.climate.bolt=0;
	g.b.hp=0; g.tick(.01f,0); q.update(g,.01);
	assert(g.phase==Reward && q.count()==1 && q.line(0)->kind==K::Equipment);
	g.wait=1; g.tick(.01f,One); q.update(g,.01);
	assert(g.level==2 && g.upgrades[0]==1 && !q.count());
	g.level=FinalRound; g.round(); q.update(g,0);
	g.b.hp=0; g.tick(.01f,0); q.update(g,.01);
	assert(g.phase==Champion && q.line(0)->kind==K::Crown);
	g.wait=1; g.tick(.01f,ContinueRun); q.update(g,.01);
	assert(g.endless && g.phase==Reward && q.count()==2 && q.line(1)->kind==K::Endless);
	g.tick(.01f,Two); q.update(g,.01);
	assert(g.level==FinalRound+1 && q.count()==0);
	g.a.hp=0; g.tick(.01f,0); q.update(g,.01);
	assert(g.phase==Defeat && q.line(0)->kind==K::Defeat);
	g.wait=1; g.tick(.01f,Restart); q.update(g,.01);
	assert(g.phase==Fight && g.level==1 && !q.count());
	q.sound(K::Jeer,1,{}); q.reset();
	assert(!q.count());
}

int main() {
	directionsAndPriority();
	for(int hz:{30,60,120}) timing(hz);
	match();
	std::puts("ArenaCaptions: directional priority, timing, muted match and restart passed");
}
