#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../Source/BBAEBIUS/RiderBalance.h"
#include "../Source/BBAEBIUS/Duel.h"
#include <cassert>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <initializer_list>

using namespace Sand;

static float length(float x, float y, float z = 0) {
	return std::sqrt(x*x + y*y + z*z);
}

struct Change {
	float cm = 0, rad = 0;

	void measure(RiderTarget a, RiderTarget b) {
		float shift = length(a.forward - b.forward, a.right - b.right, a.up - b.up);
		float tilt = length(a.pitch - b.pitch, a.bank - b.bank);
		assert(riderFinite(shift) && riderFinite(tilt));
		cm = std::fmax(cm, shift);
		rad = std::fmax(rad, tilt);
	}
	void measure(RiderPose a, RiderPose b) {
		measure(a.pelvis, b.pelvis);
		measure(a.back, b.back);
		measure(a.leftFoot, b.leftFoot);
		measure(a.rightFoot, b.rightFoot);
	}
};

static void nearPose(RiderPose a, RiderPose b) {
	Change diff;
	diff.measure(a, b);
	assert(diff.cm < .001f && diff.rad < .0001f);
}

static RiderTarget mirror(RiderTarget target) {
	target.right *= -1;
	target.bank *= -1;
	return target;
}

static void directionsAndGait() {
	RiderBalance rider;
	const float dt = 1.f / 60;
	for (int i = 0; i < 60; ++i) rider.update(true, dt, 12, 0, 0, 0);
	auto sample = [&](float turn, float accel, float phase) {
		RiderBalance copy = rider;
		return copy.update(true, dt, 12, turn, accel, phase);
	};
	auto right = sample(2, 0, .25f), left = sample(-2, 0, .25f);
	assert(right.back.bank > right.pelvis.bank && right.pelvis.bank > 0);
	assert(right.back.right > right.pelvis.right && right.pelvis.right > 0);
	assert(right.leftFoot.up < right.rightFoot.up);
	nearPose(left, {mirror(right.pelvis), mirror(right.back), mirror(right.rightFoot), mirror(right.leftFoot)});
	auto brake = sample(0, -32, 0), drive = sample(0, 32, 0);
	assert(brake.pelvis.forward > drive.pelvis.forward && brake.back.pitch > drive.back.pitch);
	assert(brake.leftFoot.forward > drive.leftFoot.forward);
	nearPose(sample(0, 0, 0), sample(0, 0, 1));
	nearPose(sample(0, 0, -.01f), sample(0, 0, .99f));
	assert(sample(0, 0, .25f).pelvis.up > sample(0, 0, .75f).pelvis.up);
}

static void reverseAndStop(int hz) {
	RiderBalance rider;
	RiderPose prev;
	Change peak;
	const float dt = 1.f / hz;
	for (int i = 0; i < 4 * hz; ++i) {
		const float speed = i < 2 * hz ? Game::Gallop : 0.f;
		const float phase = std::fmod(i * dt * 2.25f, 1.f);
		auto p = rider.update(true, dt, speed, i < hz ? 3.3f : -3.3f, i == 2 * hz ? -32.f : 0.f, phase);
		peak.measure(prev, p);
		if (i == hz) assert(p.pelvis.right > 2 && p.back.bank > .1f);
		if (i == 2 * hz) assert(p.pelvis.right < -2 && p.back.bank < -.1f);
		prev = p;
	}
	// Limit each target's per-frame motion, including the first frame of braking.
	assert(peak.cm < 95 * dt && peak.rad < 2.2f * dt);
	nearPose(prev, {});
	std::printf("%d Hz peak step %.4f cm, %.5f rad\n", hz, peak.cm, peak.rad);
}

