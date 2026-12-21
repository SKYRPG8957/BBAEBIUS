#pragma once
#include "Scene.h"

namespace Sand {
// The shoulder panel uses a closed ring. Each stitch samples the same
// triangle diagonal as the panel, including the wrap at the right shoulder.
template<int Slices,int Height>
inline void collar(Mesh& mesh,const V (&cloth)[Slices][Height],
                   const V (&normal)[Slices][Height],Tint thread,Tint fabric){
    static_assert(Height==25 && Slices%16==0);
    struct Knot{V p,n;};
    auto at=[&](float x,float y,float lift){
        const int i=int(x)%Slices,k=(i+1)%Slices,j=int(y);
        const float u=x-int(x),v=y-j;
        const float a=1.f-fmaxf(u,v),b=fabsf(u-v),c=fminf(u,v);
        const int ib=u>v?k:i,jb=u>v?j:j+1;
        V n=(normal[i][j]*a+normal[ib][jb]*b+normal[k][j+1]*c).unit();
        return Knot{cloth[i][j]*a+cloth[ib][jb]*b+cloth[k][j+1]*c+n*lift,n};
    };
    auto put=[&](Knot k,Tint tint){mesh.put(k.p,k.n,tint);};
    // A narrow convex welt, darker on the trailing face and at the root.
    auto band=[&](float x0,float x1,float y0,float y1,float radius,
                  float height,Tint tint){
        Knot a=at(x0,y0,.002f+height),b=at(x1,y1,.002f+height);
        V tangent=(b.p-a.p).unit();
        for(float sign:{-1.f,1.f}){
            Knot l=at(x0,y0+sign*radius,.0015f),r=at(x1,y1+sign*radius,.0015f);
            l.n=(l.n+cross(tangent,l.n)*(.58f*sign)).unit();
            r.n=(r.n+cross(tangent,r.n)*(.58f*sign)).unit();
            Tint side=shade(tint,sign>0?.63f:.86f),crest=shade(tint,1.2f);
            if(sign<0){
                put(l,side);put(a,crest);put(b,crest);
                put(l,side);put(b,crest);put(r,side);
            }else{
                put(a,crest);put(l,side);put(r,side);
                put(a,crest);put(r,side);put(b,crest);
            }
        }
    };
    for(int i=0;i<Slices;i++){
        int j=(i+1)%Slices;
        // Close the neckline into the body beneath the folded piping.
        V u=cloth[i][0],v=cloth[j][0];
        V left=(cloth[i][0]-cloth[i][1]).unit()*.029f-normal[i][0]*.026f;
        V right=(cloth[j][0]-cloth[j][1]).unit()*.029f-normal[j][0]*.026f;
        mesh.quad(u+left,u,v,v+right,shade(fabric,.41f));
        band(i,i+1,1.9f,1.9f,.63f,.0034f,thread);
        band(i,i+1,21.9f,21.9f,.72f,.0028f,thread);
        // Diamond chain around the shoulders. Paired threads pass over
        // and under each other at successive knots.
        for(int s=0;s<2;++s){
            float a=i+.5f*s,b=a+.5f;
            auto zig=[](float x){return fabsf(fmodf(x+2.f,8.f)-4.f)-2.f;};
            for(float sign:{-1.f,1.f}){
                float y0=11.6f+sign*1.44f*zig(a),y1=11.6f+sign*1.44f*zig(b);
                float relief=.0017f+.0012f*sign*cosf((a+.25f)*Tau/8.f);
                band(a,b,y0,y1,.34f,relief,shade(thread,.88f));
            }
        }
        if(i%4==2){
            for(float sign:{-1.f,1.f}){
                band(i-1,i,11.6f,11.6f+sign*.9f,.26f,.001f,thread);
                band(i,i+1,11.6f+sign*.9f,11.6f,.26f,.001f,thread);
            }
        }
    }
}
}
