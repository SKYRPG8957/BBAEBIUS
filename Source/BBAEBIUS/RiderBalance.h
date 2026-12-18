#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <initializer_list>

namespace Sand {

// Fast math can assume float arguments passed by value are finite. Inspect
// each sample by reference before feeding it to the persistent springs.
inline bool riderFinite(const float& sample) {
	std::uint32_t bits;
	static_assert(sizeof(bits) == sizeof(sample));
	std::memcpy(&bits, &sample, sizeof(bits));
	return (bits & 0x7f800000u) != 0x7f800000u;
}

// Offsets from the seated pose in saddle space.
struct RiderTarget {
	float forward = 0, right = 0, up = 0; // cm
	float pitch = 0, bank = 0;           // radians, positive forward / right
};

struct RiderOffset {
	float forward = 0, right = 0, up = 0;

	bool isFinite() const {
		return riderFinite(forward) && riderFinite(right) && riderFinite(up);
	}

	float squaredDistance(RiderOffset b) const {
		const float x = forward - b.forward, y = right - b.right, z = up - b.up;
		return x*x + y*y + z*z;
	}

	void approach(RiderOffset b, float fraction) {
		forward += fraction * (b.forward - forward);
		right += fraction * (b.right - right);
		up += fraction * (b.up - up);
	}
};

// Motion of the contact points relative to the rider's moving origin (cm).
struct SaddleMotion {
	RiderOffset seat, leftStirrup, rightStirrup;
	float pitch = 0, bank = 0;

	static constexpr RiderOffset seatRest{2.53f, 0, 165.43f};
	static constexpr RiderOffset leftRest{2.43f, -36.91f, 81.26f};
	static constexpr RiderOffset rightRest{2.43f, 36.91f, 81.26f};

	// War Horse by vinish.dev (CC BY 4.0). Both callbacks return a bind point's
	// displacement under one bone, in the horse's forward/right/up frame.
	template<class SpineDelta, class ChestDelta>
	static SaddleMotion warHorse(float bob, const SpineDelta& spine, const ChestDelta& chest) {
		auto sample = [](const auto& delta) {
			return SaddleMotion{delta(seatRest), delta(leftRest), delta(rightRest)};
		};
		auto back = sample(spine), front = sample(chest);
		// Keep all three points on the same bone if the other sample is unusable.
		if (!back.valid()) {
			if (!front.valid()) return back;
			back = front;
		} else if (!front.valid()) front = back;
		auto blend = [bob](RiderOffset a, RiderOffset b) {
			// Approximate the leather and steel skin weights. Bob already moves the rider.
			return RiderOffset{.48f * a.forward + .52f * b.forward,
			                   .48f * a.right + .52f * b.right,
			                   .48f * a.up + .52f * b.up - bob};
		};
		const auto s = blend(back.seat, front.seat);
		const auto l = blend(back.leftStirrup, front.leftStirrup);
		const auto r = blend(back.rightStirrup, front.rightStirrup);
		// The seat-to-stirrup axis pitches with the horse when it rears.
		constexpr float x = seatRest.forward - leftRest.forward, z = seatRest.up - leftRest.up;
		const float dx = s.forward - .5f * (l.forward + r.forward);
		const float dz = s.up - .5f * (l.up + r.up);
		const float tilt = std::atan2(z * dx - x * dz, z * (z + dz) + x * (x + dx));
		const float roll = std::atan2(l.up - r.up, rightRest.right - leftRest.right + r.right - l.right);
		return {s, l, r, tilt, roll};
	}

	bool valid() const {
		// Reject missing sockets and absolute/world coordinates. The largest
		// observed bind-relative excursion is 44 cm during Rear.
		auto local = [](const RiderOffset& p) {
			return p.isFinite() && p.squaredDistance({}) <= 60.f*60.f;
		};
		return local(seat) && local(leftStirrup) && local(rightStirrup)
		    && riderFinite(pitch) && riderFinite(bank)
		    && std::fabs(pitch) <= 1.f && std::fabs(bank) <= 1.f;
	}
};

struct RiderPose {
	RiderTarget pelvis, back, leftFoot, rightFoot;
	float contactWeight = 0; // blend for the two stirrup IK goals