static void interruptions() {
	RiderBalance rider;
	auto step = [](RiderBalance& r, float dt) { return r.update(true, dt, 14, 2, 3, .7f); };
	auto moving = step(rider, .04f);
	assert(moving.back.right > 0);
	nearPose(step(rider, 0), moving);
	auto expected = rider;
	// Inject the binary32 samples directly, even under -ffast-math.
	for (std::uint32_t bits : {0x7fc00000u, 0x7f800000u, 0xff800000u}) {
		for (int i = 0; i < 5; ++i) {
			float v[] = {.01f, 14, 2, 3, .7f};
			std::memcpy(&v[i], &bits, sizeof(bits));
			nearPose(rider.update(true, v[0], v[1], v[2], v[3], v[4]), moving);
		}
		SaddleMotion bad;
		std::memcpy(&bad.rightStirrup.up, &bits, sizeof(bits));
		assert(!bad.valid());
		RiderPose tracked;
		tracked.contactWeight = 1;
		RiderOffset goal{1, 2, 3};
		assert(!tracked.ankleGoal(true, bad.rightStirrup, {}, 38, 38, goal));
		assert(!tracked.ankleGoal(true, {}, bad.rightStirrup, 38, 38, goal));
		assert(!tracked.ankleGoal(true, {}, {}, bad.rightStirrup.up, 38, goal));
		assert(goal.squaredDistance({1, 2, 3}) == 0);
	}
	nearPose(step(rider, 1), step(expected, .05f));
	nearPose(rider.update(false, 0, 14, 2, 3, .7f), {});
	RiderBalance fresh;
	nearPose(step(rider, .02f), step(fresh, .02f));
	rider.reset();
	nearPose(step(rider, 0), {});
}

static void riderSamples() {
	const float dt = 1.f / 60;
	Fighter a;
	a.mounted = true;
	a.speed = 12;
	a.face = a.stride = {1, 0};
	RiderBalance rider;
	const auto first = rider.follow(a, dt, 0);
	RiderBalance control = rider;
	// Only the facing changes. Differencing local velocities would invent a turn.
	const auto straight = control.follow(a, dt, .1f);
	a.face = {0, 1};
	nearPose(rider.follow(a, dt, .1f), straight);
	a.stride = {};
	nearPose(rider.follow(a, dt, .2f), straight);
	a.stride = {0, 1000};
	nearPose(rider.follow(a, dt, .2f), straight);
	a.stride = {0, 1};
	const std::uint32_t invalid = 0x7fc00000u;
	std::memcpy(&a.face.x, &invalid, sizeof(invalid));
	nearPose(rider.follow(a, dt, .2f), straight);
	a.face = {0, 1};
	nearPose(rider.follow(a, 0, .2f), straight);
	const auto turned = rider.follow(a, dt, .2f);
	assert(turned.back.bank > 0);
	nearPose(turned, control.follow(a, dt, .2f));
	a.hp = 0;
	nearPose(rider.follow(a, 0, .2f), {});
	a.hp = 100;
	nearPose(rider.follow(a, dt, 0), first);
	a.mounted = false;
	nearPose(rider.follow(a, 0, .2f), {});
	a.mounted = true;
	a.face = a.stride = {-1, 0};
	nearPose(rider.follow(a, dt, 0), first);
}

