#pragma once
#include "Duel.h"
#include "RecoverySupport.h"
#include <cmath>
#include <initializer_list>

namespace Sand {

// C-Recovery. One instance per rival, evaluated after Game::tick. Purely a
// pose producer. It cannot delay Fallen, apply impulses or move a gameplay root.
class DownedRecoil {
public:
	static constexpr float Duration=1.50f;
	enum : unsigned { LeftHand=1, RightHand=2 };
	enum class Stage { Off, Brace, FirstPush, Replant, LastPush, Settle };
	enum class Role { None, Support, Reach };

	// The owner must grant an actual pre-Chaos interval, never the reward
	// screen duration. All distances below are centimetres. The fixed frame
	// has its origin under the starting pelvis, +X toward the winner, +Z
	// along the checked ground normal. Left is index 0, right is index 1.
	struct Window {
		bool enabled=false, closed=false, canBeHit=true, canExecute=true;
		bool gearClear=false, grounded=false, chaos=false;
		unsigned bout=0;        // ID captured when this result was sealed
		unsigned hands=0;       // present, free, usable and clear to move
		float seconds=0;        // guaranteed total from the end of the fight
		float rearCm=0;         // obstacle distance aft of the starting pelvis
		float normalZ=0;        // world up dot ground normal
	};
	struct Chain {
		V joint;                // shoulder or hip relative to starting pelvis
		V end;                  // starting wrist or planted ankle, fixed frame
		float upper=0,lower=0;  // measured link lengths
	};
	struct Rig {
		float pelvisZ=0;
		Chain arms[2]{},legs[2]{};
	};
	struct Limb {
		V joint,bend,end;       // shoulder/elbow/wrist or hip/knee/ankle
		bool valid=false;
	};
	struct Hand {
		Limb arm;
		Role role=Role::None;
		V normal;               // desired palm normal
		float weight=0,load=0;
	};
	struct Pose {
		Stage stage=Stage::Off;
		V pelvis;               // visual hip in the fixed frame, never Fighter::p
		float leanBack=0,lookDown=0; // radians relative to starting posture
		Hand hands[2]{};
		Limb legs[2]{};
		bool active()const{return stage!=Stage::Off;}
	};

	void reset(){*this=DownedRecoil{};}

	// Sample the absolute game clock. An invalidated window cannot reopen
	// during this result, even if a stale valid snapshot arrives next frame.
	Pose sample(const Game& g,const Window& w,const Rig& entry){
		if(bout!=g.boutId){
			reset();
			bout=g.boutId;
		}
		if(stopped)return {};
		if(g.phase==Fight){
			if(previous>=0)stopped=true;
			return {};
		}
		const Fighter& f=g.b;
		if(!eligible(g,w)||g.wait<previous||g.wait>Duration)return stop();
		const auto limbs=SupportInput::from(f);
		const unsigned hands=w.hands&(limbs.usable[0].palm?3u:unsigned(RightHand));
		const unsigned feet=(limbs.usable[0].sole?1u:0u)|(limbs.usable[1].sole?2u:0u);
		if(!hands||!feet)return stop();
		if(previous<0){
			if(g.wait>.067f||!start(g,entry,hands,feet))return stop();
		}else if(hands!=freeHands||feet!=soles||slot!=f.slot||serial!=f.touchSerial){
			return stop();
		}
		if(!(w.rearCm>=clearance&&std::isfinite(w.rearCm)))return stop();
		previous=g.wait;
		Pose out;
		if(!evaluate(g.wait,out))return stop();
		return out;
	}

private:
	unsigned bout=0,serial=0,freeHands=0,soles=0;
	int slot=0,brace=0;
	bool stopped=false;
	float previous=-1,travel=0,intensity=0,clearance=0;
	Rig rig{};
	Pose stop(){stopped=true;return {};}

