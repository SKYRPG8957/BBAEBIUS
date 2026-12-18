#pragma once
#include "Duel.h"
#include <cmath>

namespace Sand {

class MotionComfort {
public:
	struct Input {
		float yaw=0, pitch=0;
		float sprint=0, mounted=0, phase=0, sideways=0;
		float hit=0, thunder=0, reduction=0;
		bool enabled=true;
	};
	struct View {
		float yaw=0, pitch=0;
		V localShift{};
		float roll=0, fovDelta=0;
	};
	static constexpr float MaxShift=.085f, ShiftRate=.68f;
	static constexpr float MaxRoll=2.1f, RollRate=13;
	static constexpr float MaxLens=8, LensRate=19;

	void reset() { *this=MotionComfort{}; }

	View step(float dt,const Input& in) {
		// Input rotation is never filtered, even when the effects clock stops.
		if(!in.enabled || in.reduction>=1) reset();
		view.yaw=in.yaw; view.pitch=in.pitch;
		if(!in.enabled || in.reduction>=1 || !(dt>0)) return view;
		const float h=fminf(.1f,dt);
		const float scale=1-cap(in.reduction);
		hit=fmaxf(cap(in.hit),hit*expf(-h*12));
		boom=fmaxf(cap(in.thunder),boom*expf(-h*7));
		if(hit<.0001f) hit=0;
		if(boom<.0001f) boom=0;
		clock=fmodf(clock+h,1.f);
		const float running=cap(in.sprint), riding=cap(in.mounted);
		const float stride=sinf(in.phase), kick=sinf(Tau*8*clock), rumble=sinf(Tau*4*clock);
		V target={-.038f*hit,
		          running*.019f*cosf(in.phase)+hit*.038f*rumble,
		          running*(.018f+.026f*riding)*stride+hit*.07f*kick+boom*.036f*rumble};
		if(target.len()>MaxShift) target=target.unit()*MaxShift;
		const V change=(target*scale-view.localShift)*(1-expf(-h*22));
		view.localShift=view.localShift+change*(change.len()>ShiftRate*h?ShiftRate*h/change.len():1);
		if(!running && !hit && !boom && view.localShift.len()<.000001f && h>=.00001f)
			view.localShift={};
		const float bank=cap(in.sideways,-1,1)*running*(1.6f+.45f*riding)+
		                 .81f*hit*rumble+.33f*boom*kick;
		const float lens=running*(6+2*riding)-hit*5-boom*1.5f;
		view.roll=follow(view.roll,cap(bank,-MaxRoll,MaxRoll),scale,RollRate,14,h);
		view.fovDelta=follow(view.fovDelta,cap(lens,-MaxLens,MaxLens),scale,LensRate,8,h);
		return view;
	}

private:
	View view{};
	float hit=0,boom=0,clock=0;
	static float follow(float current,float target,float scale,float rate,float response,float h) {
		const float change=(target*scale-current)*(1-expf(-response*h));
		const float next=current+cap(change,-rate*h,rate*h);
		return !target && fabsf(next)<.00001f && h>=.00001f?0:next;
	}
};

} // namespace Sand
