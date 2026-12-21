#pragma once
#include <initializer_list>
#include "Scene.h"

namespace Sand {
namespace Bootwork {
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

// Right foot, medial side toward -Y. Heights are measured from the ankle.
struct Slice { float x,y,width,base,instep; };
constexpr Slice Last[]={
    {-.080f,0,.008f,-.102f,-.020f},{-.076f,0,.024f,-.105f,-.014f},
    {-.066f,0,.040f,-.109f,-.009f},{-.049f,0,.050f,-.109f,-.004f},
    {-.025f,0,.053f,-.109f,.005f},{-.006f,.002f,.050f,-.105f,.012f},
    {.022f,.005f,.045f,-.093f,.005f},{.042f,.005f,.047f,-.096f,-.009f},
    {.067f,.002f,.055f,-.106f,-.021f},{.0925f,0,.0625f,-.109f,-.033f},
    {.117f,-.001f,.0615f,-.109f,-.039f},{.141f,-.002f,.060f,-.109f,-.045f},
    {.161f,-.004f,.057f,-.107f,-.050f},{.181f,-.010f,.051f,-.104f,-.053f},
    {.197f,-.018f,.040f,-.099f,-.056f},{.208f,-.027f,.026f,-.094f,-.061f},
    {.214f,-.031f,.014f,-.091f,-.068f},{.215f,-.031f,.006f,-.090f,-.071f}
};
constexpr int Rows=sizeof(Last)/sizeof(Slice);
inline Slice at(float x){
    for(int i=1;i<Rows;++i){
        Slice a=Last[i-1],b=Last[i];
        if(x>b.x)continue;
        float t=cap((x-a.x)/(b.x-a.x));
        return {x,a.y+t*(b.y-a.y),a.width+t*(b.width-a.width),
                a.base+t*(b.base-a.base),a.instep+t*(b.instep-a.instep)};
    }
    return Last[Rows-1];
}

inline void sole(Mesh& m){
    auto edge=[&](int i,int s,float z){
        Slice p=Last[i];
        return V{p.x,p.y+s*p.width,p.base+z};
    };
    auto welt=[&](int i,int s,int j,int t){
        constexpr float h[]={0,.007f,.010f,.018f};
        constexpr Tint tint[]={0x311c18,0x97603c,Leather};
        for(int k=0;k<3;++k)
            quad(m,edge(i,s,h[k]),edge(j,t,h[k]),edge(j,t,h[k+1]),edge(i,s,h[k+1]),tint[k]);
    };
    for(int i=0;i<Rows-1;++i){
        quad(m,edge(i,-1,0),edge(i,1,0),edge(i+1,1,0),edge(i+1,-1,0),0x35221b);
        quad(m,edge(i,-1,.018f),edge(i+1,-1,.018f),edge(i+1,1,.018f),edge(i,1,.018f),0x8b5434);
        welt(i,-1,i+1,-1);welt(i+1,1,i,1);
    }
    welt(0,1,0,-1);welt(Rows-1,-1,Rows-1,1);
    for(int i:{2,3,4,6,8,9,10,11,12,13,14,15}){
        Slice p=Last[i];
        int count=(i==6||i>=14)?1:2;
        for(int k=-count;k<=count;++k){
            V tip={p.x,p.y+.76f*p.width*k/count,p.base-.004f};
            post(m,tip,tip+Up*.006f,.004f,.0056f,Iron,8);
        }
    }
}

// A thick leather patch, including the inside walls of every punched slot.
template<class Point,class Cut>
inline void hide(Mesh& m,int nu,int nv,Point point,Cut cut,Tint tint){
    auto filled=[&](int i,int j){return i>=0&&i<nu&&j>=0&&j<nv&&!cut(i,j);};
    for(int i=0;i<nu;++i)for(int j=0;j<nv;++j){
        if(!filled(i,j))continue;
        V a=point(i,j,0),b=point(i+1,j,0),c=point(i+1,j+1,0),d=point(i,j+1,0);
        V e=point(i,j,-.003f),f=point(i+1,j,-.003f);
        V g=point(i+1,j+1,-.003f),h=point(i,j+1,-.003f);
        quad(m,a,b,c,d,tint);quad(m,h,g,f,e,0x49241a);
        if(!filled(i,j-1))quad(m,b,a,e,f,0xb27744);
        if(!filled(i+1,j))quad(m,c,b,f,g,0xb27744);
        if(!filled(i,j+1))quad(m,d,c,g,h,0xb27744);
        if(!filled(i-1,j))quad(m,a,d,h,e,0xb27744);
    }
}

inline V upper(float x,float angle,float lift){
    Slice p=at(x);
    float bottom=p.base+.012f;
    return {x,p.y+(p.width-.005f+lift)*sinf(angle),
            bottom+(p.instep-bottom+lift)*cosf(angle)};
}

inline void leather(Mesh& m){
    auto solid=[](int,int){return false;};
    // Toe box folds over the big toe. Slots go through both skins.
    hide(m,12,20,[](int i,int j,float lift){
        return upper(.154f+.060f*i/12,(j-10)*Tau/40,lift);
    },[](int i,int j){return (i==3||i==4)&&(j==5||j==9||j==13);},Leather);
    // Round off the toe rather than leaving the final cross-section open.
    V toe={.214f,-.031f,-.077f};
    for(int j=0;j<20;++j){
        V a=upper(.214f,(j-10)*Tau/40,0),b=upper(.214f,(j-9)*Tau/40,0);
        tri(m,toe,b,a,Leather);
    }
    // Heel counter, with two rows of ventilation slots and a bound top edge.
    auto counter=[](int i,int j,float lift){
        float a=Tau*(.20f+.60f*i/32);
        return V{-.017f+(.061f+lift)*cosf(a),(.049f+lift)*sinf(a),
                 -.094f+.131f*j/10};
    };
    hide(m,32,10,counter,[](int i,int j){
        return (j==3||j==6)&&(i%5==2||i%5==3);
    },Leather);
    for(int i=0;i<32;++i)post(m,counter(i,10,-.001f),counter(i+1,10,-.001f),.002f,.002f,Brass,6);
    for(int row=0;row<3;++row)for(int sign:{-1,1}){
        float centre=.040f+row*.047f;
        hide(m,2,24,[&](int i,int j,float lift){
            float a=(j-12)*Tau/48;
            float x=centre+(i-1)*.007f+sign*.029f*sinf(a);
            return upper(x,a,lift+(sign>0?.004f:0.f));
        },solid,sign>0?0x89502d:Leather);
        float x=centre+.029f;
        V p=upper(x,sign*1.31f,0);
        post(m,p-V{0,sign*.004f,0},p+V{0,sign*.004f,0},.005f,.003f,Brass);
    }
    for(int row=0;row<2;++row){
        hide(m,28,1,[&](int i,int j,float lift){
            float a=Tau*(i%28)/28;
            return V{-.006f+(.052f+lift)*cosf(a),(.050f+lift)*sinf(a),
                     -.027f+.038f*row+.016f*j};
        },solid,row?Wine:Leather);
        V p={.044f,0,-.019f+.038f*row};
        post(m,p,p+V{.006f,0,0},.008f,.006f,Brass);
    }
}
} // namespace Bootwork

inline void caliga(Mesh& m,bool left){
    int begin=m.size;
    Bootwork::sole(m);
    Bootwork::leather(m);
    if(left)for(int i=begin;i<m.size;i+=3){
        for(int j=i;j<i+3;++j){
            m.data[j].p.y*=-1;m.data[j].n.y*=-1;
        }
        Vertex tmp=m.data[i+1];m.data[i+1]=m.data[i+2];m.data[i+2]=tmp;
    }
}

struct SoleRoll {
    float pitch,lift;
    V place(V p)const{
        float c=cosf(pitch),s=sinf(pitch);
        return {.0925f+c*(p.x-.0925f)+s*(p.z+.113f),p.y,
                -.113f-s*(p.x-.0925f)+c*(p.z+.113f)+lift};
    }
};
// Dedicated boot mesh. Rotate about the ball, then put the lowest point on the ground.
inline SoleRoll caligaRoll(const Mesh& boot,float radians){
    SoleRoll pose{cap(radians,-.6f,.8f),0};
    float bottom=1;
    for(int i=0;i<boot.size;++i)bottom=fminf(bottom,pose.place(boot.data[i].p).z);
    if(boot.size)pose.lift=-.113f-bottom;
    return pose;
}
} // namespace Sand