	// Inputs and output in rider component space (cm). Rotate the boot's
	// ankle-to-sole vector by its desired orientation before calling.
	bool ankleGoal(bool right, const RiderOffset& hip, const RiderOffset& ankleToSole,
	               const float& thigh, const float& calf, RiderOffset& goal) const {
		if (!riderFinite(contactWeight) || contactWeight <= 0 || !hip.isFinite() || !ankleToSole.isFinite()
		    || !riderFinite(thigh) || !riderFinite(calf) || thigh < 1 || calf < 1) return false;
		const auto& rest = right ? SaddleMotion::rightRest : SaddleMotion::leftRest;
		const auto& foot = right ? rightFoot : leftFoot;
		// Stable.inl moves the rider by 72 cm plus the bob removed in warHorse().
		const RiderOffset ankle{rest.forward + foot.forward - ankleToSole.forward,
		                        rest.right + foot.right - ankleToSole.right,
		                        rest.up - 72.f + foot.up - ankleToSole.up};
		const float d2 = hip.squaredDistance(ankle);
		if (!riderFinite(d2) || d2 < .0001f) return false;
		// Leave a small bend at full extension, as in FCastProxy::Reach.
		const float distance = std::sqrt(d2);
		const float reach = std::fmin(thigh + calf - .15f, std::fmax(std::fabs(thigh - calf) + .1f, distance));
		goal = hip;
		goal.approach(ankle, reach / distance);
		return true;
	}
};

class RiderBalance {
	// Exact critical damping for a held target. Keep velocity across rein changes.
	struct Spring {
		float value = 0, velocity = 0;

		void follow(float target, float rate, float dt) {
			const float decay = std::exp(-rate * dt);
			const float error = value - target;
			const float drift = (velocity + rate * error) * dt;
			value = target + (error + drift) * decay;
			velocity = (velocity - rate * drift) * decay;
		}
	};

	Spring pace, turn, inertia, rise, sweep;
	SaddleMotion support;
	float hold = 0, contactWeight = 0;
	float velocityX = 0, velocityY = 0; // planar velocity in world axes, m/s
	bool seated = false, haveVelocity = false;
	static constexpr float gallop = 16.27f;
	static constexpr float maxAcceleration = 32.f; // mounted acceleration in Game::update

	static float paceSpeed(float speed) {
		return std::fmax(0.f, std::fmin(speed, gallop));
	}

	SaddleMotion estimated() const {
		const float brace = 1.6f * inertia.value - .35f * sweep.value;
		auto foot = [&](float side) {
			const float inside = side * turn.value;
			return RiderOffset{brace + .5f * inside, .4f * turn.value, .25f * rise.value + .9f * inside};
		};
		return {{.7f * sweep.value, 0, 1.2f * rise.value}, foot(-1), foot(1)};
	}

	void followSupport(const SaddleMotion* contact, float dt) {
		if (contact && contact->valid()) {
			hold = .05f;
			contactWeight = seated ? contactWeight + 10.f * dt : 1.f;
		} else {
			contact = nullptr;
			const float held = std::fmin(dt, hold);
			hold -= held;
			dt -= held;
			if (dt <= 0) return;
			contactWeight -= 10.f * dt;
		}
		// Round off sub-frame residue so the IK switch closes at the same time at every rate.
		if (contactWeight < 1.e-6f) contactWeight = 0;
		if (contactWeight > 1.f - 1.e-6f) contactWeight = 1;
		const SaddleMotion goal = contact ? *contact : estimated();
		// Interpolate all three contacts together so the feet cannot outrun the
		// pelvis. Rear can move the seat 44 cm in a 1/6 s clip transition.
		const bool rearing = std::fabs(goal.pitch) > .05f || std::fabs(support.pitch) > .05f;
		const float limit = (contact && rearing ? 320.f : 150.f) * dt;
		const float distance2 = std::fmax(support.seat.squaredDistance(goal.seat),
			std::fmax(support.leftStirrup.squaredDistance(goal.leftStirrup),
			          support.rightStirrup.squaredDistance(goal.rightStirrup)));
		const float angle = std::fmax(std::fabs(goal.pitch - support.pitch), std::fabs(goal.bank - support.bank));
		if (!seated || (distance2 <= limit*limit && angle <= limit / 50.f)) {
			support = goal;
			return;
		}
		const float fraction = limit / std::fmax(std::sqrt(distance2), 50.f * angle);
		support.seat.approach(goal.seat, fraction);
		support.leftStirrup.approach(goal.leftStirrup, fraction);
		support.rightStirrup.approach(goal.rightStirrup, fraction);
		support.pitch += fraction * (goal.pitch - support.pitch);
		support.bank += fraction * (goal.bank - support.bank);
	}

