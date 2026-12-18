#pragma once
#include <initializer_list>
#include "Scene.h"

namespace Sand {
struct RoseMount {V pivot,calyx;};

namespace Florist {
// Thin rims and small fittings need unit normals even below V::unit's floor.
inline void tri(Mesh& m,V a,V b,V c,Tint color){
    V n=cross(b-a,c-a);
    n=n*(1.f/n.len());
    m.put(a,n,color);m.put(b,n,color);m.put(c,n,color);
}
inline void quad(Mesh& m,V a,V b,V c,V d,Tint color){
    tri(m,a,b,c,color);tri(m,a,c,d,color);
}
inline void post(Mesh& m,V a,V b,float base,float tip,Tint color,int sides=10){
    V w=(b-a).unit();
    V x=cross(w,fabsf(w.z)<.8f?Up:V{1,0,0}).unit(),y=cross(w,x);
    V prev=x;
    for(int j=1;j<=sides;++j){
        float t=Tau*j/sides;
        V next=j==sides?x:x*cosf(t)+y*sinf(t);
        V p=a+prev*base,q=a+next*base,u=b+next*tip,v=b+prev*tip;
        quad(m,p,q,u,v,color);
        tri(m,a,q,p,color);tri(m,b,v,u,color);
        prev=next;
    }
}
// A closed round wire in the plane spanned by orthonormal axes u,v.
inline void hoop(Mesh& m,V centre,V u,V v,float radius,float wire,Tint tint,int sides,int facets){
    V axis=cross(u,v);
    auto point=[&](int i,int j){
        float a=Tau*(i%sides)/sides,b=Tau*(j%facets)/facets;
        return centre+(u*cosf(a)+v*sinf(a))*(radius+wire*cosf(b))+axis*(wire*sinf(b));
    };
    for(int i=0;i<sides;++i)for(int j=0;j<facets;++j)
        quad(m,point(i,j),point(i+1,j),point(i+1,j+1),point(i,j+1),tint);
}

constexpr Tint Stem=0x465527,Vein=0x91a24b;
inline void blade(Mesh& m,V a,V b,V c,Tint tint){
    tri(m,a,b,c,tint);tri(m,c,b,a,shade(tint,.77f));
}

inline void leaf(Mesh& m,V base,V forward,float size,int lod){
    V side=forward.right();
    auto point=[&](float t,float w){
        float width=(.035f+.242f*sinf(t*Tau*.5f))*(1+.07f*cosf(t*Tau*5));
        return base+(forward*t+side*(w*width)+Up*(.27f*sinf(t*3.7f)+.06f*w*w))*size;
    };
    int n=lod==0?8:lod==1?4:2;
    for(int i=0;i<n;++i){
        float t=float(i)/n,u=float(i+1)/n;
        for(int s:{-1,1}){
            V a=point(t,0),b=point(u,0),c=point(u,float(s)),d=point(t,float(s));
            Tint green=s>0?0x627739:0x43582c;
            blade(m,a,b,c,green);blade(m,c,d,a,green);
            if(lod==0&&i%2==0&&i>0)
                blade(m,a+Up*.0005f,mix(a,b,.13f)+Up*.0005f,mix(b,c,.86f)+Up*.0005f,Vein);
        }
        if(!lod)post(m,point(t,0),point(u,0),.0008f,.00055f,Vein,4);
    }
}

inline void bloom(Mesh& m,V centre,float scale,Tint color,int lod,float phase){
    // The five sepals spring from the neck shared with the stem.
    post(m,centre-Up*(.013f*scale),centre+Up*(.003f*scale),.005f*scale,.014f*scale,Stem,8-lod*2);
    for(int i=0;i<5;++i){
        V d=dir(i*Tau/5+phase),base=centre-Up*(.009f*scale);
        V tip=centre+(d*.043f-Up*.007f)*scale;
        V mid=centre+d*(.015f*scale),side=d.right()*(.007f*scale);
        blade(m,base,mid-side,tip,Stem);
        blade(m,base,tip,mid+side,0x729044);
    }
    int layers=lod==0?4:lod==1?3:2;
    int steps=lod==0?5:lod==1?3:1,segments=lod==0?6:lod==1?4:2;
    for(int layer=0;layer<layers;++layer){
        int petals=lod==2?5:7-layer;
        float open=1.f-float(layer)/(layers-.35f);
        for(int i=0;i<petals;++i){
            float a=phase+layer*2.4f+i*Tau/petals;
            auto point=[&](int x,int y){
                float u=2.f*x/segments-1,t=float(y)/steps;
                float angle=a+u*(.38f+.45f*t)+.42f*t;
                float flare=.003f+.004f*open+(.007f+.046f*open)*t*(.40f+.60f*t);
                float r=flare*(1-.24f*u*u)+.006f*t*u+.002f*t*sinf(a*4+u);
                float curl=.005f*sinf(a*3+u*3.1f)*t*t;
                float height=t*(.069f-.035f*open)-.014f*t*u*u+
                             .012f*sinf(t*3.14f)-.0035f*expf(-30*u*u)*t+curl;
                return centre+(dir(angle)*r+Up*height)*scale;
            };
            for(int j=0;j<steps;++j)for(int k=0;k<segments;++k){
                V a0=point(k,j),b=point(k+1,j),c=point(k+1,j+1),d=point(k,j+1);
                Tint dye=shade(color,.67f+.43f*(j+1)/steps+.045f*cosf(a+k)-.04f*layer);
                blade(m,a0,b,c,dye);blade(m,a0,c,d,dye);
            }
        }
    }
    if(lod<2)post(m,centre,centre+Up*(scale*.034f),.004f*scale,.003f*scale,Brass,6);
    if(lod==0)for(int i=0;i<9;++i){
        V p=centre+dir(phase+i*Tau/9)*(.004f*scale);
        post(m,p,p+Up*(scale*(.048f+.003f*sinf(i))),.0008f*scale,.0016f*scale,Gold,4);
    }
}
} // namespace Florist

// lod 0,1,2 = close, intermediate, distant. +Z is the flower axis.
inline RoseMount roseGarland(Mesh& m,bool wreath,int lod,unsigned variant){
    using namespace Florist;
    constexpr Tint palette[]={0xc02438,0xf3bf88,0xe5cdac,0xa81b43,0xf89c3f};
    lod=lod<0?0:lod>2?2:lod;
    float phase=(variant%17)*.47f;
    if(wreath){
        hoop(m,{},V{1,0,0},V{0,1,0},.109f,.009f,Stem,32>>lod,6-lod);
        for(int i=0;i<8;++i){
            V d=dir(i*Tau/8),p=d*.109f+Up*.009f;
            bloom(m,p,.70f,palette[(variant+i)%5],lod==0?1:2,phase+i);
            if(lod<2)leaf(m,d*.107f,(d+d.right()).unit(),.062f,lod+1);
        }
        return {{},{.109f,0,.009f}};
    }
    auto stalk=[](float t){
        return V{.016f*sinf(Tau*t*.5f),.007f*sinf(Tau*t),-.27f+.257f*t};
    };
    int n=lod==0?12:lod==1?6:2;
    for(int i=0;i<n;++i)
        post(m,stalk(float(i)/n),stalk(float(i+1)/n),.0032f,.0032f,Stem,8-lod*2);
    if(lod<2){
        leaf(m,stalk(.5f),dir(phase),.090f,lod);
        leaf(m,stalk(2.f/3),dir(phase+2.91f),.078f,lod);
    }
    bloom(m,{},1,palette[variant%5],lod,phase);
    return {stalk(.5f),{}};
}

// Minimum signed height relative to the pivot after any rigid rotation.
// Pass the world ground normal expressed in flower-local space.
inline float roseLowest(const Mesh& mesh,V pivot,V upLocal){
    if(!mesh.size||upLocal.len()<.0001f)return 0;
    V n=upLocal.unit();
    float low=dot(mesh.data[0].p-pivot,n);
    for(int i=1;i<mesh.size;++i)low=fminf(low,dot(mesh.data[i].p-pivot,n));
    return low;
}
} // namespace Sand
