#include "SpectatorFocus.h"
#include "RailAct.h"
#include "RailDress.inl"
#include <optional>

// Recycle the nearest seats as the player moves around the rail.
struct FFrontRow {
    static constexpr int Count=Sand::RailAct::Pool;
    FPerformer People[Count];
    std::optional<Sand::SpectatorFocus> Focus[Count];
    int SeatIds[Count]{};
    unsigned Bout=0;
    // One stone throw or two front-row bouquets use synchronous wrists.
    // Solve over the fresh team take before submitting the skin.
    Sand::RailAct::Response Responses[Count]{};
    bool Controlled[Count]{};
    int ThrowSeat=-1;
    float PalmErrorCm=-1;
    int StoneTarget=-1;
    float GripErrorCm=-1;
    void Control(int I,USkeletalMeshComponent* Figure,bool Enable){
        if(Controlled[I]==Enable)return;
        Controlled[I]=Enable;
        Figure->SetComponentTickEnabled(!Enable);
        Figure->SetComponentSpaceTransformsDoubleBuffering(!Enable);
        Figure->SetForcedLOD(Enable?1:Figure->GetSkeletalMeshAsset()->GetLODNum());
        if(!Enable)Figure->SetMorphTarget(TEXT("ClaspR"),0);
    }
    void Throw(USkeletalMeshComponent* Figure,const Sand::RailAct::Pose& Motion,int Id){
        using Act=Sand::RailAct;
        GripErrorCm=-1;
        Figure->SetMorphTarget(TEXT("ClaspR"),Motion.grip);
        Figure->TickAnimation(0.f,false);
        Figure->RefreshBoneTransforms();
        auto& Bones=Figure->GetEditableComponentSpaceTransforms();
        const auto& Rig=Figure->GetSkeletalMeshAsset()->GetRefSkeleton();
        const int Spine=Figure->GetBoneIndex(TEXT("spine_01"));
        const int Arm[2][3]={
            {Figure->GetBoneIndex(TEXT("upperarm_r")),Figure->GetBoneIndex(TEXT("lowerarm_r")),Figure->GetBoneIndex(TEXT("hand_r"))},
            {Figure->GetBoneIndex(TEXT("upperarm_l")),Figure->GetBoneIndex(TEXT("lowerarm_l")),Figure->GetBoneIndex(TEXT("hand_l"))}
        };
        if(!Bones.IsValidIndex(Spine)||Bones.Num()!=Rig.GetNum())return;
        for(const auto& Side:Arm)for(int Joint:Side)if(!Bones.IsValidIndex(Joint))return;
        const auto Previous=Bones;
        const FQuat Coil=FQuat(FVector::UpVector,Motion.turn)*FQuat(FVector::RightVector,Motion.lean);
        Bones[Spine].SetRotation((Coil*Bones[Spine].GetRotation()).GetNormalized());
        // Preserve every authored child transform through the chest twist,
        // then propagate the corrected wrist into the fingers below it.
        auto Descend=[&](int Index){
            const int Parent=Rig.GetParentIndex(Index);
            if(Parent>=Spine)Bones[Index]=Previous[Index].GetRelativeTransform(Previous[Parent])*Bones[Parent];
        };
        for(int Index=Spine+1;Index<Bones.Num();++Index)Descend(Index);
        const auto& Frame=Figure->GetComponentTransform();
        const FVector Palm(1.3,-4.4,-7.3); // same local grip as CastMotion's seal
        const FQuat Grip(FVector::RightVector,-UE_DOUBLE_PI*.5-.36*Motion.cock);
        const auto ToMetres=[](const FVector& V){return Sand::V{float(V.X*.01),float(V.Y*.01),float(V.Z*.01)};};
        for(int Side=0;Side<2;++Side){
            auto& Upper=Bones[Arm[Side][0]];
            auto& Lower=Bones[Arm[Side][1]];
            auto& Hand=Bones[Arm[Side][2]];
            const FVector A=Upper.GetLocation(),B=Lower.GetLocation(),C=Hand.GetLocation();
            FVector Goal=Frame.InverseTransformPosition(WorldPoint(Side?Motion.brace:Motion.centre));
            if(!Side)Goal-=Grip.RotateVector(Palm);
            const Sand::V Pole=Side?Sand::V{-.38f,-.51f,-1}:Sand::V{-.52f,.45f,-.57f};
            const auto Chain=Act::reach(ToMetres(A),ToMetres(B),ToMetres(C),ToMetres(Goal),Pole,Motion.influence);
            if(!Chain.valid)return;
            const FVector End=WorldPoint(Chain.wrist);
            const FVector Elbow=WorldPoint(Chain.elbow);
            const auto Fore=FQuat::FindBetweenVectors(C-B,End-Elbow);
            Upper.SetRotation((FQuat::FindBetweenVectors(B-A,Elbow-A)*Upper.GetRotation()).GetNormalized());
            Lower.SetRotation((Fore*Lower.GetRotation()).GetNormalized());
            Lower.SetLocation(Elbow);
            const auto Original=(Fore*Hand.GetRotation()).GetNormalized();
            Hand.SetRotation(Side?Original:FQuat::Slerp(Original,Grip,double(Motion.influence)).GetNormalized());
            Hand.SetLocation(End);
            if(!Side){
                const auto Actual=Frame.TransformPosition(Hand.TransformPosition(Palm));
                GripErrorCm=float((Actual-WorldPoint(Motion.centre)).Size());
                if(StoneTarget==Id){
                    PalmErrorCm=GripErrorCm;
                    ThrowSeat=Id;
                }
            }
        }
        for(int Index=Spine+1;Index<Bones.Num();++Index){
            bool Fixed=false;
            for(const auto& Side:Arm)for(int Joint:Side)Fixed|=Index==Joint;
            if(!Fixed)Descend(Index);
        }
        Figure->UpdateChildTransforms();
        Figure->UpdateBounds();
        Figure->MarkRenderDynamicDataDirty();
    }


