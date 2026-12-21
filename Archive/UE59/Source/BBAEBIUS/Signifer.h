#pragma once
#include <initializer_list>
#include "Scene.h"

namespace Sand {
namespace Insignia {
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

constexpr V Front{1,0,0},Side{0,1,0};
constexpr Tint LeafGold=0xd39f4a,Shadow=0x805024,Marble=0xc5ac89;

// A raised midrib on both faces. Long and short diagonals lie in the YZ plane.
inline void blade(Mesh& m,V a,V b,float width,float depth,Tint light,Tint dark){
    V c=mix(a,b,.42f);
    V d=cross(Front,b-a).unit()*width;
    V outline[]={a,c-d,b,c+d};
    for(int i=0;i<4;++i){
        V p=outline[i],q=outline[(i+1)%4];
        tri(m,p,q,c+Front*depth,i<2?light:dark);
        tri(m,q,p,c-Front*depth,i<2?dark:light);
    }
}

inline void medal(Mesh& m,float z,float radius,bool farView){
    V c=Up*z;
    if(farView){
        // Keep the bright rim and red centre readable at distance.
        for(int i=0;i<8;++i){
            auto radial=[&](int j){
                float t=Tau*(j%8)/8;
                return (Side*cosf(t)+Up*sinf(t))*radius;
            };
            V a=radial(i),b=radial(i+1),axis=Front*.044f;
            quad(m,c+a-axis,c+b-axis,c+b+axis,c+a+axis,Brass);
            for(int s:{-1,1}){
                V base=c+axis*float(s),p=s>0?a:b,q=s>0?b:a;
                quad(m,base+p,base+q,base+q*.61f,base+p*.61f,Gold);
                tri(m,base+p*.61f,base+q*.61f,base+Front*(s*.028f),Wine);
            }
        }
        return;
    }
    constexpr float r[]={1,.95f,.84f,.77f,.72f,.50f,.43f,.32f,0};
    constexpr float x[]={.030f,.042f,.042f,.035f,.036f,.036f,.046f,.045f,.072f};
    constexpr Tint colors[]={Shadow,Gold,Brass,Iron,Wine,LeafGold,Brass,Gold};
    for(int i=0;i<32;++i){
        auto at=[&](int j,int k,int sign){
            float t=Tau*(j%32)/32;
            return c+(Side*cosf(t)+Up*sinf(t))*(radius*r[k])+Front*(sign*x[k]);
        };
        quad(m,at(i,0,-1),at(i+1,0,-1),at(i+1,0,1),at(i,0,1),Iron);
        for(int s:{-1,1})for(int k=0;k<8;++k){
            int l=s>0?i:i+1,h=s>0?i+1:i;
            V a=at(l,k,s),b=at(h,k,s),d=at(l,k+1,s);
            tri(m,a,b,d,colors[k]);
            if(k<7)tri(m,b,at(h,k+1,s),d,colors[k]);
        }
    }
}

inline void laurel(Mesh& m,bool farView){
    int count=farView?5:11;
    for(int s:{-1,1}){
        auto branch=[&](float t){
            float a=2.91f*t;
            return V{0,s*.235f*sinf(a),2.464f-.272f*cosf(a)};
        };
        for(int i=0;i<count;++i){
            V a=branch(float(i)/count),b=branch(float(i+1)/count);
            post(m,a,b,.009f,.009f,Brass,farView?4:8);
            V tangent=(b-a).unit(),outward=cross(Front,tangent)*float(-s);
            blade(m,a,a+tangent*.088f+outward*.064f,farView?.038f:.021f,.009f,LeafGold,Shadow);
            if(!farView)blade(m,a,a+tangent*.068f-outward*.039f,.014f,.008f,Gold,Brass);
        }
    }
}

inline void streamer(Mesh& m,int side,bool farView){
    int rows=farView?4:18,cols=farView?1:5;
    auto point=[&](int i,int j,float offset){
        float t=float(i)/rows,u=float(j)/cols-.5f;
        float fold=t*(.036f*sinf(t*10+side)+.023f*u);
        return V{fold+offset,side*(.221f+.043f*t*t)+u*.091f,
                 2.102f-1.08f*t+.086f*u*t*t};
    };
    for(int i=0;i<rows;++i)for(int j=0;j<cols;++j){
        V a=point(i,j,.003f),b=point(i+1,j,.003f);
        V c=point(i+1,j+1,.003f),d=point(i,j+1,.003f);
        V e=point(i,j,-.003f),f=point(i+1,j,-.003f);
        V g=point(i+1,j+1,-.003f),h=point(i,j+1,-.003f);
        Tint color=!farView&&(i==1||i==rows-2||j==2)?Brass:Wine;
        quad(m,a,b,c,d,color);quad(m,e,h,g,f,color);
        if(i==0)quad(m,a,d,h,e,Leather);
        if(i==rows-1)quad(m,b,f,g,c,Gold);
        if(j==0)quad(m,a,e,f,b,Wine);
        if(j==cols-1)quad(m,c,g,h,d,Wine);
    }
    if(!farView)for(int j=0;j<=cols;++j){
        V knot=point(rows,j,0);
        post(m,knot,knot-Up*.068f,.003f,.005f,Brass,6);
    }
}
} // namespace Insignia

// Base centre at ground level. +X faces the arena, metres throughout.
inline void signifer(Mesh& m,bool farView){
    using namespace Insignia;
    int sides=farView?8:24;
    post(m,{},Up*.102f,.249f,.240f,Marble,8);
    post(m,Up*.102f,Up*.208f,.207f,.115f,Iron,sides);
    post(m,Up*.208f,Up*2.868f,.036f,.027f,Leather,farView?6:16);
    if(!farView){
        post(m,Up*.084f,Up*.106f,.245f,.244f,Brass,8);
        post(m,Up*.184f,Up*.298f,.143f,.055f,Brass,24);
        for(float z:{.32f,.39f,.87f,1.19f,1.50f,1.84f,2.13f,2.74f})
            post(m,Up*z,Up*(z+.035f),.050f,.047f,Brass,16);
    }
    medal(m,1.342f,.117f,farView);
    medal(m,1.675f,.132f,farView);
    medal(m,1.999f,.112f,farView);
    medal(m,2.464f,.161f,farView);
    V bar=Up*2.10f;
    post(m,bar-Side*.299f,bar+Side*.299f,.016f,.016f,Brass,farView?6:12);
    for(int s:{-1,1}){
        V end=bar+Side*(s*.291f);
        post(m,end,end+Side*(s*.027f),.025f,.017f,Gold,farView?4:10);
        streamer(m,s,farView);
    }
    laurel(m,farView);
    post(m,Up*2.772f,Up*2.903f,.048f,.035f,Brass,sides);
    blade(m,Up*2.849f,Up*3.18f,.077f,.029f,Silver,Iron);
}

// Forum.inl omits three step cells at every fifth span. Reserve the entire aisle.
inline bool signiferSite(int span,bool right,V& origin,V& facing){
    if(span<0||span>=132||span%5)return false;
    V radial=dir(span*Tau/132);
    origin=radial*121.40f+radial.right()*(right?2.20f:-2.20f);
    facing=radial*(-1);
    return true;
}
} // namespace Sand
