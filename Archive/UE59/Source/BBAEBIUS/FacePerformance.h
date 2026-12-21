#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace Sand {

enum class FaceState { Awake, Unconscious, Dead };

struct FaceInput {
	FaceState state = FaceState::Awake;
	float lookRight = 0, lookUp = 0; // target in head space, -1..1
	float effort = 0, airHunger = 0, cold = 0;
	float inhalation = -1; // supply a shared respiratory cycle when available
	float windup = 0, parry = 0, impact = 0; // 0..1, pulse on a new hit
};

struct FacePose {
	float blinkL = 0, blinkR = 0, jawOpen = 0;
	float cheek = 0, crease = 0, nose = 0;
	float pupilRight = 0, pupilUp = 0, pupilVisibility = 1;
};

class FacePerformance {
	FacePose pose;
	double time = 0, breath = 0;
	float offset = 0, lookingX = 0, lookingY = 0, pain = 0;
	bool stopped = false;

	// UE builds may assume float arithmetic is finite. Inspect binary32 before use.
	static bool finiteSample(const float& v) {
		std::uint32_t bits;
		static_assert(sizeof(bits)==sizeof(v));
		std::memcpy(&bits,&v,sizeof(bits));
		return (bits & 0x7f800000u)!=0x7f800000u;
	}

	static float unit(float value) { return std::clamp(value, 0.f, 1.f); }

	static float smooth(float x) {
		x = unit(x);
		return x*x*(3.f-2.f*x);
	}

	static void approach(float& value, float target, float rate, float dt) {
		value += (target-value) * (1.f-std::exp(-rate*dt));
	}

	void step(const FaceInput& f, float dt) {
		const bool awake = f.state == FaceState::Awake;
		const float effort = unit(f.effort), strain = unit(f.airHunger), cold = unit(f.cold);
		const float focus = std::max(unit(f.windup), unit(f.parry));
		time += dt;
		breath += dt * (2.7 + 1.6*effort + 1.1*strain);
		pain *= std::exp(-10.f*dt);
		const float tension = awake ? unit(pain + .44f*focus + .18f*effort) : 0;
		// Close faster than the lids reopen. A short plateau hides the pupils.
		const float t = float(std::fmod(time + offset*3.6, 3.6));
		const float blink = smooth((t-1.45f)/.065f) * smooth((1.70f-t)/.125f);
		approach(pose.blinkL, awake ? unit(blink + .66f*tension) : 1.f, 48, dt);
		approach(pose.blinkR, awake ? unit(blink + .62f*tension) : 1.f, 48, dt);

		// Brief glances settle on the opponent during a wind-up or a parry.
		const double cycle = (time + offset*2.8) / .94;
		const float u = float(cycle-std::floor(cycle));
		const float glance = (1-focus)*smooth(u/.046f)*smooth((.19f-u)/.08f);
		const float side = std::fmod(cycle, 2.) < 1. ? -1.f : 1.f;
		const float x = std::clamp(f.lookRight + side*.093f*glance, -1.f, 1.f);
		const float y = std::clamp(f.lookUp + .037f*glance - .13f*pain, -1.f, 1.f);
		approach(lookingX, awake ? x : 0, 25, dt);
		approach(lookingY, awake ? y : 0, 25, dt);
		const float lid = std::max(pose.blinkL, pose.blinkR);
		pose.pupilVisibility = smooth((.85f-lid)/.80f);
		pose.pupilRight = lookingX * pose.pupilVisibility;
		pose.pupilUp = lookingY * pose.pupilVisibility;

		const float inhale = f.inhalation>=0 ? unit(f.inhalation) : .5f + .5f*float(std::sin(breath));
		const float shiver = cold * .017f * float(std::sin(41.*time));
		const float jaw = .055f + (.085f+.11f*effort+.22f*strain)*inhale + .24f*tension + shiver;
		approach(pose.jawOpen, awake ? unit(jaw) : .09f, 12, dt);
		approach(pose.cheek, .72f*tension, 19, dt);
		approach(pose.crease, .24f+.68f*tension, 19, dt);
		approach(pose.nose, .65f*tension, 19, dt);
	}

public:
	explicit FacePerformance(unsigned character = 0) { reset(character); }

	void reset(unsigned character) {
		pose = {};
		offset = float(character%6) / 6.f;
		breath = offset * 6.283185307;
		time = 0;
		lookingX = lookingY = pain = 0;
		stopped = false;
	}

	FacePose update(const float& seconds, const FaceInput& input) {
		if (input.state == FaceState::Dead) stopped = true;
		if (stopped || !finiteSample(seconds) || seconds<=0) return pose;
		for (const float* v : {&input.lookRight, &input.lookUp, &input.effort, &input.airHunger,
		                       &input.cold, &input.inhalation, &input.windup, &input.parry, &input.impact})
			if (!finiteSample(*v)) return pose;
		if (input.state == FaceState::Awake) pain = std::max(pain, unit(input.impact));
		else pain = 0;
		// Never skip a blink or replay a long stall in a single animation update.
		const float elapsed = std::min(seconds, .05f);
		const int steps = std::clamp(int(std::ceil(120.f*elapsed)), 1, 6);
		for (int i=0; i<steps; ++i) step(input, elapsed/steps);
		return pose;
	}
};

} // namespace Sand
