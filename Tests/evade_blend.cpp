#define BBAEBIUS_EVADE_ONLY
#include "../Source/BBAEBIUS/Performer.inl"
#undef BBAEBIUS_EVADE_ONLY
#include "../Source/BBAEBIUS/Performance.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

using namespace Sand;
namespace {
void sample(int hz,bool roll){
    auto g=Game{};
    g.field=g.playerView=true;
    g.climate.forced=Climate::Clear;
    g.round();
    const float dt=1.f/hz;
    const int key=roll?Forward:Right;
    EvadeBlend blend;
    blend.gaitRate=1.65f;
    const float stride=.83f,take=roll?1.17f:.64f;
    float outgoing=.99f*stride,prev=0,mix=0;
    blend.begin(outgoing);
    int frames=0,recovery=0;
    for(int i=0;i<hz;++i){
        g.tick(dt,i?0:Dodge|key);
        if(!g.a.evading())break;
        const float phase=EvadeBlend::phase(g.a);
        assert(phase>prev&&phase<=1&&phase-prev<2.4f*dt);
        assert(g.a.evade.roll==roll);
        assert(PerformanceCue::actor(g.a,0,true,phase).clip==-1);
        const float alpha=blend.step(dt,true,roll,true,false,stride,outgoing);
        assert(alpha>=mix&&alpha<=1&&outgoing>=0&&outgoing<stride);
        if(!i)assert(alpha<.38f&&outgoing<.06f);
        if(g.a.dodge<=.08f)++recovery;
        prev=phase;mix=alpha;++frames;
    }
    assert(mix==1&&prev>.94f&&recovery>hz/4);
    assert(fabsf((frames+1)*dt-(roll?.66f:.52f))<dt+.0001f);
    const float seconds=roll?.105f:.085f;
    const float expected=.99f+seconds*blend.gaitRate*.5f;
    assert(fabsf(outgoing/stride-(expected-floorf(expected)))<.0001f);
    outgoing=prev*take;
    blend.begin(outgoing);
    mix=0;
    for(int i=0;i<hz/4;++i){
        const float last=outgoing;
        const auto alpha=blend.step(dt,false,roll,false,true,take,outgoing);
        assert(alpha>=mix&&outgoing>=last&&outgoing<=take);
        if(!i)assert(alpha<.25f&&outgoing<take);
        mix=alpha;
    }
    assert(mix==1&&fabsf(outgoing-take)<.0001f);
    std::printf("%d Hz %s %d simulation samples, %d vulnerable, last %.3f\n",
        hz,roll?"roll":"dash",frames,recovery,prev);
}
void reverse(){
    EvadeBlend blend;
    blend.gaitRate=-1.8f;
    float t=.01f;
    blend.begin(t);
    const float intro=blend.step(.017f,true,true,true,false,.8f,t);
    assert(intro>0&&intro<.1f&&t>.75f&&t<.8f);
    blend.begin(.6f);
    const float restart=blend.step(.017f,true,false,false,true,.65f,t);
    assert(restart>0&&restart<.15f&&t>.6f&&t<.65f);
}
}
int main(){
    for(int hz:{30,60,90,120,144}){sample(hz,true);sample(hz,false);}
    reverse();
}
