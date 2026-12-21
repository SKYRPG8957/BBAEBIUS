#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../Source/BBAEBIUS/ReinTension.h"
#include "../Source/BBAEBIUS/Duel.h"
#include <cassert>
#include <cstdio>
#include <cmath>
#include <initializer_list>

using namespace Sand;
using Model=ReinTension;
using Line=Model::Line;

static void fitted(const Model::Rope& rope,const Line& line) {
	assert(rope.visible && !rope.obstructed);
	assert((rope.points.front()-line.hand).len()==0 && (rope.points.back()-line.bit).len()==0);
	assert(rope.tension>=0 && rope.tension<=1 && std::isfinite(rope.path));
	for(std::size_t i=1;i<Model::Points;++i) for(int j=0;j<=8;++j) {
		V p=mix(rope.points[i-1],rope.points[i],j/8.f);
		assert(sqrtf(p.x*p.x+p.y*p.y)>=.2f);
	}
}

int main() {
	Model model;
	Model::Neck neck{{0,0,.5f},{0,0,2},.2f};
	Line l{{-.8f,-.055f,1.4f},{.8f,-.055f,1.4f},2};
	Line r{{-.8f,.055f,1.4f},{.8f,.055f,1.4f},2};
	auto level=model.step(l,r,neck,0,true);
	fitted(level.left,l); fitted(level.right,r);
	assert(fabsf(level.left.path-l.length)<.0002f && fabsf(level.pull)<.001f);
	assert(level.left.points[10].y<-.2f && level.left.points[10].z<l.hand.z-.1f);
	r.length=1.22f;
	auto pull=model.step(l,r,neck,0,true);
	assert(pull.pull>.8f && pull.right.shortfall>.38f && !pull.left.shortfall);
	for(float yaw:{1.56f,-1.56f,2.8f,0.f}) {
		auto turn=model.step(l,r,neck,yaw,true);
		fitted(turn.left,l); fitted(turn.right,r);
	}
	auto paused=model.step({}, {}, {},1,true,true);
	assert((paused.left.points[10]-pull.left.points[10]).len()==0);
	r.bit.z+=.25f;
	auto back=model.step(l,r,neck,.6f,true);
	fitted(back.left,l); fitted(back.right,r);
	assert(back.right.points.back().z==r.bit.z);
	Line same{l.hand,l.hand,0};
	auto folded=model.step(same,same,{},0,true);
	assert(folded.left.path<.00001f && !folded.left.tension);
	same.length=1;
	assert(fabsf(model.step(same,same,{},0,true).left.path-1)<.001f);
	l.held=false;
	auto released=model.step(l,r,neck,0,true);
	assert(!released.left.visible && released.right.visible);
	auto off=model.step(l,r,neck,0,false,true);
	assert(!off.left.visible && !off.right.visible && off.pull==0);
	r.hand={0,0,1};
	assert(model.step(l,r,neck,0,true).right.obstructed);
	std::puts("ReinTension: anchors, slack, one-sided pull, clearance, pause and release passed");
}
