#pragma once
#include "Duel.h"
#include <stdlib.h>

namespace Sand {
using Tint=unsigned;
constexpr Tint Gold=0xffbc6c,Brass=0xb67a37,Iron=0x434754,Silver=0xd1e0e3,Black=0x211923,
    Wine=0x991e27,Linen=0xffdfa6,Leather=0x532921,Stone=0xcfad81,Skin=0xbb6742;
inline Tint shade(Tint c,float f){
    return (unsigned(cap((c>>16)*f,0,255))<<16)|(unsigned(cap(((c>>8)&255)*f,0,255))<<8)|unsigned(cap((c&255)*f,0,255));
}
struct Vertex { V p,n; Tint color; };
struct Mesh {
    Vertex* data=nullptr;
    int size=0,capacity=0;
    Mesh()=default;
    Mesh(const Mesh&)=delete;
    Mesh& operator=(const Mesh&)=delete;
    ~Mesh(){free(data);}
    void put(V p,V n,Tint c){
        if(size==capacity){
            capacity=capacity?capacity*2:8192;
            data=static_cast<Vertex*>(realloc(data,sizeof(Vertex)*capacity));
        }
        data[size++]={p,n,c};
    }
    void tri(V a,V b,V c,Tint col){
        V n=cross(b-a,c-a).unit();put(a,n,col);put(b,n,col);put(c,n,col);
    }
    void quad(V a,V b,V c,V d,Tint col){tri(a,b,c,col);tri(a,c,d,col);}
    // Half-extent vectors, with no requirement that the axes be world aligned.
    void box(V p,V x,V y,V z,Tint c){
        for(int i=0;i<3;i++){
            for(float s=-1;s<=1;s+=2){
                V q=p+z*s;
                quad(q-x-y*s,q+x-y*s,q+x+y*s,q-x+y*s,c);
            }
            V t=x;x=y;y=z;z=t;
        }
    }
    void rod(V a,V b,float r,float end,Tint c,int sides=10,V ax={0,1,0},float ratio=1){
        V w=(b-a).unit();
        if(cross(w,ax).len()<.01f)ax=Up;
        V y=cross(w,ax).unit(),x=cross(y,w);
        V prev=x;
        for(int i=1;i<=sides;i++){
            float t=Tau*i/sides;
            V next=x*cosf(t)+y*(sinf(t)*ratio);
            V n=(prev+w*((r-end)/(b-a).len())).unit();
            V m=(next+w*((r-end)/(b-a).len())).unit();
            V p=a+prev*r,q=a+next*r,u=b+next*end,v=b+prev*end;
            put(p,n,c);put(q,m,c);put(u,m,c);put(p,n,c);put(u,m,c);put(v,n,c);
            if(r>0)tri(a,q,p,c);
            if(end>0)tri(b,v,u,c);
            prev=next;
        }
    }
    void band(V a,V b,float t,float r,Tint c,float thickness=.025f){
        V p=mix(a,b,t),delta=(b-a).unit()*thickness*.5f;
        rod(p-delta,p+delta,r,r,c,12);
    }
};
inline void spray(Mesh& m,const Game& g){
    m.size=0;
    // Keep a stable vertex count across particle emissions for UpdateMeshSection.
    for(auto& p:g.dust){
        if(p.life<=0||p.type!=1){
            for(int k=0;k<3;++k)m.put({},Up,0);
            continue;
        }
        float s=p.size*cap(p.life*6);
        m.tri(p.p-Up*s,p.p+g.a.face.right()*s,p.p+Up*s+p.v*.014f,
              p.type==1?0xa31016:p.type?0xffdb72:0xf3cc8c);
    }
}
struct Camera {
    V eye,look;
    explicit Camera(const Game& g){
        V forward=g.forward(),side=forward.right();
        float pitch=.226f+g.elevation;
        V pivot=g.a.p+Up*1.18f;
        eye=pivot-forward*(3.85f*cosf(pitch))+Up*(3.85f*sinf(pitch))+side*1.14f;
        look=pivot+forward*1.48f-Up*(1.48f*tanf(pitch));
        if(g.focused){
            float close=cap((4-(g.b.p-g.a.p).len())*.4f);
            eye=pivot-forward*(3.7f-close*.76f)+side*(1.25f+close*1.51f)+Up*1.14f;
            look=mix(g.a.p,g.b.p,.45f)+Up*1.1f;
        }
        eye.z+=g.shake*.19f*sinf(g.time*133);
        look.z+=g.shake*.11f*sinf(g.time*97);
    }
};
}
