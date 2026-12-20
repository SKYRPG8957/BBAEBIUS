#pragma once
#include <cmath>
#include <cstdint>

namespace Sand {

// One reader per observer. Only resolved combat events cross this boundary.
class ReadOpponent {
public:
	enum class Defense { None, Block, Parry, Dodge };
	enum class Tactic { None, SwitchGuard, Feint };

	struct Advice {
		Tactic tactic = Tactic::None;
		int move = -1;
		int zone = -1;
		Defense defense = Defense::None;
	};

	void beginRound(std::uint32_t seed, int ownWeapon, int otherWeapon) {
		*this = ReadOpponent{};
		initialSeed = randomState = seed;
		own = ownWeapon;
		other = otherWeapon;
	}

	void setWeapons(int ownWeapon, int otherWeapon) {
		if (own != ownWeapon || other != otherWeapon)
			beginRound(initialSeed, ownWeapon, otherWeapon);
	}

	// Round seconds. At most one resolved action per opponent per simulation step.
	bool recordAttack(double at, int move, int zone) {
		if (move < 0 || move >= 7 || zone < 0 || zone >= 4) return false;
		return record(at, {Tactic::SwitchGuard, move, zone, Defense::None});
	}

	bool recordDefense(double at, Defense defense) {
		if (defense < Defense::Block || defense > Defense::Dodge) return false;
		return record(at, {Tactic::Feint, -1, -1, defense});
	}

	float confidence(double now) const {
		if (!std::isfinite(now) || now < lastTime || now - lastTime >= ForgetAfter)
			return 0;
		const double age = now - lastTime;
		if (age <= 0.75) return evidence;
		return evidence * static_cast<float>((ForgetAfter - age) / (ForgetAfter - 0.75));
	}

	// For Game::update's melee decision, after the existing parry check.
	// Take only the observer. No opponent state or input buffer is available here.
	template<class Observer>
	Advice suggestFor(double now, const Observer& npc, bool opening) {
		if (opening || !npc.freeToAct() || npc.prone() || npc.trauma.falling() || npc.parry > 0)
			return {};
		return suggest(now, npc.skill, npc.trauma.fatigue,
			!npc.severed && npc.guard >= 15, npc.cool <= 0);
	}

	// Skill and fatigue describe the observer. Both range from 0 to 1.
	Advice suggest(double now, float skill, float fatigue, bool canGuard, bool canFeint) {
		if (consumed || now < nextAllowed || !std::isfinite(skill) || !std::isfinite(fatigue))
			return {};
		const float strength = confidence(now);
		if (strength <= 0) return {};
		if (prediction.tactic == Tactic::SwitchGuard ? !canGuard : !canFeint) return {};

		skill = unit(skill);
		fatigue = unit(fatigue);
		const double delay = 0.14 + 0.34 * (1 - skill) + 0.22 * fatigue;
		if (now - lastTime < delay) return {};

		// A miss consumes this opportunity too. Polling every frame cannot reroll it.
		consumed = true;
		const float chance = strength * (0.25f + 0.75f * skill) * (1 - 0.75f * fatigue);
		if (roll >= chance) return {};
		nextAllowed = now + 1.15 + 0.85 * (1 - skill) + 0.6 * fatigue;
		return prediction;
	}

private:
	friend struct RunFields;
	static constexpr int Capacity = 9;
	static constexpr double ForgetAfter = 3.5;
	Advice recent[Capacity]{}; // Most recent first, stored as the counter to that action.
	Advice prediction{};
	int count = 0, own = 0, other = 0;
	std::uint32_t initialSeed = 0, randomState = 0;
	double lastTime = -1, nextAllowed = 0;
	float evidence = 0, roll = 0;
	bool consumed = true;

	static float unit(float x) { return x < 0 ? 0 : x > 1 ? 1 : x; }

	static bool same(const Advice& a, const Advice& b) {
		return a.move == b.move && a.zone == b.zone && a.defense == b.defense;
	}

	bool record(double at, Advice counter) {
		if (!std::isfinite(at) || at < 0 || at <= lastTime) return false;
		if (at - lastTime >= ForgetAfter) count = 0;
		if (count < Capacity) ++count;
		for (int i = count - 1; i > 0; --i) recent[i] = recent[i - 1];
		recent[0] = counter;
		lastTime = at;
		evidence = 0;
		consumed = false;
		// Local stream advances once per observation, independent of frame rate and game RNG.
		randomState = 1664525u * randomState + 1013904223u;
		roll = static_cast<float>(randomState >> 8) / 16777216.f;

		// Require AAA or two full cycles (ABAB, ABCABC). A break cancels the old read.
		for (int period = 1; period <= 3; ++period) {
			const int required = period == 1 ? 3 : 2 * period;
			int run = period;
			while (run < count && same(recent[run], recent[run - period])) ++run;
			if (run < required) continue;
			prediction = recent[period - 1];
			evidence = unit(0.7f + 0.1f * (run - required));
			break;
		}
		return true;
	}
};

} // namespace Sand
