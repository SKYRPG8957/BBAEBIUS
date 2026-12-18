#define BBAEBIUS_REACTION_TEST
#include "../Source/BBAEBIUS/ReactionProbe.inl"
#undef BBAEBIUS_REACTION_TEST
#include "../Source/BBAEBIUS/BodyReaction.h"
#include <cassert>
#include <cstdio>

namespace {
using Probe=FReactionProbe;
using V=Probe::V;
struct Peak {float first=-1,shift=0,sink=0,gaze=0;};
Peak replay(int hz,float depth){
    Sand::Fighter f;
    f.hp=f.maxHp=600;
    f.armor=.35f;f.root=30;f.slow=1.9f;
    f.face={-1,0,0};f.lastSide=1;f.lastZone=Sand::Leg;
    f.injury[Sand::Leg]=depth;f.trauma.kick=1.4f;
    const Sand::HitMark mark{Sand::Leg,1,depth,1,0,false};
    Peak peak;
    for(int tick=0;tick<=hz;++tick){
        f.hitAge=float(tick)/hz;
        auto response=Sand::BodyReaction::derive(f,f.hitAge,std::fmax(0.f,.36f-f.hitAge));
        response.refine(f,mark);
        const auto& hit=response.reaction;
        if(hit.sink>.001f&&peak.first<0)peak.first=f.hitAge;
        peak.shift=std::fmax(peak.shift,-hit.shift);
        peak.sink=std::fmax(peak.sink,hit.sink);
        peak.gaze=std::fmax(peak.gaze,response.lookPitch);
        assert(f.root==30&&f.hp==600&&f.injury[Sand::Leg]==depth);
    }
    assert(peak.first>0&&peak.sink>0&&peak.shift>0&&peak.gaze>0);
    return peak;
}
}
int main(){
    int samples=0;
    for(int c=-1;c<=5;++c)for(int f=0;f<150;++f)for(int s=-1;s<=2;++s)
        samples+=Probe::window(c,f,s);
    assert(samples==5*96*2);
    for(float a:{0.f,.7f,1.5f,3.14159f,-2.1f}){
        const V face=Sand::dir(a),d=face*37+face.right()*(-4)+Sand::Up*85;
        const V local=Probe::local(d,face);
        assert((local-V{37,-4,85}).len()<.001f);
    }
    assert(Probe::flex({0,0,90},{0,0,50},{0,0,10})<.01f);
    assert(std::fabs(Probe::flex({0,0,90},{0,0,50},{40,0,50})-90)<.01f);
    assert(Probe::flex({0,0,50},{0,0,50},{40,0,50})<0);
    assert(std::fabs(Probe::lean(-5,5)+45)<.01f);
    for(float depth:{.3078f,.2777f}){
        const Peak a=replay(60,depth),b=replay(120,depth);
        assert(std::fabs(a.first-b.first)<=1.f/60+.0001f);
        assert(std::fabs(a.sink-b.sink)<.04f);
        std::printf("depth %.4f first %.3f/%.3f s, shift %.3f cm sink %.3f cm gaze %.3f rad\n",
                    depth,a.first,b.first,a.shift,a.sink,a.gaze);
    }
    std::puts("PASS local axes, knee angles, sampling windows and nominal 60/120 Hz cues");
}
