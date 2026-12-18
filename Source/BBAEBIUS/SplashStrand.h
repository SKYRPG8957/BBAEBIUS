#pragma once
#include "ImpactFlow.h"

namespace Sand {
// The unbroken tail of a fast bead stays on its own ballistic arc. Once it
// pinches off there is no connection to the fighter's moving skeleton.
struct SplashStrand {
    static constexpr int Limit=24,Sides=6,Rings=6;
    static constexpr int Vertices=(Rings-1)*Sides*6+Sides*3;
    using Arc=ImpactFlow::Arc;
    struct Sample {V p,axis;float radius;};
    static float ease(float t){t=cap(t);return t*t*(3-2*t);}
    // The same launch always tears in the same place, even if the game
    // replays at another frame rate. No simulation RNG is consumed here.
    static float shape(const Arc& a){
        return .5f+.5f*sinf(a.tail*735.f+a.width*413.f+dot(a.speed,{.9f,1.7f,2.1f}));
    }
    static float strain(const Arc& a,float seed){
        const float release=(a.tail>=.036f?.039f:.021f)+.027f*seed
            -.017f*cap((a.speed.len()-2.1f)/3.f);
        return ease((a.age-release+.012f)/.024f);
    }
    static bool path(const Arc& a,Sample (&out)[Rings]){
        // ImpactFlow distinguishes the first sheet and the smaller
        // companions from later, slow drops by their tail interval.
        const bool sheet=a.tail>=.036f&&a.tail<.07f;
        const bool spray=a.tail>=.005f&&a.tail<.0191f;
        if(!(a.age>.004f&&a.age<a.land&&a.age<.174f&&a.width>.005f&&
             a.width<.025f&&(sheet||spray)&&std::isfinite(a.floor)&&
             ImpactFlow::finitePoint(a.origin)&&ImpactFlow::finitePoint(a.speed)))return false;
        const float speed=a.speed.len();
        if(!(speed>1.35f&&speed<12.f))return false;
        const float lift=a.speed.z-9.81f*a.age;
        const float rate=sqrtf(sq(a.speed.x)+sq(a.speed.y)+sq(lift));
        if(!(rate>.72f))return false;
        const float seed=shape(a),split=strain(a,seed);
        const float drawn=ease((a.age-.004f)/.021f);
        const float tension=1.f-ease(sheet?(a.age-.070f)/.094f:(a.age-.036f)/.073f);
        const float length=fminf((sheet?.063f+.047f*seed:.026f+.031f*seed)/speed,
                                  a.tail*(sheet?1.20f:1.75f));
        const float start=fmaxf(a.age*.12f,a.age-length*tension);
        const float end=a.age-.24f*a.width/rate;
        if(!(end-start>.004f))return false;
        const float pressure=.72f+.28f*cap((speed-1.35f)/1.9f);
        // Widen the initial fan at the wound. Thinner filaments separate
        // first. Collapse the centre before putting air between the lobes.
        const float crown=sheet?fminf(.0167f,.004f+1.82f*a.width):fminf(.0073f,1.12f*a.width);
        const float narrow=cap((a.width-.0085f)/.005f);
        const float scale=crown*drawn*pressure*tension*(1.f-.32f*narrow)*(1.f-.43f*split);
        const float opening=ease((split-.48f)/.52f);
        const float neck=.49f-.42f*ease(split*2.f)+opening*.36f;
        const float center=.38f+seed*.20f;
        const float gap=.06f+opening*(.11f+.075f*seed);
        const float left=center-gap,right=center+gap;
        const float positions[Rings]={0,.64f*left,left,right,right+.52f*(1-right),1};
        const float taper[Rings]={.16f+.05f*seed,.73f+.17f*seed,neck,
                                  neck*.83f,.93f-.11f*seed,.37f+.12f*opening};
        for(int i=0;i<Rings;++i){
            const float t=start+positions[i]*(end-start);
            const V centerline=a.point(t),v=a.speed-Up*(t*9.81f);
            const float radius=scale*taper[i];
            if(!(v.len()>.42f&&radius>.00004f&&centerline.z>a.floor+radius+.001f))return false;
            out[i]={centerline,v.unit(),radius};
        }
        return true;
    }
    static bool append(Mesh& m,const Arc& a){
        Sample line[Rings];
        if(!path(a,line))return false;
        constexpr float c[6]={1,.5f,-.5f,-1,-.5f,.5f};
        constexpr float k=.8660254f,s[6]={0,k,k,0,-k,-k};
        const bool sheet=a.tail>=.036f;
        const float split=strain(a,shape(a));
        const bool separate=split>=.5f;
        // A liquid sheet is widest across the release, then contracts
        // towards the head. Vary its roll with the original discharge,
        // never with the camera or a new random draw.
        const V along=line[0].axis;
        const V base=ImpactFlow::sideOf(along);
        const float spin=a.tail*143.f+a.width*88.f;
        V edge=base*cosf(spin)+cross(along,base)*sinf(spin);
        Vertex prev[Sides]{};
        for(int i=0;i<Rings;++i){
            const auto& row=line[i];
            const V axis=row.axis;
            edge=(edge-axis*dot(edge,axis)).unit();
            const auto side=cross(axis,edge);
            const float ratio=sheet?.54f+.044f*i+.21f*split:.77f+.16f*split;
            const int lo=(i==0||(separate&&i==3))?i:i-1;
            const int hi=(i==Rings-1||(separate&&i==2))?i:i+1;
            const float slope=cap((line[lo].radius-line[hi].radius)/
                                fmaxf(.0001f,(line[hi].p-line[lo].p).len()),-1.6f,1.6f);
            Vertex ring[Sides];
            for(int j=0;j<Sides;++j){
                const V offset=edge*c[j]+side*(s[j]*ratio);
                const V n=(edge*c[j]+side*(s[j]/ratio)+axis*slope).unit();
                const float light=.86f+.18f*n.z+.18f*i/(Rings-1);
                ring[j]={row.p+offset*row.radius,n,shade(j==1?0xf24337u:j==5?0x790817u:0xcf101au,light)};
            }
            auto put=[&](const Vertex& p){m.put(p.p,p.n,p.color);};
            for(int j=0;j<Sides;++j){
                const int n=(j+1)%Sides;
                if(!i){
                    m.put(row.p,axis*(-1),0x790814);put(ring[n]);put(ring[j]);
                }else if(i==3&&separate){
                    // Two closed ends cost exactly as much as the old
                    // connecting quad. Their tips stay inside the free gap.
                    const auto& a2=line[2];
                    const float d=(row.p-a2.p).len()*.21f;
                    const V tail=a2.p+a2.axis*fminf(d,a2.radius*.68f);
                    const V tip=row.p-axis*fminf(d,row.radius*.68f);
                    put(prev[j]);put(prev[n]);m.put(tail,a2.axis,0xc4131d);
                    m.put(tip,axis*(-1),0x850916);put(ring[n]);put(ring[j]);
                }else{
                    put(prev[j]);put(prev[n]);put(ring[n]);
                    put(prev[j]);put(ring[n]);put(ring[j]);
                }
            }
            for(int j=0;j<Sides;++j)prev[j]=ring[j];
        }
        return true;
    }
    static int draw(Mesh& mesh,const ImpactFlow& flow){
        int used=0;
        for(unsigned i=0;i<ImpactFlow::Capacity&&used<Limit;++i){
            if(i>=flow.emitted)break;
            const auto n=(flow.emitted-1u-i)%ImpactFlow::Capacity;
            if(append(mesh,flow.arcs[n]))++used;
        }
        return used;
    }
};
}
