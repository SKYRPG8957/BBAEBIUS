#pragma once
#include <initializer_list>
#include "Mantle.h"

namespace Sand {
// Sew the device from the title screen to the simulated fabric. Evaluate the
// same two triangles as Mantle::update so a fold also bends the embroidery.
inline void laurel(Mesh& mesh,const Mantle& cloth,Tint thread,float damp){
    struct Stitch { V point,normal; };
    auto sample=[&](V uv){
        float x=cap(uv.x)*Mantle::Width,y=cap(uv.y)*Mantle::Length;
        int i=int(fminf(x,Mantle::Width-1)),j=int(fminf(y,Mantle::Length-1));
        float u=x-i,v=y-j;
        const auto& a=cloth.grid[j][i];
        const auto& b=u>v?cloth.grid[j][i+1]:cloth.grid[j+1][i];
        const auto& c=cloth.grid[j+1][i+1];
        float w0=1-fmaxf(u,v),w1=fabsf(u-v),w2=fminf(u,v);
        V n=(a.normal*w0+b.normal*w1+c.normal*w2).unit();
        return Stitch{a.p*w0+b.p*w1+c.p*w2+n*.0031f,n};
    };
    auto put=[&](Stitch s,Tint tint){mesh.put(s.point,s.normal,tint);};
    auto line=[&](V start,V end,float half,int segments,bool leaf){
        V vec=end-start,side=vec.unit().right();
        Stitch left{},right{};
        for(int i=0;i<=segments;i++){
            float t=float(i)/segments;
            V m=start+vec*t;
            V spread=side*(half*(leaf?.04f+.96f*sinf(Tau*.5f*t):1.f));
            Stitch a=sample(m+spread),b=sample(m-spread);
            if(i){
                Tint warm=shade(thread,.86f+.12f*t);
                Tint shine=shade(thread,1.18f-.16f*damp);
                put(left,warm);put(right,shine);put(b,shine);
                put(left,warm);put(b,shine);put(a,warm);
            }
            left=a;right=b;
        }
    };
    for(int side:{-1,1}){
        float s=float(side);
        auto arc=[s](float t){
            float angle=t*1.96f;
            return V{.5f+s*.278f*sinf(angle),.406f+.231f*cosf(angle),0};
        };
        for(int k=0;k<8;k++){
            float t=k*.125f;
            V a=arc(t),b=arc(t+.125f);
            line(a,b,.007f,4,false);
            V tangent=(b-a).unit(),out=tangent.right()*s;
            line(b,b+tangent*.074f+out*.058f,.021f,7,true);
            line(b,b+tangent*.051f-out*.052f,.015f,6,true);
        }
        V tip={.5f+s*.105f,.423f,0};
        line({.5f,.271f,0},tip,.017f,11,false);
        line(tip,{.5f,.575f,0},.017f,11,false);
        float border=.5f+s*.418f;
        line({border,.03f,0},{border,.846f,0},.006f,48,false);
        line({border,.846f,0},{.5f,.846f,0},.006f,30,false);
    }
    line({.5f,.368f,0},{.5f,.478f,0},.034f,9,true);
}
}
