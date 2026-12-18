#pragma once
#include "ArmorResponse.h"
#include "WoundResponse.h"
#include "ContactDrops.h"

namespace Sand {

// Triangles are the actual forged section in component-local metres.
// The collision capsule can be well inside the ornamental outer plate.
struct CuirassSurface {
    static constexpr float Travel=.0018f;
    ArmorResponse damage;

    static bool project(const Mesh& rest,WoundMark& mark){
        if(!mark.valid()||!mark.serial||mark.zone!=Chest||rest.size%3||
           !std::isfinite(mark.point.len())||!std::isfinite(mark.normal.len())||
           !std::isfinite(mark.relative.len())||mark.normal.len()<.9f||
           !(dot(mark.normal,mark.relative)<0))return false;
        const V n=mark.normal.unit();
        // Backtrack the incoming point. Limit the sideways travel of glances
        // so a narrow scrape cannot skip around to the far side of the body.
        const V velocity=mark.relative.unit();
        const V slide=velocity-n*dot(n,velocity);
        const V ray=(n-slide*.52f).unit();
        float best=-.055f;
        V axis{};
        for(int i=0;i<rest.size;i+=3){
            const V p=rest.data[i].p;
            const V x=rest.data[i+1].p-p,y=rest.data[i+2].p-p;
            const V face=cross(x,y);
            const float det=dot(face,ray);
            if(fabsf(det)<1.e-10f)continue;
            const float lambda=dot(face,p-mark.point)/det;
            if(lambda<=best||lambda>.18f)continue;
            const V q=mark.point+ray*lambda-p;
            const float u=dot(cross(q,y),ray)/det;
            if(u<-.0001f||u>1.0001f)continue;
            const float v=dot(cross(x,q),ray)/det;
            if(v<-.0001f||u+v>1.0001f)continue;
            const V surface=face*((det<0?-1.f:1.f)/face.len());
            if(dot(surface,n)<.40f||dot(surface,velocity)>=0)continue;
            best=lambda;
            axis=surface;
        }
        if(axis.len()<.9f)return false;
        V t=mark.relative-axis*dot(axis,mark.relative);
        if(t.len()<.001f)t=mark.tangent-axis*dot(axis,mark.tangent);
        if(t.len()<.001f)t=cross(axis,fabsf(axis.z)<.9f?Up:V{1,0,0});
        mark.point=mark.point+ray*best;
        mark.normal=axis;
        mark.tangent=t.unit();
        mark.incidence=cap(-dot(axis,velocity));
        return true;
    }

    // Always rebuild from the retained, unworn plate. An inverted triangle
    // rejects this strike without replacing the last valid rendered surface.
    bool dent(const Mesh& rest,Mesh& out,const WoundMark& hit){
        if((hit.kind!=WoundKind::Bruise&&hit.kind!=WoundKind::Puncture)||hit.zone!=Chest)
            return false;
        Contact c;
        c.point=hit.point;c.relative=hit.relative;c.normal=hit.normal;
        c.time=0;c.zone=hit.zone;c.bone=hit.bone;
        ArmorResponse next=damage;
        if(!next.strike(damage.bout,damage.item,hit.serial,c,hit.pressure())||
           !next.rebuild(rest,out,Travel))return false;
        damage=next;
        return true;
    }
};
} // namespace Sand

