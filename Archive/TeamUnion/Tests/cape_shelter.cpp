#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../Source/BBAEBIUS/CapeShelter.h"
#include "../Source/BBAEBIUS/Duel.h"
#include <cassert>
#include <cstdio>
#include <cmath>
#include <initializer_list>

using namespace Sand;
using Cape=CapeShelter;

static Cape::Input pose(float yaw,bool lifted,bool mounted) {
	Cape::Input in;
	const V f=dir(yaw),r=f.right();
	in.back=f*(-1);
	in.left=r*(-.24f)+Up*1.75f;
	in.right=r*.24f+Up*1.75f;
	for(std::size_t i=0;i<Cape::Count;++i) {
		const float side=float(i%Cape::Columns)*.12f-.24f;
		in.authored[i]=r*side+Up*(1.75f-float(i/Cape::Columns)*.18f)-f*.02f;
	}
	in.torso={Up*.8f,Up*1.43f,.215f};
	const V shield=f*(-.23f)-r*.155f+Up*(lifted?1.2f:.15f);
	in.shield={shield-Up*.15f,shield+Up*.15f,.19f};
	in.mounted=mounted;
	in.saddle={Up*.72f-f*.23f,Up*.72f-f*.42f,.17f};
	return in;
}

static void verify(const Cape::Input& in,const Cape::Result& out) {
	assert((out.points[0]-in.left).len()<.00001f);
	assert((out.points[4]-in.right).len()<.00001f);
	assert(out.finalDepth<.0001f && out.pinDepth==0);
	for(std::size_t i=0;i<Cape::Count;++i) {
		assert((in.authored[i]+out.delta[i]-out.points[i]).len()<.0001f);
		assert(out.delta[i].len()<.8f);
		if(i<Cape::Columns) continue;
		for(auto body:{in.torso,in.shield,in.mounted?in.saddle:Cape::Capsule{}}) {
			if(body.radius<=0) continue;
			for(int k=0;k<=20;++k)
				assert((out.points[i]-mix(body.a,body.b,k/20.f)).len()>=body.radius+.011f);
		}
	}
}

int main() {
	Cape model;
	auto in=pose(0,false,false);
	const auto free=model.step(.016f,in);
	verify(in,free);
	assert(free.initialDepth>.17f);
	in=pose(0,true,false);
	const auto shield=model.step(.016f,in);
	verify(in,shield);
	assert(shield.points[16].x<free.points[16].x-.1f);
	in=pose(0,true,true);
	const auto mounted=model.step(.016f,in);
	verify(in,mounted);
	assert(mounted.points[32].x<shield.points[32].x-.25f);
	for(int i=0;i<240;++i) {
		in=pose(i*.19f,i%7<4,i%9<6);
		in.wet=i%2;
		verify(in,model.step(i%10==0?.35f:1.f/60,in));
	}
	auto test=pose(0,true,true);
	Cape dry,wet;
	dry.step(.01f,test); wet.step(.01f,test);
	test.torso=test.saddle=test.shield={};
	auto released=dry.step(.05f,test);
	test.wet=1;
	auto damp=wet.step(.05f,test);
	assert(damp.damping>released.damping && damp.points[32].z<released.points[32].z);
	assert(fabsf(damp.delta[32].x)<fabsf(released.delta[32].x));
	test.left.z=8;
	assert(wet.step(0,test).points[0].z==damp.points[0].z);
	wet.reset();
	assert(wet.step(.01f,test).points[0].z==8);
	test.torso={test.left,test.left,.1f};
	auto blocked=wet.step(.01f,test);
	assert(blocked.pinDepth>.1f && blocked.points[0].z==8);
	std::puts("CapeShelter: pins, shield lift, saddle, wet decay and 240 intersecting poses passed");
}
