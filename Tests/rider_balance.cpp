#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../Source/BBAEBIUS/RiderBalance.h"
#include "../Source/BBAEBIUS/Duel.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
#include <limits>

using namespace Sand;

static float length(float x, float y, float z = 0) {
	return std::sqrt(x*x + y*y + z*z);
}

struct Change {
	float cm = 0, rad = 0;

	void measure(RiderTarget a, RiderTarget b) {
		float shift = length(a.forward - b.forward, a.right - b.right, a.up - b.up);
		float tilt = length(a.pitch - b.pitch, a.bank - b.bank);
		assert(std::isfinite(shift) && std::isfinite(tilt));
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
	nearPose(rider.update(true, .01f, 14, 2, 3, std::numeric_limits<float>::quiet_NaN()), moving);
	auto expected = rider;
	nearPose(step(rider, 1), step(expected, .05f));
	nearPose(rider.update(false, 0, 14, 2, 3, .7f), {});
	RiderBalance fresh;
	nearPose(step(rider, .02f), step(fresh, .02f));
	rider.reset();
	nearPose(step(rider, 0), {});
}

// Run the same inputs with and without pose evaluation on field.cpp's course.
struct RideTrial {
	Game g, control;
	RiderBalance rider;
	float dt;

	explicit RideTrial(int hz) : dt(1.f / hz) {
		g.level = 4;
		g.field = true;
		g.climate.forced = Climate::Clear;
		g.round();
		g.yaw = g.horseYaw = 0;
		g.a.p = {-120, 0};
		g.a.face = {1, 0};
		g.b.p = {-57, 68};
		g.b.root = g.think = 99;
		control = g;
	}

	RiderPose tick(int keys) {
		const float before = g.a.speed;
		const V face = g.a.face;
		control.tick(dt, keys);
		g.tick(dt, keys);
		const float turn = std::atan2(cross(face, g.a.face).z, dot(face, g.a.face));
		auto p = rider.update(g.a.mounted, dt, g.a.speed, turn / dt, (g.a.speed - before) / dt, g.time * 2);
		assert(g.a.p.x == control.a.p.x && g.a.p.y == control.a.p.y && g.a.speed == control.a.speed);
		assert(g.a.hp == control.a.hp && g.b.hp == control.b.hp);
		assert(g.a.mounted == control.a.mounted && g.parkedHorse == control.parkedHorse);
		assert(g.phase == control.phase && g.wins() == control.wins());
		return p;
	}
};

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
			// Stage the last wind-up frame. Game::strike resolves contact and side.
			game->b.p = game->a.p + game->a.face.right() * (distance * side);
			game->b.target = Leg;
			game->b.start(Slash, 1, true);
			game->b.swing = .38f + trial.dt * .5f;
		}
		const auto after = trial.tick(keys);
		const Fighter& a = trial.g.a;
		assert(trial.g.sounds & Whoosh);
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
	for (int hz : {30, 60, 120}) {
		reverseAndStop(hz);
		for (int side : {-1, 1}) turningDismounts(hz, side);
		std::printf("%d Hz both turns, charging and swinging: Ride, miss and forced dismount OK\n", hz);
		crossingAndDuel(hz);
	}
}
