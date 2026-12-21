#include "../Source/BBAEBIUS/ReadOpponent.h"
#include "../Source/BBAEBIUS/Duel.h"
#include <cstdio>
#include <cstdlib>
#include <limits>

using Reader = Sand::ReadOpponent;
using Defense = Reader::Defense;
using Tactic = Reader::Tactic;

// Keep checks active even with NDEBUG in an optimized test build.
#define REQUIRE(condition) do { if (!(condition)) { \
	std::fprintf(stderr, "line %d: %s\n", __LINE__, #condition); \
	std::exit(1); \
} } while (false)

static Reader repeatedAttack(unsigned seed) {
	Reader reader;
	reader.beginRound(seed, 0, 1);
	for (int i = 0; i < 3; ++i) REQUIRE(reader.recordAttack(i, 1, 2));
	return reader;
}

static void patterns() {
	Reader reader;
	reader.beginRound(42, 0, 1);
	REQUIRE(reader.suggest(0, 1, 0, true, true).tactic == Tactic::None);
	for (int i = 0; i < 4; ++i) {
		if (i % 2 == 0) REQUIRE(reader.recordAttack(i, 0, 3));
		else REQUIRE(reader.recordDefense(i, Defense::Parry));
		if (i < 3) REQUIRE(reader.confidence(i) == 0);
	}
	// Attack, parry, attack, parry: expect the attack, not the last observation.
	REQUIRE(reader.suggest(3.3, 1, 0, false, true).tactic == Tactic::None);
	auto guard = reader.suggest(3.3, 1, 0, true, true);
	REQUIRE(guard.tactic == Tactic::SwitchGuard && guard.move == 0 && guard.zone == 3);
	REQUIRE(reader.recordAttack(4, 0, 3));
	REQUIRE(reader.suggest(4.6, 1, 0, true, false).tactic == Tactic::None);
	auto feint = reader.suggest(4.6, 1, 0, true, true);
	REQUIRE(feint.tactic == Tactic::Feint && feint.defense == Defense::Parry);
	REQUIRE(feint.move == -1 && feint.zone == -1);

	reader.beginRound(42, 0, 0);
	for (int cycle = 0; cycle < 5; ++cycle) {
		REQUIRE(reader.recordDefense(3 * cycle, Defense::Dodge));
		REQUIRE(reader.recordAttack(3 * cycle + 1, 1, 2));
		REQUIRE(reader.recordDefense(3 * cycle + 2, Defense::Block));
	}
	auto next = reader.suggest(14.5, 1, 0, true, true);
	REQUIRE(next.tactic == Tactic::Feint && next.defense == Defense::Dodge);
	REQUIRE(reader.recordDefense(15, Defense::Parry));
	REQUIRE(reader.confidence(15) == 0);
}

static void timingAndReset() {
	auto reader = repeatedAttack(42);
	REQUIRE(reader.confidence(1.99) == 0);
	REQUIRE(reader.suggest(2.13, 1, 0, true, true).tactic == Tactic::None);
	reader.setWeapons(0, 1);
	REQUIRE(reader.suggest(2.15, 1, 0, true, true).tactic == Tactic::SwitchGuard);
	REQUIRE(reader.recordAttack(2.8, 1, 2));
	REQUIRE(reader.suggest(3.29, 1, 0, true, true).tactic == Tactic::None);
	REQUIRE(reader.suggest(3.31, 1, 0, true, true).tactic == Tactic::SwitchGuard);
	REQUIRE(reader.suggest(4.7, 1, 0, true, true).tactic == Tactic::None);

	reader.setWeapons(1, 1);
	REQUIRE(reader.confidence(3.4) == 0);
	for (int i = 0; i < 3; ++i) REQUIRE(reader.recordDefense(3.4 + i * .3, Defense::Block));
	REQUIRE(reader.suggest(4.2, 1, 0, true, true).tactic == Tactic::Feint);
	reader.setWeapons(1, 0);
	REQUIRE(reader.suggest(5.6, 1, 0, true, true).tactic == Tactic::None);
	REQUIRE(reader.confidence(4.3) == 0);

	reader = repeatedAttack(42);
	REQUIRE(reader.suggest(2.2, 1, 0, true, true).tactic == Tactic::SwitchGuard);
	reader.beginRound(42, 0, 1);
	REQUIRE(reader.confidence(0) == 0);
	for (int i = 0; i < 3; ++i) REQUIRE(reader.recordAttack(i, 1, 2));
	REQUIRE(reader.suggest(2.2, 1, 0, true, true).tactic == Tactic::SwitchGuard);
}

static void forgetting() {
	auto reader = repeatedAttack(1);
	REQUIRE(reader.confidence(2.3) > reader.confidence(4));
	REQUIRE(reader.confidence(4) > 0 && reader.confidence(5.5) == 0);
	REQUIRE(reader.recordAttack(5.5, 1, 2));
	REQUIRE(reader.confidence(5.5) == 0);
	reader = repeatedAttack(1);
	REQUIRE(reader.recordAttack(3, 1, 3)); // Same move, new zone.
	REQUIRE(reader.confidence(3) == 0);
	reader = repeatedAttack(1);
	REQUIRE(reader.recordAttack(3, 0, 2)); // Same zone, new move.
	REQUIRE(reader.confidence(3) == 0);
}