	static bool quiet(const Fighter& f){
		return f.swing==0&&!f.held&&!f.block&&!f.finisher&&f.parry==0&&
			f.throwing==Throw::None&&!f.mounted&&!f.posture.airborne();
	}
	static bool eligible(const Game& g,const Window& w){
		if(!w.enabled||w.chaos||!w.closed||w.canBeHit||w.canExecute||
		   !w.gearClear||!w.grounded||w.hands>3||!(w.normalZ>=.985f&&w.normalZ<=1.f)||
		   !(w.seconds>=Duration&&std::isfinite(w.seconds)))return false;
		const Fighter& f=g.b;
		return g.phase==Reward&&g.boutId&&w.bout==g.boutId&&g.card.venue==Venue::Arena&&
			!(g.longStory()&&storyBoss(g.level))&&g.wait>=0&&
			g.a.hp>0&&g.a.trauma.ending==Condition::Active&&!g.a.headLost&&
			f.hp==0&&f.trauma.ending==Condition::Incapacitated&&
			f.breath>0&&std::isfinite(f.breath)&&!f.headLost&&!f.bothLegsLost&&
			f.hop==0&&quiet(f)&&quiet(g.a);
	}
	static bool point(V p){return p.len()<250.f;}
	static bool chain(const Chain& c){
		return point(c.joint)&&point(c.end)&&c.upper>=15&&c.upper<=60&&
			c.lower>=15&&c.lower<=60;
	}
	bool start(const Game& g,const Rig& entry,unsigned hands,unsigned feet){
		const Fighter& f=g.b;
		if(!(entry.pelvisZ>=14&&entry.pelvisZ<=32&&std::isfinite(f.trauma.kick)))return false;
		for(int i=0;i<2;++i){
			if((hands&(1u<<i))&&(!chain(entry.arms[i])||entry.arms[i].end.z<5))return false;
			if((feet&(1u<<i))&&(!chain(entry.legs[i])||entry.legs[i].end.z<5))return false;
		}
		V toward=g.a.p-f.p;toward.z=0;
		if(!(toward.len()>.1f&&toward.len()<300.f&&f.push.len()<1.e4f))return false;
		const float side=dot(f.push,toward.unit().right());
		// Prefer the unstruck arm for weight bearing. A single arm is
		// reserved for support even when it is the weapon hand.
		brace=side>0?1:0;
		if(f.lastZone==Arm&&(f.lastSide==0||f.lastSide==1))brace=1-f.lastSide;
		if(hands!=3)brace=hands==RightHand?1:0;
		intensity=cap((f.trauma.kick-.36f)/1.26f);
		travel=(13+6*intensity)*(.6f+.4f*cap(f.breath/100))*
			   (feet==3?1.f:.60f)*(hands==3?1.f:.8f);
		rig=entry;freeHands=hands;soles=feet;slot=f.slot;serial=f.touchSerial;
		// Check the second plant and maximum heel extension before displaying
		// the first frame. Check actual samples again in case of contact loss.
		// Reserve 12 cm beyond the most rearward torso or arm joint.
		for(float t:{0.f,.15f,.30f,.43f,.50f,.66f,.82f,.94f,1.15f,1.28f,Duration}){
			Pose test;
			if(!evaluate(t,test))return false;
			clearance=fmaxf(clearance,12-test.pelvis.x);
			for(const auto& h:test.hands)if(h.arm.valid){
				const float back=fminf(h.arm.joint.x,fminf(h.arm.bend.x,h.arm.end.x));
				clearance=fmaxf(clearance,12-back);
			}
		}
		return true;
	}

