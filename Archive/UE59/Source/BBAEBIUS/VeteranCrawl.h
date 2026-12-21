#pragma once
#include "Fighter.h"
#include <cmath>

namespace Sand {

class VeteranCrawl {
public:
	enum class Choice { Stay, Advance, Evade, Guard, Counter };
	struct Side { bool hand=true, palm=true, knee=true, sole=true; };
	struct Input {
		Side left{},right{};
		V opponent{},facing{1,0,0};
		float closing=0, skill=0, aggression=.5f, stamina=1, guard=1;
		bool eligible=false, blade=false, shield=false, opening=false, ready=true;

		static Input from(const Fighter& f,const Fighter& enemy,bool armed,bool shieldHeld) {
			Input in;
			in.left.hand=in.left.palm=!f.severed;
			in.right.hand=in.right.palm=!f.disarmed;
			in.left.knee=!f.missingLeg(false);
			in.right.knee=!f.missingLeg(true);
			in.left.sole=!f.missingFoot(false);
			in.right.sole=!f.missingFoot(true);
			in.opponent=enemy.p-f.p;
			in.opponent.z=0;
			in.facing=f.face;
			in.closing=dot(f.stride*f.speed-enemy.stride*enemy.speed,in.opponent.unit());
			in.skill=f.skill; in.stamina=cap(f.breath*.01f); in.guard=cap(f.guard*.01f);
			in.eligible=f.prone() && f.grounded && f.freeToAct() && !f.mounted && !f.root &&
			            !f.headLost && f.trauma.ending==Condition::Active && enemy.hp>0;
			in.blade=armed&&in.right.hand; in.shield=shieldHeld&&in.left.hand;
			in.ready=!f.cool && !f.held;
			in.opening=enemy.swing>0 && enemy.swing<=.38f;
			return in;
		}
	};
	struct Plan {
		Choice choice=Choice::Stay;
		V velocity{};
		float advance=0, evade=0, guard=0, counter=0;
		unsigned supports=0;
	};

	void reset() { cooldown=0; seen=false; }

	Plan step(float dt,const Input& in) {
		Plan p;
		if(!(dt>0)) return p;
		cooldown=fmaxf(0,cooldown-dt);
		const bool fresh=in.opening && !seen;
		seen=in.opening;
		if(!in.eligible || in.stamina<=0 || in.skill<.6f) return p;
		const bool blade=in.blade && in.right.hand;
		const bool shield=in.shield && in.left.hand;
		const bool left=in.left.hand && in.left.palm && !shield;
		const bool right=in.right.hand && in.right.palm && !blade;
		const bool legL=in.left.knee || in.left.sole, legR=in.right.knee || in.right.sole;
		p.supports=unsigned(left)+unsigned(right)+unsigned(legL)+unsigned(legR);
		if(!p.supports) return p;
		const V flat={in.opponent.x,in.opponent.y,0};
		const float distance=flat.len();
		if(distance<.001f) return p;
		const V axis=flat.unit();
		const float front=dot(axis,in.facing.unit());
		const float bold=cap(in.aggression), skill=cap(in.skill);
		const float rush=cap(in.closing/3), retreat=cap(-in.closing/3);
		const float proximity=cap((2.9f-distance)/1.9f);
		const float drive=cap(float(p.supports)*.3f)*(.35f+.65f*cap(in.stamina));
		p.advance=cap((.35f+.62f*bold)*(1-proximity)+.35f*retreat)*drive;
		p.evade=cap(.19f+proximity*(.75f-.51f*bold)+.37f*rush-.45f*retreat)*drive;
		if(shield && front>.2f && in.guard>.1f)
			p.guard=cap((proximity+.42f*rush)*(.63f+.27f*skill)*cap(in.guard));
		if(blade && in.ready && fresh && !cooldown && distance<=1.57f && front>.56f &&
		   in.stamina>.24f && skill>=.7f && bold>=.37f && !retreat) {
			p.counter=cap(.45f+.31f*skill+.24f*bold);
			p.choice=Choice::Counter;
			cooldown=1.55f;
			return p;
		}
		if(p.guard>0 && p.guard>=fmaxf(p.advance,p.evade)) p.choice=Choice::Guard;
		else if(p.evade>p.advance) {
			p.choice=Choice::Evade;
			const float lean=(left||legL) && !(right||legR)?-1.f:1.f;
			p.velocity=(axis*(-1)+axis.right()*(.55f*lean)).unit()*(.79f*p.evade);
		} else if(p.advance>0) {
			p.choice=Choice::Advance;
			p.velocity=axis*(.79f*p.advance);
		}
		return p;
	}

private:
	float cooldown=0;
	bool seen=false;
};

} // namespace Sand
