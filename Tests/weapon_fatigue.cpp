#include "../Source/BBAEBIUS/Duel.h"
#include <cassert>
#include <cstdio>
namespace Sand {
#include "../Source/BBAEBIUS/GearStress.h"
}
using namespace Sand;
using G=GearStress;
using W=G::Weapon;
namespace {
struct Pair {
    G source,target;
    G::Input i;
    Pair(W kind,float speed=17.f){
        source.equip(7,0,11,12);target.equip(7,1,21,22);
        i.weapon=kind;i.bout=7;i.owner=0;i.victim=1;i.weaponId=11;i.shieldId=22;
        i.touch.time=.32f;i.touch.shield=true;i.touch.point={.34f,0,.083f};
        i.touch.relative=Up*(-speed);i.touch.normal=Up;i.touch.blade=.87f;
        i.hand=i.touch.point+V{kind==W::Mace?-.86f:-1.71f,0,.024f};
        i.tip=i.hand+V{kind==W::Mace?.94f:1.88f,0,0};
    }
    G::Result next(){
        if(target.shieldBroken){
            // A new target shield never repairs the attacker's old weapon.
            const float old=source.weaponWear;
            target.equip(7,1,21,++i.shieldId);
            assert(source.weaponWear==old);
        }
        ++i.swing;return source.strike(target,i);
    }
};
void freeOfWear(W kind){
    for(int mode=0;mode<7;++mode){
        Pair p(kind);
        auto& i=p.i;
        if(mode==0){ // Straight thrust at the same reinforced location.
            const float reach=(i.tip-i.hand).len();
            i.hand=i.touch.point+Up*(reach-.06f);i.tip=i.hand-Up*reach;
        }
        if(mode==1)i.parry=true;
        if(mode==2){i.hand=i.touch.point+V{-.20f,0,.021f};i.tip=i.hand+V{1,0,0};}
        if(mode==3){i.touch.point.x-=.16f;i.hand.x-=.16f;i.tip.x-=.16f;}
        if(mode==4)i.touch.relative=Up*(-6.f);
        if(mode==5)i.touch.relative={29,0,-4};
        if(mode==6)i.touch.relative={42,0,-16}; // Fast but moving down its shaft.
        for(int j=0;j<12;++j){
            const auto r=p.next();
            assert(r.accepted&&!r.sideLoad&&!r.weaponBroke&&!p.source.weaponWear);
        }
    }
}
void breaksOnce(W kind,int hz){
    Pair p(kind);
    float wear=0;
    int events=0;
    for(int j=0;j<8&&!p.source.weaponBroken;++j){
        const auto r=p.next();
        assert(r.accepted&&r.sideLoad>.98f&&r.sideLoad<=1);
        assert(p.source.weaponWear>wear&&p.source.weaponWear<=1);
        wear=p.source.weaponWear;
        if(!j)assert(!r.weaponBroke&&wear<.35f);
        for(int frame=0;frame<hz;++frame){
            auto replay=p.source.strike(p.target,p.i);
            assert(!replay.accepted&&!replay.weaponBroke&&p.source.weaponWear==wear);
        }
        events+=int(r.weaponBroke);
    }
    assert(events==1&&wear==1&&p.source.weaponBroken);
    assert(p.i.swing==(kind==W::Mace?4u:3u));
    auto after=p.next();
    assert(!after.accepted&&!after.weaponBroke);
    p.source.equip(7,0,11,13);assert(p.source.weaponBroken);
    p.source.equip(7,0,33,13);assert(!p.source.weaponBroken&&!p.source.weaponWear);
    assert(!p.next().accepted);
    p.i.weaponId=33;
    assert(p.next().accepted&&p.source.weaponWear>0);
    p.source.equip(8,0,33,13);
    assert(!p.source.weaponWear&&!p.source.weaponBroken);
    std::printf("kind %d, %d Hz, one fracture, no replay\n",int(kind),hz);
}
}
int main(){
    for(auto kind:{W::Mace,W::Pole}){
        freeOfWear(kind);
        for(int hz:{24,30,60,120,144,240})breaksOnce(kind,hz);
        Pair mid(kind,kind==W::Mace?11.f:12.f),severe(kind);
        const auto a=mid.next(),b=severe.next();
        assert(a.sideLoad>0&&a.sideLoad<b.sideLoad&&mid.source.weaponWear<severe.source.weaponWear);
        Pair metal(kind);metal.i.material=G::Material::Metal;
        metal.i.touch.point.x-=.2f;metal.i.tip.x-=.2f;metal.i.hand.x-=.2f;
        assert(metal.next().sideLoad>0);
        Pair extreme(kind,100000.f);const auto e=extreme.next();
        assert(e.accepted&&!e.weaponBroke&&e.sideLoad<=1&&e.energy<=550);
    }
    Pair rope(W::Net),stone(W::Other);
    assert(!rope.next().accepted&&!stone.next().accepted);
}
