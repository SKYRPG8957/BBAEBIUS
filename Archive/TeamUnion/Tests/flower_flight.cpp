#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../Source/BBAEBIUS/FlowerFlight.h"
#include "../Source/BBAEBIUS/Duel.h"
#include <cassert>
#include <cstdio>
#include <cmath>
#include <initializer_list>

using namespace Sand;
using Flight=FlowerFlight;

static Flight::Flower land(V hand,V bout,V wind,int hz) {
	Flight pool;
	int i=pool.cast(hand,bout,wind,411);
	assert(i==0);
	auto first=pool.at(0);
	assert(first.v.len()<=19.5f && first.v.z>0 && first.spin!=0);
	for(int n=0;n<6*hz && !pool.at(0).landed;++n) pool.step(1.f/hz,wind);
	auto f=pool.at(0);
	assert(f.landed && !f.touched && f.p.z==Flight::Radius);
	assert(f.angle!=first.angle && f.spin==0 && f.v.len()==0);
	assert((f.p-f.aim).len()<.19f);
	pool.step(.4f,{15,5,0});
	assert((pool.at(0).p-f.p).len()==0);
	return f;
}

static void fence() {
	// The wind changes after release, pushing the flowers back toward the seats.
	// A nearly tangential approach must not slip through the outside face.
	Flight pool({120,2.25f});
	bool struck=false;
	for(int k=0;k<24;++k) {
		pool.reset();
		assert(pool.cast({123,0,2.1f},{117,11,0},{},k)==0);
		for(int tick=0;tick<360 && !pool.at(0).landed;++tick) {
			pool.step(1.f/120,{float(k*2),0,0});
			auto f=pool.at(0);
			if(f.touched) {
				assert(f.p.z<=2.32f);
				assert(fabsf(V{f.p.x,f.p.y,0}.len()-120)>=.059f || f.landed);
				struck=true;
				break;
			}
		}
	}
	assert(struck);
}

int main() {
	const auto low=land({122.3f,0,1.75f},{109,1,0},{},60);
	assert(!low.diverted && (low.p-V{109,1,0}).len()<2);
	auto high=land({153,0,21},{0,0,0},{},60);
	assert(high.diverted && fabsf(high.p.len()-120)<1.7f);
	for(int hz:{30,60,120}) {
		const auto a=land({123,0,2},{109,1,0},{7,1,0},hz);
		assert(!a.diverted && (a.p-low.p).len()<.2f);
	}
	Flight calm,head;
	calm.cast({123,0,2},{109,1,0},{},411);
	head.cast({123,0,2},{109,1,0},{7,0,0},411);
	assert(head.at(0).v.x<calm.at(0).v.x);
	fence();
	Flight a,b;
	for(std::size_t i=0;i<Flight::Capacity;++i) {
		assert(a.cast({123,0,2},{114,1,0},{},unsigned(i))==int(i));
		assert(b.cast({123,0,2},{114,1,0},{},unsigned(i))==int(i));
	}
	assert(a.cast({123,0,2},{},{},0)==-1);
	a.step(.7f,{0,2,0}); b.step(.7f,{0,2,0});
	for(std::size_t i=0;i<Flight::Capacity;++i) {
		assert((a.at(i).p-b.at(i).p).len()==0 && a.at(i).spin==b.at(i).spin);
	}
	a.step(7,{});
	assert(a.cast({123,0,2},{114,1,0},{},7)==0);
	a.reset();
	assert(!a.at(0).active);
	std::puts("FlowerFlight: tiers, drag, fence, rest and 96 deterministic slots passed");
}