    FRailCostume Costumes[Count];
    void Update(UWorld* World,const Sand::Game& G,const Sand::Spectacle& S,float Clock,bool Title){
        using namespace Sand;
        ThrowSeat=-1;PalmErrorCm=-1;
        const auto& Act=S.stones.act;
        const int Selected=Act.slot>=0?Act.shot.seat:-1;
        StoneTarget=Selected;
        const bool Active=!Title&&G.field&&G.a.p.len()>90;
        using Seats=AudienceSeats;
        static_assert(Seats::Front%Count==0);
        if(Bout!=G.boutId){
            Bout=G.boutId;
            for(auto& SeatFocus:Focus)SeatFocus.reset();
            for(auto& Reaction:Responses)Reaction={};
        }
        const auto Runner=[](const Fighter& F){
            const float Height=F.prone()?.44f:F.mounted?2.27f:1.32f;
            return SpectatorFocus::Runner{F.p+Up*Height,F.stride*F.speed};
        };
        const auto A=Runner(G.a),B=Runner(G.b);
        float Angle=atan2f(G.a.p.y,G.a.p.x);
        int Center=FMath::RoundToInt(Angle*Seats::Front/Tau);
        if(Selected>=0){
            // Keep the actor in the existing 28-slot pool, even at a gate.
            int NearSeat=Selected;
            if(NearSeat-Center>Seats::Front/2)NearSeat-=Seats::Front;
            if(NearSeat-Center< -Seats::Front/2)NearSeat+=Seats::Front;
            Center=FMath::Clamp(Center,NearSeat-Count/2+1,NearSeat+Count/2);
        }
        for(int Seat=Center-Count/2;Seat<Center+Count/2;++Seat){
            const int Id=(Seat+Seats::Front)%Seats::Front;
            const int I=Id%Count;
            auto& Cast=People[I];
            if(!Active||!Seats::open(Id)){
                Focus[I].reset();Responses[I]={};
                if(Cast.Skin){
                    Control(I,Cast.Skin,false);
                    Cast.Skin->GetOwner()->SetActorHiddenInGame(true);
                    Cast.Skin->SetComponentTickEnabled(false);
                }
                continue;
            }
            auto& Clothes=Costumes[I];
            if(!Cast.Skin){
                Cast.Extra=true;
                const int Portrait=RailAct::style(Id);
                Cast.Init(World,10+Portrait);
                Cast.Skin->SetWorldScale3D(FVector(RailAct::heightScale(Id)));
                Cast.Skin->HideBoneByName("head",PBO_None);
                Cast.CastHead=FPortrait::For((5*Portrait+3)%6).Spawn(Cast.Skin);
                // Absolute head scale survives HideBoneByName. Fit it back
                // to the individual actor rather than using one head size.
                if(Cast.CastHead)Cast.CastHead->SetWorldScale3D(FVector(RailAct::heightScale(Id)));
            }
            auto* Figure=Cast.Skin;
            Clothes.Dress(Cast,Id);
            Figure->GetOwner()->SetActorHiddenInGame(false);
            const auto Bouquet=Selected<0?S.bouquetPose(Id):RailAct::Pose{};
            const bool Throwing=Id==Selected||Bouquet.influence>.001f;
            Control(I,Figure,Throwing);
            Figure->SetComponentTickEnabled(!Throwing);
            const float Theta=Seats::angle(Id);
            const V Radial=dir(Theta),Place=Radial*Seats::Rail+Up*Seats::Floor;
            if(!Focus[I]||SeatIds[I]!=Id){
                const float Height=1.62f*RailAct::heightScale(Id);
                Focus[I].emplace(SpectatorFocus::Seat{Place+Up*Height,Radial*(-1)},unsigned(Id));
                SeatIds[I]=Id;
            }
            const auto& Look=Focus[I]->step(S.frameDt,A,B);
            const auto Level=S.wave.at(Seats::sector(Theta),0).level;
            const auto Action=Responses[I].step(Id,Clock,S.frameDt,cap(Level[CrowdWave::Cheer]*1.5f),
                cap(Level[CrowdWave::Boo]*1.24f),Selected,Act.age);
            const auto Movement=Id==Selected?Act.pose():Bouquet;
            const float T=Action.beat;
            const float Joy=Action.joy,Anger=Action.jeer;
            const float Toss=fmaxf(S.salute.lift(Id),Level[CrowdWave::Flowers]*(.44f+.12f*Action.clip));
            const float Rise=Level[CrowdWave::Rise];
            FRotator Body=WorldPoint(Radial*(-1)).Rotation();
            const float Posture=Look.torsoYaw*(1-Movement.influence)+Action.glance*.31f;
            Body.Yaw+=FMath::RadiansToDegrees(Posture);
            Figure->SetWorldLocationAndRotation(WorldPoint(Place),Body);
            if(Cast.CastHead)Cast.CastHead->SetRelativeRotation(FRotator(
                FMath::RadiansToDegrees(Look.headPitch-.19f*Action.flinch+Movement.lean*.54f),
                FMath::RadiansToDegrees(Look.headYaw+Action.glance-Movement.turn*.70f),
                FMath::RadiansToDegrees(.096f*Action.glance)));
            auto* P=Cast.Pose;
            P->At=fmodf(T,P->Takes[0]->GetPlayLength());
            P->Crowd=1;
            P->Drag=sinf(T*6.7f);
            P->Lean=fmaxf(Action.lean,fmaxf(Toss,.72f*Rise));
            P->Labor=cap(Anger*(.69f+.31f*cosf(T*4.3f))+.67f*Action.flinch);
            P->Flinch=cap(.3f+.27f*sinf(T)+.6f*Rise+Action.flinch);
            P->Beat=T;
            P->Cue=PerformanceCue::spectator(Action.clip,T,fmaxf(Joy,.48f*Action.lean),Anger);
            if(Throwing)Throw(Figure,Movement,Id);
#if !UE_BUILD_SHIPPING
            if(Throwing&&Selected<0&&S.frameDt>0){
                static const bool CheckPetals=FParse::Param(FCommandLine::Get(),TEXT("ArenaStandEncore"));
                if(CheckPetals)for(const auto& H:S.hands)if(H.seat==Id&&H.slot>=0){
                    const auto& Flower=S.flowers.at(H.slot);
                    if(Flower.active&&!Flower.age)
                        UE_LOG(LogTemp,Display,TEXT("STAND_PETAL_RELEASE seat=%d slot=%d error_cm=%.3f"),Id,H.slot,GripErrorCm);
                }
            }
#endif
        }
    }
};