static void invalidObservations() {
	const double nan = std::numeric_limits<double>::quiet_NaN();
	Reader reader;
	REQUIRE(!reader.recordDefense(nan, Defense::Block));
	REQUIRE(!reader.recordDefense(-1, Defense::Block));
	REQUIRE(!reader.recordDefense(0, Defense::None));
	REQUIRE(!reader.recordAttack(0, 7, 0));
	REQUIRE(!reader.recordAttack(0, 0, -1));
	REQUIRE(reader.recordAttack(1, 6, 3));
	REQUIRE(!reader.recordAttack(1, 6, 3));
	REQUIRE(!reader.recordDefense(.5, Defense::Parry));
	REQUIRE(reader.recordAttack(2, 6, 3));
	REQUIRE(reader.confidence(2) == 0);
	reader = repeatedAttack(42);
	REQUIRE(reader.suggest(nan, 1, 0, true, true).tactic == Tactic::None);
	REQUIRE(reader.suggest(2.3, 1, std::numeric_limits<float>::infinity(), true, true).tactic == Tactic::None);
	REQUIRE(reader.suggest(2.3, 1, 0, true, true).tactic == Tactic::SwitchGuard);
}

// One bit per resolved event. Vary polling frequency without changing the event stream.
static unsigned replay(unsigned seed, int hz, float skill, float fatigue) {
	Reader reader;
	reader.beginRound(seed, 0, 1);
	unsigned decisions = 0;
	for (int event = 0; event < 16; ++event) {
		REQUIRE(reader.recordDefense(event * 2, Defense::Block));
		for (int tick = 0; tick < 2 * hz; ++tick) {
			double now = event * 2 + double(tick) / hz;
			auto choice = reader.suggest(now, skill, fatigue, true, true);
			if (choice.tactic == Tactic::None) continue;
			REQUIRE(choice.tactic == Tactic::Feint && choice.defense == Defense::Block);
			REQUIRE(!(decisions & (1u << event)));
			decisions |= 1u << event;
		}
	}
	return decisions;
}

static void skillAndFatigue() {
	// Seed 12 allows all three to react. Only the reaction time differs here.
	auto ready = repeatedAttack(12), slow = ready, weary = ready;
	REQUIRE(ready.suggest(2.2, 1, 0, true, true).tactic == Tactic::SwitchGuard);
	REQUIRE(slow.suggest(2.2, 0, 0, true, true).tactic == Tactic::None);
	REQUIRE(weary.suggest(2.2, 1, 1, true, true).tactic == Tactic::None);
	REQUIRE(weary.suggest(2.37, 1, 1, true, true).tactic == Tactic::SwitchGuard);
	REQUIRE(slow.suggest(2.49, 0, 0, true, true).tactic == Tactic::SwitchGuard);

	// A failed read cannot become a success by polling again after fatigue drops.
	auto missed = repeatedAttack(42);
	REQUIRE(missed.suggest(2.4, 1, 1, true, true).tactic == Tactic::None);
	REQUIRE(missed.suggest(2.5, 1, 0, true, true).tactic == Tactic::None);

	int novice = 0, expert = 0, tired = 0;
	for (unsigned seed = 0; seed < 256; ++seed) {
		auto sample = repeatedAttack(seed);
		auto low = sample, high = sample, exhausted = sample;
		novice += low.suggest(2.7, .13f, 0, true, true).tactic == Tactic::SwitchGuard;
		expert += high.suggest(2.7, .97f, 0, true, true).tactic == Tactic::SwitchGuard;
		tired += exhausted.suggest(2.7, .97f, 1, true, true).tactic == Tactic::SwitchGuard;
	}
	REQUIRE(novice > 0 && tired > 0 && expert > 2 * novice && expert > 2 * tired);
	std::printf("Guard proposals / 256: novice %d, expert %d, tired expert %d\n", novice, expert, tired);
}

static void readiness() {
	auto reader = repeatedAttack(42);
	Sand::Fighter npc;
	npc.skill = .97f;
	auto blocked = [&](const Sand::Fighter& observer) {
		REQUIRE(reader.suggestFor(2.4, observer, false).tactic == Tactic::None);
	};
	REQUIRE(reader.suggestFor(2.4, npc, true).tactic == Tactic::None);
	auto hurt = npc;
	hurt.topple(.8f);
	blocked(hurt);
	hurt.knock = 0;
	REQUIRE(hurt.freeToAct() && hurt.trauma.falling());
	blocked(hurt);
	hurt = npc;
	hurt.stun = .2f;
	blocked(hurt);
	hurt.stun = 0;
	hurt.broken = .2f;
	blocked(hurt);
	hurt = npc;
	hurt.ankle = hurt.grounded = true;
	REQUIRE(hurt.crawling() && hurt.freeToAct());
	blocked(hurt);
	hurt = npc;
	hurt.finish(Sand::Condition::Immediate);
	blocked(hurt);
	hurt = npc;
	hurt.severed = true;
	blocked(hurt);
	npc.parry = .1f;
	blocked(npc);
	npc.parry = 0;
	npc.guard = 14;
	blocked(npc);
	npc.guard = 15;
	// A blocked observation can still be used once the observer recovers.
	REQUIRE(reader.suggestFor(2.4, npc, false).tactic == Tactic::SwitchGuard);
}

