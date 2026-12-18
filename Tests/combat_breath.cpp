#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../Source/BBAEBIUS/CombatBreath.h"
#include "../Source/BBAEBIUS/Duel.h"
#include <cassert>
#include <cstdio>
#include <cmath>
#include <initializer_list>

using namespace Sand;
struct Session { unsigned count=0; float phase=0; };

static Session train(int hz) {
	Fighter f;
	CombatBreath model;
	Session result;
	float base=0, sprint=0;
	for(int i=0;i<60*hz;++i) {
		const double seconds=double(i)/hz;
		const bool running=seconds>=10 && seconds<25;
		f.speed=running?6.44f:0;
		f.held=seconds>=15 && seconds<16;
		f.flash=seconds>=20 && seconds<20.5?.15f:0;
		auto p=model.step(f,1./hz,running?.9f:0);
		if(i==9*hz) base=p.frequency;
		if(i==24*hz) sprint=p.frequency;
		if(i==25*hz) assert(p.frequency>.7f);
		if(i==59*hz) assert(fabsf(p.frequency-base)<.001f);
		assert(p.expansion>=0 && p.expansion<=.026f);
		assert(p.leftLift==p.rightLift && p.leftLift<.017f);
		if(p.held) assert(!p.exhales);
		result.count+=p.exhales;
		result.phase=p.phase;
	}
	assert(base>.2f && sprint>base*3);
	return result;
}

int main() {
	const auto ref=train(120);
	assert(ref.count>=21 && ref.count<27);
	for(int hz:{30,60}) {
		auto s=train(hz);
		assert(s.count==ref.count && fabsf(s.phase-ref.phase)<.0001f);
	}
	Fighter f;
	f.face={0,1,0}; f.target=Head; f.weapon=1;
	CombatBreath model;
	auto before=model.step(f,1,0);
	f.held=1;
	auto hold=model.step(f,.05,0);
	assert(hold.held && before.phase==hold.phase);
	assert(!model.step(f,.2,0).held);
	f.held=0;
	f.receive(Slash,Leg,.5f,0);
	auto hit=model.step(f,.01,.3f);
	assert(hit.interrupted && hit.held && !hit.exhales);
	assert(!model.step(f,.05,.3f).interrupted);
	assert(!model.step(f,.25,.3f).held);
	assert(f.face.y==1 && f.target==Head && f.weapon==1);
	f.severed=true;
	const auto missing=model.step(f,.05f,.8f);
	assert(missing.leftLift==0 && missing.rightLift>0);
	f.finish(Condition::Incapacitated);
	auto silent=model.step(f,2,1);
	assert(silent.expansion==0 && !silent.exhales && !silent.frequency);
	f=Fighter{};
	auto restart=model.step(f,12,0);
	assert(restart.exhales==3 && fabsf(restart.phase-.7f)<.0001f);
	assert(!model.step(f,0,1).exhales);
	model.reset();
	f.trauma.fatigue=1; f.breath=30;
	assert(model.step(f,2,0).frequency>before.frequency);
	f.lung=9;
	f.decay(4);
	assert(f.hp==0 && !model.step(f,.2,1).frequency);
	f=Fighter{}; f.headLost=true;
	assert(!model.step(f,.2,1).frequency);
	std::printf("CombatBreath: %u exhales in 60 s at all three rates, interruption and restart passed\n",ref.count);
}