#if defined(WITH_ENGINE) && WITH_ENGINE
// A single cache belongs to the arena. Never edit the skeletal asset,
// collision geometry, bleed outlet or the gameplay contact.
struct FCuirassContact {
    static Sand::V Metres(FVector P){
        return {float(P.X*.01),float(P.Y*.01),float(P.Z*.01)};
    }
    static int32 Owner(const Sand::Game& Game,const Sand::Fighter& Victim){
        if(&Victim==&Game.a)return 0;
        return Victim.slot>=0&&Victim.slot<Sand::ContactDrops::Owners-1&&
               Game.bySlot(Victim.slot)==&Victim?Victim.slot+1:INDEX_NONE;
    }
    static UProceduralMeshComponent* Find(const FPerformer& Actor){
        // Harness::cuirass and a narrow belt share a socket. Only the
        // larger base section at the socket origin is the fitted shell.
        UProceduralMeshComponent* Best=nullptr;
        int32 Size=0;
        for(auto Child:Actor.Skin->GetAttachChildren()){
            auto* Item=Cast<UProceduralMeshComponent>(Child);
            if(!Item||!Item->IsVisible()||Item->GetAttachSocketName()!=TEXT("spine_01")||
               FMath::Abs(Item->GetRelativeLocation().Z)>6)continue;
            const auto* Section=Item->GetProcMeshSection(0);
            if(!Section||!Section->bSectionVisible||Section->bEnableCollision)continue;
            const int32 Num=Section->ProcVertexBuffer.Num();
            if(Num>Size&&Num<=160000&&Num%3==0&&Num==Section->ProcIndexBuffer.Num()){
                Size=Num;Best=Item;
            }
        }
        return Best;
    }
    static void Upload(UProceduralMeshComponent* Part,const Sand::Mesh& Mesh){
        if(!Part||!Part->IsRegistered())return;
        const auto* Section=Part->GetProcMeshSection(0);
        if(!Section||Mesh.size!=Section->ProcVertexBuffer.Num())return;
        TArray<FVector> Positions,Normals;
        TArray<FColor> Colors;
        Positions.Reserve(Mesh.size);Normals.Reserve(Mesh.size);Colors.Reserve(Mesh.size);
        for(int32 I=0;I<Mesh.size;++I){
            const auto& V=Mesh.data[I];
            Positions.Add(WorldPoint(V.p));Normals.Add(WorldPoint(V.n)*.01);
            Colors.Emplace(uint8(V.color>>16),uint8(V.color>>8),uint8(V.color),
                           Section->ProcVertexBuffer[I].Color.A);
        }
        // Vertex order, material alpha, UVs and tangents belong to ForgePart.
        Part->UpdateMeshSection(0,Positions,Normals,TArray<FVector2D>(),Colors,TArray<FProcMeshTangent>());
    }
    struct FTrack {
        TWeakObjectPtr<USkeletalMeshComponent> Skin;
        TWeakObjectPtr<UProceduralMeshComponent> Part;
        Sand::Mesh Rest;
        Sand::CuirassSurface Surface;
        Sand::WoundMark Raw[Sand::WoundResponse::Capacity]{};
        Sand::WoundMark Seen[Sand::WoundResponse::Capacity]{};
        int32 Count=0;
        void Reset(){
            if(Surface.damage.count)FCuirassContact::Upload(Part.Get(),Rest);
            Rest.size=0;Part.Reset();Skin.Reset();Count=0;
            Surface.damage=Sand::ArmorResponse{};
        }
        void Remember(const Sand::WoundMark& Original,const Sand::WoundMark& Corrected){
            // Reopen the same entry as WoundResponse, even after more than
            // twelve repeat hits. Other, older marks then keep their anchors.
            int32 Last=INDEX_NONE;
            float Closest=.045f;
            for(int32 I=0;Original.reopened&&I<Count;++I){
                const auto& Old=Raw[I];
                if(Old.zone!=Original.zone||Old.bone!=Original.bone||Old.right!=Original.right||
                   Old.foot!=Original.foot||Sand::dot(Old.normal,Original.normal)<.5f)continue;
                const float Distance=(Old.point-Original.point).len();
                if(Distance<Closest){Last=I;Closest=Distance;}
            }
            if(Last==INDEX_NONE){
                if(Count<Sand::WoundResponse::Capacity)++Count;
                Last=Count-1;
            }
            for(int32 I=Last;I>0;--I){Raw[I]=Raw[I-1];Seen[I]=Seen[I-1];}
            Raw[0]=Original;Seen[0]=Corrected;
        }
    } Tracks[Sand::ContactDrops::Owners];
    void Reset(){for(auto& Track:Tracks)Track.Reset();}

