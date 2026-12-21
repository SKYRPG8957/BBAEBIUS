#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../Source/BBAEBIUS/DuelPacing.h"
#include "../Source/BBAEBIUS/Duel.h"
#include <cassert>
#include <cstdio>
#include <cmath>
#include <initializer_list>

using namespace Sand;
using Pacing=DuelPacing;
using Weights=Pacing::Weights;

static void valid(Weights w) {
	assert(w.pressure>0 && w.space>0 && w.reenter>0);
	assert(fabsf(w.pressure+w.space+w.reenter-1)<.00001f);
	assert(w.lull>=0 && w.lull<=12 && fabsf(w.closing)<=18.001f);
}

static Weights standoff(int hz,bool veteran,bool guards=false) {
	Game game;
	game.veteran=veteran;
	game.a.p={}; game.b.p={1.7f,0,0};
	Pacing ai;
	Weights w;
	for(int i=0;i<hz*6;++i) {
		w=ai.step(game,1,1.f/hz,{false,false,guards && i%(hz/2)==0});
		valid(w);
	}
	return w;
}

int main() {
	Game g;
	g.a.p={}; g.b.p={1.7f,0,0};
	Pacing ai;
	auto fresh=ai.step(g,1,.01f,{});
	auto stalled=standoff(60,false), veteran=standoff(60,true), guarded=standoff(60,false,true);
	assert(stalled.space<fresh.space && stalled.reenter>fresh.reenter);
	assert(veteran.space<stalled.space && guarded.space<stalled.space);
	assert(fabsf(standoff(30,false).pressure-standoff(120,false).pressure)<.0001f);
	auto lead=Pacing{}.step(g,1,.01f,{true});
	auto behind=Pacing{}.step(g,1,.01f,{false,true});
	assert(lead.pressure>behind.pressure && lead.space<behind.space);
	auto whiff=Pacing{}.step(g,1,.01f,{false,false,false,true});
	auto opening=Pacing{}.step(g,1,.01f,{false,false,false,false,true});
	assert(whiff.space>fresh.space && opening.pressure>fresh.pressure);
	g.b.breath=8; g.b.trauma.fatigue=.9f; g.b.hp=20;
	auto tired=Pacing{}.step(g,1,.01f,{}); assert(tired.space>fresh.space);
	g.b.hp=g.b.maxHp; g.b.trauma.fatigue=0; g.b.breath=100; g.a.breath=3;
	assert(Pacing{}.step(g,1,.01f,{}).pressure>fresh.pressure);
	g.a.breath=100;
	g.b.p.x=2;
	auto away=ai.step(g,1,.1f,{});
	assert(away.closing<0);
	g.b.p.x=1.6f;
	assert(ai.step(g,1,.1f,{}).closing>0);
	g.b.p.x=45;
	Weights w;
	for(int i=0;i<36000;++i) {
		w=ai.step(g,1,1.f/60,{false,false,false,true}); valid(w);
	}
	assert(w.lull==12 && w.reenter>.75f && w.space<.08f);
	g.b.p.x=1.7f; g.prev=Light|Guard;
	const unsigned seed=g.rng.seed;
	auto retry=ai.step(g,2,.01f,{});
	assert(retry.pressure==fresh.pressure && !retry.closing);
	assert(g.prev==(Light|Guard) && g.rng.seed==seed && g.a.hp==100 && g.b.hp==g.b.maxHp);
	assert(ai.step(g,2,0,{}).lull==retry.lull);
	g.phase=Reward;
	assert(!ai.step(g,2,.01f,{}).pressure);
	g.phase=Fight;
	assert(ai.step(g,2,.01f,{}).pressure==fresh.pressure);
	std::puts("DuelPacing: standoff, guards, advantage, whiffs, 10 min avoidance and retry passed");
}