static void contactGeometry() {
	// Vertical motion already passed through Stable.inl must not be applied twice.
	auto spine = [](RiderOffset) { return RiderOffset{0, 0, 5}; };
	auto chest = [](RiderOffset) { return RiderOffset{0, 0, 10}; };
	const auto level = SaddleMotion::warHorse(7.6f, spine, chest);
	RiderBalance rider;
	auto rest = rider.update(true, .02f, 0, 0, 0, 0, &level);
	nearPose(rest, {});
	assert(rest.contactWeight == 1);
	auto missing = [](RiderOffset p) { return p; }; // absolute bind positions, not deltas
	const auto backOnly = SaddleMotion::warHorse(5, spine, missing);
	const auto chestOnly = SaddleMotion::warHorse(10, missing, chest);
	assert(backOnly.valid() && chestOnly.valid());
	assert(!SaddleMotion::warHorse(0, missing, missing).valid());
	nearPose(rider.update(true, .02f, 0, 0, 0, 0, &backOnly), rest);
	nearPose(rider.update(true, .02f, 0, 0, 0, 0, &chestOnly), rest);
	for (int side : {-1, 1}) {
		const RiderOffset hip{-.4f, side * 14.3f, 86.6f}, sole{6, 0, -8.2f};
		RiderOffset goal;
		assert(rest.ankleGoal(side > 0, hip, sole, 38.09f, 37.65f, goal));
		assert(goal.squaredDistance({-3.57f, side * 36.91f, 17.46f}) < .000001f);
		// Shorter limbs must stop within reach even if this leaves a gap.
		assert(rest.ankleGoal(side > 0, hip, sole, 32, 31, goal));
		assert(std::fabs(std::sqrt(hip.squaredDistance(goal)) - 62.85f) < .001f);
		const RiderOffset folded{-3.57f, side * 36.91f, 18};
		assert(rest.ankleGoal(side > 0, folded, sole, 32, 31, goal));
		assert(std::fabs(goal.up - 16.9f) < .001f);
		assert(!rest.ankleGoal(side > 0, hip, sole, 32, 0, goal));
	}

	// Rotate the whole tack about a point 120 cm above the ground.
	auto rear = [](RiderOffset p) {
		const float s = std::sin(-.78f), c = std::cos(-.78f);
		return RiderOffset{(c-1)*p.forward + s*(p.up-120), 0, (c-1)*(p.up-120) - s*p.forward};
	};
	const auto raised = SaddleMotion::warHorse(0, rear, rear);
	assert(raised.valid() && std::fabs(raised.pitch + .78f) < .0001f);
	const auto transition = rider.update(true, .01f, 0, 0, 0, 0, &raised);
	const float fraction = transition.pelvis.forward / raised.seat.forward;
	assert(fraction > 0 && fraction < 1);
	assert(std::fabs(transition.leftFoot.up - fraction * raised.leftStirrup.up) < .001f);
	assert(std::fabs(transition.pelvis.pitch - fraction * raised.pitch) < .0001f);
	rider.reset();
	const auto up = rider.update(true, .01f, 0, 0, 0, 0, &raised);
	assert(std::fabs(up.pelvis.pitch + .78f) < .0001f && up.back.pitch == 0);
	assert(std::fabs(up.rightFoot.pitch + .39f) < .0001f && up.leftFoot.forward > 20);
	const auto off = rider.update(false, 0, 0, 0, 0, 0, &raised);
	RiderOffset unused;
	assert(off.contactWeight == 0 && !off.ankleGoal(false, {}, {}, 38, 38, unused));
	nearPose(off, {});
	nearPose(rider.update(true, .01f, 0, 0, 0, 0, &level), rest);
}

