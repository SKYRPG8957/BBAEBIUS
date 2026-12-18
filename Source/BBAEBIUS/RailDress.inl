#pragma once
#include "Harness.h"
#include "RailAct.h"

// Include after Performer.inl. Use the team's panel cutter, yoke and torso
// measurements. No change to the performers, their bones or fighter fittings.
namespace Sand {
struct RailDress {
    // Geometry follows a pooled body. Re-dye its panels for each new seat.
    static constexpr Tint Flax=1,Border=2,Wrap=3,Lining=4,Cord=5,EdgeStitch=6;
    struct Palette {
        Tint colour[7]{};
        explicit Palette(int id){
            const auto o=AudienceSeats::outfit(id);
            const Tint main=AudienceWardrobe::rgb(o.dye),accent=AudienceWardrobe::rgb(o.trim);
            const float sun=.89f+.024f*o.shade;
            colour[Flax]=shade(main,sun);
            colour[Wrap]=shade(accent,sun*1.04f);
            colour[Border]=(o.dye==2||o.dye==5||o.dye==9)?0x572c27:0xcab283;
            colour[Lining]=shade(main,sun*.60f);
            colour[Cord]=(o.tunic%3)?0x563626:0x75372d;
            colour[EdgeStitch]=shade(colour[Cord],1.48f);
        }
        Tint rgb(Tint dye)const{return dye<=EdgeStitch?colour[dye]:dye;}
    };
    unsigned slot;
    float side,build,girth,drop,phase,pleats;
    bool drape,clavi,clasp,shawl;
    static RailDress cut(int id){
        const unsigned i=unsigned(id)%RailAct::Pool;
        Dice d{(i+117u)*2654435761u};
        const float broad=d.roll();
        const bool stole=(i%2==1)&&(i%7!=0);
        return {i,d.roll()<.5f?-1.f:1.f,.988f+.118f*broad,
            .985f+.13f*(.65f*d.roll()+.35f*broad),.314f+.283f*d.roll(),
            d.roll()*Tau,9.f+float(i%5),stole,!stole&&i%3!=2,
            stole||i%4==2,!stole&&i%3!=0};
    }
    // Pelvis coordinates in metres. Folds grow towards an uneven hem. Their
    // vertical phase varies, so they do not read as straight, glued-on pipes.
    V skirt(float a,float t)const{
        const float c=cosf(a),s=sinf(a);
        const float ripple=sinf(pleats*a+phase+.67f*sinf(a*3+1.6f*t))+.29f*cosf(19*a-2*t);
        const float gather=(.005f+.009f*t)*ripple;
        const float rise=.012f*sinf(4*a+phase)+.006f*ripple+.023f*side*s;
        const float ease=sinf(t*1.46f);
        return {.032f-.018f*t+c*(.196f*girth+.084f*ease+gather),
                s*(.239f*girth+.087f*ease+gather),.177f-(.177f+drop-rise)*t};
    }
    V belt(float a,float v)const{
        const float x=cosf(a),y=sinf(a),sag=.008f*sinf(a*2+phase)-.009f*x;
        const float w=.004f*sinf(v*6+.4f*sinf(a*5));
        return {.037f+x*(.217f*girth+.006f*v+w),y*(.263f*girth+.006f*v+w),
                .132f+sag-(slot%3?.061f:.075f)*v};
    }
    static void button(Mesh& m,V p,V n,float radius,Tint tone){
        const int first=m.size;
        n=n.unit();
        m.rod(p-n*.003f,p+n*.004f,radius,radius*.87f,tone,12);
        m.rod(p+n*.003f,p+n*.009f,radius*.56f,radius*.43f,Brass,10);
        for(int j=first;j<m.size;++j)m.data[j].n=m.data[j].n.unit();
    }
    void lower(Mesh& m)const{
        RivalDress::panel(m,44,7,[&](float u,float v){return skirt(Tau*u,v);},Flax);
        RivalDress::panel(m,44,1,[&](float u,float v){
            const float a=Tau*u;
            return skirt(a,.925f+v*.052f)+dir(a)*.003f;
        },slot%3==1?Wrap:Border);
        RivalDress::panel(m,44,1,[&](float u,float v){
            const float a=Tau*u;
            return skirt(a,1)-dir(a)*(.017f*v)+Up*(.008f*v);
        },Lining);
        RivalDress::panel(m,32,4,[&](float u,float v){return belt(Tau*u,v);},Cord);
        for(float row:{.04f,.87f})RivalDress::panel(m,32,1,[&](float u,float v){
            const float a=Tau*u;
            return belt(a,row+.088f*v)+dir(a)*.0024f;
        },EdgeStitch);
        // One end of the sash tucks under the waist. Its loose short tail
        // follows the fabric underneath instead of hanging through the legs.
        const float knot=.32f*side;
        RivalDress::panel(m,6,5,[&](float u,float v){
            const float a=knot+.208f*(u-.5f)+.22f*v*side;
            return skirt(a,.175f+.25f*v)+dir(a)*(.010f+.005f*sinf(5*u+v));
        },slot%3==0?Wrap:Cord);
        button(m,belt(knot,.52f)+dir(knot)*.003f,dir(knot),.021f,slot%3==0?Gold:Brass);
    }
    // Start at the opening and turn over the shoulders. The cut has an open
    // armhole so it never imposes a false sleeve direction on the throw.
    V body(float a,float v)const{
        const float c=cosf(a),s=sinf(a);
        const float ridge=.004f*sinf(13*a+phase-2*v)+.0026f*sinf(8*a+phase+8*v);
        const float flare=(shawl?.070f:drape?.047f:.021f)*sq(s);
        const float t=v*4;
        V p;
        if(t<1.f){
            RivalDress fit{};fit.chest=build;
            p=fit.yoke(a,t)+Up*.356f;
            p.y+=s*flare*t*t;
            p.x+=c*.019f*t;
            p.z+=.016f*t*sq(s);
        }else{
            RivalDress fit{};fit.chest=build;
            const V shoulder=fit.yoke(a,1)+V{c*.019f,s*flare,.356f+.016f*sq(s)};
            const V breast=Harness::chest(a,.68f,.007f);
            if(t<2.f)p=mix(shoulder,breast,t-1);
            else p=Harness::chest(a,.68f*(4-t)*.5f,.007f);
        }
        const float below=cap((t-1.8f)*.52f);
        const float size=1.f+(build-1.f)*cap(t)*(1-below)+(girth-1.f)*below;
        const float tuck=.0042f*sinf(54*v+1.2f*sinf(3*a+phase))*cap((v-.7f)*5);
        return V{p.x*size,p.y*size,p.z}+dir(a)*(ridge*cap(t)+tuck);
    }
    static V lift(float a,float v){
        return (dir(a)+Up*cap((.31f-v)*5)).unit();
    }
    V fold(float a,float t)const{
        // A continuous loop from one shoulder under the opposite arm and
        // back. Loose folds and a dipped centre follow the chest surface.
        const float v=.399f-.305f*side*sinf(a)+.034f*cosf(a)+.205f*t;
        const float w=.022f+.0041f*sinf(10*t+1.23f*cosf(a+phase))+.0013f*sinf(16*t+3*a);
        return body(a,v)+lift(a,v)*w;
    }
    void upper(Mesh& m)const{
        RivalDress::panel(m,40,12,[&](float u,float v){return body(Tau*u,v);},Flax);
        RivalDress::panel(m,40,2,[&](float u,float v){
            const float a=Tau*u;
            return body(a,0)-(dir(a)*.029f+Up*.034f)*v;
        },Lining,true);
        RivalDress::panel(m,40,2,[&](float u,float v){
            const float a=Tau*u;
            return body(a,.002f+.034f*v)+lift(a,0)*(.002f+.002f*sinf(v*Tau*.5f));
        },slot%3==2?Wrap:Border);
        if(clavi)for(float sign:{-1.f,1.f}){
            RivalDress::panel(m,3,12,[&](float u,float v){
                const float a=.69f*sign+(u-.5f)*(slot%4==0?.18f:.093f);
                const float t=.032f+v*.89f;
                return body(a,t)+lift(a,t)*.0047f;
            },Wrap);
        }
        if(shawl){
            RivalDress::panel(m,40,6,[&](float u,float t){
                const float a=Tau*u,v=.055f+(.202f+.069f*side*sinf(a))*t;
                const float roll=.015f+.006f*sinf(13*t+.63f*cosf(3*a));
                return body(a,v)+lift(a,v)*roll;
            },Wrap);
        }
        if(drape){
            RivalDress::panel(m,52,9,[&](float u,float v){return fold(Tau*u,v);},Wrap);
            for(float edge:{.013f,.907f})RivalDress::panel(m,52,1,[&](float u,float v){
                const float a=Tau*u;
                return fold(a,edge+.059f*v)+lift(a,.49f-.305f*side*sinf(a))*.006f;
            },Border);
        }
        if(clasp){
            const float a=side*.773f;
            const V n=lift(a,.218f);
            const V p=drape?fold(a,.42f):body(a,.192f)+n*(shawl?.017f:.003f);
            button(m,p+n*.004f,n,.024f,Gold);
        }
    }
};
} // namespace Sand


