#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../Source/BBAEBIUS/WeaponGrip.h"
#include "../Source/BBAEBIUS/Duel.h"
#include <cassert>
#include <cstdio>
#include <cmath>
#include <initializer_list>

using namespace Sand;
using Grip=WeaponGrip;
static V mirror(V v) { return {v.x,-v.y,v.z}; }
static float angle(V a,V b) { return acosf(cap(dot(a.unit(),b.unit()),-1,1)); }
static void lengths(Grip::Arm before,Grip::Arm after,Grip::Limits limits) {
	V upper=after.elbow-after.shoulder, lower=after.wrist-after.elbow;
	assert((after.shoulder-before.shoulder).len()<=limits.clavicle+.0001f);
	assert(fabsf(upper.len()-(before.elbow-before.shoulder).len())<.0001f);
	assert(fabsf(lower.len()-(before.wrist-before.elbow).len())<.0001f);
	assert(angle(before.elbow-before.shoulder,upper)<=limits.shoulderTurn+.0002f);
	assert(angle(upper,lower)>=limits.minFlex-.0002f && angle(upper,lower)<=limits.maxFlex+.0002f);
}

int main() {
	Grip::Arm a{{0,-.2f,1.4f},{.2f,-.34f,1.2f},{.45f,-.2f,1.29f},{.03f,0,0}};
	Grip::Arm b{mirror(a.shoulder),mirror(a.elbow),mirror(a.wrist),mirror(a.palmOffset)};
	Grip::Handle spear{{.16f,0,1.3f},{1.85f,0,1.3f},.34f,.12f};
	auto p=Grip::solve(a,b,spear,1);
	assert(p.left.assigned && p.right.assigned && p.left.error<.0001f && p.right.error<.0001f);
	assert(fabsf(p.left.target.x-.5f)<.0001f && fabsf(p.right.target.x-.28f)<.0001f);
	spear.leftForward=false;
	auto swapped=Grip::solve(a,b,spear,1);
	assert((mirror(p.left.pose.elbow)-swapped.right.pose.elbow).len()<.0001f);
	assert((mirror(p.right.pose.wrist)-swapped.left.pose.wrist).len()<.0001f);
	spear.fore=spear.rear=.2f;
	auto crowded=Grip::solve(a,b,spear,1);
	assert(crowded.left.assigned && crowded.right.assigned);
	assert(crowded.right.target.x-crowded.left.target.x>.10f);
	Grip::Handle sword{{.31f,0,1.3f},{.44f,0,1.3f},.07f,.07f,false,true};
	auto shortGrip=Grip::solve(a,b,sword,1);
	assert(!shortGrip.left.assigned && shortGrip.right.assigned && shortGrip.right.error<.0001f);
	sword.twoHands=false;
	sword.front.x=.32f;
	assert(!Grip::solve(a,b,sword,1).right.assigned);
	spear.fore=1.4f;
	auto far=Grip::solve(a,b,spear,1);
	assert(far.right.error>.7f);
	lengths(b,far.right.pose,{});
	spear.fore=.34f;
	spear.rear=.12f;
	V previous=swapped.right.pose.wrist;
	for(int i=99;i>=0;--i) {
		auto hand=Grip::solve(a,b,spear,i*.01f).right;
		assert((hand.pose.wrist-previous).len()<.006f);
		lengths(b,hand.pose,{});
		previous=hand.pose.wrist;
	}
	assert((previous-b.wrist).len()==0);
	Grip::Limits tight{.012f,.28f,.35f,2.3f};
	for(int i=0;i<360;++i) {
		spear.butt=dir(Tau*i/360)*.88f+Up*1.4f;
		spear.front=spear.butt+Up;
		auto test=Grip::solve(a,b,spear,1,tight);
		lengths(b,test.right.pose,tight);
	}
	a.available=false;
	assert(!Grip::solve(a,b,spear,1).left.assigned);
	spear.leftForward=true;
	assert(!Grip::solve(a,b,spear,1).left.assigned);
	std::puts("WeaponGrip: spacing, handedness, limits, 360 targets and release passed");
}