static void movingContacts(int hz) {
	const float dt = 1.f / hz;
	RiderBalance rider;
	RiderPose p;
	for (int i = 0; i < 2 * hz; ++i) {
		// Gallop runs a 0.5 s animation at 1.16x. Roll the stirrups oppositely.
		const float phase = i * dt * 2.32f;
		const float bob = 5 * std::sin(Tau * phase);
		const float lift = 6 * std::cos(Tau * phase);
		const float roll = .02f * std::sin(Tau * phase);
		auto move = [&](RiderOffset v) {
			return RiderOffset{0, (std::cos(roll)-1)*v.right, bob + lift - std::sin(roll)*v.right};
		};
		const auto motion = SaddleMotion::warHorse(bob, move, move);
		p = rider.update(true, dt, Game::Gallop, 1, 0, phase, &motion);
		assert(std::fabs(p.pelvis.up - lift) < .001f && p.pelvis.right > 0);
		assert(std::fabs(p.leftFoot.up - lift - 36.91f * std::sin(roll)) < .001f);
		assert(std::fabs(p.rightFoot.up - lift + 36.91f * std::sin(roll)) < .001f);
		assert(std::fabs(motion.bank - roll) < .0001f);
		const float spine = length(p.back.forward - p.pelvis.forward, p.back.right - p.pelvis.right,
		                           p.back.up + 30 - p.pelvis.up);
		assert(std::fabs(spine - 30) < .001f);
	}
	// A single bad socket must not throw one foot into world space.
	SaddleMotion invalid;
	invalid.leftStirrup.up = 1000;
	const auto last = p;
	for (int i = 1; i <= 2 * hz; ++i) {
		p = rider.update(true, dt, 0, 0, 0, 0, &invalid);
		const float expected = cap(1.f - (i * dt - .05f) * 10);
		assert(std::fabs(p.contactWeight - expected) < .0001f);
		if (i * dt <= .05f) {
			assert(p.leftFoot.up == last.leftFoot.up && p.rightFoot.up == last.rightFoot.up);
		}
	}
	nearPose(p, {});
	RiderOffset goal;
	assert(!p.ankleGoal(true, {}, {}, 38, 38, goal));
	const SaddleMotion restored;
	for (int i = 1; i <= hz / 10; ++i) {
		p = rider.update(true, dt, 0, 0, 0, 0, &restored);
		assert(std::fabs(p.contactWeight - i * dt * 10) < .0001f);
	}
	assert(p.contactWeight == 1);

	// Only the part of a frame past the 50 ms hold can move a lost contact.
	const RiderOffset offset{35, 0, 0};
	const SaddleMotion shifted{offset, offset, offset};
	rider.reset();
	rider.update(true, dt, 0, 0, 0, 0, &shifted);
	for (int i = 1; i <= hz / 5; ++i) {
		const float released = std::fmax(0.f, i * dt - .05f);
		p = rider.update(true, dt, 0, 0, 0, 0);
		assert(std::fabs(p.pelvis.forward - (35.f - 150.f * released)) < .0001f);
		if (i * 20 >= 3 * hz) assert(p.contactWeight == 0);
	}
}

// Run the same inputs with and without pose evaluation on field.cpp's course.
struct RideTrial {
	Game g, control;
	RiderBalance rider;
	float dt;

	explicit RideTrial(int hz, int weather = Climate::Clear) : dt(1.f / hz) {
		g.level = 4;
		g.field = true;
		g.climate.forced = weather;
		g.round();
		g.yaw = g.horseYaw = 0;
		g.a.p = {-120, 0};
		g.a.face = {1, 0};
		g.b.p = {-57, 68};
		g.b.root = g.think = 99;
		control = g;
	}

	RiderPose tick(int keys) {
		control.tick(dt, keys);
		g.tick(dt, keys);
		const float phase = g.time * 2.32f;
		const float lift = .3f * g.a.speed * std::sin(Tau * phase);
		const RiderOffset shift{0, 0, lift};
		const SaddleMotion motion{shift, shift, shift};
		const bool riding = g.a.mounted && g.a.hp > 0;
		auto p = rider.follow(g.a, dt, phase, &motion);
		assert(p.contactWeight == (riding ? 1.f : 0.f));
		assert(g.a.p.x == control.a.p.x && g.a.p.y == control.a.p.y && g.a.speed == control.a.speed);
		assert(g.a.hp == control.a.hp && g.b.hp == control.b.hp);
		assert(g.a.mounted == control.a.mounted && g.parkedHorse == control.parkedHorse);
		assert(g.phase == control.phase && g.wins() == control.wins());
		return p;
	}
};

// Tracking an opponent can turn the head away from the actual change of course.
static void focusedStrafe(int hz, int weather, int side) {
	RideTrial run(hz, weather);
	for (int i = 0; i < 2 * hz; ++i) run.tick(Forward);
	run.g.b.p = run.control.b.p = run.g.a.p + V{80, 0};
	const int strafe = side > 0 ? Right : Left;
	RiderPose pose;
	for (int i = 0; i < 3 * hz / 10; ++i) pose = run.tick(strafe | (i == 0 ? Focus : 0));
	const auto& rider = run.g.a;
	assert(run.g.focused && rider.mounted && rider.speed > 8);
	assert(rider.face.y * side < 0 && rider.stride.y * side > 0);
	assert(pose.back.bank * side > .09f && pose.pelvis.right * side > 1.5f);
}

