#include "../Source/BBAEBIUS/FootTrip.h"
#include <cassert>
#include <cstdio>

namespace {
struct Run {
#define BBAEBIUS_TRIP_REVIEW_ONLY
#include "../Source/BBAEBIUS/FootTripCheck.inl"
#undef BBAEBIUS_TRIP_REVIEW_ONLY
};
using namespace Sand;
using Track=Run::FTripReview;

void launch(int sample,float angle,int sign){
    Game g;
    Track review;
    FootTrip sensor;
    review.keys(g,sensor,sample,0);
    const bool deck=sample>=2;
    const bool crossDeck=deck&&sample<4;
    const V center{.16f,-.74f,(deck?DeckZ:0)+.07f},side=dir(angle),span=side*.16f;
    const V shield=center+side.right()*(.56f*sign);
    const FootTrip::Piece piece{137,{center-span,center+span,.07f},center.z-.07f,3.8f};
    auto& object=sensor.objects[review.slot];object.before=piece;
    sensor.bout=g.boutId;object.age=.25f;
    const int stage=review.keys(g,sensor,sample,Track::Stage,&shield);
    assert(!stage&&review.ready&&review.id==137);
    assert(fabsf(dot(review.route,review.route)-1)<.0001f);
    if(deck)assert(review.route.x==1&&review.route.y==0);
    else{
        assert(fabsf(dot(review.route,side))<.0001f);
        assert(dot(shield-center,review.route)>.55f);
    }
    assert((object.before.axis.a-piece.axis.a).len()==0);
    assert((object.before.axis.b-piece.axis.b).len()==0);
    assert(fabsf(dot(center-g.a.p,review.route)-(crossDeck?3.96f:4.20f))<.0001f);
    assert(fabsf(dot(g.a.p-center,review.route.right())-(crossDeck?-.04f:.11f))<.0001f);
    assert(review.control==(sample>=4?sample-3:0));
    assert((dir(g.yaw)-review.route).len()<.0001f&&g.a.p.z==(deck?DeckZ:0));
    for(int n=Track::Stage+1;n<Track::Start+60;++n){
        const int keys=review.keys(g,sensor,sample,n,&shield);
        assert(keys==(n<Track::Start?0:Forward));g.tick(1.f/60,keys);
    }
    assert(dot(g.a.p-center,review.route)>0);
}
void drift(){
    Track review;Game g;FootTrip sensor;
    review.keys(g,sensor,0,0);sensor.bout=g.boutId;
    auto& p=sensor.objects[0];p.age=.25f;
    p.before={85,{{0,-.16f,.07f},{0,.16f,.07f},.07f},0,3.8f};
    review.keys(g,sensor,0,Track::Stage);
    g.a.severed=true;
    auto& leg=sensor.legs[0];
    leg.before.id=37;
    for(auto& s:leg.before.sole)s={{.22f,0,.075f},{.29f,0,.075f},.045f};
    p.before.axis.a.x=p.before.axis.b.x=.086f;
    review.observe(g,sensor,Track::Start);
    assert(review.drift>.085f&&review.observed==1&&review.nearest==Track::Start);
    assert(review.minGap>.018f&&review.minGap<.021f&&!review.contacts);
    leg.delay=.38f;g.a.push={1,0,0};g.a.topple(.82f);
    for(int n=1;n<220;++n){
        review.observe(g,sensor,Track::Start+n);
        g.a.decay(1.f/60);
    }
    assert(review.contacts==1&&review.fall&&review.down&&review.recovered&&review.clean);
    assert(review.travel==0&&!review.passed());
    p.before.axis.a.x=p.before.axis.b.x=.115f;
    review.observe(g,sensor,Track::Start+220);
    assert(review.travel>.028f&&review.travel<.030f&&review.passed());
}
}
int main(){
    Track control;
    control.control=1;control.ready=true;control.contacts=1;control.travel=.02f;
    assert(!control.passed());control.stumbled=true;assert(control.passed());
    control.fall=true;assert(!control.passed());
    control={};control.ready=true;control.control=2;control.observed=72;control.minGap=.01f;
    assert(control.passed());control.contacts=1;assert(!control.passed());
    control.contacts=0;control.minGap=-.001f;assert(!control.passed());
    for(int sample=0;sample<6;++sample)for(int step=0;step<48;++step)
        for(int side:{-1,1})launch(sample,Tau*step/48,side);
    drift();
    std::puts("FootTripRoute: 576 real input paths. Pre-impact drift cannot pass the impulse check.");
}
