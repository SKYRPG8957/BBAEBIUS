#pragma once
// Included inside Sand. Times in seconds. See Docs/IMPACT.md.
#include "Response.inl"
#include "BraceTrace.inl"
#include "Fold.inl"
enum class Condition { Active, Incapacitated, Immediate, Delayed };
enum class InjuryKind { Cut, Puncture, Bruise, Fracture, Strain, Dislocation, Amputation, Internal };
struct Trauma {
    Condition ending=Condition::Active;
    InjuryKind kind=InjuryKind::Bruise;
    unsigned evidence=0;
    float strain=0, grip=0, limp=0, dizzy=0, fatigue=0,shock=0;
    float fallTime=0, contact=0, settle=0, rise=0, low=0;
    int orientation=1, sequence=0;
    V impulse,arrival;
    float kick=1.f;
    // Relative motion at contact controls the recoil and Chaos impulse only.
    void transfer(V line,V aim,V incoming,V current,float charge,bool heavy){
        arrival=current;
        V relative=incoming-current;
        float closing=dot(relative,line);
        float direct=cap(dot(aim,line));
        float through=.63f+.37f*direct;
        kick=cap((.62f+.46f*charge+(heavy?.18f:0)+.047f*closing)*through,.36f,1.62f);
    }
    bool falling() const {return contact>0 && fallTime<contact+settle+rise;}
    bool descending() const {return contact>0 && fallTime<contact;}
    float trace(int joint, bool after=false) const {
        if(contact<=0)return 0;
        float cursor=after?16+8*cap((fallTime-contact)/settle):16*cap(fallTime/contact);
        int i=int(cursor);
        const auto* samples=BraceTrace[orientation][joint];
        int j=i<24?i+1:i;
        return (samples[i]+(samples[j]-samples[i])*(cursor-i))/255.f;
    }
    float fold(int part) const {
        if(!contact || fallTime>contact)return 0;
        const int group=orientation==0?1:orientation==1?0:orientation==2?2:3;
        return PostureFold[group][part]*sinf(Tau*.5f*trace(part==0?0:1));
    }
    float recovering() const { return contact>0?cap((fallTime-contact-settle)/rise):0; }
    float bounce() const {
        if(!contact || fallTime<contact || fallTime>=contact+settle)return 0;
        float phase=cap((fallTime-contact)/settle);
        return (.52f*trace(0,true)+.24f*(trace(1,true)+trace(2,true)))*sinf(phase*Tau*.86f)*(1-phase);
    }
    void record(InjuryKind type,int zone){
        kind=type;evidence=Support[int(type)][zone];
    }
    void drop(V direction,V facing,float severity,float mastery,float pace){
        if(falling())return;
        float front=dot(direction,facing), side=dot(direction,facing.right());
        orientation=fabsf(side)>fabsf(front)?(side>0?3:4):front<0?2:pace>3.5f?0:1;
        const float* t=Timing[orientation];
        contact=cap(t[0]+(.58f-severity)*t[2],.24f,.98f);
        settle=t[1];
        rise=1.15f+.54f*severity-.43f*mastery;
        fallTime=0;low=0;impulse=direction*(1.4f+severity*1.6f);++sequence;
    }
    void step(float dt,bool stay){
        strain=fmaxf(0,strain-dt*.31f);
        grip=fmaxf(0,grip-dt*.21f);limp=fmaxf(0,limp-dt*.16f);
        dizzy=fmaxf(0,dizzy-dt*.44f);fatigue=fmaxf(0,fatigue-dt*.19f);
        shock=fmaxf(0,shock-dt*.13f);
        if(!contact)return;
        fallTime+=dt;
        low=trace(0);
        if(!stay)low*=1-recovering();
        if(!falling()&&!stay){low=0;contact=0;}
    }
};
// Sweep the cutting edge relative to moving feet. A pass close to a stationary
// edge does not count. Units here are metres, including the socket radius.
struct EdgeSample { V base,tip,feet[2]; };
inline int sweptContact(const EdgeSample& from,const EdgeSample& to,float dt){
    if(dt<=0 || dt>.12f)return -1;
    float extent=fmaxf((from.base-to.base).len(),(from.tip-to.tip).len());
    if(extent>2.7f||extent<dt*.95f)return -1;
    int slices=int(cap(1+(extent+fmaxf((from.feet[0]-to.feet[0]).len(),
                                       (from.feet[1]-to.feet[1]).len()))/.035f,2,120));
    for(int i=0;i<=slices;++i){
        float t=float(i)/slices;
        V a=mix(from.base,to.base,t),edge=mix(from.tip,to.tip,t)-a;
        for(int side=0;side<2;++side){
            V point=mix(from.feet[side],to.feet[side],t)-a;
            float u=cap(dot(point,edge)/fmaxf(.00001f,dot(edge,edge)));
            V diff=point-edge*u;
            V delta=mix(to.base-from.base,to.tip-from.tip,u)-(to.feet[side]-from.feet[side]);
            if(dot(diff,diff)<sq(.108f) && delta.len()>dt*.95f)return side;
        }
    }
    return -1;
}