// These fixtures allow only one attacker. In live combat the sound flags are shared,
// so record at the corresponding strike branches, never from the audio mix.
static void committedAttacks(int hz) {
	Sand::Game game;
	game.think = 60;
	game.orbit = 0;
	game.b.skill = .97f;
	game.a.target = Sand::Leg;
	Reader reader;
	reader.beginRound(42, game.b.weapon, game.a.weapon);
	int attacks = 0;
	auto run = [&](int keys, int frames) {
		for (int frame = 0; frame < frames; ++frame) {
			game.tick(1.f / hz, keys);
			if (!(game.sounds & Sand::Whoosh)) continue;
			REQUIRE(!game.b.swing && game.a.move == Sand::Thrust);
			REQUIRE(reader.recordAttack(game.roundTime, game.a.move, game.a.target));
			++attacks;
		}
	};
	for (int i = 0; i < 2; ++i) {
		run(Sand::Heavy, 1);
		run(0, hz * 4 / 5);
	}
	REQUIRE(attacks == 2 && reader.confidence(game.roundTime) == 0);

	game.a.cool = .12f;
	run(Sand::Heavy, 1);
	REQUIRE(game.pendingAttack == Sand::Heavy);
	run(Sand::Guard, 1);
	REQUIRE(!game.pendingAttack);
	run(0, hz / 5);
	run(Sand::Heavy, hz / 10);
	REQUIRE(game.a.held && game.a.charging > 0);
	run(Sand::Dodge, 1);
	REQUIRE(game.a.dodge && !game.a.held);
	run(0, hz / 2);
	run(Sand::Heavy, 1);
	run(0, 1);
	REQUIRE(game.a.swing > .38f);
	game.a.interrupt();
	run(0, hz * 2 / 3);
	REQUIRE(attacks == 2 && reader.confidence(game.roundTime) == 0);

	run(Sand::Heavy, 1);
	run(0, hz / 5);
	REQUIRE(attacks == 3 && reader.confidence(game.roundTime) > 0);
	REQUIRE(reader.suggestFor(game.roundTime, game.b, false).tactic == Tactic::None);
	run(0, hz / 4);
	const unsigned before = game.rng.seed;
	auto guard = reader.suggestFor(game.roundTime, game.b, false);
	REQUIRE(guard.tactic == Tactic::SwitchGuard && guard.move == Sand::Thrust && guard.zone == Sand::Leg);
	REQUIRE(!game.b.block && game.rng.seed == before);
}

static void heldGuard(int hz) {
	Sand::Game game;
	game.think = 60;
	game.orbit = 0;
	game.b.skill = .97f;
	Reader reader;
	reader.beginRound(42, game.b.weapon, game.a.weapon);
	int blocks = 0;
	auto guard = [&](int frames) {
		for (int frame = 0; frame < frames; ++frame) {
			game.tick(1.f / hz, Sand::Guard);
			if (!(game.sounds & Sand::Clash)) continue;
			REQUIRE((game.sounds & Sand::Whoosh) && game.a.block && !game.parries);
			REQUIRE(reader.recordDefense(game.roundTime, Defense::Block));
			++blocks;
		}
	};
	guard(hz);
	REQUIRE(!blocks && game.a.block);
	for (int i = 1; i <= 3; ++i) {
		game.b.start(Sand::Slash, 0, true);
		guard(i == 3 ? hz : hz * 2);
		REQUIRE(blocks == i);
		REQUIRE((reader.confidence(game.roundTime) > 0) == (i == 3));
	}
	REQUIRE(game.b.freeToAct() && game.b.cool > 0);
	REQUIRE(reader.suggestFor(game.roundTime, game.b, false).tactic == Tactic::None);
	guard(hz / 2);
	REQUIRE(!game.b.cool && blocks == 3);
	auto feint = reader.suggestFor(game.roundTime, game.b, false);
	REQUIRE(feint.tactic == Tactic::Feint && feint.defense == Defense::Block);
}

int main() {
	patterns();
	timingAndReset();
	forgetting();
	invalidObservations();
	skillAndFatigue();
	readiness();
	for (int hz = 30; hz <= 120; hz *= 2) {
		committedAttacks(hz);
		heldGuard(hz);
	}
	std::puts("Duel input cancellation, committed strikes, held guard and NPC readiness passed");
	const unsigned reference = replay(42, 60, .72f, .3f);
	REQUIRE(reference == 0xc8f8 && reference != replay(17, 60, .72f, .3f));
	REQUIRE(reference == replay(42, 60, .72f, .3f));
	REQUIRE(reference == replay(42, 30, .72f, .3f));
	REQUIRE(reference == replay(42, 120, .72f, .3f));
	std::printf("ReadOpponent passed, seed 42 at 30/60/120 Hz: %04x\n", reference);
}
