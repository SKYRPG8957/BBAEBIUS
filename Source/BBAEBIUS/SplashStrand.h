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
    static bool path(const Arc& a,Sample (&out)[Rings]){
        if(!(a.age>.004f&&a.age<a.land&&a.age<.174f&&a.width>.005f&&
             a.width<.025f&&a.tail>=.036f&&a.tail<.07f&&std::isfinite(a.floor)&&
             ImpactFlow::finitePoint(a.origin)&&ImpactFlow::finitePoint(a.speed)))return false;
        const float speed=a.speed.len();
        if(!(speed>1.35f&&speed<12.f))return false;
        const float lift=a.speed.z-9.81f*a.age;
        const float rate=sqrtf(sq(a.speed.x)+sq(a.speed.y)+sq(lift));
        if(!(rate>.72f))return false;
        const float drawn=ease((a.age-.004f)/.025f);
        const float tension=1.f-ease((a.age-.055f)/.119f);
        const float length=fminf(.19f/speed,a.tail*1.52f);
        const float start=fmaxf(a.age*.12f,a.age-length*tension);
        const float end=a.age-.24f*a.width/rate;
        if(!(end-start>.004f))return false;
        const float pressure=.64f+.36f*cap((speed-1.35f)/2.f);
        // Offset the rupture along the path, not toward the camera. The
        // early wide neck contracts into two narrow lobes as it stretches.
        constexpr float taper[Rings]={.16f,.59f,.84f,.66f,.78f,.38f};
        for(int i=0;i<Rings;++i){
            const float u=float(i)/(Rings-1),t=start+u*(end-start);
            const V center=a.point(t),v=a.speed-Up*(t*9.81f);
            const float radius=fminf(.011f,a.width*pressure*taper[i]*drawn*tension);
            if(!(v.len()>.42f&&radius>.00006f&&center.z>a.floor+radius+.001f))return false;
            out[i]={center,v.unit(),radius};
        }
        return true;
    }
    static bool append(Mesh& m,const Arc& a){
        Sample line[Rings];
        if(!path(a,line))return false;
        constexpr float c[6]={1,.5f,-.5f,-1,-.5f,.5f};
        constexpr float k=.8660254f,s[6]={0,k,k,0,-k,-k};
        V edge=ImpactFlow::sideOf(line[0].axis);
        Vertex prev[Sides]{};
        for(int i=0;i<Rings;++i){
            const auto& row=line[i];
            const V axis=row.axis;
            edge=(edge-axis*dot(edge,axis)).unit();
            const auto side=cross(axis,edge);
            Vertex ring[Sides];
            for(int j=0;j<Sides;++j){
                const V offset=edge*c[j]+side*(s[j]*.82f);
                const V n=(edge*c[j]+side*(s[j]/.82f)).unit();
                const float light=.82f+.21f*n.z+.10f*i/(Rings-1);
                ring[j]={row.p+offset*row.radius,n,shade(j==1?0xee3b32u:j==5?0x890917u:0xc4121du,light)};
            }
            auto put=[&](const Vertex& p){m.put(p.p,p.n,p.color);};
            for(int j=0;j<Sides;++j){
                const int n=(j+1)%Sides;
                if(!i){
                    m.put(row.p,axis*(-1),0x790814);put(ring[n]);put(ring[j]);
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
