#pragma once
#include "ArmorResponse.h"
#include "WoundPaint.h"
#include "ContactDrops.h"
#include "FallingBlade.h"

namespace Sand {

// Triangles are the actual forged section in component-local metres.
// The collision capsule can be well inside the ornamental outer plate.
struct CuirassSurface {
    static constexpr float Travel=.0018f;
    ArmorResponse damage;

    static bool project(const Mesh& rest,WoundMark& mark,Segment spear={}){
        if(!mark.valid()||!mark.serial||mark.zone!=Chest||rest.size%3||
           !std::isfinite(mark.point.len())||!std::isfinite(mark.normal.len())||
           !std::isfinite(mark.relative.len())||mark.normal.len()<.9f||
           !(dot(mark.normal,mark.relative)<0))return false;
        const V n=mark.normal.unit();
        // A capsule can sit centimetres inside the raised outer plate.
        // Prefer where the finite spear actually enters that plate. Reject
        // an unrelated shaft, a withdrawn tip and a back-facing weapon.
        if(mark.kind==WoundKind::Puncture&&mark.action==Thrust&&spear.radius>0&&
           spear.radius<.065f&&(spear.b-mark.point).len()<.14f){
            const V axis=spear.a-spear.b;
            const float length=axis.len();
            if(length>.08f&&length<.85f&&dot(axis.unit(),n)>.40f&&
               cast(rest,mark,spear.b,axis.unit(),-.0001f,fminf(.18f,length)))return true;
        }
        // Backtrack the original contact if a visible edge is unavailable.
        // Limit a glancing scrape so it cannot reach the far shell.
        const V velocity=mark.relative.unit();
        const V slide=velocity-n*dot(n,velocity);
        return cast(rest,mark,mark.point,(n-slide*.52f).unit(),-.055f,.18f);
    }

private:
    static bool cast(const Mesh& rest,WoundMark& mark,V origin,V ray,float best,float limit){
        const V n=mark.normal.unit(),velocity=mark.relative.unit();
        V axis{};
        for(int i=0;i<rest.size;i+=3){
            const V p=rest.data[i].p;
            const V x=rest.data[i+1].p-p,y=rest.data[i+2].p-p;
            const V face=cross(x,y);
            const float det=dot(face,ray);
            if(fabsf(det)<1.e-10f)continue;
            const float lambda=dot(face,p-origin)/det;
            if(lambda<=best||lambda>limit)continue;
            const V q=origin+ray*lambda-p;
            const float u=dot(cross(q,y),ray)/det;
            if(u<-.0001f||u>1.0001f)continue;
            const float v=dot(cross(x,q),ray)/det;
            if(v<-.0001f||u+v>1.0001f)continue;
            const V surface=face*((det<0?-1.f:1.f)/face.len());
            if(dot(surface,n)<.40f||dot(surface,velocity)>=0)continue;
            // Face winding is ambiguous after backtracking the hit ray.
            // Reject the inward lining using the original surface normals.
            const V facing=rest.data[i].n+rest.data[i+1].n+rest.data[i+2].n;
            if(dot(surface,facing)<0)continue;
            if((origin+ray*lambda-mark.point).len()>.18001f)continue;
            best=lambda;
            axis=surface;
        }
        if(axis.len()<.9f)return false;
        V t=mark.relative-axis*dot(axis,mark.relative);
        if(t.len()<.001f)t=mark.tangent-axis*dot(axis,mark.tangent);
        if(t.len()<.001f)t=cross(axis,fabsf(axis.z)<.9f?Up:V{1,0,0});
        mark.point=origin+ray*best;
        mark.normal=axis;
        mark.tangent=t.unit();
        mark.incidence=cap(-dot(axis,velocity));
        return true;
    }

public:
    // Wear lives on the forged vertices. A flat tangent patch can float well
    // above the shoulder curves or slice through the embossed crest. Evaluate
    // each impression once in the same undeformed frame as ArmorResponse.
    static Tint mixColor(Tint base,Tint finish,float amount){
        const float w=cap(amount);
        auto channel=[&](int shift){
            const float a=float((base>>shift)&255),b=float((finish>>shift)&255);
            return unsigned(a+(b-a)*w+.5f)<<shift;
        };
        return channel(16)|channel(8)|channel(0);
    }
    static int imprint(const Mesh& rest,Mesh& bent,const WoundMark& hit,Tint* pigment,int count){
        if(!pigment||!hit.valid()||hit.zone!=Chest||!hit.serial||&rest==&bent||
           rest.size!=bent.size||count!=rest.size||!std::isfinite(hit.point.len())||
           !(hit.normal.len()>.99f&&hit.normal.len()<1.01f)||
           !(hit.tangent.len()>.99f&&hit.tangent.len()<1.01f)||
           !(hit.incidence>=0&&hit.incidence<=1&&hit.severity>=0&&hit.severity<=1&&
             hit.depth>=0&&hit.depth<=1))return 0;
        const V side=cross(hit.normal,hit.tangent);
        if(!(side.len()>.99f))return 0;
        const bool leather=hit.layer==WoundLayer::Leather;
        const bool crush=hit.kind==WoundKind::Bruise,point=hit.kind==WoundKind::Puncture;
        const bool graze=hit.kind==WoundKind::Graze;
        const float load=hit.pressure(),slant=1-hit.incidence;
        const float along=crush?.036f+.032f*load:
                          point?.022f+.014f*load+.014f*slant:.035f+.053f*load;
        const float across=crush?.028f+.023f*load:
                           point?.014f+.010f*load:graze?.007f:.012f+.006f*load;
        const float depth=crush?.046f:.030f;
        const float extent=sq(fmaxf(along,fmaxf(across,depth)));
        int covered=0;
        for(int i=0;i<count;++i){
            const auto& source=rest.data[i];
            auto& color=bent.data[i].color;
            Tint& paint=pigment[i];
            if(paint!=source.color)color=paint;
            const V delta=source.p-hit.point;
            if(dot(delta,delta)>extent||dot(source.n,hit.normal)<0)continue;
            const float x=dot(delta,hit.tangent)/along;
            const float y=dot(delta,side)/across;
            const float z=dot(delta,hit.normal)/depth;
            const float radial=sq(x)+sq(y)+sq(z);
            if(!(radial<1))continue;
            const float r=sqrtf(radial);
            // Flaked finish is strongest on the lip in the motion
            // direction. A uniform light rim reads as a painted circle,
            // especially in shadow. Leave the trailing edge in patina.
            const float edge=crush||point?x:y;
            const float ridgeSide=crush||point?y:x;
            const float scrape=crush?r:point?.54f*r+.46f*(fabsf(x)+fabsf(y)):fabsf(y);
            const float fleck=sinf(16*ridgeSide+5*edge+2*z);
            const float grain=.83f+.17f*sinf(25*ridgeSide-4*edge+fleck);
            const float ridge=sq(cap(1-sq((scrape-.53f-.072f*fleck)/(point?.36f:.29f))));
            const float feather=cap((1-r)*4);
            const float pressure=cap(1-sq(scrape/(point?.50f:.58f)));
            const float shadeIn=(graze?.32f:.83f)*pressure+.15f;
            const float lead=cap(.19f+edge*(1.52f+.28f*slant)+.17f*fleck);
            const float rub=sq(cap(1-sq((ridgeSide-.08f*fleck)/.19f)))*cap(1.4f*edge);
            // Bare facets sit on the advancing rim. Keep the lip and
            // the darker core distinct even under an arm's shadow.
            const float catchLight=(ridge*lead+.34f*rub)*(leather?.59f:1.f);
            // ForgePart stores linear RGB bytes, with material identity in A.
            const bool warm=leather||((source.color>>16)>(source.color&255)*1.2f);
            const Tint bare=leather?0x613014:warm?0xeaa44e:0xe1ded8;
            const Tint dark=leather?0x080301:0x020204;
            const Tint base=mixColor(paint,dark,shadeIn);
            paint=mixColor(paint,mixColor(base,bare,catchLight),feather*grain*(.62f+.38f*load));
            if(paint!=source.color){color=paint;++covered;}
        }
        return covered;
    }

