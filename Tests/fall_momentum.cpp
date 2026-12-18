#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../Source/BBAEBIUS/FallMomentum.h"
#include "../Source/BBAEBIUS/Duel.h"
#include <cassert>
#include <cstdio>
#include <cmath>
#include <initializer_list>

using namespace Sand;
using Sweep=FallMomentum;
using Capsule=Sweep::Capsule;
using Blade=Sweep::Blade;

static Capsule vertical(float x,float y,unsigned id,unsigned part,float radius=.09f) {
	Sweep::Axis z{{x,y,-.4f},{x,y,.4f}};
	return {z,z,radius,id,part};
}

static void translation() {
	const Blade a{{-1,0,0},{-1,1,0}}, b{{1,0,0},{1,1,0}};
	Capsule c=vertical(0,.6f,2,Leg);
	auto hit=Sweep::first(a,b,.01f,.1f,1,&c,1).other;
	assert(hit.found && hit.part==Leg && fabsf(hit.seconds-.045f)<.00001f);
	assert(fabsf(hit.speed-20)<.001f && (hit.point-V{-.09f,.6f,0}).len()<.0001f);
	c.from=vertical(.5f,.6f,2,Leg).from;
	c.to=vertical(-.5f,.6f,2,Leg).to;
	hit=Sweep::first(a,b,.01f,.1f,1,&c,1).other;
	assert(hit.found && fabsf(hit.speed-30)<.001f && hit.relative.x>0);
	assert(!Sweep::first(a,a,.01f,.1f,1,&c,1).other.found);
	assert(!Sweep::first(a,b,.01f,0,1,&c,1).other.found);
	c=vertical(0,1.1005f,2,Arm);
	assert(!Sweep::first(a,b,.01f,.1f,1,&c,1).other.found);
	c=vertical(0,1.0995f,2,Arm);
	assert(Sweep::first(a,b,.01f,.1f,1,&c,1).other.found);
	c.from=c.to={{0,.4f,0},{0,.8f,0}};
	assert(Sweep::first(a,b,.01f,.1f,1,&c,1).other.found);
}

static void separate() {
	Capsule bodies[]={vertical(-.6f,.5f,1,Leg),vertical(-.4f,.5f,2,Arm),
		vertical(.2f,.5f,2,Head),vertical(.2f,.5f,2,Chest)};
	bodies[1].alreadyTouched=true;
	const Blade a{{-1,0,0},{-1,1,0}}, b{{1,0,0},{1,1,0}};
	for(int order=0;order<2;++order) {
		auto r=Sweep::first(a,b,.01f,.05f,1,bodies,4);
		assert(r.self.found && r.self.part==Leg && r.self.seconds<r.repeated.seconds);
		assert(r.repeated.found && r.repeated.part==Arm && r.repeated.seconds<r.other.seconds);
		assert(r.other.found && r.other.actor==2 && r.other.part==Chest);
		Capsule tmp=bodies[3]; bodies[3]=bodies[2]; bodies[2]=tmp;
	}
}

static V rotate(int i,int hz) { return dir(Tau*(float(i)/hz-.5f)*.5f); }
static Sweep::Hit rotation(int hz) {
	Capsule c=vertical(.94f,0,2,Arm,.07f);
	c.from=c.to={{.94f,0,0},{.94f,0,0}};
	for(int i=0;i<hz;++i) {
		auto h=Sweep::first({{},rotate(i,hz)},{{},rotate(i+1,hz)},.01f,1.f/hz,1,&c,1).other;
		if(!h.found) continue;
		h.seconds+=float(i)/hz;
		assert(fabsf(h.seconds-(.5f-asinf(.08f/.94f)*2/Tau))<.00002f);
		assert(fabsf(h.speed-Tau*.5f*sqrtf(.94f*.94f-.08f*.08f))<.0003f);
		return h;
	}
	assert(false);
	return {};
}

int main() {
	translation();
	separate();
	const auto ref=rotation(120);
	for(int hz:{30,60}) {
		const auto h=rotation(hz);
		assert((ref.point-h.point).len()<.00005f);
		assert(fabsf(h.seconds-ref.seconds)<.00002f);
	}
	// The blade slides a metre while closing a lateral gap of just 0.1 mm.
	Capsule sliding=vertical(.8f,.1001f,2,Arm);
	auto slow=Sweep::first({{0,0,0},{1,0,0}},{{1,.0002f,0},{2,.0002f,0}},.01f,.1f,1,&sliding,1).other;
	assert(slow.found && fabsf(slow.seconds-.05f)<.0002f);
	// A chord between blade tips would miss this arc entirely.
	Capsule c=vertical(.96f,0,2,Leg,.02f);
	const auto r=Sweep::first({{},dir(-1.4f)},{{},dir(1.4f)},.01f,.08f,1,&c,1);
	assert(r.other.found && r.other.seconds>.035f && r.other.seconds<.04f);
	std::puts("FallMomentum: continuous sweep, categories and angular first contact passed");
}