	static float ease(float t,float a,float b){
		const float u=cap((t-a)/(b-a));
		return u*u*(3-2*u);
	}
	// Analytic two-link IK. An unreachable contact cancels the overlay,
	// never stretches the limb or slides a planted endpoint.
	static bool solve(const Chain& c,V root,V target,V pole,Limb& out){
		const V line=target-root;
		const float d=line.len(),a=c.upper,b=c.lower;
		if(!(d>fabsf(a-b)+.1f&&d<a+b-.1f&&target.z>=5))return false;
		const V axis=line*(1/d);
		const float x=(a*a-b*b+d*d)/(2*d);
		const V centre=root+axis*x;
		const float radius=sqrtf(fmaxf(0,a*a-x*x));
		V bend=pole-axis*dot(axis,pole);
		if(!(bend.len()>.001f))return false;
		bend=bend.unit();
		// Rotate the elbow pole on the IK circle when it would hit the sand.
		if(centre.z+bend.z*radius<7){
			const V rise=Up-axis*axis.z;
			const float lift=rise.len()*radius;
			if(!(lift>.001f&&centre.z+lift>=7))return false;
			const V up=rise.unit();
			const float h=cap((7-centre.z)/lift,-1,1);
			V across=bend-up*dot(up,bend);
			if(across.len()<.001f)across=cross(axis,up);
			bend=up*h+across.unit()*sqrtf(fmaxf(0,1-h*h));
		}
		out={root,centre+bend*radius,target,true};
		return out.bend.z>=6.99f;
	}

	bool evaluate(float t,Pose& p)const{
		const float land=ease(t,0,.30f),first=ease(t,.34f,.66f);
		const float lift=ease(t,.70f,.94f),last=ease(t,1.01f,1.28f);
		const float settle=ease(t,1.32f,Duration);
		const float effort=4*(first*(1-first)+.72f*last*(1-last));
		const float side=brace?1.f:-1.f;
		p.stage=t<.32f?Stage::Brace:t<.70f?Stage::FirstPush:t<.97f?Stage::Replant:
				t<1.32f?Stage::LastPush:Stage::Settle;
		// The heel(s) take the load during replant. Horizontal travel only
		// happens with a hand planted. Never move a collision capsule.
		p.pelvis={-travel*(.58f*first+.42f*last),side*(1.7f*land-.9f*lift),
				  rig.pelvisZ-1.4f*land+1.8f*effort-.45f*settle};
		p.leanBack=(.26f+.12f*intensity)*land-.075f*effort+.10f*settle;
		p.lookDown=.18f*land-.11f*first+.23f*settle;
		const float cs=cosf(p.leanBack),sn=sinf(p.leanBack);
		for(int i=0;i<2;++i){
			const float sign=i?1.f:-1.f;
			if(soles&(1u<<i)){
				const Chain& leg=rig.legs[i];
				if(!solve(leg,p.pelvis+leg.joint,leg.end,{.1f,.2f*sign,1},p.legs[i]))return false;
			}
			if(!(freeHands&(1u<<i)))continue;
			const Chain& c=rig.arms[i];
			const V d=c.joint;
			const V shoulder=p.pelvis+V{cs*d.x-sn*d.z,d.y,sn*d.x+cs*d.z};
			Hand& h=p.hands[i];
			V wrist;
			if(i==brace){
				// Fixed world-space palm on each push. Lift and move back
				// only between the two pushes, with no support load.
				h.role=Role::Support;
				const V anchor{-26-.58f*travel*lift,sign*33,5.5f};
				wrist=mix(c.end,anchor,land)+Up*(4*lift*(1-lift)*8);
				h.normal=Up*(-1);
				h.weight=land;
				h.load=ease(t,.30f,.32f)*(1-ease(t,.68f,.70f)+ease(t,.94f,.97f))*
					   (1-settle);
			}else{
				h.role=Role::Reach;
				h.weight=ease(t,.06f,.43f);
				const float reach=(c.upper+c.lower)*(.79f+.065f*intensity-.18f*settle);
				const V ahead=shoulder+V{reach,-4*sign,5+4*first-16*settle};
				wrist=mix(c.end,ahead,h.weight);
				h.normal=V{1,0,.18f-.3f*settle}.unit();
			}
			if(!solve(c,shoulder,wrist,{-.34f,sign,-.42f},h.arm))return false;
		}
		return true;
	}
};
} // namespace Sand
