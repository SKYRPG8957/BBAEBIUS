#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../Source/BBAEBIUS/GateEntrance.h"
#include "../Source/BBAEBIUS/Duel.h"
#include <cassert>
#include <cstdio>
#include <cmath>
#include <initializer_list>

using namespace Sand;
using Stage=GateEntrance::Stage;

static void finish(GateEntrance::Frame f,const Game& g) {
	assert(f.start && !f.camera && f.controls && f.stage==Stage::Playing);
	assert(!f.gateA && !f.gateB && f.cameraPhase==1);
	assert((f.a-g.a.p).len()==0 && (f.b-g.b.p).len()==0);
	assert(f.mountedA==g.a.mounted && f.mountedB==g.b.mounted);
}

int main() {
	Game game;
	const V a=game.a.p-V{1.5f,0,0}, b=game.b.p+V{1.5f,0,0};
	GateEntrance model;
	assert(!model.state().camera);
	const Stage stages[]={Stage::Opening,Stage::Introduction,Stage::Reaction,Stage::Entering,Stage::Closing};
	const double times[]={.16,.56,.84,1.24,2.1};
	for(unsigned i=0;i<5;++i) {
		assert(model.begin(i,game,a,b));
		assert(!model.begin(i,game,a,b));
		assert(fabs(model.duration()-2.35)<1.e-7);
		auto f=model.step(times[i],false);
		assert(f.stage==stages[i] && !f.controls && f.camera);
		if(f.stage==Stage::Entering) {
			assert(f.gateA==1 && f.gateB==1 && f.a.x>a.x && f.b.x<b.x);
		}
		auto pause=model.step(100,true,true);
		assert(pause.cameraPhase==f.cameraPhase && !pause.start);
		assert(!model.step(.001,true).start);
		model.step(.001,false);
		auto done=model.step(.01,true);
		assert(done.consumed && done.playSeconds==0);
		finish(done,game);
		for(int n=0;n<30;++n) {
			auto p=model.step(.01,n%2);
			assert(!p.camera && p.controls && !p.start && p.playSeconds==.01);
		}
	}
	assert(model.begin(5,game,a,b,true));
	assert(!model.step(.1,true).start);
	auto low=model.step(3,false);
	finish(low,game);
	assert(fabs(low.playSeconds-.75)<.000001);
	game.field=true; game.level=4; game.round();
	assert(game.a.mounted && model.begin(6,game,game.a.p-game.a.face*8,game.b.p));
	assert(model.duration()>3);
	int signals=0;
	for(int i=0;i<600;++i) {
		auto f=model.step(1./60,false);
		if(f.start) { ++signals; finish(f,game); }
		if(f.stage==Stage::Entering) assert(f.mountedA && f.gateA==1);
	}
	assert(signals==1 && !model.begin(6,game,a,b));
	game.tick(.01f,Forward);
	assert(!model.begin(7,game,a,b));
	game.restart();
	assert(model.begin(7,game,game.a.p,game.b.p));
	finish(model.step(0,true),game);
	assert(model.begin(8,game,a,b));
	model.cancel();
	assert(!model.step(9,false).start && !model.state().camera);
	std::puts("GateEntrance: all stage skips, pause, held input, retry, mount and single start passed");
}
