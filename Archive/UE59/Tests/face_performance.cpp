#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../Source/BBAEBIUS/FacePerformance.h"
#include "../Source/BBAEBIUS/Duel.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <cstdint>
#include <cstring>

using namespace Sand;

static void check(FacePose p) {
	for (float x : {p.blinkL,p.blinkR,p.jawOpen,p.cheek,p.crease,p.nose,p.pupilVisibility})
		assert(x>=0 && x<=1);
	assert(std::fabs(p.pupilRight)<=p.pupilVisibility && std::fabs(p.pupilUp)<=p.pupilVisibility);
	if (p.blinkL>=.85f || p.blinkR>=.85f)
		assert(p.pupilVisibility==0 && p.pupilRight==0 && p.pupilUp==0);
}

static void same(FacePose a, FacePose b) {
	assert(a.blinkL==b.blinkL && a.blinkR==b.blinkR && a.jawOpen==b.jawOpen);
	assert(a.cheek==b.cheek && a.crease==b.crease && a.nose==b.nose);
	assert(a.pupilRight==b.pupilRight && a.pupilUp==b.pupilUp && a.pupilVisibility==b.pupilVisibility);
}

static FacePose replay(int hz) {
	std::array<int,6> first{};
	int hidden=0;
	float maxJaw=0, maxGaze=0;
	FacePose end;
	for (int actor=0;actor<6;++actor) {
		FacePerformance face(actor);
		FaceInput input;
		input.lookRight=.52f;
		input.lookUp=-.2f;
		FacePose prev;
		for (int i=0;i<6*hz;++i) {
			input.windup=i>=hz && i<2*hz;
			input.parry=i>=2*hz && i<3*hz;
			input.impact=i==4*hz;
			input.airHunger=input.cold=(i>=3*hz);
			auto p=face.update(1.f/hz,input);
			check(p);
			if (p.pupilVisibility==0) {
				++hidden;
				if (!first[actor]) first[actor]=i+1;
			}
			maxJaw=std::max(maxJaw,std::fabs(p.jawOpen-prev.jawOpen));
			maxGaze=std::max(maxGaze,std::fabs(p.pupilRight-prev.pupilRight));
			if (i==4*hz+hz/15) assert(p.cheek>.15f);
			if (i==6*hz-1) assert(p.cheek<.001f);
			prev=end=p;
		}
		assert(first[actor]>0);
		for(int other=0;other<actor;++other) assert(std::abs(first[actor]-first[other])>hz/3);
	}
	assert(maxJaw < 5.f/hz && maxGaze < 24.f/hz);
	std::printf("%d Hz six phases, %d hidden samples, max jaw %.5f gaze %.5f\n",hz,hidden,maxJaw,maxGaze);
	return end;
}

int main() {
	auto ref=replay(120);
	for (int hz : {30,60}) {
		auto p=replay(hz);
		assert(std::fabs(ref.jawOpen-p.jawOpen)<.002f);
		assert(std::fabs(ref.pupilRight-p.pupilRight)<.002f);
	}
	FacePerformance glance, locked;
	FaceInput alert;
	alert.windup=1;
	FacePose a,b;
	for (int i=0;i<12;++i) {
		a=glance.update(1.f/120,{});
		b=locked.update(1.f/120,alert);
	}
	assert(a.pupilRight<-.05f && b.pupilRight==0);
	for (int i=0;i<50;++i) a=glance.update(1.f/120,{});
	assert(std::fabs(a.pupilRight)<.001f);
	FacePerformance face(2);
	FaceInput f;
	f.lookRight=1;
	const auto start=face.update(.05f,f);
	assert(start.pupilRight>.5f);
	auto other=face;
	same(face.update(2,f),other.update(.05f,f));
	const std::uint32_t nanBits=0x7fc00000u;
	std::memcpy(&f.lookUp,&nanBits,sizeof(nanBits));
	same(face.update(.01f,f),other.update(0,{}));
	f={};
	f.state=FaceState::Unconscious;
	FacePose p;
	for(int i=0;i<60;++i) p=face.update(1.f/60,f);
	assert(p.blinkL>.99f && p.pupilVisibility==0 && std::fabs(p.jawOpen-.09f)<.001f);
	f.state=FaceState::Awake;
	for(int i=0;i<60;++i) p=face.update(1.f/60,f);
	assert(p.pupilVisibility>.9f);
	f.state=FaceState::Dead;
	same(face.update(0,f),p);
	f.state=FaceState::Awake;
	f.impact=1;
	for(int i=0;i<300;++i) same(face.update(1.f/60,f),p);
	face.reset(2);
	f={}; f.lookRight=1;
	same(face.update(.05f,f),start);
}
