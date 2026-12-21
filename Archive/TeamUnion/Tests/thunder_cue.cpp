#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../Source/BBAEBIUS/ThunderCue.h"
#include "../Source/BBAEBIUS/Duel.h"
#include <cassert>
#include <cstdio>
#include <cmath>
#include <initializer_list>

using namespace Sand;
using Cue=ThunderCue;
using K=Cue::Kind;

static Cue::Batch from(float distance,bool reduced=false) {
	Cue listener;
	listener.reset({distance,0,0});
	assert(listener.schedule(1,{},0));
	assert(!listener.schedule(1,{},0));
	auto batch=listener.step(3,{distance,0,0},false,reduced);
	assert(batch.count==(reduced?3:5));
	for(std::size_t i=0;i<batch.count;++i) {
		const auto& event=batch.events[i];
		assert(event.id==1 && int(event.kind)==int(i)+(reduced?2:0));
		assert(event.gain>0 && event.gain<=1 && event.duration>0);
		if(i) assert(batch.events[i-1].when<=event.when);
	}
	assert(!listener.step(1,{},false,false).count);
	return batch;
}

static void moving(int hz,float speed) {
	Cue model;
	model.reset({200,0,0});
	assert(model.schedule(1,{},0));
	int strikes=0;
	for(int i=1;i<=2*hz;++i) {
		auto batch=model.step(1./hz,{200+speed*i/hz,0,0},false,false);
		for(std::size_t k=0;k<batch.count;++k) if(batch.events[k].kind==K::Thunder) {
			++strikes;
			assert(fabs(batch.events[k].when-200./(343-speed))<.000002);
		}
	}
	assert(strikes==1);
}

int main() {
	const auto near=from(3.43f), far=from(343), reduced=from(343,true);
	assert(fabs(near.events[2].when-.01)<.000001 && fabs(far.events[2].when-1)<.000001);
	assert(far.events[2].gain<near.events[2].gain);
	for(int i=0;i<3;++i) {
		assert(reduced.events[i].when==far.events[i+2].when);
		assert(reduced.events[i].gain==far.events[i+2].gain);
	}
	for(int hz:{30,60,120}) for(float speed:{-12.f,18.f}) moving(hz,speed);
	Cue model;
	model.schedule(10,{343,0,0},0);
	model.schedule(11,{34.3f,0,0},.04);
	assert(!model.step(20,{200,0,0},true,false).count && model.time()==0);
	auto batch=model.step(2,{},false,false);
	assert(batch.count==10 && batch.events[4].kind==K::Thunder && batch.events[4].id==11);
	for(std::size_t i=1;i<batch.count;++i) assert(batch.events[i].when>=batch.events[i-1].when);
	assert(!model.schedule(9,{},.1));
	model.reset({});
	for(unsigned i=0;i<Cue::Capacity;++i) assert(model.schedule(i,{100,0,0},.1));
	assert(!model.schedule(555,{},0));
	assert(model.step(.12,{},false,true).count==0);
	model.reset({});
	assert(!model.step(3,{},false,false).count);
	Game g;
	g.climate.flash(g.a,g.b,g.a.p);
	const float hp=g.a.hp;
	const unsigned seed=g.climate.random.seed;
	model.reset(g.a.p);
	model.schedule(1,g.climate.impact,0);
	assert(model.step(.5,g.a.p,false,false).count==5);
	assert(hp==g.a.hp && seed==g.climate.random.seed && g.climate.struck==1);
	std::puts("ThunderCue: moving wave, overlapping events, reduction, pause and reset passed");
}
