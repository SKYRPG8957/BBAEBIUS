#include "../Source/BBAEBIUS/Duel.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

namespace {
using namespace Sand;
using G=GearStress;
using W=G::Weapon;

// CP07FractureTune, Win64 case 0 at 1.82 m. The log gives normal speed,
// angle and full rim contact, not local coordinates. Use a 34 cm radius
// on the Open shield as a representative point on that rim.
struct Blow {float closing,degrees;};
constexpr Blow run[]={{6.782f,9.18f},{6.816f,9.51f},{6.780f,9.59f},{6.782f,9.27f},
                      {3.099f,11.69f},{3.112f,11.43f},{3.132f,10.32f},
                      {6.791f,9.44f},{6.792f,9.95f}};

G::Input contact(Blow b,float radius=.34f,float azimuth=0){
    G::Input i;
    i.bout=7;i.owner=1;i.victim=2;i.swing=1;i.weaponId=11;i.shieldId=22;
    i.weapon=W::Mace;
    i.touch.time=.51f;i.touch.shield=true;i.touch.blade=.93f;
    i.touch.point=dir(azimuth)*radius+Up*.09f;i.touch.normal=Up;
    i.touch.relative={b.closing*tanf(b.degrees*Tau/360.f),0,-b.closing};
    i.hand=i.touch.point+V{-.86f,0,.033f};i.tip=i.hand+V{.94f,0,0};
    i.cutAxis={0,1,0};
    return i;
}

void replay(bool reverse,int repeats){
    G tool;
    Fighter defender;
    auto& board=defender.gear;
    tool.equip(7,reverse?2:1,11,12);board.equip(7,reverse?1:2,21,22);
    unsigned hits=0;
    for(const auto& b:run){
        auto i=contact(b,.34f,hits%2?.04f:-.04f);
        i.owner=tool.owner;i.victim=board.owner;i.swing=++hits;
        defender.block=true;
        assert(defender.canBlock());
        const float before=board.shieldWear;
        const auto r=tool.strike(board,i);
        assert(r.accepted&&r.rim==1&&r.dent>0&&board.shieldWear>before);
        assert(!r.weaponBroke&&!tool.weaponWear);
        const float after=board.shieldWear;
        for(int k=0;k<repeats;++k)assert(!tool.strike(board,i).accepted);
        assert(board.shieldWear==after);
        defender.applyGearDamage();
        if(!reverse&&repeats==1)std::printf("rim hit %u wear %.4f\n",hits,after);
        if(r.shieldBroke){
            assert(hits>=3&&hits<=5&&after==1&&!defender.block&&!defender.canBlock());
            ++i.swing;
            assert(!tool.strike(board,i).accepted);
            return;
        }
        assert(defender.block&&defender.canBlock());
    }
    assert(false&&"the measured series did not break the shield");
}

float single(G::Input i){
    G tool,board;
    tool.equip(7,1,11,12);board.equip(7,2,21,22);
    const auto r=tool.strike(board,i);
    assert(r.accepted&&!r.shieldBroke&&!board.shieldBroken);
    return board.shieldWear;
}

void unchanged(){
    // Prior first-hit wear at the same rim point. A parry, weak hit,
    // glancing hit, saturated hit and both non-mace weapons keep their scale.
    auto i=contact(run[0]);i.parry=true;
    assert(fabsf(single(i)-.00651567f)<.00001f);
    assert(fabsf(single(contact(run[4]))-.02343121f)<.00001f);
    assert(fabsf(single(contact({6.782f,55.f}))-.13416854f)<.00001f);
    assert(fabsf(single(contact({12.f,0}))-.30228332f)<.00001f);
    i=contact({8.5f,0});i.weapon=W::Sword;
    assert(fabsf(single(i)-.06868715f)<.00001f);
    i.weapon=W::Pole;
    assert(fabsf(single(i)-.05521839f)<.00001f);
}

void controls(){
    G tool,board;
    tool.equip(7,1,11,12);board.equip(7,2,21,22);
    auto miss=contact(run[0],.50f);
    assert(!tool.strike(board,miss).accepted);
    auto away=contact(run[0]);away.touch.relative=Up*6.782f;
    assert(!tool.strike(board,away).accepted&&!board.shieldWear);
    for(unsigned swing=1;swing<=5;++swing){
        auto i=contact(run[0],.34f,swing*Tau/5.f);i.swing=swing;
        assert(tool.strike(board,i).accepted&&!board.shieldBroken);
    }
    std::printf("five dispersed rim strikes wear %.4f\n",board.shieldWear);
    unsigned serial=5;
    for(bool parry:{false,true}){
        board.equip(7,2,21,parry?24:23);
        for(int j=0;j<31;++j){
            auto i=contact(run[parry?0:4]);i.swing=++serial;i.shieldId=board.shieldId;i.parry=parry;
            assert(tool.strike(board,i).accepted&&!board.shieldBroken);
        }
    }
}

void bounds(){
    for(float radius:{0.f,.21f,.27f,.31f,.34f,.35f}){
        for(float angle:{0.f,9.f,20.f,35.f,45.f,50.f,60.f,80.f}){
            float previous=0;
            for(int n=1;n<=240;++n){
                const float wear=single(contact({.1f*n,angle},radius));
                assert(wear+.00001f>=previous&&wear<.49f);
                previous=wear;
            }
        }
    }
}

void profiles(){
    for(auto kit:{School::Open,School::Murmillo,School::Secutor,School::Hoplomachus,School::Thraex}){
        const float height=kit==School::Open?.35f:kit==School::Murmillo?.56f:
                           kit==School::Secutor?.49f:.252f;
        int prior=6;
        for(float speed:{6.f,6.4f,6.78f,7.2f}){
            G tool,board;
            tool.equip(7,1,11,12);board.equip(7,2,21,22);
            auto i=contact({speed,10.f},height*(.34f/.35f));i.kit=kit;
            int hits=0;
            while(!board.shieldBroken&&hits<6){
                i.swing=++hits;
                const auto result=tool.strike(board,i);
                assert(result.accepted&&result.rim==1);
            }
            assert(board.shieldBroken&&hits>=3&&hits<=5&&hits<=prior);
            prior=hits;
            if(kit==School::Open)std::printf("normal %.2f m/s, %d hits\n",speed,hits);
        }
    }
}
}

int main(){
    for(bool reverse:{false,true})for(int repeats:{1,30,60,120})replay(reverse,repeats);
    unchanged();controls();bounds();profiles();
}
