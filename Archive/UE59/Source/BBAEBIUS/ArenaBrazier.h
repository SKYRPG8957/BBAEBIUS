#pragma once
#include <initializer_list>
#include "Scene.h"

namespace Sand {
struct BrazierMount {
    V fire;
    float footRadius;
    V hinges[2];
};

namespace Tripod {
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

constexpr Tint Bronze=0x985b30,Patina=0x4c6657,Ash=0x564e49,Ember=0xe05b24;
constexpr V X{1,0,0},Y{0,1,0};

struct Ring {float r,z; Tint tint;};
inline void vessel(Mesh& m,std::initializer_list<Ring> profile,int sides){
    auto a=profile.begin();
    for(auto b=a+1;b!=profile.end();++a,++b)for(int i=0;i<sides;++i){
        V u=dir(Tau*i/sides),v=dir(Tau*((i+1)%sides)/sides);
        V p=u*a->r+Up*a->z,q=v*a->r+Up*a->z;
        V r=v*b->r+Up*b->z,s=u*b->r+Up*b->z;
        if(a->r>0)tri(m,p,q,r,a->tint);
        if(b->r>0)tri(m,p,r,s,a->tint);
    }
}

inline void bowl(Mesh& m,bool farView){
    if(farView){
        vessel(m,{{0,.425f,Bronze},{.15f,.435f,Bronze},{.268f,.554f,Bronze},
                  {.328f,.716f,Brass},{.354f,.769f,Brass},{.313f,.769f,Iron},
                  {.258f,.633f,Iron},{0,.49f,Iron}},12);
        return;
    }
    vessel(m,{{0,.425f,Iron},{.104f,.425f,Patina},{.149f,.439f,Bronze},
              {.204f,.474f,Bronze},{.255f,.528f,Bronze},{.292f,.591f,Patina},
              {.306f,.632f,Bronze},{.319f,.69f,Bronze},{.326f,.723f,Brass},
              {.346f,.739f,Brass},{.354f,.750f,Gold},{.349f,.764f,Brass},
              {.335f,.769f,Brass},{.318f,.765f,Iron},{.306f,.736f,Iron},
              {.273f,.605f,Iron},{.222f,.532f,Iron},{.149f,.469f,Iron},
              {0,.451f,Iron}},48);
    hoop(m,Up*.636f,X,Y,.307f,.007f,Brass,48,6);
    hoop(m,Up*.704f,X,Y,.322f,.008f,Brass,48,6);
    for(int i=0;i<24;++i){
        V d=dir((i+.5f)*Tau/24);
        post(m,d*.308f+Up*.671f,d*.323f+Up*.671f,.013f,.007f,Brass,8);
    }
}

inline void stand(Mesh& m,bool farView){
    for(int i=0;i<3;++i){
        V d=dir(i*Tau/3);
        V base=d*.307f;
        post(m,base,base+Up*.035f,.052f,.043f,Iron,12);
        V knee=d*.238f+Up*.313f,joint=d*.206f+Up*.489f;
        if(farView){
            post(m,base+Up*.024f,joint,.033f,.042f,Bronze,6);
            continue;
        }
        V ankle=d*.287f+Up*.084f;
        post(m,base+Up*.032f,ankle,.040f,.027f,Brass,12);
        post(m,ankle,knee,.026f,.036f,Bronze,12);
        post(m,knee,joint,.036f,.046f,Bronze,12);
        post(m,knee-Up*.022f,knee+Up*.012f,.044f,.045f,Brass,12);
        post(m,joint,joint+d*.05f+Up*.061f,.042f,.019f,Patina,12);
        post(m,joint+d*.043f+Up*.05f,joint+d*.076f+Up*.05f,.024f,.012f,Brass,12);
    }
    if(!farView)hoop(m,Up*.303f,X,Y,.241f,.012f,Brass,36,8);
}

inline void coal(Mesh& m,V p,float size,float phase,int sides){
    auto corner=[&](int i,bool top){
        float a=Tau*(i%sides)/sides;
        float r=size*(.88f+.12f*cosf(3*a+phase));
        return p+dir(a+phase)*r*(top?.81f:1.f)+Up*(top?size*(.72f+.17f*sinf(a+phase)):-.014f);
    };
    for(int i=0;i<sides;++i){
        V a=corner(i,false),b=corner(i+1,false),c=corner(i+1,true),d=corner(i,true);
        quad(m,a,b,c,d,i%3==0?Ember:0x4f2319);
        tri(m,p+Up*(size*1.08f),d,c,i%2?0x302725:0x221a19);
        tri(m,p-Up*.014f,b,a,Black);
    }
}

inline void fuel(Mesh& m,bool farView){
    post(m,Up*.62f,Up*.66f,.265f,farView?.274f:.289f,Ash,farView?12:48);
    coal(m,Up*.662f,.068f,0,farView?5:8);
    for(int j=0;j<(farView?1:2);++j){
        int count=farView?7:9+7*j;
        for(int k=0;k<count;++k){
            float a=(k+.4f*j)*Tau/count;
            float radius=farView?.150f:.101f+.092f*j+.009f*cosf(5*a);
            float r=farView?.066f:.042f+.004f*sinf(7*a);
            coal(m,dir(a)*radius+Up*(.662f+.005f*cosf(4*a)),r,1.7f*k,farView?4:6);
        }
    }
}
} // namespace Tripod

// Static mesh in metres. The ring handles hang in XZ on the two Y sides.
inline BrazierMount arenaBrazier(Mesh& m,bool large,bool farView){
    using namespace Tripod;
    int begin=m.size;
    float scale=large?1.f:.72f;
    BrazierMount result{Up*(.782f*scale),.359f*scale,{}};
    stand(m,farView);bowl(m,farView);fuel(m,farView);
    for(int s:{-1,1}){
        V out=Y*float(s),pin=out*.381f+Up*.681f;
        result.hinges[s>0]=pin*scale;
        post(m,pin-out*.077f,pin+out*.023f,.023f,.017f,Brass,farView?6:16);
        if(!farView){
            post(m,pin-out*.070f,pin-out*.047f,.043f,.036f,Patina,16);
            post(m,pin+out*.012f,pin+out*.029f,.026f,.020f,Gold,12);
        }
        hoop(m,pin-Up*.084f,X,Up,.084f,.012f,Brass,farView?10:32,farView?4:8);
    }
    for(int i=begin;i<m.size;++i)m.data[i].p=m.data[i].p*scale;
    return result;
}
} // namespace Sand
