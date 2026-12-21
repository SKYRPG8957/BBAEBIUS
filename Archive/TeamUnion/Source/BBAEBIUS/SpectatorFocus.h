#pragma once
#include "Duel.h"
#include <cmath>

namespace Sand {

class SpectatorFocus {
public:
	struct Seat { V eye, inward; };
	struct Runner { V chest, velocity; };
	enum class Watch { Rest, First, Second, Exchange };
	struct Pose {
		Watch watch=Watch::Rest;
		V target{};
		float torsoYaw=0, headYaw=0, headPitch=0, eyeYaw=0, eyePitch=0;
		bool behind=false;
	};

	// Semi-axes at this row. The perpendicular to the ellipse is not radial.
	static Seat ellipse(float angle,float major,float minor,float eyeHeight) {
		const V r=dir(angle);
		major=fmaxf(1,major); minor=fmaxf(1,minor);
		return {{major*r.x,minor*r.y,eyeHeight},V{-r.x/major,-r.y/minor,0}.unit()};
	}

	SpectatorFocus(Seat s,unsigned seatId) : seat(s) {
		seat.inward.z=0;
		if(seat.inward.len()<.001f) seat.inward={1,0,0};
		seat.inward=seat.inward.unit();
		unsigned h=seatId+0x9e3779b9u;
		h=(h^(h>>16))*0x7feb352du;
		h=(h^(h>>15))*0x846ca68bu;
		h^=h>>16;
		reaction=.085f+.19f*float(h&65535u)/65535;
		preference=float(h>>16)/65535-.5f;
		reset();
	}

	void reset() {
		pose={};
		pose.target=seat.eye+seat.inward;
		pending=Watch::Rest; age=0; side=preference<0?-1.f:1.f;
	}

	const Pose& step(float dt,Runner a,Runner b) {
		if(!(dt>0)) return pose;
		const V mid=mix(a.chest,b.chest,.5f);
		const float separation=(b.chest-a.chest).len();
		const float margin=pose.watch==Watch::Exchange?7.f:5.5f;
		Watch wanted=Watch::Exchange;
		if(separation>margin) {
			const float bias=pose.watch==Watch::First?.12f:pose.watch==Watch::Second?-.12f:0;
			wanted=salience(a)-salience(b)+bias+.24f*preference>=0?Watch::First:Watch::Second;
		}
		if(pending!=wanted) { pending=wanted; age=0; }
		if(wanted!=pose.watch) {
			const V event=wanted==Watch::Exchange?mid:wanted==Watch::First?a.chest:b.chest;
			const float delay=reaction+.18f*cap((event-seat.eye).len()/240.f);
			age+=dt;
			if(age>=delay) {
				pose.watch=wanted;
				dt=fminf(dt,age-delay);
			}
		}
		if(pose.watch==Watch::Rest) return pose;
		pose.target=pose.watch==Watch::Exchange?mid:pose.watch==Watch::First?a.chest:b.chest;
		const V delta=pose.target-seat.eye;
		const float x=dot(delta,seat.inward), y=dot(delta,seat.inward.right());
		const float range=sqrtf(x*x+y*y);
		pose.behind=x<0;
		// Keep turning to the same side inside the blind cone across +/- pi.
		float yaw=range>.001f?atan2f(y,x):0;
		if(fabsf(yaw)>2.62f) yaw=side*2.62f;
		else if(fabsf(yaw)>.015f) side=yaw>0?1.f:-1.f;
		const float pitch=atan2f(delta.z,fmaxf(.001f,range));
		pose.torsoYaw=follow(pose.torsoYaw,cap(yaw*.51f,-.93f,.93f),4,1.55f,dt);
		const float neck=yaw-pose.torsoYaw;
		pose.headYaw=follow(pose.headYaw,cap(neck,-1.12f,1.12f),8,3.7f,dt);
		pose.headPitch=follow(pose.headPitch,cap(.81f*pitch,-.83f,.58f),7,2.8f,dt);
		pose.eyeYaw=follow(pose.eyeYaw,cap(neck-pose.headYaw,-.34f,.34f),24,8,dt);
		pose.eyePitch=follow(pose.eyePitch,cap(pitch-pose.headPitch,-.26f,.26f),24,8,dt);
		return pose;
	}

private:
	Seat seat;
	Pose pose;
	Watch pending=Watch::Rest;
	float reaction=0, preference=0, age=0, side=1;
	float salience(Runner r) const {
		return 1.4f*cap(r.velocity.len()/16.f)+1.f/(1.f+(r.chest-seat.eye).len()*.043f);
	}
	static float follow(float x,float goal,float rate,float speed,float dt) {
		return x+cap((goal-x)*(1-expf(-rate*dt)),-speed*dt,speed*dt);
	}
};

} // namespace Sand
