#pragma once
#include <initializer_list>
#include "Scene.h"

namespace Sand {
namespace Cuirass {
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

constexpr int Around=72;
constexpr Tint SteelPlate=0x86939c,GiltPlate=0xcf9858;
struct Rib {float z,depth,width;};
constexpr Rib Profile[]={
    {-.090f,.174f,.243f},{-.080f,.174f,.243f},{-.070f,.165f,.236f},
    {-.050f,.162f,.233f},{-.030f,.164f,.234f},{-.010f,.167f,.238f},
    {.010f,.170f,.242f},{.030f,.174f,.247f},{.050f,.178f,.252f},
    {.070f,.181f,.256f},{.090f,.185f,.259f},{.105f,.188f,.261f},
    {.125f,.191f,.264f},{.145f,.193f,.266f},{.165f,.194f,.267f},
    {.185f,.194f,.269f},{.205f,.192f,.270f},{.225f,.187f,.271f},
    {.245f,.179f,.270f},{.265f,.167f,.266f},{.276f,.154f,.254f},
    {.286f,.137f,.221f},{.295f,.112f,.167f},{.299f,.099f,.128f},
    {.310f,.097f,.124f}
};
constexpr int Last=sizeof(Profile)/sizeof(Rib)-1;
inline int wrap(int i){return (i+Around)%Around;}
inline bool fabric(int i,int j){
    int k=wrap(i)%(Around/2);
    return j>=0&&j<Last&&!(j>=11&&j<19&&k>=12&&k<24);
}

inline V sample(float i,int j,int style){
    Rib r=Profile[j];
    // Bring the upper and lower corners of the armholes towards the side.
    float side=floorf(i/36.f)*36+18,dist=fabsf(i-side);
    float end=fabsf(j-15.f);
    float shrink=end==4?.53f:end==3||end==5?.21f:end==2||end==6?.07f:0;
    float shift=(side-i)*shrink*cap((12-dist)/6);
    float a=Tau*(i+shift)/Around;
    float corner=cap(dist/6)*cap((11-dist)/5);
    r.z+=.011f*corner*(cap(1-fabsf(j-11.f)/2)-cap(1-fabsf(j-19.f)/2));
    float spread=1+(style-2)*.009f;
    float y=r.width*sinf(a)*spread;
    float x=r.depth*cosf(a);
    if(x>0){
        float pec=expf(-sq((fabsf(y)-.085f)/.074f)-sq((r.z-.176f)/.056f));
        float ridge=expf(-sq((r.z-.058f+fabsf(y)*.31f)/.045f));
        float flank=expf(-sq((fabsf(y)-.112f)/.082f));
        x+=.019f*pec+.009f*flank*ridge*(1+cosf(120*r.z+10*fabsf(y)));
    }
    return {x,y,r.z};
}

struct Node {V outer,inner,normal;};
inline void shell(Mesh& m,int style,Tint metal,Tint trim){
    Node grid[Last+1][Around]{};
    for(int j=0;j<=Last;++j)for(int i=0;i<Around;++i){
        Node& v=grid[j][i];
        v.outer=sample(float(i),j,style);
        float roof=cap((j-18)*.25f);
        v.inner=v.outer-V{v.outer.x,v.outer.y,0}.unit()*.006f-Up*(.005f*roof);
    }
    // Accumulate only incident faces. A single wrapped index supplies both
    // sides of the longitudinal seam, while the turned hems stay sharp.
    for(int pass=0;pass<2;++pass){
        for(int j=0;j<Last;++j)for(int i=0;i<Around;++i){
            if(!fabric(i,j))continue;
            Node& a=grid[j][i];Node& b=grid[j][wrap(i+1)];
            Node& c=grid[j+1][wrap(i+1)];Node& d=grid[j+1][i];
            Tint color=j==0||j==Last-1?trim:j==1?Iron:metal;
            auto skin=[&](Node& p,Node& q,Node& r){
                if(!pass){
                    V n=cross(q.outer-p.outer,r.outer-p.outer);
                    n=n*(1.f/n.len());
                    p.normal=p.normal+n;q.normal=q.normal+n;r.normal=r.normal+n;
                    return;
                }
                for(Node* v:{&p,&q,&r})m.put(v->outer,v->normal*(1/v->normal.len()),color);
                tri(m,r.inner,q.inner,p.inner,Leather);
            };
            skin(a,b,c);skin(a,c,d);
            if(pass){
                auto hem=[&](Node& p,Node& q){
                    quad(m,q.outer,p.outer,p.inner,q.inner,trim);
                    if(j>0&&j<Last-1)post(m,p.outer,q.outer,.0038f,.0038f,trim,8);
                };
                if(!fabric(i,j-1))hem(a,b);
                if(!fabric(i+1,j))hem(b,c);
                if(!fabric(i,j+1))hem(c,d);
                if(!fabric(i-1,j))hem(d,a);
            }
        }
    }
}

inline void clasps(Mesh& m,int style,Tint trim){
    for(int side:{-1,1})for(int row:{4,8}){
        int base=side*18;
        for(int i=base-4;i<base+4;++i){
            auto strap=[&](int k,int j,float lift){
                return sample(float(k),j,style)+dir(Tau*k/Around)*lift;
            };
            V a=strap(i,row-1,.005f),b=strap(i+1,row-1,.005f);
            V c=strap(i+1,row+1,.005f),d=strap(i,row+1,.005f);
            quad(m,a,b,c,d,Leather);
            quad(m,b,a,strap(i,row-1,-.001f),strap(i+1,row-1,-.001f),Wine);
            quad(m,d,c,strap(i+1,row+1,-.001f),strap(i,row+1,-.001f),Wine);
            if(i==base-4)quad(m,a,d,strap(i,row+1,-.001f),strap(i,row-1,-.001f),Wine);
            if(i==base+3)quad(m,c,b,strap(i+1,row-1,-.001f),strap(i+1,row+1,-.001f),Wine);
        }
        auto corner=[&](int x,int z){
            return sample(float(base+x),row+z,style)+V{0,side*.008f,0};
        };
        for(int k:{-1,1}){
            post(m,corner(k,-1),corner(k,1),.004f,.004f,trim);
            post(m,corner(-1,k),corner(1,k),.004f,.004f,trim);
            V p=sample(base+k*3.f,row,style);
            V n=dir(Tau*(base+k*3)/Around);
            post(m,p+n*.004f,p+n*.010f,.006f,.003f,Brass);
        }
        post(m,corner(-1,0),corner(1,0),.003f,.002f,trim);
    }
}

inline void emboss(Mesh& m,int style,Tint trim){
    // Map a short relief into the front of the curved plate in ring coordinates.
    auto stamp=[&](float i,float j,float lift){
        int k=int(j);
        return mix(sample(i,k,style),sample(i,k+1,style),j-k)+V{lift,0,0};
    };
    int petals=style==5?8:style+3;
    for(int k=0;k<petals;++k){
        float a=Tau*k/petals;
        auto point=[&](float t,float offset,float lift){
            float r=.75f+2.46f*t;
            return stamp(r*cosf(a)-offset*sinf(a),15+r*sinf(a)+offset*cosf(a),lift);
        };
        for(int j=0;j<6;++j){
            float u=j/6.f,v=(j+1)/6.f;
            auto rim=[&](float t,int side){
                return point(t,side*(.06f+.41f*sinf(t*Tau*.5f)),-.002f);
            };
            V p=point(u,0,.006f),q=point(v,0,.006f);
            quad(m,rim(u,-1),rim(v,-1),q,p,trim);
            quad(m,p,q,rim(v,1),rim(u,1),style==5?Wine:Brass);
        }
    }
    // Paired palm fronds follow the pectoral arch.
    for(int side:{-1,1})for(int k=0;k<6;++k){
        auto feather=[&](float t,float offset,float lift){
            float i=3.5f+k*1.04f+t*1.25f+offset;
            float j=12.9f+sq(k*.26f)+t*(1.60f-.15f*k);
            return stamp(i*side,j,lift);
        };
        for(int j=0;j<5;++j){
            float t=j*.2f,u=t+.2f;
            auto edge=[&](float f,int sign){
                return feather(f,side*sign*(.05f+.25f*sinf(Tau*.5f*f)),-.002f);
            };
            V a=feather(t,0,.005f),b=feather(u,0,.005f);
            quad(m,a,b,edge(u,-1),edge(t,-1),trim);
            quad(m,edge(t,1),edge(u,1),b,a,Brass);
        }
    }
    V p=sample(0,15,style);
    post(m,p-V{.002f,0,0},p+V{.008f,0,0},.018f,.014f,trim,20);
    post(m,p+V{.007f,0,0},p+V{.012f,0,0},.011f,.007f,style==5?Wine:Iron,16);
}
} // namespace Cuirass

// One spine_01-local, metre-scale shell. -1 = Minwoo, 0..4 = tournament roster.
inline bool shellCorslet(Mesh& m,int style){
    if(style< -1||style>4)return false;
    int index=style<0?5:style;
    Tint trim=style<0?Cuirass::SteelPlate:Cuirass::GiltPlate;
    Tint metal=style==4?Brass:style==1||style==3?Cuirass::SteelPlate:Iron;
    Cuirass::shell(m,index,metal,trim);
    Cuirass::clasps(m,index,trim);
    Cuirass::emboss(m,index,trim);
    return true;
}
} // namespace Sand
