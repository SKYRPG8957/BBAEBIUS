#pragma once
#include "Scene.h"
#include <cmath>

namespace Sand {
namespace Manica {
constexpr int Sectors=24;
constexpr float LiningArc=2.50f, PlateArc=1.57f;

// Small rivets and hems fall below the length floor in V::unit().
inline void face(Mesh& mesh,V a,V b,V c,Tint tint){
    V n=cross(b-a,c-a);
    n=n*(1.f/n.len());
    mesh.put(a,n,tint);mesh.put(b,n,tint);mesh.put(c,n,tint);
}

inline void pin(Mesh& mesh,V a,V b,float r,float end,Tint tint){
    V w=(b-a).unit();
    V x=cross(w,fabsf(w.z)<.8f?Up:V{1,0,0}).unit(),y=cross(w,x);
    V prev=x;
    for(int j=1;j<=8;++j){
        float t=Tau*j/8;
        V next=j==8?x:x*cosf(t)+y*sinf(t);
        V p=a+prev*r,q=a+next*r,u=b+next*end,v=b+prev*end;
        face(mesh,p,q,u,tint);face(mesh,p,u,v,tint);
        face(mesh,a,q,p,tint);face(mesh,b,v,u,tint);
        prev=next;
    }
}

struct Segment {
    Mesh& mesh;
    V elbow,axis,outer,side,bisector;
    float length,sign,halfTan,roll,hand;