static void slipperyReversal(int hz, int weather, int side) {
	RideTrial run(hz, weather);
	const int first = Forward | (side > 0 ? TurnRight : TurnLeft);
	const int reverse = Forward | (side > 0 ? TurnLeft : TurnRight);
	for (int i = 0; i < 2 * hz; ++i) run.tick(Forward);
	RiderPose pose;
	for (int i = 0; i < 7 * hz / 10; ++i) pose = run.tick(first);
	assert(pose.back.bank * side > .1f);
	for (int i = 1; i <= 7 * hz / 10; ++i) {
		const auto& a = run.g.a;
		const V before = a.stride * a.speed;
		pose = run.tick(reverse);
		if (i == hz / 5) {
			// The reins have reversed for 200 ms, but the horse is still sliding.
			assert(dot(a.stride * a.speed - before, a.face.right()) * side > 0);
			assert(pose.back.bank * side > .09f);
		}
	}
	assert(pose.back.bank * side < -.09f);
	for (int i = 0; i < 3 * hz; ++i) pose = run.tick(0);
	assert(run.g.a.speed < .0001f);
	nearPose(pose, {});
}

static void chargeAtDifferentRates(int weather) {
	RideTrial slow(30, weather), fast(120, weather);
	float peak = 0;
	for (int i = -60; i < 60; ++i) {
		// Charge for 300 ms, release, then accelerate back to a gallop.
		const int keys = Forward | (i >= 0 && i < 9 ? Light : 0);
		const auto a = slow.tick(keys);
		RiderPose b;
		for (int j = 0; j < 4; ++j) b = fast.tick(keys);
		if (i >= 0) peak = std::fmax(peak, std::fabs(a.pelvis.forward - b.pelvis.forward));
		if (i == 9) assert(slow.g.a.swing && fast.g.a.swing);
	}
	std::printf("weather %d charge 30 vs 120 Hz fore-aft difference %.4f cm\n", weather, peak);
	assert(peak < .06f);
}

// Replay the same moving pose with manual dismount, a miss and a hit.
static void checkExits(const RideTrial& start, int side, int keys) {
	assert(start.g.a.mounted && start.g.a.speed > 0);
	RideTrial uninterrupted = start;
	const auto expected = uninterrupted.tick(keys);
	assert(expected.back.bank * side > 0);
	RideTrial manual = start;
	const auto pose = manual.tick(keys | Ride);
	if (start.g.a.swing > 0) {
		assert(manual.g.a.mounted && !manual.g.parkedHorse);
		nearPose(pose, expected);
	} else {
		assert(!manual.g.a.mounted && manual.g.parkedHorse);
		nearPose(pose, {});
	}

	for (bool inRange : {false, true}) {
		const float distance = inRange ? 1.9f : 3.2f;
		RideTrial trial = start;
		for (Game* game : {&trial.g, &trial.control}) {
			// The live game uses the animated weapon sweep for the struck
			// region. A planned leg attack alone conveys no ankle injury.
			game->liveContacts = true;
			game->b.p = game->a.p + game->a.face.right() * (distance * side);
			game->b.target = Leg;
			game->b.start(Slash, 1, true);
			game->b.swing = .38f + trial.dt * .5f;
		}
		auto after = trial.tick(keys);
		assert(trial.g.sounds & Whoosh);
		for (Game* game : {&trial.g, &trial.control}) {
			assert(!game->a.ankle && game->a.mounted);
			const auto axis = (game->a.p - game->b.p).unit();
			const V along = game->a.face;
			const V attack = game->b.p + Up * .86f;
			const V ankle = game->a.p + game->a.face.right() * (side * .33f) + Up * .86f;
			const auto blade = [&](float u) -> Segment {
				return {attack + axis * .81f + along * u, attack + axis * 2.03f + along * u, .016f};
			};
			const Segment foot{ankle, ankle+Up*.102f, .089f};
			Contact contact;
			const bool cut = sweepPair(blade(-.24f), blade(.24f), foot, foot, trial.dt, contact);
			assert(cut == inRange);
			if (cut) {
				contact.zone = Leg;
				contact.right = side > 0;
				contact.bone = contact.right ? 11 : 18;
				contact.foot = true;
				game->resolve(game->b,game->a,&contact);
			}
		}
		// Contact runs after the animation sample. Process the resulting
		// loss of balance on the next simulation step, as in AArenaHUD.
		if (inRange) after = trial.tick(keys);
		const Fighter& a = trial.g.a;
		if (!inRange) {
			assert(a.mounted && !a.ankle && a.hp == start.g.a.hp);
			nearPose(after, expected);
			continue;
		}
		assert(a.ankle && a.rightFoot == (side > 0));
		assert(!a.mounted && trial.g.parkedHorse && !a.held && !a.swing);
		nearPose(after, {});
		nearPose(trial.tick(Ride), {});
		assert(!a.mounted);
	}
}

