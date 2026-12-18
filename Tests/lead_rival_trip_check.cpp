#include "../Source/BBAEBIUS/FootTrip.h"
#include <cassert>
#include <cstdio>
namespace {
using namespace Sand;
struct Run {
#define BBAEBIUS_TRIP_REVIEW_ONLY
#include "../Source/BBAEBIUS/FootTripCheck.inl"
#undef BBAEBIUS_TRIP_REVIEW_ONLY
};
using Trial=Run::FTripReview;

// The only supplied object describes a settled limb for the launch layout.
// Never synthesize a foot contact, a stumble or a fall. The verdict must
// remain false with no animation and no live Chaos impulse.
float path(int sample,float angle,bool resting){
    Trial review;Game g;FootTrip sensor;
    const V center{-.74f,.42f,.07f},span=dir(angle)*.16f;
    const V shield=center+dir(angle).right()*.60f;
    float near=100,pace=0,expected=0;
    V player{};
    for(int n=0;n<Trial::Start+90;++n){
        if(n==Trial::Stage&&resting){
            sensor.bout=g.boutId;
            auto& body=sensor.objects[review.slot];
            body.before={57,{center-span,center+span,.07f},0,3.8f};
            body.age=.35f;
        }
        const int keys=review.keys(g,sensor,sample,n,&shield,true);
        assert(!keys&&review.walker>0&&review.walker==review.owner);
        assert(review.walker==FootTrip::actor(g,g.b)&&review.slot==review.walker*FootTrip::Parts);
        assert(g.level==(sample?4:1));
        if(n==Trial::Stage)player=g.a.p;
        if(n>=Trial::Stage&&n<Trial::Start)assert(g.b.root>0);
        g.tick(1.f/60,keys);
        review.observe(g,sensor,n);
        if(n>=40)assert(g.b.severed&&g.b.bleed>0&&g.b.hp>0&&!g.a.severed);
        if(n<Trial::Start)continue;
        assert((player-g.a.p).len()<.001f);
        if(!resting){assert(!review.ready&&g.b.root>0);continue;}
        assert(review.ready&&!g.b.root&&g.b.knock==0);
        const float range=FootTrip::flat(g.b.p-center).len();
        if(range<near){
            near=range;pace=g.b.speed;
            // The loss of warmth between injury and approach slows the NPC.
            expected=(sample?5.62f:4.39f)*(.55f+.0045f*g.b.warmth);
        }
    }
    assert(!review.passed()&&!review.contacts&&!review.fall&&review.chase<0);
    if(resting)assert(near<.10f&&fabsf(pace-expected)<.09f&&dot(g.b.p-center,review.route)>1.f);
    return near;
}
void released(){
    Trial review;Game g;FootTrip sensor;
    review.keys(g,sensor,0,0);
    review.keys(g,sensor,0,40);
    assert(g.a.severed);
    sensor.bout=g.boutId;
    auto& body=sensor.objects[0];
    body.before={57,{{0,-.1f,.07f},{.25f,0,.07f},.07f},0,3.8f};
    body.age=.35f;
    review.keys(g,sensor,0,Trial::Stage);
    assert(review.ready&&review.walker==0&&dot(review.route,g.a.push)>.99f);
}
}
int main(){
    float worst=0;
    for(int sample=0;sample<2;++sample){
        path(sample,0,false);
        for(int i=0;i<48;++i)worst=fmaxf(worst,path(sample,Tau*i/48,true));
    }
    released();
    std::printf("RivalTripCheck: 96 AI approaches, 2 refused starts. Max root offset %.2f cm. No artificial contacts.\n",100*worst);
}
