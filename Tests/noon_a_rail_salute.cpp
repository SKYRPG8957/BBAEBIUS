#include "../Source/BBAEBIUS/RailSalute.h"
#include <cassert>
#include <cstdio>
using namespace Sand;

int main(){
    using Seats=AudienceSeats;
    Game g;g.field=g.playerView=true;g.restart();
    RailSalute s;
    for(int id=0;id<Seats::Front;++id)for(int side:{1,-1}){
        const float angle=Seats::angle(id);
        g.a.p=dir(angle)*115.f;
        g.yaw=angle+side*Tau*.25f;
        s.begin(g,g.a.p,7,76);
        assert(s.active&&s.limit==83&&s.count<=11);
        if(Seats::open(id))assert(s.count>=9);
        assert(s.room(82-s.count)&&!s.room(83-s.count));
        bool distinct=false;
        float previous=0;
        for(int i=0;i<s.count;++i){
            const auto& toss=s.first[i];
            assert(!s.free(toss.seat)&&Seats::open(toss.seat));
            assert(Seats::sector(angle)==Seats::sector(Seats::angle(toss.seat)));
            assert(toss.when-previous>.033f&&toss.when<=.55f);
            if(i>1)distinct|=fabsf((toss.when-previous)-(previous-s.first[i-2].when))>.001f;
            previous=toss.when;
            for(int j=0;j<i;++j)assert(toss.seat!=s.first[j].seat);
            s.elapsed=toss.when;
            assert(s.lift(toss.seat)>.99f);
            s.elapsed+=.5f;
            assert(!s.lift(toss.seat));
            s.used(toss.seat);++s.next;
            assert(!s.free(toss.seat));
        }
        if(s.count>=9)assert(distinct);
        assert(s.room(82)&&!s.room(83));
    }
    g.a.p=dir(.7f)*115;
    s.begin(g,g.a.p,0,3);assert(s.count==3);
    s.begin(g,{},0,76);assert(!s.count);
    g.card.venue=Venue::Bridge;
    s.begin(g,g.a.p,0,76);assert(!s.count);
    s.begin(g,g.a.p,0,0);assert(!s.active&&!s.count);
    std::puts("Rail salute: 840 bearings both headings, stages, stagger, seat exclusions and budget");
}
