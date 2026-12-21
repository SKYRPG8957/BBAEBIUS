#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../Source/BBAEBIUS/VeteranCrawl.h"
#include "../Source/BBAEBIUS/Duel.h"
#include <cassert>
#include <cstdio>
#include <cmath>
#include <initializer_list>

using namespace Sand;
using Crawl=VeteranCrawl;
using Choice=Crawl::Choice;

int main() {
	Fighter f,enemy;
	f.skill=.92f; f.ankle=true; f.rightFoot=true; f.grounded=true; f.face={1,0,0};
	enemy.p={1.3f,0,0}; enemy.stride={-1,0,0}; enemy.speed=3;
	auto in=Crawl::Input::from(f,enemy,true,true);
	assert(in.eligible && !in.right.sole && in.left.sole && in.closing==3);
	Crawl model;
	auto guard=model.step(.01f,in);
	assert(guard.choice==Choice::Guard && guard.guard>0 && guard.supports==2);
	in.skill=.2f;
	assert(model.step(.1f,in).choice==Choice::Stay);
	in.skill=.91f; in.shield=false;
	auto evade=model.step(.01f,in);
	assert(evade.choice==Choice::Evade && evade.velocity.x<0);
	in.closing=-3;
	auto chase=model.step(.1f,in);
	assert(chase.choice==Choice::Advance && chase.velocity.x>0);
	in.closing=0; in.opponent={6,0,0};
	in.aggression=.2f;
	auto cautious=model.step(.1f,in);
	in.aggression=1;
	assert(model.step(.1f,in).advance>cautious.advance);
	enemy.swing=.26f;
	in=Crawl::Input::from(f,enemy,true,true);
	assert(model.step(.01f,in).choice==Choice::Counter);
	for(int k=0;k<60;++k) {
		in.opening=k%2;
		assert(!model.step(.02f,in).counter);
	}
	assert(!model.step(.7f,in).counter);
	in.opening=false; model.step(.01f,in);
	in.opening=true;
	assert(model.step(.01f,in).counter>0);
	model.reset();
	in.opponent={-1,0,0};
	auto behind=model.step(.1f,in);
	assert(!behind.guard && !behind.counter);
	in.opponent={1,0,0};
	in.right.hand=false;
	model.reset();
	assert(!model.step(.1f,in).counter);
	in.left.hand=false;
	in.left.knee=in.left.sole=in.right.knee=in.right.sole=false;
	auto none=model.step(.01f,in);
	assert(!none.supports && none.choice==Choice::Stay && !none.velocity.len() && !none.guard);
	in.left.knee=true;
	auto single=model.step(.1f,in);
	assert(single.supports==1 && single.choice==Choice::Evade && single.velocity.y<0);
	f.severed=true; f.legLost=true; f.bothLegsLost=true;
	in=Crawl::Input::from(f,enemy,false,true);
	auto oneHand=model.step(.01f,in);
	assert(oneHand.supports==1 && !oneHand.guard && !oneHand.counter);
	f.headLost=true;
	assert(model.step(.1f,Crawl::Input::from(f,enemy,true,true)).choice==Choice::Stay);
	f=Fighter{};
	assert(!Crawl::Input::from(f,enemy,false,false).eligible);
	assert(!model.step(0,in).counter);
	std::puts("VeteranCrawl: support masks, equipment, facing, skill and counter lockout passed");
}
