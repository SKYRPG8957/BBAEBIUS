#pragma once
#include "ArmorerHands.h"
#include "Arms.h"
#include "ShellCorslet.h"
#include "GladiatorGear.h"
#include "Harness.h"

namespace Sand::Shop {
// The width of the tray, the merchant's grip, and the size of the actual
// weapons must agree. Oversize equipment uses a scaled display sample.
inline constexpr float HalfWidth=.728f;
inline constexpr float Pad=1.055f;
inline void bench(Mesh& m){
    m.size=0;
    constexpr V x{1,0,0},y{0,1,0};
    auto box=[&](float a,float b,float z,float u,float v,float h,Tint tint){
        m.box({a,b,z},x*u,y*v,Up*h,tint);
    };
    box(0,0,1.037f,.19f,HalfWidth,.012f,0x51281a);
    box(0,0,1.051f,.177f,HalfWidth-.012f,.004f,0x691e20);
    for(float side:{-1.f,1.f}){
        box(.183f*side,0,1.052f,.007f,HalfWidth,.003f,0x854923);
        box(0,(HalfWidth-.006f)*side,1.052f,.176f,.006f,.003f,0x854923);
        for(float h:{1.03f,1.046f})
            box(.1903f*side,0,h,.00045f,HalfWidth,.0011f,Brass);
        for(float inset:{.022f,.027f}){
            box(side*(.19f-inset),0,Pad,.0008f,HalfWidth-inset,.00021f,Brass);
            box(0,side*(HalfWidth-inset),Pad,.19f-inset,.0008f,.00021f,Brass);
        }
        for(float sign:{-1.f,1.f}){
            V pin={side*.181f,sign*(HalfWidth-.021f),Pad};
            m.rod(pin-Up*.002f,pin+Up*.002f,.005f,.004f,Gilt,12);
            for(int i=0;i<22;++i){
                V origin={side*.15f,sign*(.018f+.03f*i),Pad+.00021f};
                V a=x*.006f,b=y*.012f;
                m.quad(origin-a,origin-b,origin+a,origin+b,0xad6742);
            }
        }
    }
}
inline void product(Mesh& m,int index,int form=0){
    m.size=0;
    if(!Armorer::item(index))return;
    const bool coat=index==Armorer::Cuirass, shield=index==Armorer::Shield;
    const float scale=shield?.48f:index==Armorer::Spear?.42f:1.f;
    if(form&&shield)ArenaForge::board(m,form==1?School::Thraex:School::Open,ArenaKit::pack(form==1?2:3,0),false);
    else if(form&&coat){
        if(form==1)Harness::leather(m,false);
        else shellCorslet(m,3);
    }else if(form){
        const School type=index==Armorer::Spear?School::Hoplomachus:
            index==Armorer::Sword&&form==2?School::Thraex:School::Open;
        primaryGear(m,type,index==Armorer::Mace,CampaignKit{form,0,0}.flags());
    }else if(shield)secondaryGear(m,School::Murmillo,-1);
    else if(index==Armorer::Spear)primaryGear(m,School::Hoplomachus,false);
    else if(coat)shellCorslet(m,-1);
    else blade(m,index==Armorer::Mace);
    // Turn the broad side up. Tilt the weapon a little toward the visitor.
    // For the cuirass, face the visitor and keep its neck upright.
    auto rotate=[coat,shield](V v){
        if(shield)return V{-v.y,v.x,v.z};
        if(coat)return V{-v.x,-v.y,v.z};
        const float a=.27f;
        return V{v.y*cosf(a)-v.x*sinf(a),v.z,v.x*cosf(a)+v.y*sinf(a)};
    };
    V low={10,10,10},high={-10,-10,-10};
    for(int j=0;j<m.size;++j){
        auto& v=m.data[j];
        v.n=rotate(v.n);v.p=rotate(v.p)*scale;
        low={fminf(low.x,v.p.x),fminf(low.y,v.p.y),fminf(low.z,v.p.z)};
        high={fmaxf(high.x,v.p.x),fmaxf(high.y,v.p.y),fmaxf(high.z,v.p.z)};
    }
    const V anchor={-(low.x+high.x)*.5f,-(low.y+high.y)*.5f,Pad-low.z};
    for(int j=0;j<m.size;++j)m.data[j].p=m.data[j].p+anchor;
    if(coat||scale<1)return;
    // Padded transverse rests touch the shaft on the handle side, and
    // support the tip side of the lighter sword.
    for(int j=0;j<(index==0?2:1);++j){
        const float z=anchor.z-(j?.0084f:.019f);
        const float y=anchor.y+(j?(form==2?.40f:.78f):-.04f);
        if(z>Pad+.001f)
            m.box({0,y,(z+Pad)*.5f},{.065f,0,0},{0,.017f,0},Up*((z-Pad)*.5f),Leather);
    }
}
// Apply once at round setup, before spawning the two weapon meshes.
// Keep the main-hand grip separate from the purchased shield geometry.
inline void fitPlayer(Game& g){
    const Armorer& p=g.purse;
    const int guard=p.tier(Armorer::Shield);
    const bool spear=p.weapon==Armorer::Spear&&p.tier(Armorer::Spear);
    g.a.weapon=p.mace?1:0;
    g.a.fittings=CampaignKit::worn(p);
    if(g.extendedStory)g.a.bareHead=(g.a.fittings.outfit(g.upgrades[2]>0?4:0)&4)==0;
    g.a.school=spear?School::Hoplomachus:
        !p.mace&&g.a.fittings.hand==2?School::Thraex:
        g.a.fittings.board==1&&!p.mace?School::Murmillo:School::Open;
    // The final shop selection can change after round() issues the loaner.
    g.equipGear(g.a,1);
    g.a.armor=cap(cap(.10f*g.upgrades[1],0,.58f)+cap(.04f*guard,0,.16f)+g.a.fittings.protection(),0,.79f);
}
} // namespace Sand::Shop
