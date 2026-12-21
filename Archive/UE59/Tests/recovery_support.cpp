#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../Source/BBAEBIUS/RecoverySupport.h"
#include "../Source/BBAEBIUS/Duel.h"
#include <cassert>
#include <cstdio>
#include <cmath>
#include <initializer_list>

using namespace Sand;

static void valid(const SupportInput& in, const SupportPose& p) {
	float sum=p.torso;
	for(int i=0;i<2;++i) {
		auto w=p.side[i];
		for(float v:{w.palm,w.knee,w.sole,w.guardScale}) assert(v>=0 && v<=1);
		assert(in.usable[i].palm || (w.palm==0 && w.guardScale==0));
		assert(in.usable[i].knee || w.knee==0);
		assert(in.usable[i].sole || w.sole==0);
		sum+=w.palm+w.knee+w.sole;
	}
	assert(std::fabs(sum-1)<.00001f && p.height>=0 && p.height<=1);
}

static float rise(int hz,float skill) {
	SupportInput a,b;
	a.skill=b.skill=skill;
	a.orientation=3; b.orientation=4;
	a.rightUphill=.18f; b.rightUphill=-.18f;
	RecoverySupport l,r;
	int palm=0,knee=0,sole=0;
	float peak=0;
	SupportPose prev;
	for(int i=1;i<=3*hz;++i) {
		auto p=l.update(1.f/hz,a);
		auto q=r.update(1.f/hz,b);
		valid(a,p);valid(b,q);
		for(int j=0;j<2;++j) {
			auto x=p.side[j],y=q.side[1-j],z=prev.side[j];
			assert(x.palm==y.palm && x.knee==y.knee && x.sole==y.sole);
			peak=std::max({peak,std::fabs(x.palm-z.palm),std::fabs(x.knee-z.knee),std::fabs(x.sole-z.sole)});
		}
		if(!palm && p.side[1].palm>.05f) {palm=i;assert(p.side[1].palm>p.side[0].palm);}
		if(!knee && p.side[1].knee>.05f) knee=i;
		if(!sole && p.side[1].sole>.05f) sole=i;
		if(p.stage==RecoveryStage::Standing) {
			assert(palm>0 && palm<knee && knee<sole && p.height==1 && peak*hz<7.f);
			std::printf("%d Hz skill %.0f stand %.4fs peak %.5f\n",hz,skill,float(i)/hz,peak);
			return float(i)/hz;
		}
		prev=p;
	}
	assert(false);
	return 0;
}

int main() {
	for(int hz:{30,60,120}) {
		const float rookie=rise(hz,0), skilled=rise(hz,1);
		assert(rookie-skilled>.5f);
		for(int mask=0;mask<64;++mask) {
			SupportInput in;
			for(int i=0;i<2;++i) in.usable[i]={bool(mask&(1<<i)),bool(mask&(4<<i)),bool(mask&(16<<i))};
			RecoverySupport r;
			SupportPose p;
			for(int n=0;n<3*hz;++n) {p=r.update(1.f/hz,in);valid(in,p);}
			const bool enough=(mask&3) && (mask&60)==60;
			assert(p.stage==(enough ? RecoveryStage::Standing : RecoveryStage::Crawl));
			assert(p.height==(enough ? 1 : 0));
		}
	}
	SupportInput in;
	RecoverySupport r;
	// Lose a support on a paused standing frame. Route the deficit to the torso.
	for(int n=0;n<120;++n) r.update(1.f/60,in);
	in.usable[1].sole=false;in.interrupted=true;
	auto lost=r.update(0,in);valid(in,lost);
	assert(lost.stage==RecoveryStage::Crawl && lost.torso>.49f && lost.side[1].sole==0);
	in.interrupted=false;
	for(int i=0;i<90;++i) valid(in,r.update(1.f/60,in));
	assert(r.update(0,in).height==0);
	in.usable[1].sole=true;
	for(int i=0;i<120;++i) valid(in,r.update(1.f/60,in));
	assert(r.update(0,in).stage==RecoveryStage::Standing);
	r.reset();
	SupportPose before;
	for(int i=0;i<35;++i) before=r.update(1.f/60,in);
	auto resume=r;
	in.interrupted=true;
	for(int i=0;i<90;++i) {
		auto p=r.update(.03f,in);
		assert(p.side[1].palm==before.side[1].palm && p.side[0].knee==before.side[0].knee);
	}
	in.interrupted=false;
	assert(r.update(1,in).side[0].knee==resume.update(.05f,in).side[0].knee);
	in.uphill=.8f;
	assert(r.update(.03f,in).stage==RecoveryStage::Crawl);
	Fighter f;
	f.skill=.8f; f.legLost=true; f.hop=.02f; f.severed=true;
	in=SupportInput::from(f);
	auto p=r.update(.01f,in);
	valid(in,p);
	assert(p.stage==RecoveryStage::Hop && p.side[1].sole==1);
	f.decay(.03f);
	assert(f.hop==0 && f.trauma.falling());
	in=SupportInput::from(f);in.grounded=false;
	assert(r.update(.01f,in).stage==RecoveryStage::Off);
	in.grounded=true;
	for(int i=0;i<60;++i) p=r.update(.02f,in);
	valid(in,p);assert(p.stage==RecoveryStage::Crawl && p.side[1].knee>0);
	f.bothLegsLost=true;
	in=SupportInput::from(f);in.interrupted=true;
	p=r.update(0,in);valid(in,p);
	assert(p.side[1].knee==0 && p.side[1].sole==0);
	f.headLost=true;
	p=r.update(0,SupportInput::from(f));
	assert(p.stage==RecoveryStage::Off && p.side[1].palm==0 && p.side[1].guardScale==0);
	f=Fighter{};f.ankle=true;f.rightFoot=true;
	assert(!SupportInput::from(f).usable[1].sole && SupportInput::from(f).usable[0].sole);
}
