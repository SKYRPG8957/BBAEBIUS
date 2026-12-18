#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../Source/BBAEBIUS/SandWake.h"
#include "../Source/BBAEBIUS/Duel.h"
#include <cassert>
#include <cstdio>
#include <cmath>
#include <initializer_list>

using namespace Sand;
using Wake=SandWake;
using Contact=Wake::Contact;

static int trail(int hz,float distance,bool hoof,int kind) {
	Contact c;
	c.velocity={6,0,0}; c.pressure=1; c.distanceToEye=distance; c.hoof=hoof;
	c.snow=kind==Wake::Powder; c.water=kind==Wake::Mud; c.ice=kind==Wake::Chips;
	Wake model;
	int total=0;
	for(int i=0;i<2*hz;++i) {
		auto out=model.step(1.f/hz,c);
		const auto& b=out.material[kind];
		assert(out.total()==b.count && b.count<=Wake::PerKind);
		if(b.count) assert(b.velocity.x>0 && b.velocity.z>0);
		total+=out.total();
	}
	return total;
}

int main() {
	for(int kind=0;kind<4;++kind) {
		const int near=trail(30,1,false,kind);
		assert(near==trail(60,1,false,kind) && near==trail(120,1,false,kind));
		assert(near>trail(60,35,false,kind) && trail(30,80,false,kind)==0);
		assert(near<trail(120,1,true,kind));
	}
	assert(trail(60,0,false,Wake::Dust)==108);
	Wake model;
	Contact c;
	c.pressure=1;
	for(int i=0;i<90;++i) assert(model.step(.01f,c).total()==0);
	c.pressure=0; c.velocity={0,0,-5};
	assert(!model.step(.02f,c).total());
	c.pressure=1;
	auto landed=model.step(.02f,c);
	assert(landed.landing && landed.total()>0 && landed.material[0].velocity.z>0);
	assert(!model.step(.02f,c).total());
	c.velocity={9,0,0};
	model.step(.05f,c);
	c.velocity={0,-9,0};
	auto turn=model.step(.05f,c);
	assert(turn.total()>0 && turn.material[0].velocity.y<0 && turn.material[0].velocity.x>0);
	c.velocity={0,-2,0};
	auto brake=model.step(.1f,c), steady=model.step(.1f,c);
	assert(brake.total()>0 && brake.material[0].velocity.z>steady.material[0].velocity.z);
	c.velocity={}; assert(model.step(.1f,c).total()==0);
	c.normal={0,1,1}; c.velocity={30,0,0}; c.hoof=true;
	c.ice=.3f; c.snow=.4f; c.water=.5f;
	auto full=model.step(20,c);
	for(auto b:full.material) {
		assert(b.count>0 && b.count<=Wake::PerKind);
		assert(dot(b.velocity,c.normal)>0);
	}
	assert(full.total()<=96);
	assert(!model.step(0,c).total());
	c.velocity={};
	assert(!model.step(.01f,c).total());
	model.reset();
	c.normal=Up; c.velocity={0,0,-5};
	assert(model.step(.01f,c).landing);
	std::puts("SandWake: 12 m = 108 dust, Hz parity, materials, landing, braking and bounds passed");
}