// FrontRow already includes Performer and Armory. No new scene components.
// Two pooled cloth pieces and their material stay alive for the actor's lifetime.
#if defined(ENGINE_MAJOR_VERSION)
struct FRailCostume {
    int Seat=INDEX_NONE;
    UProceduralMeshComponent* Parts[2]{};
    TArray<uint8> Regions[2];
    void Dress(FPerformer& Person,int Id){
        if(Seat==Id||!Person.Extra||!Person.Skin)return;
        const Sand::RailDress::Palette Palette(Id);
        if(!Parts[0]){
            auto* Figure=Person.Skin;
            const auto Cut=Sand::RailDress::cut(Id);
            if(Person.CastHead){
                const double H=Sand::RailAct::heightScale(Id);
                Person.CastHead->SetWorldScale3D(FVector(
                    H*(.98+.014*(Cut.slot%4)),H*(.956+.022*((Cut.slot*3)%5)),H*(1.04-.019*(Cut.slot%5))));
            }
            if(auto* Model=Figure->GetSkeletalMeshAsset()){
                for(const TCHAR* Name:{TEXT("Weave"),TEXT("Sash"),TEXT("Shorts")}){
                    const int32 Material=Figure->GetMaterialIndex(Name);
                    if(Material==INDEX_NONE)continue;
                    for(int32 L=0;L<Model->GetLODNum();++L)
                        Figure->ShowMaterialSection(Material,Material,false,L);
                }
            }
            const int32 Trapezius=Figure->GetMaterialIndex(TEXT("Face"));
            const int32 Body=Figure->GetMaterialIndex(TEXT("Skin"));
            if(Trapezius>=0&&Body>=0)Figure->SetMaterial(Trapezius,Figure->GetMaterial(Body));
            Sand::Mesh Fabric;
            for(int Part=0;Part<2;++Part){
                Fabric.size=0;
                if(Part)Cut.upper(Fabric);else Cut.lower(Fabric);
                Regions[Part].Reserve(Fabric.size);
                for(int K=0;K<Fabric.size;++K){
                    auto& Tone=Fabric.data[K].color;
                    Regions[Part].Add(Tone<=Sand::RailDress::EdgeStitch?uint8(Tone):uint8(0));
                    Tone=Palette.rgb(Tone);
                }
                Parts[Part]=ForgePiece(Figure,Part?TEXT("spine_01"):TEXT("pelvis"),Fabric);
            }
        }else{
            // A slot is reused every 28 seats. Keep the metal alpha, all
            // UVs, attachment sockets, geometry and animation unchanged.
            FColor Swatches[7]{};
            for(unsigned J=1;J<=Sand::RailDress::EdgeStitch;++J){
                const auto C=Palette.rgb(J);
                auto Linear=FLinearColor::FromSRGBColor(FColor(C>>16,(C>>8)&255,C&255));
                Linear.A=.03f;Swatches[J]=Linear.ToFColor(false);
            }
            TArray<FVector> Points;
            TArray<FColor> Colours;
            for(int Part=0;Part<2;++Part){
                const auto& Verts=Parts[Part]->GetProcMeshSection(0)->ProcVertexBuffer;
                Points.Reset(Verts.Num());Colours.Reset(Verts.Num());
                for(int K=0;K<Verts.Num();++K){
                    const auto Region=Regions[Part][K];
                    Points.Add(Verts[K].Position);
                    Colours.Add(Region?Swatches[Region]:Verts[K].Color);
                }
                Parts[Part]->UpdateMeshSection(0,Points,TArray<FVector>(),TArray<FVector2D>(),
                    Colours,TArray<FProcMeshTangent>());
            }
        }
        Seat=Id;
    }
};
#endif
