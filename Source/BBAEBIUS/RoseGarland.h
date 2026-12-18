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

// The victory row uses the same cut rose and garland as the distant crowd.
// The extra buds are a tied spray, never extra flights or scoring events.
struct VictoryFlowers {
    static RoseMount bind(Mesh& m,bool wreath,int lod,unsigned dye){
        using namespace Florist;
        const int first=m.size;
        const auto mount=roseGarland(m,wreath,lod,dye);
        const V pivot=mount.pivot;
        for(int i=first;i<m.size;++i){
            auto& v=m.data[i];
            if(wreath)v.p=v.p*1.29f;
            else if(v.p.z>-.013f)v.p=(v.p+Up*.013f)*1.18f-Up*.013f;
            if(v.color==Gold||v.color==Brass)v.color=0xffd869;
            else if(((v.color>>16)&255)>((v.color>>8)&255)){
                // Keep the folds dark, with warm, pale petal rims in the
                // shaded rows. The base vertex material treats metal dyes
                // specially. Use ordinary nonmetallic colour for pollen.
                const float edge=cap((v.p.z+.008f)*15);
                const unsigned c=shade(v.color,1.14f+.28f*edge);
                const float light=.16f*edge;
                const auto channel=[&](int b,int peak){
                    return unsigned(((c>>b)&255)*(1-light)+light*peak);
                };
                v.color=(channel(16,255)<<16)|(channel(8,237)<<8)|channel(0,165);
            }
            if(v.color==Gold||v.color==Brass||v.color==Silver||v.color==Iron)v.color=0xffd869;
        }
        if(wreath)return {pivot,mount.calyx*1.29f};
        constexpr Tint accents[]={0xffeca0,0xed4360,0xff973f,0xfff2dd,0xffbe4d};
        const V radial=dir(.89f*dye+.28f);
        const int start=m.size;
        for(int i=0;i<2;++i){
            const V axis=radial*(i?-1.f:1.f);
            const V tip=axis*(i?.081f:.093f)+radial.right()*.022f-Up*(i?.054f:.031f);
            const float scale=i?.82f:.91f;
            post(m,pivot,tip-Up*(.013f*scale),.003f,.0024f,0x6e8d39,4);
            bloom(m,tip,scale,accents[(dye+2*i)%5],lod?2:1,.62f*i+.94f*dye);
            if(lod<2)leaf(m,mix(pivot,tip,.48f),axis,.083f,2);
        }
        post(m,pivot-Up*.012f,pivot+Up*.018f,.007f,.008f,0xe1bd65,6);
        for(int i=start;i<m.size;++i){
            auto& c=m.data[i].color;
            if(c==Gold||c==Brass||c==Silver||c==Iron)c=0xffd869;
        }
        return mount;
    }

    struct Pose {
        V x,y,z;
        V turn(V v)const{return x*v.x+y*v.y+z*v.z;}
        V vertical()const{return {x.z,y.z,z.z};}
    };
    static Pose pose(bool wreath,V path,float angle,float height,float rest){
        const float u=cap(height/1.24f),air=u*u*(3-2*u);
        // A wreath turns about its own axis while its plane precesses
        // towards the sand. The soft rim rocks briefly on first contact.
        const float bounce=rest>0&&rest<.36f?expf(-17*rest)*sinf(36*rest):0;
        const float heading=wreath?atan2f(path.y,path.x)+.24f*sinf(angle*.67f):angle;
        const float roll=wreath?angle:air*.64f*sinf(angle*.88f);
        const float tilt=wreath?air*(1.02f+.28f*sinf(angle*.76f))+.32f*bounce:
            Tau*.25f-.17f+air*.94f*sinf(angle)+.22f*bounce;
        const V forward=dir(heading),lateral=forward.right();
        const V high=forward*cosf(tilt)-Up*sinf(tilt);
        return {high*cosf(roll)+lateral*sinf(roll),lateral*cosf(roll)-high*sinf(roll),
            forward*sinf(tilt)+Up*cosf(tilt)};
    }
};
} // namespace Sand
