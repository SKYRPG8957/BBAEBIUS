#pragma once
#include "ArenaKit.h"
#include "Scutum.h"

namespace Sand {
// All fittings are in hand-local metres. Pigments used for bare metal are
// also material keys in M_Patina, the weapon fracture and the board fracture.
struct ArenaForge {
    struct Livery {
        School helmet;
        Tint plate,trim,cloth,board;
        int crest;
    };
    static constexpr Livery liveries[ArenaKit::Count]={
        {School::Murmillo,Brass,Gold,0x7d231c,0x661a16,0},
        {School::Thraex,0x9d6737,Silver,0x473051,0x421832,1},
        {School::Hoplomachus,0x4c6657,Brass,0x155355,0x153635,2},
        {School::Secutor,Iron,Steel,0x3a3646,0x181a20,3},
        {School::Open,Steel,Gold,0x8a3925,0x513516,4},
        {School::Open,0x556274,Silver,0x25658b,0x132738,5},
        {School::Open,0x81412a,Gold,0x8c2115,0x71160e,0}
    };
    static constexpr Livery colors(int gear){
        return ArenaKit::active(gear)?liveries[ArenaKit::type(gear)]:
            Livery{School::Open,Iron,Gilt,Wine,0x661a16,0};
    }
    struct Ring {float h,r;Tint color;};
    // Sweep a turning profile once. Adjacent courses share a rim, so the
    // polished bevels cost no hidden end caps and have no overlaid faces.
    static void turn(Mesh& m,int count,std::initializer_list<Ring> nodes){
        auto a=nodes.begin();
        for(auto b=a+1;b!=nodes.end();++a,++b){
            const float rise=b->h-a->h,flare=b->r-a->r;
            const float scale=1.f/sqrtf(rise*rise+flare*flare);
            for(int i=0;i<count;++i){
                const V left=dir(Tau*i/count),right=dir(Tau*((i+1)%count)/count);
                const V p=Up*a->h+left*a->r,q=Up*a->h+right*a->r;
                const V u=Up*b->h+right*b->r,v=Up*b->h+left*b->r;
                const V n=(left*rise-Up*flare)*scale,t=(right*rise-Up*flare)*scale;
                if(a->r>0){m.put(p,n,a->color);m.put(q,t,a->color);m.put(u,t,a->color);}
                if(b->r>0){m.put(p,n,a->color);m.put(u,t,a->color);m.put(v,n,a->color);}
            }
        }
    }
#include "ForgedSteel.inl"

    // Respect the existing 35 cm guard or 25.2 cm parma contact envelope.
    // The shield grip and central boss are never narrowed with the rim.
    static float outline(int type,float angle){
        switch(type){
        case 0:return 1-.078f*sq(cosf(2*angle));              // broad corners
        case 1:return 1-.051f*sq(cosf(4*angle));              // eight facets
        case 3:return 1-.088f*sq(sinf(angle));                // long oval
        case 4:return 1-.068f*sq(sinf(3*angle));              // six petals
        case ArenaKit::Minwoo:return 1-.041f*sq(sinf(2*angle));
        case 5:return 1-.084f*sq(sinf(angle))*(.58f-.42f*cosf(angle));
        default:return 1;
        }
    }
    static void board(Mesh& m,School kit,int gear,bool ally){
        const int first=m.size,type=ArenaKit::type(gear);
        const auto l=colors(gear);
        const Tint wood=ally?0x132738:l.board;
        // Scutum's grip and chased devices share the same crown curve.
        // Turn the laminated core and rolled edging as one profile.
        Shieldwork::turn(m,{{0,.132f,wood},{.121f,.12468f,wood},{.181f,.11562f,wood},
            {.236f,.10415f,wood},{.281f,.09252f,wood},{.320f,.08080f,l.trim},
            {.324f,.085f,Steel},{.344f,.079f,Edge},{.350f,.074f,l.plate},
            {.350f,.053f,l.trim},{.344f,.050f,Iron},{.319f,.058f,0x78452b},
            {.281f,.07452f,0x64361f},{.236f,.08615f,0x78452b},{.181f,.09762f,0x64361f},
            {.121f,.10668f,0x78452b},{0,.114f,Iron}});
        Shieldwork::turn(m,{{0,.193f,l.trim},{.016f,.193f,Steel},{.052f,.184f,l.plate},
            {.091f,.152f,l.trim},{.104f,.138f,Iron},{.118f,.135f,l.trim},
            {.124f,.130f,Steel},{.124f,.123f,Iron},{0,.121f,Iron}});
        for(int i=0;i<24;++i){
            const V d=dir(Tau*i/24),p=d*.333f+Up*.081f;
            Shieldwork::post(m,p,p+Up*.007f,.006f,.0036f,l.trim,6);
            if(i%3==0){
                const V bolt=d*.111f+Up*.135f;
                Shieldwork::post(m,bolt,bolt+Up*.007f,.0058f,.004f,Silver,6);
            }
        }
        Shieldwork::grip(m,l.trim);
        Shieldwork::heraldry(m,l.crest,l.trim);
        const float radius=kit==School::Open?.35f:.252f;
        for(int i=first;i<m.size;++i){
            auto& v=m.data[i];
            const float r=sqrtf(sq(v.p.x)+sq(v.p.y));
            if(r<=.135f)continue;
            const float angle=atan2f(v.p.y,v.p.x);
            const float target=radius*outline(type,angle);
            const float slope=(target-.135f)/.215f;
            const float width=.135f+(r-.135f)*slope;
            const float da=radius*(outline(type,angle+.001f)-outline(type,angle-.001f))*500;
            const V radial={v.p.x/r,v.p.y/r,0},tangent=radial.right();
            const float nr=dot(v.n,radial)/slope;
            const float nt=(r*dot(v.n,tangent)-nr*da*(r-.135f)/.215f)/width;
            v.p=radial*width+Up*v.p.z;
            v.n=(radial*nr+tangent*nt+Up*v.n.z).unit();
        }
    }
};
} // namespace Sand
