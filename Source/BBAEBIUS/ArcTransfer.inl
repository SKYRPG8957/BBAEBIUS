#include "BloodReceiver.h"

// Register the rigid surfaces that are visible in this pose. Transform both
// ends of the flight segment, including the movement of a shield or visor.
struct FArcTransfer {
    using V=Sand::V;
    using Receiver=Sand::BloodReceiver;
    static constexpr int Actors=20,Marks=184,Board=6,Face=7,Upper=8,Parts=9;
    struct FPart {
        TWeakObjectPtr<USceneComponent> Node;
        FTransform World=FTransform::Identity,Previous=FTransform::Identity;
        V Center{};
        float Radius=0;
        int Shape=-1,Serial=0,Frame=-1;
        bool Built=false,Portrait=false,Hidden=false;
        Receiver Geometry;
        void Bind(USceneComponent* Component,const FTransform& Transform,int Stamp,int Number,
                  bool RealHead,bool Invisible){
            const bool Fresh=Node.Get()!=Component||Stamp!=Shape||Portrait!=RealHead;
            if(Fresh){
                Node=Component;Shape=Stamp;Portrait=RealHead;
                Geometry.tris.clear();Geometry.nodes.clear();Built=false;++Serial;
            }
            Hidden=Invisible;
            Previous=Fresh||Frame+1!=Number?Transform:World;
            World=Transform;
            Frame=Number;
            Center=FWornContact::Local(RealHead?Transform.GetLocation():Component->Bounds.Origin);
            Radius=RealHead?.215f:float(Component->Bounds.SphereRadius*.01)+.025f;
            Radius+=FMath::Min(.40f,float((World.GetLocation()-Previous.GetLocation()).Size()*.01));
        }
        bool Broad(V A,V B)const{
            const V R=B-A,D=Center-A;
            const V Offset=D-R*Sand::cap(Sand::dot(R,D)/FMath::Max(1.e-9f,Sand::dot(R,R)));
            return Sand::dot(Offset,Offset)<Radius*Radius;
        }
        void Build(){
            if(Built)return;
            auto& List=Geometry.tris;
            if(Portrait){
                // The player's authored Face section has no separate
                // procedural portrait. Read its bind vertices once in the
                // actual head joint space, never a GPU readback per frame.
                auto* Body=Cast<USkeletalMeshComponent>(Node.Get());
                FSkinImpact::FView Read;
                if(!Body||!Read.Open(Body,false))return;
                const int Bone=Body->GetBoneIndex(TEXT("head"));
                if(Bone<0)return;
                const FTransform Ref(Read.Model->GetComposedRefPoseMatrix(Bone));
                const int Slot=Body->GetMaterialIndex(TEXT("Face"));
                const auto* Indices=Read.LOD->MultiSizeIndexContainer.GetIndexBuffer();
                auto Position=[&](uint32 I){return FWornContact::Local(Ref.InverseTransformPosition(FVector(Read.Bind(I))));};
                for(const auto& S:Read.LOD->RenderSections){
                    if(S.bDisabled||S.MaterialIndex!=Slot||S.BaseIndex>uint32(Indices->Num())||
                       S.NumTriangles>(uint32(Indices->Num())-S.BaseIndex)/3)continue;
                    List.reserve(List.size()+S.NumTriangles);
                    for(uint32 I=S.BaseIndex;I<S.BaseIndex+S.NumTriangles*3;I+=3){
                        const uint32 X=Indices->Get(I),Y=Indices->Get(I+1),Z=Indices->Get(I+2);
                        if(FMath::Max3(X,Y,Z)>=Read.LOD->GetNumVertices())continue;
                        const auto A=Position(X);
                        if(A.z<-.091f||A.z>.181f||A.x<-.045f)continue;
                        List.push_back({A,Position(Y),Position(Z)});
                    }
                }
            }else if(auto* Component=Cast<UProceduralMeshComponent>(Node.Get())){
                const int Num=Shape==100?Component->GetNumSections():1;
                for(int K=0;K<Num;++K){
                    const auto* Section=Component->GetProcMeshSection(K);
                    if(!Section||!Section->bSectionVisible)continue;
                    const auto& I=Section->ProcIndexBuffer;
                    const auto& Vert=Section->ProcVertexBuffer;
                    List.reserve(List.size()+I.Num()/3);
                    auto P=[&](int Index){return FWornContact::Local(Vert[I[Index]].Position);};
                    for(int J=0;J+2<I.Num();J+=3)List.push_back({P(J),P(J+1),P(J+2)});
                }
            }
            Geometry.seal();Built=true;
        }
    } Layers[Actors][Parts];
    struct FPrint {
        Receiver::Mark Stain{};
        int Actor=0,Slot=0,Serial=0;
    } Ink[Marks]{};
    unsigned Bout=0,Hits[Parts]{},OwnerHits[Actors][Parts]{},Write=0;
    int Frame=0,Active=0,Visible=0,Registered=0;
    float Last=0;
    void Begin(const Sand::Game& Game){
        if(Game.boutId!=Bout||Game.roundTime+.0001f<Last){
            Write=0;Bout=Game.boutId;
            for(auto& H:Hits)H=0;
            for(auto& Group:OwnerHits)for(auto& H:Group)H=0;
            for(auto& Mark:Ink)Mark.Stain.strength=0;
            Active=0;
        }
        Registered=0;Visible=0;++Frame;Last=Game.roundTime;
    }
    void Actor(int Id,FPerformer& Body,const Sand::Fighter& F,bool First){
        if(Id<0||Id>=Actors||!IsValid(Body.Skin))return;
        Registered|=1<<Id;
        auto Add=[&](int Slot,UProceduralMeshComponent* C,int Shape,bool Hidden=false){
            if(IsValid(C)&&C->IsRegistered()&&(C->IsVisible()||Hidden))
                Layers[Id][Slot].Bind(C,C->GetComponentTransform(),Shape,Frame,false,Hidden);
        };
        for(int I=0;I<Sand::ArenaWear::Count;++I){
            if(Body.WornStage[I]>=3)continue;
            Add(I,Body.Worn[I].Get(),I==Sand::ArenaWear::Breast&&Body.FieldPlate?100:Body.WornStage[I],First&&I==0);
        }
        Add(Board,Body.Shield,F.gear.shieldBroken?1:0);
        Add(Upper,Body.UpperGuard.Get(),0);
        if(F.headLost)return;
        if(Body.CastHead)Add(Face,Body.CastHead,0,First);
        else Layers[Id][Face].Bind(Body.Skin,Body.Skin->GetSocketTransform(TEXT("head")),0,Frame,true,First);
    }
    void Strike(Sand::ImpactFlow::Arc& Drop,float Dt,int Owner){
        if(Drop.width<.0025f||Drop.age+Dt<=0||Drop.age>=Drop.land)return;
        const auto A=Drop.point(FMath::Max(0.f,Drop.age));
        const auto B=Drop.point(FMath::Min(Drop.land,Drop.age+Dt));
        Sand::SurfaceHit Best;
        int Target=-1,Slot=-1;
        V Ray{};
        for(int I=0;I<Actors;I++){
            if(!(Registered&(1<<I))||(Owner==I&&Drop.age<.072f))continue;
            for(int J=0;J<Parts;J++){
                auto& Sheet=Layers[I][J];
                if(Sheet.Frame!=Frame||!Sheet.Broad(A,B))continue;
                Sheet.Build();
                if(Sheet.Geometry.nodes.empty())continue;
                const V From=FWornContact::Local(Sheet.Previous.InverseTransformPosition(WorldPoint(A)));
                const V To=FWornContact::Local(Sheet.World.InverseTransformPosition(WorldPoint(B)));
                if(Sheet.Geometry.cast(Best,From,To)){Target=I;Slot=J;Ray=To-From;}
            }
        }
        if(Target<0)return;
        auto& Surface=Layers[Target][Slot];
        const V Down=FWornContact::Local(Surface.World.InverseTransformVectorNoScale(FVector(0,0,-100)));
        // Follow the contact angle. Glancing droplets leave a thin line,
        // while a direct splash spreads across the target.
        const float Incidence=FMath::Abs(Sand::dot(Best.normal,Ray.unit()));
        const float Radial=Drop.width*(.72f+.49f*Incidence);
        const float Radius=Slot==Face?FMath::Clamp(Radial*.69f,.0028f,.0095f):
            FMath::Clamp(Radial,.0038f,.027f);
        auto Deposit=[&](const Sand::SurfaceHit& H,float Width){
            auto& Mark=Ink[Write++%Marks];
            Mark.Actor=Target;Mark.Slot=Slot;Mark.Serial=Surface.Serial;
            Surface.Geometry.stamp(Mark.Stain,H,Ray,Down,Width,Write+Drop.tint+47u*Target);
        };
        Deposit(Best,Radius);
        Sand::Dice Noise{(Write+1)*528213u+Drop.tint};
        const V U=Sand::cross(Best.normal,fabsf(Best.normal.z)>.65f?V{0,1,0}:Sand::Up).unit();
        const V W=Sand::cross(U,Best.normal);
        for(int K=0;K<3;++K){
            const auto Angle=Noise.roll()*Sand::Tau;
            V P=Best.point+(U*cosf(Angle)+W*sinf(Angle))*(Radius*(1.1f+Noise.roll()*1.65f));
            Sand::SurfaceHit Spot;
            const auto Hop=Best.normal*.013f;
            if(Surface.Geometry.cast(Spot,P+Hop,P-Hop)&&Sand::dot(Best.normal,Spot.normal)>.40f)
                Deposit(Spot,Radius*(.115f+.19f*Noise.roll()));
        }
        Hits[Slot]++;OwnerHits[Target][Slot]++;
        Drop.width=0;
    }
    void Paint(Sand::Mesh& M,float Dt,float Rain){
        Active=Visible=0;
        for(auto& Mark:Ink){
            if(!Mark.Stain.strength)continue;
            auto& P=Layers[Mark.Actor][Mark.Slot];
            if(P.Frame!=Frame||P.Serial!=Mark.Serial){Mark.Stain.strength=0;continue;}
            Mark.Stain.ageBy(Dt,Rain);
            if(!Mark.Stain.strength)continue;
            ++Active;
            if(P.Hidden)continue;
            ++Visible;
            Mark.Stain.draw(M,[&](V Point){
                return FWornContact::Local(P.World.TransformPosition(WorldPoint(Point)));
            });
        }
    }
};
