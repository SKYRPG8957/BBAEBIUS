#pragma once
#include "WoundResponse.h"
#include "Scene.h"

namespace Sand {
// A narrow relief on the *contact capsule*, in the current bone frame.
// The fan tapers down at either end. A closed bruise has no open edges.
// Protected plates get a dent and a polished edge instead of skin swelling.
struct WoundPaint {
    static constexpr int Slices=16, Strips=8;
    static bool append(Mesh& mesh,const WoundMark& mark,V p,V normal,V direction,bool metal){
        if(!mark.valid()||!(mark.severity>=0&&mark.severity<=1)||
           !std::isfinite(p.len())||!std::isfinite(normal.len())||normal.len()<.02f||
           !std::isfinite(direction.len()))return false;
        const V n=normal.unit();
        V t=direction-n*dot(direction,n);
        if(t.len()<.001f)return false;
        t=t.unit();
        const V side=cross(n,t).unit();
        const float f=mark.severity;
        const bool graze=mark.kind==WoundKind::Graze,bruise=mark.kind==WoundKind::Bruise;
        const bool puncture=mark.kind==WoundKind::Puncture;
        const float d=mark.zone==Arm?.063f:mark.zone==Head?.094f:mark.zone==Leg?.082f:.156f;
        const float length=puncture?.012f+.014f*f:bruise?.028f+.025f*f:.026f+.056f*f;
        const float half=fminf(length,d*.84f);
        const float span=bruise?.018f+.025f*f:graze?.0028f+.0034f*f:
                         puncture?.007f+.005f*f:.006f+.013f*f;
        const float height=metal?.006f:bruise?.004f+.010f*cap(mark.swelling):.0025f+.006f*f;
        constexpr float positions[Strips+1]={-1,-.76f,-.42f,-.22f,0,.22f,.42f,.76f,1};
        struct Row {V pos[Strips+1]{}; Tint col[Strips+1]{};};
        Row rows[2];
        const float phase=.11f*mark.bone+(mark.right?2.2f:0.f);
        auto add=[&](V a,V b,V c,Tint color){
            const V axis=cross(b-a,c-a);
            if(axis.len()<1.e-10f)return;
            const V axisN=axis*(1.f/axis.len());
            mesh.put(a,axisN,color);mesh.put(b,axisN,color);mesh.put(c,axisN,color);
        };
        for(int i=0;i<=Slices;++i){
            const float x=2.f*i/Slices-1,along=x*half;
            const float shape=cap(1-x*x);
            const float taper=bruise?sqrtf(shape):shape;
            const float ragged=.92f+.08f*sinf(27.f*x+phase);
            const float wander=(bruise?.05f:.18f)*span*sinf(6*x+phase)*shape;
            auto& now=rows[i&1];auto& prev=rows[(i+1)&1];
            for(int j=0;j<=Strips;++j){
                const float v=positions[j],a=fabsf(v);
                const float lateral=wander+v*span*ragged*(.035f+.965f*taper);
                const float curve=(lateral*lateral+.46f*along*along)/(2.2f*d);
                const float lip=cap(1.f-fabsf(a-.42f)*3.6f);
                const float crest=metal?.42f*lip:bruise?(1-a*a):.69f*lip+.1f;
                const float depth=(metal?.007f:.004f)+height*crest*taper-curve;
                now.pos[j]=p+t*along+side*lateral+n*depth;
                const Tint tint=metal?(a<.28f?0x35231f:a<.61f?0xd3a976:0x734c32):
                    bruise?(a<.28f?0x673843:a<.62f?0x8c4549:0xae5b48):
                    graze?(a<.45f?0xb32b27:0x923d31):
                    (a<.26f?0x520913:a<.60f?0xd92a29:0x942121);
                now.col[j]=shade(tint,.86f+.13f*ragged+.16f*lip*cap(.5f+.5f*sinf(i*1.61f+j)));
                if(i&&j){
                    add(prev.pos[j-1],now.pos[j-1],now.pos[j],now.col[j-1]);
                    add(prev.pos[j-1],now.pos[j],prev.pos[j],now.col[j]);
                }
            }
        }
        return true;
    }
};
} // namespace Sand
