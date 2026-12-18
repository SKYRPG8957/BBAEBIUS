#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>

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

} // namespace Sand
