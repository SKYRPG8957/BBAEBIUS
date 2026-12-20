#pragma once
#include <algorithm>
#include <cmath>

namespace Sand {

enum class RecoveryStage { Off, Hop, Crawl, Brace, Kneel, Plant, Rise, Standing };

struct SupportInput {
	struct Limb { bool palm = true, knee = true, sole = true; } usable[2]; // left, right
	int orientation = 1; // Trauma::orientation, roll/front/back/right/left
	float uphill = 0, rightUphill = 0; // slope angles in radians in the fighter's frame
	float skill = 0;
	bool active = true, grounded = true, interrupted = false, hopping = false;

	template<class FighterType>
	static SupportInput from(const FighterType& f) {
		SupportInput in;
		in.orientation = f.trauma.orientation;
		in.skill = f.skill;
		in.active = f.hp>0 && !f.headLost && !f.mounted;
		in.hopping = f.legLost && !f.bothLegsLost && f.hop>0;
		in.usable[0].palm = !f.severed;
		in.usable[1].palm = !f.rightArmLost;
		if (f.lostLeg(false)) in.usable[0].knee = in.usable[0].sole = false;
		if (f.lostLeg(true)) in.usable[1].knee = in.usable[1].sole = false;
		if (f.ankle) in.usable[f.rightFoot ? 1 : 0].sole = false;
		return in;
	}
};

struct SupportPose {
	struct Side { float palm = 0, knee = 0, sole = 0, guardScale = 0; } side[2];
	float torso = 0, height = 0;
	RecoveryStage stage = RecoveryStage::Off;
};

class RecoverySupport {
	float progress = 0;
	SupportPose pose;

	static float ramp(float x, float start, float end) {
		float t = std::clamp((x-start)/(end-start), 0.f, 1.f);
		return t*t*(3-2*t);
	}

	void step(float dt, const SupportInput& in, bool canStand, float slope) {
		const float skill = std::clamp(in.skill, 0.f, 1.f);
		const float duration = (1.55f-.58f*skill) * (1+.65f*slope + (in.orientation==2 ? .18f : 0.f));
		const float end = canStand ? 1.f : .36f;
		progress += std::clamp(end-progress, -2.4f*dt, dt/duration);
		const float brace = ramp(progress,0,.16f);
		const float knee = .72f*ramp(progress,.15f,.45f);
		const float foot = ramp(progress,.43f,.84f);
		const float lead = in.orientation==3 ? 1.f : in.orientation==4 ? -1.f : 0.f;
		const float bias = std::clamp(.24f*lead*(1-foot)-.5f*in.rightUphill,-.42f,.42f);
		const float blend = 1-std::exp(-24.f*dt);
		auto share = [&](int i, bool other) { return other ? .5f+(i ? bias : -bias) : 1.f; };
		for (int i=0;i<2;++i) {
			const auto& limb = in.usable[i];
			const auto& other = in.usable[1-i];
			auto& w = pose.side[i];
			if (limb.palm) w.palm += blend*(brace*(1-knee)*(1-foot)*share(i,other.palm)-w.palm);
			if (limb.knee) w.knee += blend*(knee*(1-foot)*share(i,other.knee)-w.knee);
			if (limb.sole) w.sole += blend*(foot*share(i,other.sole)-w.sole);
		}
		pose.height = ramp(progress,.60f,1.f);
	}

public:
	void reset() { *this = RecoverySupport{}; }

	SupportPose update(float seconds, const SupportInput& in) {
		if (!in.active || !in.grounded) { reset(); return pose; }
		if (in.hopping && in.usable[0].sole!=in.usable[1].sole) {
			reset();
			pose.stage = RecoveryStage::Hop;
			pose.side[in.usable[1].sole ? 1 : 0].sole=1;
			return pose;
		}
		if (pose.stage==RecoveryStage::Hop) reset();
		const auto& l = in.usable[0];
		const auto& r = in.usable[1];
		const float slope = std::hypot(in.uphill,in.rightUphill);
		const bool valid = std::isfinite(slope) && std::isfinite(in.skill);
		const bool canStand = valid && slope<=.55f && (l.palm || r.palm) && l.knee && r.knee && l.sole && r.sole;
		// Contact loss overrides a pause and any pending interpolation.
		for(int i=0;i<2;++i) {
			auto& w = pose.side[i];
			if (!in.usable[i].palm) w.palm=0;
			if (!in.usable[i].knee) w.knee=0;
			if (!in.usable[i].sole) w.sole=0;
		}
		if (valid && !in.interrupted && seconds>0 && std::isfinite(seconds)) {
			const float dt=std::min(seconds,.05f);
			const int n=std::clamp(int(std::ceil(dt*120)),1,6);
			for(int i=0;i<n;++i) step(dt/n,in,canStand,slope);
		}
		pose.stage = !canStand ? RecoveryStage::Crawl : progress>=1 ? RecoveryStage::Standing :
			progress>=.75f ? RecoveryStage::Rise : progress>=.43f ? RecoveryStage::Plant :
			progress>=.15f ? RecoveryStage::Kneel : RecoveryStage::Brace;
		float carried=0;
		for(int i=0;i<2;++i) {
			auto& w=pose.side[i];
			carried+=w.palm+w.knee+w.sole;
			w.guardScale=in.usable[i].palm && canStand && !in.interrupted ? pose.height*(1-w.palm) : 0.f;
		}
		pose.torso=std::clamp(1-carried,0.f,1.f);
		return pose;
	}
};

} // namespace Sand
