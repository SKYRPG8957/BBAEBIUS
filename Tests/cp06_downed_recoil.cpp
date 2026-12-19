#include "../Source/BBAEBIUS/DownedRecoil.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>

using namespace Sand;
namespace {
using R=DownedRecoil;
using Pose=R::Pose;
using Role=R::Role;
constexpr float tol=.001f; // cm
void near(V a,V b){assert((a-b).len()<tol);}

R::Rig seated(){
	R::Rig r;
	r.pelvisZ=18;
	for(int i=0;i<2;++i){
		const float s=i?1.f:-1.f;
		r.arms[i]={{0,18*s,44},{22,31*s,34},31.04f,31.63f};
		r.legs[i]={{0,11*s,-1},{48,16*s,8},38.1f,38.f};
	}
	return r;
}
R::Window permit(unsigned hands=3,unsigned bout=1){
	R::Window w;
	w.enabled=w.closed=w.gearClear=w.grounded=true;
	w.canBeHit=w.canExecute=false;
	w.bout=bout;w.hands=hands;w.seconds=R::Duration;w.rearCm=60;w.normalZ=1;
	return w;
}
void endBout(Game& g){
	assert(g.phase==Fight);
	g.b.finish(Condition::Incapacitated);
	g.tick(1.f/120,0);
	assert(g.phase==Reward&&g.a.hp>0&&g.b.hp==0&&g.purse.paidBout==g.boutId);
}
void off(const Pose& p){
	assert(!p.active());
	for(const auto& h:p.hands)assert(h.role==Role::None&&!h.arm.valid&&!h.weight&&!h.load);
	for(const auto& l:p.legs)assert(!l.valid);
	assert(p.pelvis.len()==0);
}
void check(const R::Limb& l,const R::Chain& c){
	assert(l.valid&&l.bend.z>=6.99f&&l.end.z>=5);
	assert(fabsf((l.bend-l.joint).len()-c.upper)<tol);
	assert(fabsf((l.end-l.bend).len()-c.lower)<tol);
}
void compare(const Pose& a,const Pose& b){
	assert(a.stage==b.stage);
	near(a.pelvis,b.pelvis);
	for(int i=0;i<2;++i){
		near(a.hands[i].arm.end,b.hands[i].arm.end);
		near(a.hands[i].arm.bend,b.hands[i].arm.bend);
		near(a.legs[i].bend,b.legs[i].bend);
		assert(fabsf(a.hands[i].load-b.hands[i].load)<.0001f);
	}
}

void rates(unsigned mask){
	Pose reference[46]{};
	for(int hz:{30,60,120}){
		Game g;
		endBout(g);
		R model;
		const auto w=permit(mask);
		const auto rig=seated();
		Pose prev{};
		int loadFrames=0,reaches=0;
		for(int n=0;n<=hz*3/2;++n){
			g.wait=float(n)/hz;
			const Pose p=model.sample(g,w,rig);
			if(mask==0){off(p);continue;}
			assert(p.active());
			compare(p,model.sample(g,w,{})); // paused or duplicate evaluation
			if(n%(hz/30)==0){
				if(hz==30)reference[n]=p;
				else compare(p,reference[n/(hz/30)]);
			}
			const int support=mask==2?1:0;
			const auto& planted=p.hands[support];
			assert(planted.role==Role::Support&&planted.normal.z==-1);
			if(planted.load>.999f){
				++loadFrames;
				assert(fabsf(planted.arm.end.z-5.5f)<tol);
				if(prev.hands[support].load>.999f)
					near(prev.hands[support].arm.end,planted.arm.end);
			}
			if(mask==3){
				const auto& palm=p.hands[1-support];
				assert(palm.role==Role::Reach&&palm.load==0);
				if(palm.weight>.99f){
					++reaches;
					assert(palm.normal.x>.95f&&palm.arm.end.x>palm.arm.joint.x+30);
				}
			}else assert(p.hands[1-support].role==Role::None);
			for(int i=0;i<2;++i){
				if(mask&(1u<<i))check(p.hands[i].arm,rig.arms[i]);
				else assert(!p.hands[i].arm.valid);
				check(p.legs[i],rig.legs[i]);
				near(p.legs[i].end,rig.legs[i].end);
			}
			if(n>0){
				const float back=prev.pelvis.x-p.pelvis.x;
				assert(back>=-tol&&back*hz<53);
				if(back>.001f)assert(planted.load>.6f);
				assert((prev.hands[support].arm.end-planted.arm.end).len()*hz<340);
			}
			if(g.wait>.76f&&g.wait<.87f)
				assert(planted.load==0&&planted.arm.end.z>7);
			prev=p;
		}
		if(mask){
			assert(loadFrames>hz*.5f&&prev.pelvis.x<-8);
			assert(mask==3?reaches>0:reaches==0);
		}
		g.wait=R::Duration+1.f/hz;
		off(model.sample(g,w,rig));
	}
}

void gates(){
	constexpr float nan=std::numeric_limits<float>::quiet_NaN();
	Game g;
	auto rig=seated();
	auto w=permit();
	off(R{}.sample(g,w,rig));
	endBout(g);
	off(R{}.sample(g,{},rig));
	// Model the actual CP06 order. No guaranteed pre-Chaos time, gear
	// still attached; a subsequent Weapons() call is already too late.
	auto stock=w;stock.seconds=0;stock.gearClear=false;
	R unmodified;
	off(unmodified.sample(g,stock,rig));
	stock.gearClear=true;stock.chaos=true;
	off(unmodified.sample(g,stock,rig));
	auto blocked=[&](auto change){
		Game a=g;auto b=w;auto c=rig;
		change(a,b,c);
		off(R{}.sample(a,b,c));
	};
	blocked([](Game&,auto& b,auto&){b.enabled=false;});
	blocked([](Game&,auto& b,auto&){b.closed=false;});
	blocked([](Game&,auto& b,auto&){b.canBeHit=true;});
	blocked([](Game&,auto& b,auto&){b.canExecute=true;});
	blocked([](Game&,auto& b,auto&){b.gearClear=false;});
	blocked([](Game&,auto& b,auto&){b.grounded=false;});
	blocked([](Game&,auto& b,auto&){b.chaos=true;});
	blocked([](Game&,auto& b,auto&){b.rearCm=4;});
	blocked([](Game&,auto& b,auto&){b.rearCm=37;}); // enough for hips only
	blocked([](Game&,auto& b,auto&){b.hands=7;});
	blocked([](Game&,auto& b,auto&){b.seconds=R::Duration-.01f;});
	blocked([](Game&,auto& b,auto&){b.normalZ=.7f;});
	blocked([&](Game&,auto& b,auto&){b.rearCm=nan;});
	blocked([&](Game&,auto& b,auto&){b.normalZ=nan;});
	blocked([&](Game&,auto&,auto& c){c.legs[0].upper=nan;});
	blocked([&](Game&,auto&,auto& c){c.arms[1].end.z=nan;});
	blocked([](Game&,auto&,auto& c){c.arms[0].end.x=195;});
	blocked([](Game&,auto&,auto& c){c.legs[0].end.x=66;}); // fails only on retreat
	blocked([](Game&,auto&,auto& c){c.pelvisZ=88;});
	blocked([](Game& a,auto&,auto&){a.b.hp=1;});
	blocked([](Game& a,auto&,auto&){a.a.hp=0;});
	blocked([](Game& a,auto&,auto&){a.b.headLost=true;});
	blocked([](Game& a,auto&,auto&){a.b.breath=0;});
	blocked([](Game& a,auto&,auto&){a.b.bothLegsLost=true;});
	blocked([](Game& a,auto&,auto&){a.b.legLost=a.b.ankle=a.b.rightFoot=true;});
	blocked([](Game& a,auto&,auto&){a.b.mounted=true;});
	blocked([](Game& a,auto&,auto&){a.a.mounted=true;});
	blocked([](Game& a,auto&,auto&){a.a.finisher=true;});
	blocked([](Game& a,auto&,auto&){a.a.swing=.05f;});
	blocked([](Game& a,auto&,auto&){a.b.block=true;});
	blocked([](Game& a,auto&,auto&){a.card.venue=Venue::Teams;});
	blocked([](Game& a,auto&,auto&){a.card.venue=Venue::Bridge;});
	blocked([](Game& a,auto&,auto&){a.extendedStory=true;a.series=Series::Story;a.level=2;});
	blocked([](Game& a,auto&,auto&){a.wait=.45f;});
	blocked([&](Game& a,auto&,auto&){a.wait=nan;});
	for(auto why:{Condition::Active,Condition::Immediate,Condition::Delayed})
		blocked([&](Game& a,auto&,auto&){a.b.trauma.ending=why;});
	for(int phase:{int(Fight),int(Defeat),int(Champion)})
		blocked([&](Game& a,auto&,auto&){a.phase=phase;});
}

void variations(){
	auto rig=seated();
	Game g;
	endBout(g);
	auto w=permit();
	g.b.push={0,-1,0};
	assert(R{}.sample(g,w,rig).hands[1].role==Role::Support);
	g.b.push={0,1,0};
	assert(R{}.sample(g,w,rig).hands[0].role==Role::Support);
	for(int side:{0,1}){
		g.b.lastZone=Arm;g.b.lastSide=side;
		assert(R{}.sample(g,w,rig).hands[1-side].role==Role::Support);
	}
	g.b.severed=true;
	rig.arms[0]={};
	off(R{}.sample(g,permit(1),rig));
	g.b.legLost=true;
	rig.legs[0]={};
	R single;
	assert(single.sample(g,w,rig).active());
	g.wait=1.4f;
	auto p=single.sample(g,w,rig);
	assert(p.active()&&!p.legs[0].valid&&p.legs[1].valid);
	assert(p.hands[0].role==Role::None&&p.hands[1].role==Role::Support);
	assert(p.pelvis.x<0&&p.pelvis.x>-10);
}

void lifetime(){
	Game g;
	endBout(g);
	const auto w=permit();
	const auto r=seated();
	auto interrupt=[&](auto change){
		Game a=g;auto b=w;
		R state;
		assert(state.sample(a,b,r).active());
		a.wait=.4f;
		assert(state.sample(a,b,r).active());
		change(a,b);
		off(state.sample(a,b,r));
		a=g;a.wait=.5f;
		off(state.sample(a,w,r));
	};
	interrupt([](Game&,auto& b){b.chaos=true;});
	interrupt([](Game&,auto& b){b.enabled=false;});
	interrupt([](Game&,auto& b){b.rearCm=0;});
	interrupt([](Game&,auto& b){b.hands=1;});
	interrupt([](Game& a,auto&){a.b.breath=0;});
	interrupt([](Game& a,auto&){a.b.trauma.ending=Condition::Delayed;});
	interrupt([](Game& a,auto&){a.wait=.1f;});
	interrupt([](Game& a,auto&){++a.b.touchSerial;});
	R live;
	assert(live.sample(g,w,r).active());
	const auto id=g.boutId;
	g.restart();
	off(live.sample(g,w,r));
	assert(g.boutId!=id);
	endBout(g);
	off(live.sample(g,w,r)); // old authority cannot leak through restart
	g.restart();
	endBout(g);
	assert(live.sample(g,permit(3,g.boutId),r).active());
}

void sweep(){
	const auto rig=seated();
	for(float kick:{.36f,.9f,1.62f})for(float breath:{1.f,40.f,100.f}){
		for(unsigned mask:{1u,2u,3u})for(int feet:{1,2,3})for(int hz:{30,60,120}){
			R state;Game g;
			endBout(g);
			g.b.breath=breath;
			g.b.trauma.kick=kick;
			g.b.ankle=feet!=3;
			g.b.rightFoot=feet==1;
			auto w=permit(mask);
			Pose prev;
			for(int n=0;n<=hz*3/2;++n){
				g.wait=float(n)/hz;
				auto p=state.sample(g,w,rig);
				assert(p.active());
				for(int i=0;i<2;++i){
					if(mask&(1u<<i))check(p.hands[i].arm,rig.arms[i]);
					if(feet&(1<<i))check(p.legs[i],rig.legs[i]);
					else assert(!p.legs[i].valid);
				}
				if(n){
					assert((p.pelvis-prev.pelvis).len()*hz<85);
					for(int i=0;i<2;++i){
						const auto& hand=p.hands[i];
						const auto& before=prev.hands[i];
						if(hand.load>.999f&&before.load>.999f)near(hand.arm.end,before.arm.end);
						assert((hand.arm.bend-before.arm.bend).len()*hz<520);
					}
				}
				prev=p;
			}
		}
	}
}
void noWrites(){
	Game g;R model;
	const auto r=seated();
	const auto w=permit();
	unsigned char bytes[sizeof(Game)];
	for(int i=0;i<150;++i){
		if(i==60)endBout(g);
		else g.tick(1.f/60,i<35?Guard:0);
		std::memcpy(bytes,&g,sizeof g);
		auto pose=model.sample(g,w,r);
		assert(pose.active()==(i>=60));
		assert(!std::memcmp(bytes,&g,sizeof g));
	}
}
}
int main(){
	for(unsigned m:{0u,1u,2u,3u})rates(m);
	gates();variations();lifetime();sweep();noWrites();
	std::puts("CP06 DownedRecoil: gates, 30/60/120 Hz, anchors, limb masks, abort, replay, immutable Game passed");
}
