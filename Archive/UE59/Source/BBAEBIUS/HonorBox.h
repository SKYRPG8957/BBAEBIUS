#pragma once
#include <initializer_list>
#include "Scene.h"

namespace Sand {
struct HonorSeat {
    V pelvis,leftElbow,rightElbow;
};

namespace Solium {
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

constexpr V X{1,0,0},Y{0,1,0};
constexpr Tint Wood=0x54291b,Maple=0x985630,Velvet=0x521b42;
inline V rail(float y,float z){return {-.242f-.16f*(z-.39f),y,z};}

inline void pad(Mesh& m,bool royal,bool farView){
    int n=farView?6:26;
    auto point=[&](int i,int j,bool top){
        float u=2.f*i/n-1,v=2.f*j/n-1;
        float edge=sq(sq(u))+sq(sq(v));
        float bulge=.016f*(u*u+v*v)-.033f*edge;
        float fold=0;
        if(!farView){
            fold=.0045f*(sinf(24*v+5*u+3*sinf(5*v))*sq(u)+sinf(21*u-5*v)*sq(v));
            float tuft=sq(fabsf(u)-.46f)+sq(fabsf(v)-.46f);
            fold-=.011f*expf(-52*tuft);
        }
        float z=top?.46f+bulge+fold:.397f;
        return V{.245f*u*(1-.08f*sq(sq(v))),.274f*v*(1-.08f*sq(sq(u))),z};
    };
    Tint cloth=royal?Velvet:Wine;
    if(!farView)for(int i:{7,19})for(int j:{7,19}){
        V p=point(i,j,true);
        post(m,p-Up*.003f,p+Up*.004f,.011f,.008f,shade(cloth,1.45f),10);
    }
    for(int i=0;i<n;++i)for(int j=0;j<n;++j){
        V a=point(i,j,true),b=point(i+1,j,true),c=point(i+1,j+1,true),d=point(i,j+1,true);
        V e=point(i,j,false),f=point(i+1,j,false),g=point(i+1,j+1,false),h=point(i,j+1,false);
        quad(m,a,b,c,d,cloth);quad(m,e,h,g,f,Leather);
        auto seam=[&](V p,V q,V u,V v){
            quad(m,q,p,u,v,shade(cloth,.78f));
            if(!farView)post(m,p,q,.003f,.003f,Brass,5);
        };
        if(j==0)seam(a,b,e,f);
        if(i==n-1)seam(b,c,f,g);
        if(j==n-1)seam(c,d,g,h);
        if(i==0)seam(d,a,h,e);
    }
}

inline void leg(Mesh& m,float x,float y,bool farView,Tint trim){
    auto at=[&](float z){return V{x*(1+.14f*(1-z/.35f)),y,z};};
    if(farView){post(m,at(.032f),at(.35f),.037f,.044f,Wood,6);}
    else{
        constexpr float z[]={.032f,.063f,.085f,.122f,.23f,.253f,.275f,.30f,.35f};
        constexpr float r[]={.039f,.031f,.045f,.027f,.032f,.045f,.036f,.046f,.043f};
        for(int i=0;i<8;++i)
            post(m,at(z[i]),at(z[i+1]),r[i],r[i+1],i==1||i==5?trim:Maple,12);
    }
    V p=at(0);
    post(m,p,p+Up*.039f,.049f,.043f,trim,farView?6:16);
}

inline void back(Mesh& m,float half,float high,Tint trim,bool royal,bool farView){
    float low=.535f;
    auto beam=[&](float z,float h,Tint color){
        m.box(rail(0,z),X*(color==trim?.035f:.032f),Y*(half+.012f),V{-.16f,0,1}*h,color);
    };
    beam(low,.036f,Wood);beam(high,.057f,Wood);
    // Clip both families of diagonal slats to the frame, in the sloped back plane.
    int count=farView?3:6;
    for(int s:{-1,1})for(int i=1-count;i<count;++i){
        float b=float(i)/count;
        float v0=fmaxf(0,-b),v1=fminf(1,1-b);
        auto end=[&](float v){
            return rail(s*half*(2*(b+v)-1),low+(high-low)*v)+X*(s*.008f);
        };
        V a=end(v0),d=end(v1),axis=(d-a).unit();
        V normal=V{1,0,.16f}.unit();
        m.box((a+d)*.5f,(d-a)*.5f,cross(normal,axis)*(farView?.017f:.010f),
              normal*.0085f,s==1?Maple:Wood);
    }
    if(!farView){
        beam(high+.045f,.008f,trim);beam(high-.045f,.008f,trim);
        beam(low+.026f,.006f,trim);
        for(int i=-4;i<=4;++i){
            V a=rail(i*.063f,high)+X*.031f;
            post(m,a,a+X*.010f,.014f,.009f,trim,10);
        }
    }
    if(!royal)return;
    int steps=farView?6:20;
    auto arch=[&](int i){
        float t=2.f*i/steps-1;
        return rail(t*half,high+.042f+.118f*(1-t*t));
    };
    for(int i=0;i<steps;++i){
        V a=arch(i),b=arch(i+1),c=rail(b.y,high+.023f),d=rail(a.y,high+.023f);
        quad(m,d,c,b,a,Velvet);quad(m,a-X*.018f,b-X*.018f,c-X*.018f,d-X*.018f,Leather);
        post(m,a,b,.016f,.016f,trim,farView?5:10);
    }
    V p=rail(0,high+.094f);
    post(m,p-X*.022f,p+X*.020f,.058f,.058f,trim,farView?8:24);
    if(!farView){
        post(m,p+X*.020f,p+X*.044f,.041f,.021f,Brass,24);
        for(int s:{-1,1})for(int k=0;k<4;++k){
            V a=rail(s*(.064f+k*.046f),high+.074f);
            post(m,a,a+V{0,s*.044f,.059f-k*.012f},.012f,.002f,Gold,8);
        }
    }
}
} // namespace Solium

// Static, metre-scale chair. Origin is on the floor below the pelvic socket.
inline HonorSeat honorBox(Mesh& m,bool royal,bool farView){
    using namespace Solium;
    float half=royal?.341f:.322f,high=royal?1.18f:1.025f;
    Tint trim=royal?Gold:Brass;
    m.box(Up*.366f,X*.254f,Y*(half+.034f),Up*.034f,Wood);
    if(!farView)m.box(Up*.355f,X*.256f,Y*(half+.036f),Up*.007f,trim);
    pad(m,royal,farView);
    back(m,half,high,trim,royal,farView);
    for(int s:{-1,1}){
        float y=s*half;
        leg(m,-.213f,y,farView,trim);leg(m,.201f,y,farView,trim);
        post(m,rail(y,.36f),rail(y,high+.065f),.041f,.038f,Wood,farView?6:14);
        V finial=rail(y,high+.052f);
        post(m,finial,finial+Up*.055f,.049f,.023f,trim,farView?6:16);
        V strut={.19f,y,.39f};
        post(m,strut,strut+Up*.292f,.034f,.028f,Maple,farView?6:12);
        for(float z:{.416f,.642f})
            if(!farView)post(m,{.19f,y,z},{.19f,y,z+.022f},.042f,.039f,trim,12);
        m.box({-.031f,y,.684f},X*.255f,Y*.042f,Up*.026f,Wood);
        m.box({-.031f,y,.716f},X*.225f,Y*.044f,Up*.010f,royal?Velvet:Leather);
        V knob={.217f,y,.684f};
        post(m,knob,knob+X*.037f,.044f,.028f,trim,farView?6:16);
        if(!farView){
            post(m,knob+X*.034f,knob+X*.041f,.020f,.012f,Iron,12);
            post(m,{-.227f,y,.15f},{.218f,y,.15f},.017f,.017f,Wood,10);
        }
    }
    return {{0,0,.56f},{0,-half,.726f},{0,half,.726f}};
}
} // namespace Sand