    // A cuirass dent influences at most a 55 mm radius. A hit less than 12 mm
    // from a previous centre merges into that dent. Include the complete
    // triangle for each affected vertex so its lighting normal and the
    // inversion guard match the full ArmorResponse rebuild.
    static bool updateNear(const Mesh& rest,Mesh& previous,const ArmorResponse& next,V contact){
        if(&rest==&previous||rest.size%3||rest.size!=previous.size)return false;
        auto nearby=[&](int i){
            for(int k=0;k<3;++k){
                const V v=rest.data[i+k].p-contact;
                if(dot(v,v)<sq(.068f))return true;
            }
            return false;
        };
        Mesh region,edited;
        for(int i=0;i<rest.size;i+=3)if(nearby(i)){
            for(int k=0;k<3;++k){
                const auto& v=rest.data[i+k];
                region.put(v.p,v.n,v.color);
            }
        }
        if(!next.rebuild(region,edited,Travel))return false;
        int cursor=0;
        for(int i=0;i<rest.size;i+=3)if(nearby(i))
            for(int k=0;k<3;++k)previous.data[i+k]=edited.data[cursor++];
        return true;
    }

    // Always rebuild from the retained, unworn plate. An inverted triangle
    // rejects this strike without replacing the last valid rendered surface.
    bool dent(const Mesh& rest,Mesh& out,const WoundMark& hit,bool retain=false){
        if((hit.kind!=WoundKind::Bruise&&hit.kind!=WoundKind::Puncture)||hit.zone!=Chest)
            return false;
        Contact c;
        c.point=hit.point;c.relative=hit.relative;c.normal=hit.normal;
        c.time=0;c.zone=hit.zone;c.bone=hit.bone;
        ArmorResponse next=damage;
        const auto profile=hit.kind==WoundKind::Puncture?
            ArmorResponse::Profile::Point:ArmorResponse::Profile::Broad;
        if(!next.strike(damage.bout,damage.item,hit.serial,c,hit.pressure(),profile))return false;
        const bool partial=retain&&damage.count>0&&out.size==rest.size&&out.size>0;
        if(!(partial?updateNear(rest,out,next,hit.point):next.rebuild(rest,out,Travel)))return false;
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
        Sand::Mesh Rest,Bent;
        TArray<Sand::Tint> Pigment;
        bool Printed=false;
        Sand::CuirassSurface Surface;
        Sand::WoundMark Raw[Sand::WoundResponse::Capacity]{};
        Sand::WoundMark Seen[Sand::WoundResponse::Capacity]{};
        int32 Count=0;
        void Reset(){
            if(Printed||Surface.damage.count)FCuirassContact::Upload(Part.Get(),Rest);
            Rest.size=Bent.size=0;Pigment.Reset();Printed=false;Part.Reset();Skin.Reset();Count=0;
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

    static bool Fit(FTrack& Track,const FPerformer& Actor,Sand::WoundMark& Mark,
                    const FPerformer* SpearOwner){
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
        // World-to-local normals use the transpose of the component
        // basis. Velocities and tangents below use its inverse instead.
        Local.normal=Metres(Frame.InverseTransformVectorNoScale(
            Source.TransformVectorNoScale(WorldPoint(Mark.normal)))*Scale).unit();
        Local.tangent=Metres(Frame.InverseTransformVector(Source.TransformVectorNoScale(WorldPoint(Mark.tangent)))).unit();
        Local.relative=Metres(Frame.InverseTransformVector(Source.TransformVectorNoScale(WorldPoint(Mark.relative))));
        Sand::Segment Spear{};
        if(SpearOwner&&SpearOwner->Skin&&SpearOwner->Sword&&SpearOwner->Sword->IsVisible()&&
           SpearOwner->Sword->GetAttachParent()==SpearOwner->Skin){
            Sand::FallingBlade::Frame Rig;
            Sand::FallingBlade::weapon(Rig,SpearOwner->Kit,false);
            const auto& Weapon=SpearOwner->Sword->GetComponentTransform();
            const auto LocalPoint=[&](Sand::V P){
                return Metres(Frame.InverseTransformPosition(Weapon.TransformPosition(WorldPoint(P))));
            };
            Spear={LocalPoint(Rig.blade.a),LocalPoint(Rig.blade.b),Rig.blade.radius};
        }
        if(!Sand::CuirassSurface::project(Track.Rest,Local,Spear))return false;
        const bool Plated=Actor.Style>=0?
            (Actor.Kit!=Sand::School::Retiarius&&Actor.Kit!=Sand::School::Slinger):(Actor.Equipment&2)!=0;
        Local.layer=Plated?Sand::WoundLayer::Plate:Sand::WoundLayer::Leather;
        auto& Bent=Track.Bent;
        if(!Track.Surface.dent(Track.Rest,Bent,Local,true)&&Bent.size!=Track.Rest.size&&
           !Track.Surface.damage.rebuild(Track.Rest,Bent,Sand::CuirassSurface::Travel))return false;
        const int32 Painted=Sand::CuirassSurface::imprint(Track.Rest,Bent,Local,
            Track.Pigment.GetData(),Track.Pigment.Num());
        if(!Painted&&!Track.Surface.damage.count)return false;
        Upload(Part,Bent);
        Track.Printed=true;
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
                const Sand::WoundMark& Raw,const FPerformer* Source=nullptr){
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
                    Track.Part=Part;Track.Rest.size=Track.Bent.size=0;Track.Pigment.Reset();
                    const auto* Section=Part->GetProcMeshSection(0);
                    Track.Pigment.Reserve(Section->ProcVertexBuffer.Num());
                    for(const auto& V:Section->ProcVertexBuffer){
                        const FColor C=V.Color;
                        const Sand::Tint Color=(unsigned(C.R)<<16)|(unsigned(C.G)<<8)|C.B;
                        Track.Pigment.Add(Color);
                        Track.Rest.put(Metres(V.Position),Metres(V.Normal*100.),Color);
                    }
                }
            }
            const auto& Attacker=&Victim==&Game.a?Game.b:Game.a;
            const bool Spear=Game.traceMelee&&Source&&Source->Kit==Sand::School::Hoplomachus&&
                Source->Kit==Attacker.school&&!Attacker.gear.weaponBroken&&
                Attacker.swing>0&&Attacker.move==Sand::Thrust&&Mark.kind==Sand::WoundKind::Puncture;
            if(!Fit(Track,Actor,Mark,Spear?Source:nullptr))Mark.layer=Sand::WoundLayer::Exposed;
        }
        Track.Remember(Raw,Mark);
    }
    // A fitted plate already carries the mark in its actual rendered
    // section. Only uncovered sites need a separate bone-local relief.
    static bool Append(Sand::Mesh& Mesh,const Sand::WoundMark& Mark,Sand::V P,Sand::V N,
                       Sand::V Tangent,bool Covered){
        if(Mark.layer==Sand::WoundLayer::Plate||Mark.layer==Sand::WoundLayer::Leather)
            return Mark.valid();
        return Sand::WoundPaint::append(Mesh,Mark,P,N,Tangent,Covered);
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
