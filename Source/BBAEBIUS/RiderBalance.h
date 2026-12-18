#pragma once
#include <cmath>

namespace Sand {

// Offsets from the seated pose in saddle space.
struct RiderTarget {
	float forward = 0, right = 0, up = 0; // cm
	float pitch = 0, bank = 0;           // radians, positive forward / right
};

struct RiderPose {
	RiderTarget pelvis, back, leftFoot, rightFoot;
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

	RiderPose pose() const {
		const float lateral = turn.value, surge = inertia.value;
		const float lift = rise.value, swing = sweep.value;
		RiderPose result;
		result.pelvis = {1.8f * surge + .7f * swing, 3.4f * lateral, 1.2f * lift,
		                 .05f * surge + .025f * swing, .09f * lateral};

		// Aim a point 30 cm above the hips along the tilted spine.
		const float pitch = .21f * pace.value + .12f * surge + .025f * swing;
		const float bank = .18f * lateral;
		const float height = 30.f * std::cos(pitch);
		result.back = {result.pelvis.forward + 30.f * std::sin(pitch),
		               result.pelvis.right + height * std::sin(bank),
		               result.pelvis.up + height * std::cos(bank) - 30.f, pitch, bank};

		// Brace forward under braking and load the outside stirrup in a turn.
		auto foot = [&](float side) -> RiderTarget {
			const float inside = side * lateral;
			return {1.6f * surge - .35f * swing + .5f * inside, .4f * lateral,
			        .25f * lift + .9f * inside, -.06f * surge + .02f * swing, .04f * lateral};
		};
		result.leftFoot = foot(-1);
		result.rightFoot = foot(1);
		return result;
	}

public:
	void reset() { *this = RiderBalance{}; }

	// Seconds, m/s, rad/s (+right), m/s^2 (+accelerating), cycles (FWarHorse::Phase).
	RiderPose update(bool mounted, float dt, float speed, float turnRate, float acceleration, float phase) {
		if (!mounted) {
			reset();
			return {};
		}
		if (!(dt > 0) || !std::isfinite(dt) || !std::isfinite(speed) ||
		    !std::isfinite(turnRate) || !std::isfinite(acceleration) || !std::isfinite(phase))
			return pose();
		// Limit catch-up after a hitch. Never advance the horse or the game clock.
		dt = std::fmin(dt, .05f);
		constexpr float gallop = 16.27f;
		speed = std::fmax(0.f, std::fmin(speed, gallop));
		const float stride = speed / gallop;
		const float angle = 6.283185307f * std::remainder(phase, 1.f);
		// Scale the equilibrium lean atan(v * yawRate / g) for a seated rider.
		turn.follow(.72f * std::atan(speed * turnRate / 9.81f), 13.f, dt);
		// Retain the last braking impulse at zero speed, then unload at rest.
		const float load = std::fmin(1.f, 4.f * (stride + pace.value));
		const float braking = std::fmax(-1.f, std::fmin(1.f, -acceleration / 32.f));
		inertia.follow(braking * load, 15.f, dt);
		pace.follow(stride, 12.f, dt);
		rise.follow(stride * std::sin(angle), 28.f, dt);
		sweep.follow(stride * std::cos(angle), 28.f, dt);
		return pose();
	}
};

} // namespace Sand