static void turningDismounts(int hz, int side) {
	RideTrial run(hz);
	const int steer = Forward | (side > 0 ? TurnRight : TurnLeft);
	for (int i = 0; i < hz; ++i) run.tick(Forward);
	RiderPose pose;
	for (int i = 0; i < hz / 3; ++i) pose = run.tick(steer);
	assert(pose.back.bank * side > .1f);
	checkExits(run, side, steer);
	for (int i = 0; i < hz / 2; ++i) pose = run.tick(steer | Light);
	assert(run.g.a.held == Light && run.g.a.charging > .6f && pose.back.bank * side > 0);
	checkExits(run, side, steer | Light);
	run.tick(steer);
	assert(run.g.a.move == Slash && run.g.a.swing > 0 && run.g.a.force > .6f);
	checkExits(run, side, steer);
}

static void crossingAndDuel(int hz) {
	RideTrial run(hz);
	Game& g = run.g;
	int frames = 0;
	float lean = 0;
	while (g.a.p.x < 119.99f && frames < 20 * hz) {
		lean = std::fmax(lean, run.tick(Forward).back.pitch);
		++frames;
	}
	assert(lean > .15f && std::fabs(frames * run.dt - 15.f) < .065f);

	// Exercise real damage as well as the unobstructed crossing.
	g.round();
	run.control.round();
	run.rider.reset();
	for (int i = 0; i < 90 * hz && g.phase == Fight; ++i) {
		int keys = g.focused ? 0 : Focus;
		if (g.distance() > 1.7f) keys |= Forward;
		if (g.distance() < 3.2f && g.a.freeToAct() && !g.a.cool) keys |= Light;
		run.tick(keys);
	}
	assert(g.phase != Fight && (g.a.hp == 0 || g.b.hp == 0));
	std::printf("%d Hz 240 m %.4f s, duel HP %.0f / %.0f match control\n", hz, frames * run.dt, g.a.hp, g.b.hp);
}

int main() {
	directionsAndGait();
	interruptions();
	riderSamples();
	contactGeometry();
	for (int weather : {Climate::Clear, Climate::Storm, Climate::Winter}) chargeAtDifferentRates(weather);
	for (int hz : {30, 60, 120}) {
		movingContacts(hz);
		reverseAndStop(hz);
		for (int weather : {Climate::Clear, Climate::Storm, Climate::Winter})
			for (int side : {-1, 1}) focusedStrafe(hz, weather, side);
		for (int weather : {Climate::Storm, Climate::Winter})
			for (int side : {-1, 1}) slipperyReversal(hz, weather, side);
		for (int side : {-1, 1}) turningDismounts(hz, side);
		std::printf("%d Hz both turns, charging and swinging: Ride, miss and forced dismount OK\n", hz);
		crossingAndDuel(hz);
	}
}
