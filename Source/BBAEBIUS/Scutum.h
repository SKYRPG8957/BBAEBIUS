#pragma once
#include <initializer_list>
#include "Arms.h"

namespace Sand {
namespace Shieldwork {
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

constexpr int Sectors=96;
inline float crown(float r){return .132f-.5f*r*r;}
inline V ray(int i){return dir(Tau*(i%Sectors)/Sectors);}

// Traverse a meridian from the front pole out over the edge and back inside.
struct Ring { float radius,z; Tint color; };
inline void turn(Mesh& m,std::initializer_list<Ring> profile){
    auto a=profile.begin();
    for(auto b=a+1;b!=profile.end();++a,++b){
        for(int i=0;i<Sectors;++i){
            V x=ray(i),y=ray(i+1);
            V p=x*a->radius+Up*a->z,q=x*b->radius+Up*b->z;
            V u=y*b->radius+Up*b->z,v=y*a->radius+Up*a->z;
            if(b->radius>0)tri(m,p,q,u,a->color);
            if(a->radius>0)tri(m,p,u,v,a->color);
        }
    }
}

inline void board(Mesh& m,Tint dye,Tint alloy){
    // Longitudinal boards. Adjacent chords share their ends with the folded rim.
    constexpr int strips=12;
    for(int i=0;i<Sectors/2;++i){
        auto panel=[](int row,int j,float offset){
            V u=ray(row)*.341f;
            if(row==Sectors/2)u.y=0;
            u.y*=2.f*j/strips-1;
            return u+Up*(crown(u.len())+offset);
        };
        for(int j=0;j<strips;++j){
            auto skin=[&](float offset,bool front,Tint color){
                V a=panel(i,j,offset),b=panel(i,j+1,offset);
                V c=panel(i+1,j+1,offset),d=panel(i+1,j,offset);
                if(i>0)tri(m,a,front?b:c,front?c:b,color);
                if(i+1<Sectors/2)tri(m,a,front?c:d,front?d:c,color);
            };
            skin(0,true,dye);
            constexpr Tint wood[]={0x78452b,0x814e2d,0x64361f,0x895638};
            skin(-.018f,false,wood[(i/3)%4]);
        }
        for(int k:{i,i+Sectors/2}){
            V a=ray(k)*.341f+Up*crown(.341f),b=ray(k+1)*.341f+Up*crown(.341f);
            quad(m,a,a-Up*.018f,b-Up*.018f,b,Dark);
        }
    }
    turn(m,{{.321f,.079f,Iron},{.321f,.084f,alloy},{.325f,.085f,alloy},
            {.344f,.079f,Edge},{.350f,.074f,Iron},{.350f,.053f,alloy},
            {.344f,.050f,alloy},{.321f,.058f,Iron},{.321f,.066f,Dark},
            {.341f,.055f,Dark},{.341f,.075f,Dark},{.321f,.079f,Iron}});
    turn(m,{{0,.193f,alloy},{.022f,.193f,alloy},{.030f,.191f,Iron},
            {.049f,.185f,Iron},{.072f,.171f,Iron},{.087f,.155f,Steel},
            {.096f,.142f,alloy},{.104f,.138f,alloy},{.120f,.136f,Iron},
            {.124f,.130f,Iron},{.124f,.123f,Iron},{0,.123f,Iron}});
    for(int i=0;i<36;++i){
        V d=dir(i*Tau/36);
        V p=d*.332f+Up*.081f;
        post(m,p,p+Up*.006f,.0058f,.0037f,Brass,8);
        V rear=d*.332f+Up*.0555f;
        post(m,rear,rear-Up*.0045f,.005f,.003f,Iron,8);
        if(i%3==0){
            V bolt=d*.112f+Up*.136f;
            post(m,bolt,bolt+Up*.007f,.006f,.004f,Edge,8);
        }
    }
}

inline void grip(Mesh& m,Tint alloy){
    constexpr V axis{0,1,0};
    post(m,axis*(-.107f),axis*.107f,.015f,.015f,Leather,20);
    for(int i=-7;i<=7;++i){
        V p=axis*(.01f*i);
        float r=.017f-.00025f*abs(i);
        post(m,p-axis*.005f,p+axis*.005f,r+.001f,r,0x87462d,16);
    }
    for(int s:{-1,1}){
        V a=axis*(s*.096f);
        post(m,a-Up*.009f,a+Up*.104f,.015f,.021f,Iron,16);
        post(m,a+Up*.099f,a+Up*.113f,.034f,.035f,alloy,24);
        post(m,axis*(s*.075f),axis*(s*.085f),.019f,.020f,alloy,20);
        post(m,a-Up*.012f,a-Up*.007f,.008f,.012f,Brass);
        for(int k:{-1,1}){
            // Two braces spread the load across the plank joints.
            auto strap=[&](int row,int edge,float offset){
                float t=row*.1f;
                V p=a+V{k*(.019f+.264f*t),edge*(.014f-.006f*t+.004f*cosf(Tau*t)),0};
                return p+Up*(crown(p.len())-.018f+offset);
            };
            for(int j=0;j<10;++j){
                V p=strap(j,k,-.005f),q=strap(j+1,k,-.005f);
                V u=strap(j+1,-k,-.005f),v=strap(j,-k,-.005f);
                quad(m,p,q,u,v,Iron);
                quad(m,q,p,p+Up*.006f,q+Up*.006f,Brass);
                quad(m,v,u,u+Up*.006f,v+Up*.006f,Brass);
                if(j==9)quad(m,u,q,q+Up*.006f,u+Up*.006f,Brass);
                if(j%3==0){
                    V stud=strap(j,0,-.004f);
                    post(m,stud,stud-Up*.005f,.005f,.0035f,Brass,8);
                }
            }
            V bolt=a+V{k*.025f,0,.094f};
            post(m,bolt,bolt+Up*.006f,.004f,.006f,Iron,8);
        }
    }
}

// Follow the board curvature. Each chased strip has a ridge and two sunk edges.
inline void leaf(Mesh& m,V a,V b,float width,float bow,Tint metal,Tint shadow){
    V side=(b-a).unit().right();
    auto point=[&](float t,int edge){
        float flare=sinf(Tau*.5f*t);
        V p=mix(a,b,t)+side*(bow*flare+edge*width*(.075f+.925f*flare));
        return p+Up*(crown(p.len())+(edge?-.002f:.006f));
    };
    for(int i=0;i<8;++i){
        float t=i*.125f,u=t+.125f;
        for(int k=-1;k<1;++k)
            quad(m,point(t,k),point(u,k),point(u,k+1),point(t,k+1),k?metal:shadow);
    }
    for(int end:{0,1}){
        V p=point(end,-1),q=point(end,0),r=point(end,1);
        tri(m,p,end?r:q,end?q:r,shadow);
    }
}

inline void heraldry(Mesh& m,int style,Tint metal){
    constexpr int repeats[]={4,6,8,9,16,2};
    int count=repeats[style];
    for(int i=0;i<count;++i){
        V d=dir(i*Tau/count),s=d.right();
        auto stroke=[&](float x,float y,float u,float v,float width,float bow=0.f){
            leaf(m,d*x+s*y,d*u+s*v,width,bow,metal,style==5?Steel:Brass);
        };
        switch(style){
        case 0: // Spear and two barbs
            stroke(.126f,0,.313f,0,.031f);
            for(int j:{-1,1})stroke(.155f,j*.085f,.261f,j*.018f,.014f,j*.013f);
            break;
        case 1: // Broken lightning
            stroke(.129f,-.033f,.220f,.040f,.024f);
            stroke(.218f,.040f,.218f,-.027f,.014f);
            stroke(.216f,-.028f,.308f,.037f,.019f);
            break;
        case 2: // Lozenge
            for(int j:{-1,1}){
                stroke(.128f,0,.219f,j*.060f,.012f);
                stroke(.219f,j*.060f,.312f,0,.012f);
            }
            break;
        case 3: // Swept leaves
            stroke(.132f,0,.295f,.080f,.024f,-.038f);
            stroke(.187f,-.028f,.290f,-.047f,.009f,-.020f);
            break;
        case 4: // Alternating solar rays
            stroke(.130f,0,i%2?.260f:.314f,0,i%2?.011f:.023f);
            break;
        default: // Minwoo: paired silver wings with red quills
            stroke(.125f,0,.311f,0,.021f);
            for(int j:{-1,1})for(int k=0;k<5;++k){
                float a=.27f+k*.25f;
                leaf(m,d*(.243f-k*.025f)+s*(j*(.022f+k*.026f)),
                     (d*cosf(a)+s*(j*sinf(a)))*(.310f-k*.003f),.014f,j*.011f,Edge,Wine);
            }
        }
    }
}
} // namespace Shieldwork

// +Z faces the opponent, +X is up. Origin is the centre of the transverse grip.
inline bool scutum(Mesh& m,int style){
    if(style< -1||style>4)return false;
    constexpr Tint dye[]={0x661a16,0x153635,0x513516,0x421832,0x181a20,0x132738};
    Tint metal=style<0?Steel:Gilt;
    int index=style<0?5:style;
    Shieldwork::board(m,dye[index],metal);
    Shieldwork::grip(m,metal);
    Shieldwork::heraldry(m,index,style<0?Edge:Gold);
    return true;
}
} // namespace Sand
