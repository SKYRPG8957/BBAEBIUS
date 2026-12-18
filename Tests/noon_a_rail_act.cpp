#include "../Source/BBAEBIUS/RailAct.h"
#include <cassert>
#include <cstdio>
#include <array>
#include <cmath>

int main(){
    using namespace Sand;
    using Act=RailAct;
    int seats=0;
    float maximumError=0,peak=0;
    for(int seat=0;seat<AudienceSeats::Front;++seat){
        for(int n=1;n<3;++n)assert(Act::style(seat)!=Act::style(seat+n));
        if(!AudienceSeats::open(seat))continue;
        ++seats;
        const V front=Act::inward(seat),right=front.right();
        const V departure=front*7.23f+Up*2.03f+right*.12f;
        const V base=Act::place(seat);
        const float h=Act::heightScale(seat);
        auto local=[&](V p){
            const V delta=p-base;
            return V{dot(delta,front),dot(delta,right),delta.z}*(1/h);
        };
        V last{};
        for(int n=-228;n<=144;++n){
            const auto p=Act::pose(seat,n/240.f,departure);
            const V here=local(p.centre);
            if(n!=-228)peak=fmaxf(peak,(p.centre-last).len()*240.f);
            assert(here.y<.40f&&here.y>-.05f&&here.z>.89f);
            if(n==-48)assert(here.x<-.22f&&p.turn>.32f&&p.cock>.97f);
            if(n==0){
                assert((p.centre-Act::release(seat)).len()<.0001f);
                assert((departure-(p.centre-last)*240).len()<.68f);
            }
            if(n==24)assert(here.x>.5f&&p.grip==0&&p.lean>.20f);
            // Sampled neutral shoulder, elbow, wrist and palm offsets on the
            // team skeleton. Actual animation lengths are evaluated in UE.
            const V shoulder={.004f,.239f,1.349f},elbow={-.033f,.321f,1.052f},wrist={.089f,.343f,.761f};
            const V goal=here-V{.073f,-.044f,.013f};
            const auto link=Act::reach(shoulder,elbow,wrist,goal,{-.62f,.42f,-.72f},1);
            assert(link.valid);
            assert(fabsf((link.elbow-shoulder).len()-(elbow-shoulder).len())<.0001f);
            assert(fabsf((link.wrist-link.elbow).len()-(wrist-elbow).len())<.0001f);
            maximumError=fmaxf(maximumError,(link.wrist-goal).len());
            last=p.centre;
        }
    }
    assert(!Act::reach({},{},{},{},{},1).valid);
    assert(peak<9.f&&maximumError<.001f);
    std::array<Act::Response,Act::Pool> neighbours{};
    int delay[Act::Pool]={},early=0,late=0;
    float range=0,small=1,large=0;
    unsigned styles=0;
    for(int n=1;n<=60;++n)for(int i=0;i<Act::Pool;++i){
        const auto a=neighbours[i].step(85+i,8+n/60.f,1.f/60,0,1,99,n/60.f-.6f);
        if(a.jeer>.01f&&!delay[i])delay[i]=n;
        if(n==15){early+=a.jeer>.01f;small=fminf(small,a.lean);large=fmaxf(large,a.lean);}
        if(n==60)late+=a.jeer>.01f;
        styles|=1u<<a.clip;
        if(i==13)range=fminf(range,a.glance);
        if(i==14||i>18||i<10)assert(a.glance==0&&a.flinch==0);
    }
    assert(early>=4&&early<24&&late==Act::Pool&&range<-.45f&&styles==31&&large-small>.35f);
    std::printf("Rail pose %d seats hand error %.3f mm, peak speed %.2f, early=%d late=%d\n",
        seats,maximumError*1000,peak,early,late);
}
