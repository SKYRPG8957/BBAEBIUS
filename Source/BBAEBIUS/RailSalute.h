#pragma once
#include "RailAct.h"
#include <array>

namespace Sand {
// Reserve the first few seats of the *existing* win wave. Every later
// sector/tier arrival must pick an unused seat for this celebration.
struct RailSalute {
    static constexpr int Max=11;
    using Seats=AudienceSeats;
    enum Seat : unsigned char { Free, Due, Used };
    std::array<Seat,Seats::Front> seats{};
    struct Toss {int seat=0;float when=0;V towards{};};
    Toss first[Max]{};
    int count=0,next=0,limit=0;
    float elapsed=0;
    bool active=false;
    void begin(const Game& g,V middle,int sent,int budget){
        *this={};
        if(budget<=0)return;
        active=true;limit=sent+budget;
        if(!g.field||g.card.bridge()||middle.len()<105||g.a.p.len()<104)return;
        const float angle=atan2f(middle.y,middle.x);
        const int origin=int(std::round(angle*Seats::Front/Tau)),zone=Seats::sector(angle);
        Dice rng{g.boutId*315589u+73u};
        const float side=dot(g.forward(),dir(angle).right())<0?-1.f:1.f;
        // Some early throwers ahead of a tangentially facing player, some
        // right behind the fighters. Leave gaps between groups of friends.
        constexpr int order[]={8,1,6,-4,10,4,-2,7,0,-5,3,9,-1,-7,2,5,-3,11,-6,-8,12,-9,13,-10,-11,-12,-13};
        float when=.10f;
        for(int offset:order){
            if(count>=Max||count>=budget)break;
            const int id=(origin+int(side)*offset+Seats::Front)%Seats::Front;
            if(!Seats::open(id)||Seats::sector(Seats::angle(id))!=zone||seats[id]!=Free)continue;
            const float progress=(offset>=5?1.05f+.94f*rng.roll():-.82f+1.85f*rng.roll());
            first[count++]={id,when,middle+g.forward()*progress};
            seats[id]=Due;
            when+=.034f+.010f*rng.roll();
        }
    }
    // Leave room for the last local throw, even if two distant waves
    // arrive together in a long frame.
    bool room(int sent)const{return !active||sent<limit-(count-next);}
    bool free(int id)const{return !active||seats[id]==Free;}
    void used(int id){if(active)seats[id]=Used;}
    float lift(int id)const{
        for(int i=0;i<count;++i)if(first[i].seat==id){
            const float t=elapsed-first[i].when;
            return RailAct::smooth((t+.22f)/.22f)*(1-RailAct::smooth((t-.04f)/.35f));
        }
        return 0;
    }
};
} // namespace Sand
