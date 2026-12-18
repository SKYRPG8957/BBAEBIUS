#pragma once
#include "WoundResponse.h"
#include "Scene.h"

namespace Sand {
// Bone-local relief. The centre stays at the point of impact. A closed
// contusion compresses centrally and swells around the footprint. A point
// opens a smaller pit with a raised leading edge on oblique entries.
struct WoundPaint {
    static constexpr int Slices=16, Strips=8;
    static bool append(Mesh& mesh,const WoundMark& mark,V p,V normal,V direction,bool metal){
        if(!mark.valid()||!(mark.severity>=0&&mark.severity<=1)||
           !(mark.depth>=0&&mark.depth<=1)||!(mark.incidence>=0&&mark.incidence<=1)||
           !(mark.swelling>=0&&mark.swelling<=1)||
           !std::isfinite(p.len())||!std::isfinite(normal.len())||normal.len()<.02f||
           !std::isfinite(direction.len()))return false;
        const bool leather=mark.layer==WoundLayer::Leather;
        if(mark.layer!=WoundLayer::Automatic)metal=leather||mark.layer==WoundLayer::Plate;
        const V n=normal.unit();
        V t=direction-n*dot(direction,n);
        if(t.len()<.001f)return false;
        t=t.unit();
        const V side=cross(n,t).unit();
        const float f=mark.severity,load=mark.pressure(),slant=1-mark.incidence;
        const bool graze=mark.kind==WoundKind::Graze,bruise=mark.kind==WoundKind::Bruise;
        const bool puncture=mark.kind==WoundKind::Puncture;
        const float d=mark.zone==Arm?.063f:mark.zone==Head?.094f:mark.zone==Leg?.082f:.156f;
        const float length=puncture?.013f+.011f*load+.021f*slant:
                           bruise?.034f+.031f*load+.012f*slant:.026f+.056f*f;
        const float half=fminf(length,d*.84f);
        const float span=bruise?.026f+.025f*load:graze?.0028f+.0034f*f:
                         puncture?.009f+.008f*load:.006f+.013f*f;
        constexpr float positions[Strips+1]={-1,-.76f,-.42f,-.22f,0,.22f,.42f,.76f,1};
        Vertex grid[Slices+1][Strips+1]{};
        const float phase=.11f*mark.bone+(mark.right?2.2f:0.f);
        for(int i=0;i<=Slices;++i){
            const float x=2.f*i/Slices-1,along=x*half;
            const float shape=cap(1-x*x);
            const float taper=(bruise||puncture)?sqrtf(shape):shape;
            const float ragged=.92f+.08f*sinf(27.f*x+phase);
            const float wander=(bruise?.04f:.16f)*span*sinf(6*x+phase)*shape*fabsf(x);
            for(int j=0;j<=Strips;++j){
                const float v=positions[j],a=fabsf(v);
                const float lateral=wander+v*span*ragged*(.035f+.965f*taper);
                const float curve=(lateral*lateral+.46f*along*along)/(2.2f*d);
                const float r=sqrtf(x*x+shape*v*v);
                const float ridge=(bruise||puncture)?sq(cap(1-sq((r-.54f)/.37f))):
                                  cap(1.f-fabsf(a-.42f)*3.6f)*taper;
                const float edge=ridge*(1+slant*x*(puncture?.92f:.51f));
                const float core=cap(1-sq(r/.46f));
                const float band=(bruise||puncture)?r:a;
                float relief=0;
                Tint tint=0;
                if(metal){
                    // A depressed centre catches less light than the rolled rim.
                    relief=.0021f-.0015f*core+(.0016f+.0045f*load)*edge;
                    tint=leather?(band<.26f?0x251718:band<.43f?0x47251b:band<.68f?0x9f5c32:0x63331f):
                         (band<.26f?0x231f21:band<.43f?0x50372b:band<.68f?0xd8ad73:0x785236);
                }else if(bruise){
                    relief=.003f-.0024f*core+(.005f+.009f*mark.swelling+.005f*load)*edge;
                    tint=r<.27f?0x472139:r<.45f?0x743845:r<.66f?0x9c4a48:0xaf604d;
                }else if(puncture){
                    relief=.0027f-.0022f*core+(.003f+.0065f*load)*edge;
                    tint=r<.28f?0x2a070c:r<.47f?0x690d1a:r<.70f?0xc52e30:0x86221f;
                }else{
                    relief=.004f+(.0025f+.006f*f)*(.69f*edge+.1f*taper);
                    tint=graze?(a<.45f?0xb32b27:0x923d31):
                         (a<.26f?0x520913:a<.60f?0xd92a29:0x942121);
                }
                auto& current=grid[i][j];
                current.p=p+t*along+side*lateral+n*(relief-(metal?.32f:1.f)*curve);
                current.color=shade(tint,.86f+.13f*ragged+.16f*ridge*cap(.5f+.5f*sinf(i*1.61f+j)));
            }
        }
        // Share the lighting normal across the fan. Keep the original vertex
        // budget and reject a smoothed normal crossing the steep inner lip.
        for(int i=0;i<=Slices;++i)for(int j=0;j<=Strips;++j){
            const V along=grid[i<Slices?i+1:i][j].p-grid[i?i-1:0][j].p;
            const V across=grid[i][j<Strips?j+1:j].p-grid[i][j?j-1:0].p;
            const V axis=cross(along,across);
            grid[i][j].n=axis.len()>1.e-10f?axis*(1.f/axis.len()):n;
        }
        auto add=[&](const Vertex& a,const Vertex& b,const Vertex& c){
            const V axis=cross(b.p-a.p,c.p-a.p);
            if(axis.len()<1.e-10f)return;
            const V face=axis*(1.f/axis.len());
            auto put=[&](const Vertex& v){
                mesh.put(v.p,dot(face,v.n)>.1f&&dot(n,v.n)>0?v.n:face,v.color);
            };
            put(a);put(b);put(c);
        };
        for(int i=1;i<=Slices;++i)for(int j=1;j<=Strips;++j){
            const auto& prev=grid[i-1];const auto& now=grid[i];
            add(prev[j-1],now[j-1],now[j]);
            add(prev[j-1],now[j],prev[j]);
        }
        return true;
    }
};
} // namespace Sand
