#pragma once
#include "ArmorerGoods.h"
#include "BoutSupplies.h"

namespace Sand::Shop {
// Metres relative to the moving display board. All four pieces are baked
// once when the counter opens, so scrolling only switches visibility.
inline void supplyItem(Mesh& m,int id){
    m.size=0;
    constexpr V X{1,0,0},Y{0,1,0},base{0,0,Pad};
    auto column=[&](V c,float h,float r,float top,Tint color){
        m.rod(c,c+Up*h,r,top,color,28);
    };
    if(id==BoutSupplies::Resin){
        // Terracotta jar, bronze lip, exposed amber and a separate lid.
        const V jar=base-Y*.082f;
        column(jar,.018f,.069f,.073f,0x703720);
        column(jar+Up*.018f,.086f,.073f,.096f,0xb45c33);
        column(jar+Up*.104f,.041f,.096f,.066f,0x9c4726);
        column(jar+Up*.145f,.018f,.066f,.071f,0x482820);
        column(jar+Up*.163f,.009f,.074f,.074f,Brass);
        for(float z:{.046f,.088f,.098f})
            column(jar+Up*z,.004f,.07f+z*.28f,.071f+z*.28f,0xe1ad62);
        column(jar+Up*.172f,.003f,.064f,.060f,0x814017);
        for(int i=0;i<8;++i){
            const float t=i*2.4f;
            V c=jar+Up*.175f+(X*cosf(t)+Y*sinf(t))*(i?.038f:.004f);
            m.rod(c,c+(Y*cosf(t)+Up*2.1f)*(.011f+.004f*(i%3)),.022f,.011f,
                  i%2?0xfba92e:0xca6315,6);
        }
        const V lid=base+Y*.105f-X*.046f;
        column(lid,.018f,.077f,.076f,0x854123);
        column(lid+Up*.018f,.005f,.077f,.077f,Brass);
        column(lid+Up*.023f,.023f,.071f,.026f,0xad5730);
        column(lid+Up*.046f,.018f,.018f,.024f,Gilt);
    }else if(id==BoutSupplies::Wrap){
        // A pair of rolled linen field dressings tied with dyed cord.
        for(int layer=0;layer<2;++layer){
            const V axis=(Y+X*.091f).unit();
            const V c=base+Up*((layer?.056f:.074f)+.0009f)+X*(layer?.072f:-.068f)+Y*(layer?.032f:-.027f);
            const float r=layer?.056f:.074f;
            for(int i=0;i<9;++i){
                const float width=.132f+.0015f*i,rad=r*(1-.098f*i);
                m.rod(c-axis*width,c+axis*width,rad,rad,shade(Linen,i%2?.69f:.91f),24);
            }
            for(int i=-5;i<=5;++i){
                V s=c+axis*(.025f*i);
                const bool tie=i==0||i==-1;
                m.rod(s-axis*(tie?.010f:.0016f),s+axis*(tie?.010f:.0016f),
                    r+.0009f,r+.0009f,tie?Wine:0xdcb684,24);
            }
            V knot=c+Up*r-axis*.012f;
            m.rod(knot-axis*.008f,knot+axis*.008f,.012f,.011f,0xa23223,9);
            m.rod(knot,knot+axis*.074f+Up*.006f,.005f,.003f,Wine,8);
        }
    }else if(id==BoutSupplies::Strap||id==BoutSupplies::Laces){
        // Flat sewn strap with a cast buckle, or a matched pair of narrow
        // ankle bindings. Spiral cross sections leave the coils hollow.
        const bool pair=id==BoutSupplies::Laces;
        const Tint hide=pair?0xb35c2e:0x683221;
        const float w=pair?.021f:.056f,r=pair?.054f:.091f;
        for(int copy=0;copy<=(pair?1:0);++copy){
            const V c=base+Y*(pair?(copy?.114f:-.114f):.022f)+Up*w;
            V prev{},mid{};
            for(int i=0;i<=96;++i){
                const float angle=Tau*i/32.f;
                V out=X*(-cosf(angle))+Y*sinf(angle);
                const V next=c+out*(r+.024f*i/96);
                const V inner=next-out*.006f;
                if(i){
                    const V u=Up*w;
                    m.quad(prev-u,prev+u,next+u,next-u,shade(hide,i%4?.96f:1.05f));
                    m.quad(mid-u,inner-u,inner+u,mid+u,0x47251b);
                    m.quad(prev+u,mid+u,inner+u,next+u,0xc38547);
                    if(i>65&&i%2)
                        for(float side:{-1.f,1.f}){
                            V seam=u*side*.79f+out*.0009f;
                            m.rod(prev+seam,mix(prev,next,.74f)+seam,.0014f,.0014f,Linen,5);
                        }
                }
                prev=next;mid=inner;
            }
            const V tab=prev-Y*(pair?.076f:.168f);
            m.box((prev+tab)*.5f,X*.003f,(prev-tab)*.5f,Up*w,hide);
            const V buckle=prev-Y*.054f-X*.008f+Up*.002f;
            const V h=Up*(w-.003f),q=Y*.027f;
            for(float sign:{-1.f,1.f}){
                m.rod(buckle+q*sign-h,buckle+q*sign+h,.005f,.005f,Brass,8);
                m.rod(buckle+h*sign-q,buckle+h*sign+q,.004f,.004f,Gilt,8);
            }
            m.rod(buckle+q,buckle-q-X*.006f,.004f,.003f,Gilt,8);
            if(!pair)for(int i=0;i<3;++i){
                V hole=tab+Y*(.018f+.022f*i);
                m.rod(hole,hole-X*.004f,.006f,.006f,0x251717,8);
            }
        }
    }
    // Sand::V::unit has a locomotion-scale epsilon. Normalize the smaller
    // cap and thread triangles too, without changing combat vector math.
    for(int i=0;i<m.size;++i){
        auto& n=m.data[i].n;
        const float length=n.len();
        if(length>0&&length<.999f)n=n*(1.f/length);
    }
}
} // namespace Sand::Shop