	RiderPose pose() const {
		const float lateral = turn.value, surge = inertia.value;
		const float swing = sweep.value;
		const RiderOffset seat = support.seat;
		RiderPose result;
		result.contactWeight = contactWeight;
		result.pelvis = {1.8f * surge + seat.forward, 3.4f * lateral + seat.right, seat.up,
		                 support.pitch + .05f * surge + .025f * swing, support.bank + .09f * lateral};

		// Aim a point 30 cm above the hips along the tilted spine.
		const float pitch = .21f * pace.value + .12f * surge + .025f * swing;
		const float bank = .18f * lateral;
		const float height = 30.f * std::cos(pitch);
		result.back = {result.pelvis.forward + 30.f * std::sin(pitch),
		               result.pelvis.right + height * std::sin(bank),
		               result.pelvis.up + height * std::cos(bank) - 30.f, pitch, bank};

		// Let the ankle absorb half the saddle pitch while keeping the sole planted.
		auto foot = [&](RiderOffset point) -> RiderTarget {
			return {point.forward, point.right, point.up, .5f * support.pitch - .06f * surge + .02f * swing,
			        support.bank + .04f * lateral};
		};
		result.leftFoot = foot(support.leftStirrup);
		result.rightFoot = foot(support.rightStirrup);
		return result;
	}

	RiderPose advance(float elapsed, float speed, float lateral, float forward, float phase,
	                  const SaddleMotion* contact) {
		// Limit catch-up after a hitch. Never advance the horse or the game clock.
		const float dt = std::fmin(elapsed, .05f);
		const float stride = speed / gallop;
		const float angle = 6.283185307f * std::remainder(phase, 1.f);
		// Scale the equilibrium lean atan(lateral acceleration / g) for a seated rider.
		turn.follow(.72f * std::atan(lateral / 9.81f), 13.f, dt);
		// Retain the last braking impulse at zero speed, then unload at rest.
		const float load = std::fmin(1.f, 4.f * (stride + pace.value));
		const float braking = std::fmax(-1.f, std::fmin(1.f, -forward / maxAcceleration));
		inertia.follow(braking * load, 15.f, dt);
		pace.follow(stride, 12.f, dt);
		rise.follow(stride * std::sin(angle), 28.f, dt);
		sweep.follow(stride * std::cos(angle), 28.f, dt);
		followSupport(contact, dt);
		seated = true;
		return pose();
	}

public:
	void reset() { *this = RiderBalance{}; }

	// Seconds, m/s, rad/s (+right), m/s^2 (+accelerating), cycles (FWarHorse::Phase).
	RiderPose update(bool mounted, const float& elapsed, const float& speedMps, const float& turnRate,
	                 const float& acceleration, const float& phase, const SaddleMotion* contact = nullptr) {
		if (!mounted) {
			reset();
			return {};
		}
		if (!riderFinite(elapsed) || elapsed <= 0 || !riderFinite(speedMps) || !riderFinite(turnRate) ||
		    !riderFinite(acceleration) || !riderFinite(phase))
			return pose();
		haveVelocity = false;
		const float speed = paceSpeed(speedMps);
		return advance(elapsed, speed, speed * turnRate, acceleration, phase, contact);
	}