    static bool Fit(FTrack& Track,const FPerformer& Actor,Sand::WoundMark& Mark){
        auto* Part=Track.Part.Get();
        if(!Part||Mark.bone<1||Mark.bone>=Actor.Skin->GetNumBones())return false;
        const FName Anchor=Part->GetAttachSocketName();
        const int32 Spine=Actor.Skin->GetBoneIndex(Anchor);
        if(Spine<1)return false;
        const auto Source=Actor.Skin->GetSocketTransform(Actor.Skin->GetBoneName(Mark.bone));
        const auto Target=Actor.Skin->GetSocketTransform(Anchor);
        const auto Frame=Part->GetComponentTransform();
        const FVector Scale=Frame.GetScale3D();
        if(Scale.GetAbsMin()<.001)return false;
        Sand::WoundMark Local=Mark;
        Local.point=Metres(Frame.InverseTransformPosition(Source.TransformPositionNoScale(WorldPoint(Mark.point))));
        Local.normal=Metres(Frame.InverseTransformVector(Source.TransformVectorNoScale(WorldPoint(Mark.normal)))).unit();
        Local.tangent=Metres(Frame.InverseTransformVector(Source.TransformVectorNoScale(WorldPoint(Mark.tangent)))).unit();
        Local.relative=Metres(Frame.InverseTransformVector(Source.TransformVectorNoScale(WorldPoint(Mark.relative))));
        if(!Sand::CuirassSurface::project(Track.Rest,Local))return false;
        const bool Plated=Actor.Style>=0?
            (Actor.Kit!=Sand::School::Retiarius&&Actor.Kit!=Sand::School::Slinger):(Actor.Equipment&2)!=0;
        Local.layer=Plated?Sand::WoundLayer::Plate:Sand::WoundLayer::Leather;
        Sand::Mesh Bent;
        if(Track.Surface.dent(Track.Rest,Bent,Local))Upload(Part,Bent);
        const auto Wear=Track.Surface.damage.sample(Local.point,Sand::CuirassSurface::Travel);
        Mark.point=Metres(Target.InverseTransformPositionNoScale(
            Frame.TransformPosition(WorldPoint(Local.point+Wear.offset))));
        // Inverse-transpose for the nonuniform scale in DressRival.
        Mark.normal=Metres(Target.InverseTransformVectorNoScale(
            Frame.TransformVectorNoScale(WorldPoint(Local.normal)/Scale))).unit();
        Mark.tangent=Metres(Target.InverseTransformVectorNoScale(
            Frame.TransformVector(WorldPoint(Local.tangent)))).unit();
        Mark.bone=Spine;Mark.layer=Local.layer;Mark.incidence=Local.incidence;
        return true;
    }
    void Strike(const Sand::Game& Game,const FPerformer& Actor,const Sand::Fighter& Victim,
                const Sand::WoundMark& Raw){
        const int32 Index=Owner(Game,Victim);
        if(Index==INDEX_NONE||!Actor.Skin||!Raw.valid()||!Raw.serial||
           !Sand::Game::fallPartPresent(Victim,Raw.zone,Raw.right,Raw.foot))return;
        auto& Track=Tracks[Index];
        if(Track.Skin.Get()!=Actor.Skin||Track.Surface.damage.bout!=Game.boutId){
            Track.Reset();Track.Skin=Actor.Skin;
            Track.Surface.damage.equip(Game.boutId,unsigned(Index+1),Sand::ArmorPart::Cuirass);
        }
        auto Mark=Raw.resolved(Victim);
        if(Mark.zone==Sand::Chest){
            if(!Track.Part.IsValid()){
                if(auto* Part=Find(Actor)){
                    Track.Part=Part;Track.Rest.size=0;
                    const auto* Section=Part->GetProcMeshSection(0);
                    for(const auto& V:Section->ProcVertexBuffer){
                        const FColor C=V.Color;
                        Track.Rest.put(Metres(V.Position),Metres(V.Normal*100.),
                                       (unsigned(C.R)<<16)|(unsigned(C.G)<<8)|C.B);
                    }
                }
            }
            if(!Fit(Track,Actor,Mark))Mark.layer=Sand::WoundLayer::Exposed;
        }
        Track.Remember(Raw,Mark);
    }
    Sand::WoundMark View(const Sand::Game& Game,const FPerformer& Actor,const Sand::Fighter& Victim,
                         const Sand::WoundMark& Raw)const{
        const int32 Index=Owner(Game,Victim);
        if(Index==INDEX_NONE)return Raw;
        const auto& Track=Tracks[Index];
        if(Track.Skin.Get()==Actor.Skin&&Track.Surface.damage.bout==Game.boutId){
            for(int32 I=0;I<Track.Count;++I)
                if(Track.Seen[I].serial==Raw.serial)return Track.Seen[I];
        }
        return Raw;
    }
};
#endif