    // s increases away from the joint on both halves. The inside of the
    // bend retracts along each bone to the common elbow bisecting plane.
    V point(float s,float angle,float lift)const{
        float t=s/length;
        float radius=.058f+(sign<0?.016f:-.016f)*t+.008f*sinf(Tau*.5f*t);
        float a=angle+roll*t*t;
        float x=cosf(a)*(radius+lift),y=sinf(a)*(radius+lift);
        float slide=fmaxf(0,-x)*halfTan*(1-t);
        V radial=x>0?mix(bisector,outer,cap(s/.026f)).unit():outer;
        return elbow+axis*(sign*(s+slide))+radial*x+side*y;
    }
    void quad(V a,V b,V c,V d,Tint tint)const{
        if(sign>0){
            face(mesh,a,b,c,tint);face(mesh,a,c,d,tint);
        }else{
            face(mesh,a,c,b,tint);face(mesh,a,d,c,tint);
        }
    }
    void lining()const{
        // No cap at the joint: the two open rims coincide, even at full flexion.
        constexpr int rows=16;
        auto station=[&](int j){
            return j<=3?.026f*j/3:.026f+(length-.026f)*(j-3)/(rows-3);
        };
        for(int j=0;j<rows;++j){
            float s=station(j),e=station(j+1);
            auto ring=[&](int i,float at,float lift){
                return point(at,LiningArc*(2.f*i/Sectors-1),lift);
            };
            for(int i=0;i<Sectors;++i){
                V a=ring(i,s,0),b=ring(i+1,s,0),c=ring(i+1,e,0),d=ring(i,e,0);
                V f=ring(i,s,-.004f),g=ring(i+1,s,-.004f);
                V h=ring(i+1,e,-.004f),k=ring(i,e,-.004f);
                quad(a,b,c,d,j==rows-1||j<3?Wine:Leather);
                quad(g,f,k,h,0x321b17);
                if(!i)quad(f,a,d,k,Leather);
                if(i==Sectors-1)quad(b,g,h,c,Leather);
                if(j==rows-1)quad(d,c,h,k,Brass);
            }
        }
    }
    void lame(int j,int count)const{
        float step=(length-.039f)/count;
        float start=.026f+j*step,finish=start+step+.004f;
        // Flared lip shelters the preceding narrow edge. Closed radial section.
        auto profile=[&](int i,V* p){
            float a=PlateArc*(2.f*i/Sectors-1);
            p[0]=point(start,a,.007f);
            p[1]=point(start,a,.009f);
            p[2]=point(start+.003f,a,.010f);
            p[3]=point(finish,a,.003f);
            p[4]=point(finish,a,.001f);
        };
        V prev[5],next[5];
        profile(0,prev);
        for(int i=1;i<=Sectors;++i){
            profile(i,next);
            for(int k=0;k<5;++k){
                int l=(k+1)%5;
                Tint tint=k==1?Brass:k==2?(j==0||j==count-1?Brass:0x86939c):Iron;
                quad(prev[k],next[k],next[l],prev[l],tint);
            }
            if(i==1||i==Sectors){
                V* p=i==1?prev:next;
                for(int k=1;k<4;++k){
                    if((i==1)!=(sign>0))face(mesh,p[0],p[k+1],p[k],Iron);
                    else face(mesh,p[0],p[k],p[k+1],Iron);
                }
            }
            for(int k=0;k<5;++k)prev[k]=next[k];
        }
        float mid=(start+finish)*.5f;
        for(int sideIndex=-1;sideIndex<=1;sideIndex+=2){
            float a=sideIndex*1.39f;
            pin(mesh,point(mid,a,.004f),point(mid,a,.010f),.0045f,.0032f,Brass);
        }
        for(int i=-1;i<=1;i+=2){
            float a=hand*(1.85f+i*.20f),b=hand*(1.85f-i*.20f);
            // Sink the ends in the eyelets. Arch the crossing thread over its mate.
            V eye=point(start,a,.001f),far=point(start+step,b,.001f);
            V peak=point(start+step*.5f,hand*1.85f,i>0?.0055f:.002f);
            pin(mesh,eye,peak,.0016f,.0016f,Linen);
            pin(mesh,peak,far,.0016f,.0016f,Linen);
            pin(mesh,point(start,a,-.001f),eye,.0035f,.003f,Brass);
            if(j==count-1)pin(mesh,point(start+step,b,-.001f),far,.0035f,.003f,Brass);
        }
    }
    void build(int count,bool broken=false)const{
        lining();
        // The two end plates remain tied to the leather sleeve. Shed full
        // intermediate lames, including their pins, never a half seam.
        for(int j=0;j<count;++j)if(!broken||j<2||j>=count-2)lame(j,count);
    }
};
} // namespace Manica

// All positions in one pose space (metres). wristDelta is relative to elbow.
// Supply the flexion direction in the straight pose to keep the seam clocked.
inline bool swordSleeve(Mesh& upper,Mesh& lower,V shoulder,V elbow,V wristDelta,
                        V bendHint,bool left,float wristRoll,bool broken=false){
    V arm=elbow-shoulder;
    float a=arm.len(),b=wristDelta.len();
    if(&upper==&lower||!(a>=.20f&&a<=.45f&&b>=.18f&&b<=.42f)||
       !std::isfinite(wristRoll)||!std::isfinite(bendHint.len()))return false;
    V u=arm.unit(),v=wristDelta.unit();
    if(dot(u,v)<-.70712f)return false;
    V hinge=cross(u,v);
    if(hinge.len()<1.e-6f)hinge=cross(u,bendHint);
    if(!(hinge.len()>=1.e-6f&&std::isfinite(hinge.len())))return false;
    hinge=hinge*(1.f/hinge.len());
    V mid=(u+v).unit(),bisector=cross(mid,hinge),side=hinge*(-1.f);
    float halfTan=(u-v).len()/(u+v).len(),hand=left?-1.f:1.f;
    Manica::Segment{upper,elbow,u,cross(u,hinge),side,bisector,a,-1,halfTan,0,hand}.build(8);
    Manica::Segment{lower,elbow,v,cross(v,hinge),side,bisector,b,1,halfTan,
                    hand*cap(wristRoll,-1.65f,1.65f),hand}.build(9,broken);
    return true;
}
} // namespace Sand