	// Pass Game::a after tick. Fighter::face can track an opponent even when the
	// horse moves sideways. Measure velocity in world space before projecting it.
	template<class Rider>
	RiderPose follow(const Rider& rider, const float& elapsed, const float& phase,
	                 const SaddleMotion* contact = nullptr) {
		if (!rider.mounted || !riderFinite(rider.hp) || rider.hp <= 0) {
			reset();
			return {};
		}
		const auto& face = rider.face;
		const auto& stride = rider.stride;
		auto isDirection = [](const auto& v) {
			return riderFinite(v.x) && riderFinite(v.y) && std::fabs(v.x*v.x + v.y*v.y - 1.f) < .01f;
		};
		if (!riderFinite(elapsed) || elapsed <= 0 || !riderFinite(phase) || !riderFinite(rider.speed) ||
		    !isDirection(face) || (rider.speed > .05f && !isDirection(stride)))
			return pose();
		// Game::walk leaves the last stride in place at rest. Game::tick caps time at 100 ms.
		const float speed = paceSpeed(rider.speed);
		const float vx = speed > .05f ? stride.x * speed : 0.f;
		const float vy = speed > .05f ? stride.y * speed : 0.f;
		const float dt = std::fmin(elapsed, .1f);
		float dx = haveVelocity ? vx - velocityX : 0.f;
		float dy = haveVelocity ? vy - velocityY : 0.f;
		// Charging scales speed in a single frame. Spread that change over time
		// using the horse's acceleration limit, preserving the direction of travel.
		const float limit = maxAcceleration * dt;
		const float distance2 = dx*dx + dy*dy;
		if (distance2 > limit * limit) {
			const float fraction = limit / std::sqrt(distance2);
			dx *= fraction;
			dy *= fraction;
			velocityX += dx;
			velocityY += dy;
		} else {
			velocityX = vx;
			velocityY = vy;
		}
		haveVelocity = true;
		const float lateral = (face.x * dy - face.y * dx) / dt;
		const float forward = (face.x * dx + face.y * dy) / dt;
		return advance(elapsed, speed, lateral, forward, phase, contact);
	}
};

// The horse keeps its own world transform until the rider has both supports.
// Targets are absolute world cm (RiderOffset forward/right/up = X/Y/Z).
// Evaluate once per rider after the tack has been sampled. The animation
// proxy receives a Step by value and converts the targets to component space.
class SaddleTransfer {
	using P=RiderOffset;
public:
	static constexpr float Duration=2.65f;
	struct Site {
		P seat,left,right,grip,ground; // seated pelvis, bars, handhold, landing floor
		float yaw=0,pitch=0; // horse heading and boot pitch on bar, rad
	};
	struct Pose {
		P pelvis,left,right,hand; // the two feet are leather sole contacts
		float yaw=0,leftYaw=0,rightYaw=0,leftPitch=0,rightPitch=0,lean=0;
		float leftWeight=0,rightWeight=0,handWeight=0,seatWeight=0;
	};
	enum class Change { None,Mount,Ground,Fall };
	struct Step {
		Pose pose{};
		P velocity{}; // pelvis velocity, world cm/s, retained on release
		float progress=0,seconds=0; // 0 standing, 1 seated, seconds to change within tick
		Change change=Change::None;
		bool owns=false,mounted=false,cancelled=false;
	};
	static Pose standing(const Site& s){
		Pose p;
		p.pelvis=at(s.ground,s.yaw,0,0,86.8f);
		p.left=at(s.ground,s.yaw,14.3f,9.25f,0);
		p.right=at(s.ground,s.yaw,-14.3f,9.25f,0);
		p.hand=at(s.ground,s.yaw,17,18,134);
		p.yaw=p.leftYaw=p.rightYaw=s.yaw+1.5707963f;
		return p;
	}
	static Pose seated(const Site& s){
		Pose p;
		p.pelvis=s.seat;p.left=s.left;p.right=s.right;
		p.hand=at(s.seat,s.yaw,34,-20,25);
		p.yaw=s.yaw;p.leftYaw=s.yaw-.076f;p.rightYaw=s.yaw+.076f;
		p.leftPitch=p.rightPitch=s.pitch;p.lean=.11f;
		p.seatWeight=p.leftWeight=p.rightWeight=1;
		return p;
	}
	bool active()const{return live;}
	void reset(){*this=SaddleTransfer{};}
	// A checks usable limbs, an unobstructed transfer and a swept landing.
	// Starting from a distant horse is deliberately refused.
	bool begin(bool fromSeat,const Site& s,const Pose& observed,float speedMps,bool clear){
		if(live||!clear||!valid(s)||!riderFinite(speedMps)||std::fabs(speedMps)>.55f)return false;
		const Pose nominal=fromSeat?seated(s):standing(s);
		if(!observed.pelvis.isFinite()||!observed.left.isFinite()||!observed.right.isFinite()||
		   !observed.hand.isFinite()||!riderFinite(observed.yaw)||!riderFinite(observed.leftYaw)||
		   !riderFinite(observed.rightYaw)||!riderFinite(observed.leftPitch)||!riderFinite(observed.rightPitch)||!riderFinite(observed.lean)||
		   observed.pelvis.squaredDistance(nominal.pelvis)>18*18||
		   observed.left.squaredDistance(nominal.left)>22*22||observed.right.squaredDistance(nominal.right)>22*22||
		   observed.hand.squaredDistance(nominal.hand)>45*45)return false;
		reset();live=true;down=fromSeat;last=s;
		stance=fromSeat?standing(s):observed;
		start=observed;
		start.hand=delta(nominal.hand,observed.hand,1);
		start.left=delta(nominal.left,observed.left,1);
		start.right=delta(nominal.right,observed.right,1);
		start.pelvis=delta(nominal.pelvis,observed.pelvis,1);
		value.pose=observed;value.progress=fromSeat?1.f:0.f;
		elapsed=fromSeat?Duration:0.;
		value.owns=true;value.mounted=fromSeat;
		return true;
	}
	Step tick(Site s,float dt,bool cancel=false,bool knocked=false){
		if(!live)return {};
		value.change=Change::None;value.seconds=0;
		if(knocked)return release();
		if(!riderFinite(dt)||dt<=0)return value;
		if(dt>.125f||!valid(s))return release();
		s.yaw=last.yaw+angle(s.yaw-last.yaw);
		const float step=3.f+155.f*dt;
		for(auto field:{&Site::seat,&Site::grip,&Site::left,&Site::right}){
			if((s.*field).squaredDistance(last.*field)>step*step)return release();
		}
		if(std::fabs(s.yaw-last.yaw)>.04f+dt*1.2f)return release();
		if(cancel&&!committed)returning=true;
		const float old=value.progress;
		const float sign=down!=returning?-1.f:1.f;
		elapsed+=double(sign)*dt;
		if(elapsed<1.e-6)elapsed=0;
		else if(elapsed>Duration-1.e-6)elapsed=Duration;
		const float phase=float(elapsed/Duration);
		const Pose target=evaluate(s,phase);
		value.velocity=delta(value.pose.pelvis,target.pelvis,1.f/dt);
		value.pose=target;value.progress=phase;last=s;
		const float threshold=down?.06f:.94f;
		if(!committed&&!returning&&(down?phase<=threshold:phase>=threshold)){
			committed=true;value.mounted=!down;
			value.change=down?Change::Ground:Change::Mount;
			value.seconds=std::fmin(dt,std::fabs(threshold-old)*Duration);
		}
		if(phase<=0||phase>=1){
			live=false;value.cancelled=returning;
		}
		return value;
	}

private:
	bool live=false,down=false,returning=false,committed=false;
	double elapsed=0;
	Step value{};
	Pose stance{},start{};
	Site last{};
	static float limit(float v){return std::fmin(1.f,std::fmax(0.f,v));}
	static float ease(float t,float a,float b){
		const float u=limit((t-a)/(b-a));
		return u*u*(3-2*u);
	}
	static float angle(float x){return std::atan2(std::sin(x),std::cos(x));}
	static P at(P base,float yaw,float x,float y,float z){
		const float c=std::cos(yaw),s=std::sin(yaw);
		return {base.forward+x*c-y*s,base.right+x*s+y*c,base.up+z};
	}
	static P blend(P a,P b,float t){a.approach(b,t);return a;}
	static P delta(P a,P b,float scale){
		return {(b.forward-a.forward)*scale,(b.right-a.right)*scale,(b.up-a.up)*scale};
	}
	static bool valid(const Site& s){
		if(!s.seat.isFinite()||!s.left.isFinite()||!s.right.isFinite()||!s.grip.isFinite()||
		   !s.ground.isFinite()||!riderFinite(s.yaw)||!riderFinite(s.pitch)||std::fabs(s.pitch)>.65f)return false;
		const auto base=at(s.seat,s.yaw,-12,-78,-172);
		const auto left=at(s.seat,s.yaw,2,-37,-83),right=at(s.seat,s.yaw,2,37,-83);
		return s.ground.squaredDistance(base)<31*31&&s.left.squaredDistance(left)<19*19&&
		       s.right.squaredDistance(right)<19*19&&s.grip.squaredDistance(s.seat)<55*55;
	}
	Step release(){
		live=false;value.change=Change::Fall;value.mounted=false;
		auto& p=value.pose;
		p.leftWeight=p.rightWeight=p.handWeight=p.seatWeight=0;
		return value;
	}
	Pose evaluate(const Site& s,float t)const{
		const auto ride=seated(s);
		Pose p;
		const float gather=ease(t,0,.29f),rise=ease(t,.30f,.57f),pivot=ease(t,.51f,.68f);
		const float settle=ease(t,.68f,.93f);
		const P load=at(s.seat,s.yaw,-9,-64,stance.pelvis.up-s.seat.up-4);
		p.pelvis=blend(stance.pelvis,load,gather);
		p.pelvis=blend(p.pelvis,at(s.seat,s.yaw,-6,-34,-3),rise);
		p.pelvis=blend(p.pelvis,at(s.seat,s.yaw,-4,-22,1),pivot);
		p.pelvis=blend(p.pelvis,s.seat,settle);
		p.seatWeight=ease(t,.80f,.935f);
		p.yaw=stance.yaw+angle(s.yaw-stance.yaw)*ease(t,.20f,.645f);
		const float grasp=ease(t,.02f,.14f),fold=ease(t,.29f,.55f);
		p.lean=stance.lean*(1-grasp)+.26f*grasp+.44f*fold;
		p.lean+=(ride.lean-p.lean)*ease(t,.88f,.995f);

		// Grip before loading the near foot. Keep both exact through the pivot.
		p.handWeight=ease(t,.065f,.14f)*(1-ease(t,.905f,.993f));
		p.hand=blend(t<.5f?stance.hand:ride.hand,s.grip,p.handWeight);
		const float loadLeft=ease(t,.077f,.30f);
		p.left=blend(stance.left,s.left,loadLeft);
		p.left.up+=8*4*loadLeft*(1-loadLeft);
		p.leftWeight=ease(t,.245f,.30f);
		p.leftYaw=stance.leftYaw+angle(ride.leftYaw-stance.leftYaw)*loadLeft;
		p.leftPitch=stance.leftPitch+(s.pitch-stance.leftPitch)*loadLeft;

		// The far boot clears the croup behind the saddle. Keep the toe
		// fixed on the floor until launch, and on the far bar after landing.
		const float lift=ease(t,.30f,.674f),crossing=ease(t,.536f,.816f);
		const float lower=ease(t,.688f,.932f);
		const P above=at(s.seat,s.yaw,-50,-54+108*crossing,27);
		p.right=blend(blend(stance.right,above,lift),s.right,lower);
		// Approach from the outer side, then feed the toe under the leather.
		const float outside=6.4f*ease(t,.72f,.86f)*(1-ease(t,.885f,.932f));
		p.right=at(p.right,s.yaw,0,outside,0);
		p.rightWeight=ease(t,.90f,.932f);
		p.rightYaw=stance.rightYaw+angle(ride.rightYaw-stance.rightYaw)*ease(t,.30f,.74f);
		p.rightPitch=stance.rightPitch+(s.pitch-stance.rightPitch)*lift+.28f*lift*(1-lower);
		if(down&&t>.94f){
			// Preserve the observed rider's small saddle oscillation at entry.
			const float a=ease(t,.94f,1);
			auto apply=[a](P& p,P offset){
				p.forward+=a*offset.forward;p.right+=a*offset.right;p.up+=a*offset.up;
			};
			apply(p.hand,start.hand);apply(p.pelvis,start.pelvis);
			apply(p.left,start.left);apply(p.right,start.right);
			p.yaw+=a*angle(start.yaw-p.yaw);p.lean+=a*(start.lean-p.lean);
			p.leftYaw+=a*angle(start.leftYaw-p.leftYaw);p.rightYaw+=a*angle(start.rightYaw-p.rightYaw);
			p.leftPitch+=a*(start.leftPitch-p.leftPitch);p.rightPitch+=a*(start.rightPitch-p.rightPitch);
		}
		return p;
	}
};

} // namespace Sand
