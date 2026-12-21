#pragma once
#include "Scene.h"
#include <cmath>

namespace Sand {
struct VelariumPanel {
    static constexpr int Sectors=22,Bays=4,Across=32,Depth=14;
    V cloth[Depth+1][Across+1]{};
    // Boundary nodes belong to both neighbours. The leading panel owns the cord.
    V edge(bool trailing,int row)const{return cloth[row][trailing?Across:0];}
    V anchor(bool outer,int bay)const{return cloth[outer?Depth:0][bay*(Across/Bays)];}
    static constexpr int index(int sector,int row,int column){
        return row*Across*Sectors+(sector*Across+column)%(Across*Sectors);
    }
};

namespace Awning {
using Panel=VelariumPanel;
constexpr int Pitch=Panel::Across/Panel::Bays;
constexpr Tint Rope=0x865030;
constexpr float Span[]={0,.32f,.78f,1.64f,3.2f,6.f,10.f,15.f,20.f,24.f,26.8f,28.36f,29.22f,29.68f,30.f};
static_assert(sizeof(Span)/sizeof(float)==Panel::Depth+1);

struct Weather {
    float seconds,wind,rain;

    V node(int column,int row)const{
        constexpr int count=Panel::Sectors*Panel::Across;
        int k=(column+count)%count;
        float a=Tau*k/count,t=Span[row]/30.f;
        float lateral=float(k%Pitch)/Pitch;
        float bow=4*lateral*(1-lateral),along=4*t*(1-t);
        float rise=20.4f+4.5f*t;
        // Pin the ten control points explicitly. Sag on either side of a
        // radial rope follows the same suspended edge, including sector 21/0.
        if((row==0||row==Panel::Depth)&&k%Pitch==0)
            return dir(a)*(136+Span[row])+Up*rise;
        float pleat=.10f*sinf(3*Tau*lateral+.45f*sinf(Tau*t))*bow;
        float sag=.57f*along+(.29f+.75f*along)*bow+pleat;
        float load=(.22f+.32f*bow)*along*rain;
        float travelling=sinf(3.4f*t+6*a-1.65f*seconds);
        float ripple=sinf(13*t-12*a+2.9f*seconds+Tau*lateral);
        float billow=wind*(.32f*travelling+.10f*ripple)*bow*(.35f+.65f*along);
        return dir(a)*(136+Span[row])+Up*(rise-sag-load+billow);
    }
};

inline Tint linen(int column,int row){
    int k=column%Pitch;
    bool red=(column/Pitch)%2!=0;
    if(row==0||row==Panel::Depth-1)return 0x56221d;
    if(row==1||row==Panel::Depth-2)return Brass;
    if(row==2||row==Panel::Depth-3)return red?Wine:0xb78f59;
    if((row==3||row==10)&&(k==3||k==4))return 0xd59d49;
    if(k==0||k==Pitch-1)return red?0x7b2423:0xc6aa7d;
    return red?0x9c332b:0xe6d1a5;
}

inline void ropes(Mesh& m,const Panel& p){
    auto fix=[&](int row,int i){
        V v=p.cloth[row][i];
        V radial=V{v.x,v.y,0}.unit();
        float shift=row==0?.12f:row==Panel::Depth?-.12f:0;
        return v+radial*shift+Up*.035f;
    };
    for(int i=0;i<Panel::Across;i+=Pitch){
        for(int j=0;j<Panel::Depth;++j)
            m.rod(fix(j,i),fix(j+1,i),.055f,.055f,Rope,5,Up);
        for(int row=0;row<=Panel::Depth;row+=Panel::Depth){
            V q=fix(row,i);
            m.rod(q-Up*.112f,q+Up*.11f,.093f,.086f,Brass,8);
        }
    }
    for(int row=0;row<=Panel::Depth;row+=Panel::Depth)
        for(int i=0;i<Panel::Across;++i)
            m.rod(fix(row,i),fix(row,i+1),.043f,.043f,Rope,5,Up);
}

inline void embroidery(Mesh& m,const Panel& p){
    // A split lozenge sewn onto each bay. Use the same cell diagonals
    // as the linen so the thin braid does not cut through the moving cloth.
    for(int i=0;i<Panel::Across;++i)for(int j=4;j<10;++j){
        auto path=[&](float x,float y){
            return fabsf(x-4.f)+1.15f*fabsf(y-7.f);
        };
        float x=i%Pitch;
        V a=p.cloth[j][i],b=p.cloth[j+1][i],c=p.cloth[j+1][i+1],d=p.cloth[j][i+1];
        struct Knot {V pos;float f;};
        auto patch=[&](Knot u,Knot v,Knot w,float low,float high,Tint thread){
            Knot polygon[6]={u,v,w};
            int count=3;
            auto clip=[&](float bound,float sign){
                Knot result[6];
                int n=0;
                for(int k=0;k<count;++k){
                    Knot l=polygon[k],r=polygon[(k+1)%count];
                    bool in=(l.f-bound)*sign>0,other=(r.f-bound)*sign>0;
                    if(in)result[n++]=l;
                    if(in!=other)result[n++]={mix(l.pos,r.pos,(bound-l.f)/(r.f-l.f)),bound};
                }
                count=n;
                for(int k=0;k<n;++k)polygon[k]=result[k];
            };
            clip(low,1);clip(high,-1);
            for(int k=2;k<count;++k){
                V h=polygon[0].pos,l=polygon[k-1].pos,r=polygon[k].pos;
                V offset=Up*.011f;
                m.tri(h+offset,l+offset,r+offset,thread);
                offset=Up*.029f;
                m.tri(h-offset,r-offset,l-offset,thread);
            }
        };
        Knot left{a,path(x,j)},right{c,path(x+1,j+1)};
        auto motif=[&](float low,float high,Tint thread){
            patch(left,{b,path(x,j+1)},right,low,high,thread);
            patch(left,right,{d,path(x+1,j)},low,high,thread);
        };
        motif(2.54f,3.13f,i/Pitch%2?Linen:Wine);
        motif(-1,.92f,Brass);
    }
}

inline void fringe(Mesh& m,const Panel& p){
    // A stitched, scalloped valance seen from the seating area.
    auto point=[&](int i,float t){
        V v=p.cloth[0][i];
        float u=float(i%Pitch)/Pitch;
        float drop=.46f+1.16f*4*u*(1-u);
        V radial=V{v.x,v.y,0}.unit();
        return v+radial*(.17f*t*t)-Up*(drop*t);
    };
    for(int i=0;i<Panel::Across;++i){
        for(int j=0;j<2;++j){
            float a=j?.86f:0,b=j?1.f:.86f;
            V q=point(i,a),r=point(i+1,a),s=point(i+1,b),t=point(i,b);
            Tint tint=j?Brass:i/Pitch%2?Wine:0x243744;
            m.quad(q,r,s,t,tint);
            m.quad(q,t,s,r,tint);
        }
    }
}
} // namespace Awning

// Append one sector. Clock in seconds, signed wind and rain intensity normalized.
inline bool velarium(Mesh& m,VelariumPanel& p,int sector,float clock,float wind,float rain){
    using namespace Awning;
    if(sector<0||sector>=Panel::Sectors||!std::isfinite(clock)||
       !std::isfinite(wind)||!std::isfinite(rain))return false;
    Weather w{fmodf(clock,20*Tau),cap(wind,-1,1),cap(rain)};
    V normals[Panel::Depth+1][Panel::Across+1];
    for(int j=0;j<=Panel::Depth;++j){
        for(int i=0;i<=Panel::Across;++i){
            int k=sector*Panel::Across+i;
            V v=w.node(k,j);
            p.cloth[j][i]=v;
            V along=(j<Panel::Depth?w.node(k,j+1):v)-(j?w.node(k,j-1):v);
            V across=w.node(k+1,j)-w.node(k-1,j);
            normals[j][i]=cross(along,across).unit();
        }
    }
    // Two distinct skins. Vertex layout and UV grid correspondence never change.
    for(int j=0;j<Panel::Depth;++j)for(int i=0;i<Panel::Across;++i){
        Tint tint=linen(i,j);
        auto add=[&](int x,int y,bool under){
            m.put(p.cloth[y][x]-Up*(under?.018f:0),normals[y][x]*(under?-1.f:1.f),tint);
        };
        add(i,j,false);add(i,j+1,false);add(i+1,j+1,false);
        add(i,j,false);add(i+1,j+1,false);add(i+1,j,false);
        add(i,j,true);add(i+1,j+1,true);add(i,j+1,true);
        add(i,j,true);add(i+1,j,true);add(i+1,j+1,true);
        if(!j||j==Panel::Depth-1){
            V a=p.cloth[j?Panel::Depth:0][i],b=p.cloth[j?Panel::Depth:0][i+1];
            V h=Up*.018f;
            if(!j)m.quad(a,b,b-h,a-h,tint);
            else m.quad(b,a,a-h,b-h,tint);
        }
    }
    ropes(m,p);embroidery(m,p);fringe(m,p);
    return true;
}
} // namespace Sand
