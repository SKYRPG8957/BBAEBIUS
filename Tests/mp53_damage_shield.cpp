#include "../Source/BBAEBIUS/Duel.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

// Controlled variation on the wooden face and rim. These are synthetic
// vectors exercising the measured guard path, not a recording of UE motion.
namespace {
using namespace Sand;
int series(float radius,float closing,bool dispersed) {
    GearStress striker,guard;
    striker.equip(26,1,11,12);guard.equip(26,2,21,22);
    for(unsigned strike=1;strike<=5;++strike){
        GearStress::Input i{};
        i.bout=26;i.owner=1;i.victim=2;i.swing=strike;i.weaponId=11;i.shieldId=22;
        i.weapon=GearStress::Weapon::Mace;
        i.touch.time=.4f;i.touch.shield=true;i.touch.blade=.94f;i.touch.normal=Up;
        i.touch.relative={1.3f,0,-closing};
        const float angle=dispersed?strike*Tau/5.f:(strike%2?1.f:-1.f)*.05f/radius;
        i.touch.point=dir(angle)*radius+Up*.09f;
        i.hand=i.touch.point+V{-.86f,0,.02f};i.tip=i.hand+V{.94f,0,0};i.cutAxis={0,1,0};
        auto hit=striker.strike(guard,i);
        assert(hit.accepted&&!hit.weaponBroke);
        const float wear=guard.shieldWear;
        assert(!striker.strike(guard,i).accepted&&guard.shieldWear==wear);
        if(hit.shieldBroke)return int(strike);
    }
    return 0;
}
}
int main(){
    int cracks=0;
    for(float radius:{.21f,.26f,.31f,.34f})for(float closing:{6.2f,6.5f,6.8f}){
        int count=series(radius,closing,false);
        if(count)assert(count>=3&&count<=5);
        cracks+=int(count>0);
        assert(series(radius,closing,true)==0);
        assert(series(radius,3.1f,false)==0);
    }
    std::printf("Synthetic guard paths, five blows with +/- 5 cm drift: %d/12 breaks\n",cracks);
    assert(cracks==12);
}
