#pragma once
#include "Armorer.h"
#include "ArenaRun.h"

namespace Sand {
// Independent primary, torso and shield. Keep private match kit bits 6..9
// untouched. The same form index drives the smith, grip, edge and wardrobe.
struct CampaignKit {
    int hand=0,coat=0,board=0; // coat / board zero means loan gear
    static CampaignKit worn(const Armorer& p){
        return {p.model(p.weapon),p.tier(Armorer::Cuirass)?1+p.model(Armorer::Cuirass):0,
            p.tier(Armorer::Shield)?1+p.model(Armorer::Shield):0};
    }
    int flags()const{return (hand<<10)|(coat<<12)|(board<<14);}
    static CampaignKit read(int gear){return {(gear>>10)&3,(gear>>12)&3,(gear>>14)&3};}
    int outfit(int base)const{
        if(coat==2)base&=~2;
        if(coat==3)base|=2|4;
        return base|flags();
    }
    School shield(School kit)const{
        return board==1?School::Murmillo:board==2?School::Thraex:board==3?School::Open:kit;
    }
    float pace()const{
        return (coat==2?1.105f:coat==3?.905f:1.f)*(board==1?.955f:board==2?1.046f:1.f);
    }
    float wind(bool blunt,bool pole)const{
        if(!hand)return 0;
        if(blunt)return hand==1?.047f:.099f;
        if(pole)return hand==1?-.018f:.035f;
        return hand==1?.028f:-.044f;
    }
    float load(bool blunt,bool pole,bool point,bool crushing)const{
        if(!hand)return 1.f;
        if(blunt)return hand==1?1.10f:crushing?1.31f:1.08f;
        if(pole)return hand==1?(point?1.17f:.89f):(point?.96f:1.17f);
        return hand==1?(point?.96f:1.13f):(point?.83f:1.07f);
    }
    float guardScale()const{return board==3?.83f:1.f;}
    float protection()const{return coat==3?.115f:coat==2?-.047f:0.f;}
};
}
