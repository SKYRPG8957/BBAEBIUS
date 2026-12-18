#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../Source/BBAEBIUS/CrowdHands.h"
#include "../Source/BBAEBIUS/Duel.h"
#include <cassert>
#include <cstdio>
#include <cmath>
#include <initializer_list>

using namespace Sand;
using Hands=CrowdHands;
using Gesture=Hands::Gesture;

static Hands::Input person() {
	Hands::Input in;
	in.left={{0,-.23f,1.35f},{.28f,-.2f,1.1f},.55f,.085f};
	in.right={{0,.23f,1.35f},{.27f,.19f,1.1f},.59f,.095f};
	in.mouth={.1f,0,1.52f};
	in.gesture=Gesture::Clap;
	return in;
}

static int rhythm(int hz,unsigned seat) {
	Hands model(seat);
	auto in=person();
	int total=0;
	for(int sec=0;sec<10;++sec) {
		int sounds=0;
		for(int i=0;i<hz;++i) sounds+=model.step(in,1.f/hz,1).sounds;
		assert(sounds>=1 && sounds<=3);
		total+=sounds;
	}
	return total;
}

int main() {
	auto in=person();
	for(float arm:{.38f,.49f,.68f}) for(float width:{.065f,.09f,.12f}) {
		in.left.length=arm; in.right.length=arm+.03f;
		in.left.width=width; in.right.width=width+.008f;
		for(int k=0;k<=100;++k) {
			auto p=Hands::sample(in,k*.01f);
			assert(p.paired && p.gap>=-.00001f);
			assert((p.left-in.left.shoulder).len()<=in.left.length);
			assert((p.right-in.right.shoulder).len()<=in.right.length);
			if(k==0 || k==100) assert(fabsf(p.gap)<.00001f);
			if(k==50) assert(p.gap>.30f);
		}
	}
	in=person(); in.ceiling=1.26f;
	auto low=Hands::sample(in,0);
	assert(low.paired && low.left.z+in.left.width*.5f<=in.ceiling+.0001f);
	assert(low.right.z+in.right.width*.5f<=in.ceiling+.0001f);
	Hands model(45);
	auto phase=model.step(in,0,1).phase;
	assert(phase!=Hands(46).step(in,0,1).phase);
	assert(phase==Hands(45).step(in,0,1).phase);
	assert(!model.step(in,0,1).sounds);
	for(unsigned i=0;i<50;++i) assert(rhythm(30,i)==rhythm(120,i) && rhythm(60,i)==rhythm(120,i));
	in.left.occupied=true;
	auto hold=model.step(in,1,1);
	assert(!hold.paired && !hold.sounds && (hold.left-in.left.wrist).len()==0);
	in.ceiling=2; in.gesture=Gesture::Jeer;
	auto boo=model.step(in,1,1);
	assert(boo.atMouth && !boo.sounds && (boo.left-in.left.wrist).len()==0);
	assert((boo.right-in.mouth).len()<.16f);
	in.right.occupied=true;
	assert(!model.step(in,.1f,1).atMouth);
	in=person(); in.left.length=in.right.length=.03f;
	assert(!model.step(in,1,1).sounds);
	std::puts("CrowdHands: 909 poses, contact clearance, props and 50 seat rhythms passed");
}
