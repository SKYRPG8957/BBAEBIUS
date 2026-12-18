// Include after Armory.inl. One instance per principal performer, updated on
// the game thread once the current equipment and the contract set are posed.
#include "CourtPerformance.h"
#include "CourtDress.h"

namespace Sand::Court {
// SculptFaces.py projects 478 landmarks plus 29 forehead points and then
// closes the skull with rings. Their original scalp UVs cross the eyes and
// mouth in a single triangle at the jaw. Unwrap the lower rings down into
// the same portrait's neck. Work in the 3 x 2 atlas, not screen space.
struct RoyalAtlas {
    static constexpr int Front=478+29;
    float centre,span,chinV,chinZ,chinX;
    RoyalAtlas(V left,V right,V chin,V point)
        :centre(.5f*(left.x+right.x)),span(right.x-left.x),chinV(chin.y),chinZ(point.z),chinX(point.x){}
    V head(int i,V p,V source)const{
        if(i<Front||p.z>=.023f)return source;
        const float side=cap(p.y/.065f,-1.f,1.f);
        const float projected=chinV+(chinZ-p.z)*(1.5f*span/.1635f);
        // Distance behind the jaw in the portrait's bind frame. Advancing
        // V here gives each rear ring a new strip of skin instead of pulling
        // a single texel from the chin to the ear.
        const float depth=cap((chinX-10.8f*sq(p.y)-p.x)/.057f);
        const float under=chinV+1.5f*span*(.083f*depth-.182f*sq(side));
        const float weight=CourtAct::Portrait::ramp((.023f-p.z)/.039f);
        const float lower=CourtAct::Portrait::ramp((-.012f-p.z)/.029f);
        const V skin={centre-.38f*span*side,projected+(under-projected)*lower,0};
        return mix(source,skin,weight);
    }
    static float jawWeight(int row){
        // First ring inside the jaw, first visible row, then six intervals.
        const float rows=Throat::Rows*.5f;
        return .97f*cap((1+rows-row)/rows);
    }
    template<class Vec> static Vec shade(Vec jaw,Vec radial,Vec geometric,float w){
        // When bowing the jaw points down and the throat can face up.
        // Blending through a radial control keeps the interpolant away
        // from a zero vector even for almost opposite normals.
        const float t=1-w;
        return jaw*(w*w)+radial*(2*w*t)+geometric*(t*t);
    }
    V neck(V pinned,V axis,float t)const{
        // Leave a filtering margin both at the edge of the neck and at the
        // bottom of the image. The back half returns around the same patch.
        const V base={centre-.39f*span*axis.y,.990f-.004f*axis.x,0};
        return mix(pinned,base,t);
    }
};
} // namespace Sand::Court

#ifndef BBAEBIUS_COURT_SKIN_ONLY
struct FCourtPerformance {
    TWeakObjectPtr<USkeletalMeshComponent> Body;
    TWeakObjectPtr<UProceduralMeshComponent> PortraitMesh;
    TWeakObjectPtr<UProceduralMeshComponent> RoyalHead;
    Sand::Court::Throat Neck;
    TArray<FVector> NeckPoints,NeckNormals;
    TArray<FVector2D> HeadUV,NeckUV;
    Sand::CourtAct::Expression Expression;
    TArray<float> JawWeights;
    TArray<FVector> Points,Normals,NormalDelta;
    float LastJaw=-1;
    bool SwordFitted=false,ShieldFitted=false;

    static Sand::V Metres(const FVector& P){
        return {float(P.X*.01),float(P.Y*.01),float(P.Z*.01)};
    }

    // Only correct a held component once. Never re-parent a dropped weapon,
    // move the attack trajectory, or accumulate a world-space offset.
    static bool FitHand(USkeletalMeshComponent* Skin,UProceduralMeshComponent* Item,bool Left){
        if(!Item||!Item->IsVisible()||Item->GetAttachParent()!=Skin)return false;
        const FName Upper=Left?TEXT("upperarm_l"):TEXT("upperarm_r");
        const FName Lower=Left?TEXT("lowerarm_l"):TEXT("lowerarm_r");
        const FName Hand=Left?TEXT("hand_l"):TEXT("hand_r");
        if(Item->GetAttachSocketName()!=Hand||Skin->GetBoneIndex(Hand)==INDEX_NONE||
           Skin->GetBoneIndex(Upper)==INDEX_NONE||Skin->GetBoneIndex(Lower)==INDEX_NONE)return false;
        const auto Wrist=Skin->GetSocketTransform(Hand,RTS_Component);
        Sand::WeaponGrip::Arm Arm{};
        Arm.shoulder=Metres(Skin->GetSocketTransform(Upper,RTS_Component).GetLocation());
        Arm.elbow=Metres(Skin->GetSocketTransform(Lower,RTS_Component).GetLocation());
        Arm.wrist=Metres(Wrist.GetLocation());
        Arm.palmOffset=Metres(Wrist.TransformVectorNoScale(WorldPoint(Sand::CourtAct::palm(Left))));
        const FVector Axis=Left?FVector::RightVector:FVector::UpVector;
        const FVector LocalAxis=Item->GetRelativeRotation().RotateVector(Axis);
        const auto Result=Sand::CourtAct::grip(Arm,Metres(Wrist.TransformPosition(Item->GetRelativeLocation())),
            Metres(Wrist.TransformVectorNoScale(LocalAxis)*100.),Left);
        if(!Result.accepted)return false;
        Item->SetRelativeLocation(Wrist.InverseTransformPosition(WorldPoint(Result.origin)));
#if !UE_BUILD_SHIPPING
        if(FParse::Param(FCommandLine::Get(),TEXT("ArenaTeamTest")))
            UE_LOG(LogTemp,Display,TEXT("COURT_GRIP hand=%s residual_mm=%.3f"),*Hand.ToString(),double(Result.remaining)*1000.);
#endif
        return true;
    }

    static Sand::V AtlasPoint(FVector2D UV){
        return {float(UV.X),float(UV.Y),0};
    }

    static Sand::Court::RoyalAtlas RoyalChart(const FPortrait& Rest){
        return {AtlasPoint(Rest.Tex[234]),AtlasPoint(Rest.Tex[454]),
            AtlasPoint(Rest.Tex[152]),Metres(Rest.Points[152])};
    }

    // Cache immutable UVs per royal portrait, separate from FPortrait::For.
    // A combat opponent can share style 5 but not the king's fitted collar.
    void BindRoyalSkin(FPerformer& Actor,const FPortrait& Rest){
        const auto Chart=RoyalChart(Rest);
        HeadUV=Rest.Tex;
        for(int I=Sand::Court::RoyalAtlas::Front;I<HeadUV.Num();++I){
            const auto UV=Chart.head(I,Metres(Rest.Points[I]),AtlasPoint(Rest.Tex[I]));
            HeadUV[I]=FVector2D(UV.x,UV.y);
        }
        // The underlying actor also has shoulder vertices in the Face slot.
        // Keep them filled with the king's body material through every nod.
        const int32 FaceSlot=Actor.Skin->GetMaterialIndex(TEXT("Face"));
        const int32 BodySlot=Actor.Skin->GetMaterialIndex(TEXT("Skin"));
        if(FaceSlot!=INDEX_NONE&&BodySlot!=INDEX_NONE)
            if(auto* Surface=Actor.Skin->GetMaterial(BodySlot))Actor.Skin->SetMaterial(FaceSlot,Surface);
    }

    void ProjectedJaw(FPerformer& Actor,const Sand::FacePose& Pose){
        auto* Head=Actor.CastHead;
        if(!Head||Actor.Style<0)return;
        const auto& Rest=FPortrait::For(Actor.Style);
        if(PortraitMesh.Get()!=Head){
            const auto* Section=Head->GetProcMeshSection(0);
            if(!Section||Rest.Points.Num()<478||Section->ProcVertexBuffer.Num()!=Rest.Points.Num())return;
            const auto& Source=Rest.Points;
            const Sand::CourtAct::Portrait Shape{float((Source[13].Z+Source[14].Z)*.005),float(Source[152].Z*.01)};
            if(!Shape.valid())return;
            Points=Source;
            JawWeights.SetNumUninitialized(Source.Num());
            Normals=Rest.Normals;
            NormalDelta.SetNumUninitialized(Source.Num());
            for(int32 I=0;I<Source.Num();++I){
                const auto P=Metres(Source[I]);
                JawWeights[I]=Shape.weight(P);
                const auto N=Metres(Rest.Normals[I]*100.);
                NormalDelta[I]=WorldPoint(Shape.normalDelta(P,N))*.01;
            }
            HeadUV.Reset();
            if(Actor.Style==5&&(Actor.Equipment&8))BindRoyalSkin(Actor,Rest);
            LastJaw=-1;
            PortraitMesh=Head;
        }
        if(FMath::Abs(LastJaw-Pose.jawOpen)<.004f)return;
        LastJaw=Pose.jawOpen;
        for(int32 I=0;I<Points.Num();++I){
            if(JawWeights[I]<=0)continue;
            Points[I]=Rest.Points[I]+WorldPoint(Sand::CourtAct::Portrait::offset(JawWeights[I],Pose));
            Normals[I]=(Rest.Normals[I]+NormalDelta[I]*double(LastJaw)).GetSafeNormal();
        }
        // Reuse the existing material, indices, UVs and component. The crown
        // stays attached to the head and does not inherit a jaw transform.
        Head->UpdateMeshSection(0,Points,Normals,HeadUV.IsEmpty()?Rest.Tex:HeadUV,TArray<FColor>(),TArray<FProcMeshTangent>());
    }

    void JoinRoyalNeck(FPerformer& Actor){
        using Profile=Sand::Court::Throat;
        auto* Face=Actor.CastHead;
        if(!Face||PortraitMesh.Get()!=Face||Actor.Style!=5||!(Actor.Equipment&8)||HeadUV.IsEmpty())return;
        const auto& Rest=FPortrait::For(Actor.Style);
        const bool Create=RoyalHead.Get()!=Face;
        if(Create){
            if(!Neck.fit(Rest.Indices.Num(),[&](int I){return Metres(Rest.Points[I]);},
                [&](int I){return Rest.Indices[I];})){
                UE_LOG(LogTemp,Error,TEXT("Royal neck failed to bind to portrait"));
                return;
            }
            NeckPoints.SetNumUninitialized(Profile::Count);
            NeckNormals.SetNumUninitialized(Profile::Count);
            NeckUV.SetNumUninitialized(Profile::Count);
            const auto Chart=RoyalChart(Rest);
            const auto Read=[&](int I){return AtlasPoint(HeadUV[I]);};
            for(int I=0;I<Profile::Sides;++I){
                const auto Axis=Sand::dir(Sand::Tau*I/Profile::Sides);
                // Reuse the exact triangle weights that drive speech. No UV
                // sliding or texture copies while the jaw opens and closes.
                const auto Pin=Neck.ring[I].sample(Read);
                for(int J=0;J<=Profile::Rows;++J){
                    const auto UV=Chart.neck(Pin,Axis,float(J)/Profile::Rows);
                    NeckUV[Profile::offset(I,J)]=FVector2D(UV.x,UV.y);
                }
            }
        }
        // The hidden skeletal head has zero scale. Work from the actual
        // absolute-scale portrait and transform the collar out of spine space.
        const auto FaceFrame=Face->GetComponentTransform();
        const auto Spine=Actor.Skin->GetSocketTransform(TEXT("spine_01"));
        const auto Local=[&](FVector P){return Metres(Spine.InverseTransformPositionNoScale(P));};
        const auto Base=Local(Actor.Skin->GetSocketLocation(TEXT("neck_01")));
        const auto Skull=Local(Actor.Skin->GetSocketLocation(TEXT("head")));
        const auto Vertex=[&](int I){return Metres(Points[I]);};
        for(int I=0;I<Profile::Sides;++I){
            const float Angle=Sand::Tau*I/Profile::Sides;
            const auto Jaw=Neck.ring[I].sample(Vertex);
            const auto Axis=Sand::dir(Angle);
            const auto Lower=Sand::Court::neckOpening(Angle,Base,Skull)+Axis*.0025f-Sand::Up*.002f;
            const auto Opening=Metres(FaceFrame.InverseTransformPositionNoScale(
                Spine.TransformPositionNoScale(WorldPoint(Lower))));
            for(int J=0;J<=Profile::Rows;++J){
                const float T=float(J)/Profile::Rows;
                const int K=Profile::offset(I,J);
                NeckPoints[K]=WorldPoint(Profile::section(Jaw,Opening,Axis,Angle,T));
            }
        }
        for(int I=0;I<Profile::Sides;++I){
            const auto& Pin=Neck.ring[I];
            // Carry the animated jaw normal across the small overlap, then
            // ease out toward the tendons. Keep the collar purely geometric.
            const FVector JawNormal=(Normals[Pin.a]*(1-Pin.u-Pin.v)+
                Normals[Pin.b]*Pin.u+Normals[Pin.c]*Pin.v).GetSafeNormal();
            const FVector Radial=WorldPoint(Sand::dir(Sand::Tau*I/Profile::Sides))*.01;
            for(int J=0;J<=Profile::Rows;++J){
                const auto Along=NeckPoints[Profile::offset(I+1,J)]-NeckPoints[Profile::offset(I-1,J)];
                const auto Up=NeckPoints[Profile::offset(I,FMath::Max(0,J-1))]-
                    NeckPoints[Profile::offset(I,FMath::Min(Profile::Rows,J+1))];
                const FVector Normal=(Along^Up).GetSafeNormal();
                using Atlas=Sand::Court::RoyalAtlas;
                const float W=Atlas::jawWeight(J);
                NeckNormals[Profile::offset(I,J)]=W>0?Atlas::shade(JawNormal,Radial,Normal,W).GetSafeNormal():Normal;
            }
        }
        if(Create){
            TArray<int32> Triangles;
            Triangles.Reserve(Profile::Sides*Profile::Rows*6);
            for(int I=0;I<Profile::Sides;++I)for(int J=0;J<Profile::Rows;++J){
                const int A=Profile::offset(I,J),B=Profile::offset(I+1,J);
                const int C=A+Profile::Sides,D=B+Profile::Sides;
                Triangles.Append({A,B,C,B,D,C});
            }
            Face->SetMaterial(1,Face->GetMaterial(0));
            Face->CreateMeshSection(1,NeckPoints,Triangles,NeckNormals,NeckUV,
                TArray<FColor>(),TArray<FProcMeshTangent>(),false);
            RoyalHead=Face;
        }else Face->UpdateMeshSection(1,NeckPoints,NeckNormals,NeckUV,
            TArray<FColor>(),TArray<FProcMeshTangent>());
    }

    void Update(FPerformer& Actor,const Sand::Fighter& F,float Dt,const Sand::StoryEntrance& Scene){
        if(!Actor.Skin||Actor.Extra||Actor.Fallen||Actor.Head||F.headLost||F.hp<=0||!(Dt>0))return;
        auto* Skin=Actor.Skin;
        const bool Hero=Actor.Style<0;
        if(Body.Get()!=Skin){
            Body=Skin;
            PortraitMesh.Reset();
            Expression.reset(Hero?0u:unsigned(Actor.Style+1));
            SwordFitted=ShieldFitted=false;
        }
        const float Speech=Sand::CourtAct::speech(Scene.shot,Scene.age(),Hero);
        const auto Pose=Expression.update(F,Dt,Speech);
        if(Actor.CastHead)ProjectedJaw(Actor,Pose);
        else{
            Skin->SetMorphTarget(TEXT("BlinkR"),Pose.blinkR);
            Skin->SetMorphTarget(TEXT("BlinkL"),Pose.blinkL);
            Skin->SetMorphTarget(TEXT("JawOpen"),Pose.jawOpen);
            Skin->SetMorphTarget(TEXT("ActCheek"),Pose.cheek);
            Skin->SetMorphTarget(TEXT("ActCrease"),Pose.crease);
            Skin->SetMorphTarget(TEXT("ActNose"),Pose.nose);
        }

        if(Scene.court()){
            if(!Hero)JoinRoyalNeck(Actor);
            // The existing signet IK owns wrist rotation and reach. An open
            // palm is used for the oath. FoldL/FoldR belong to the garment.
            Skin->SetMorphTarget(TEXT("ClaspR"),Hero||!Actor.Pose?0.f:Actor.Pose->SealHand);
            Skin->SetMorphTarget(TEXT("ClaspL"),0.f);
            return;
        }
        if(!SwordFitted)SwordFitted=FitHand(Skin,Actor.Sword,false);
        if(!ShieldFitted&&F.canBlock()&&!Actor.Arm&&!Actor.GroundShield.Released)
            ShieldFitted=FitHand(Skin,Actor.Shield,true);
        Skin->SetMorphTarget(TEXT("ClaspR"),SwordFitted?1.f:.88f);
        if(!Actor.Arm&&!F.severed){
            const float Hold=ShieldFitted&&!Actor.GroundShield.Released?1.f:.88f;
            Skin->SetMorphTarget(TEXT("ClaspL"),Hold-.17f*Sand::cap(F.trauma.grip));
        }
    }
};
#endif // BBAEBIUS_COURT_SKIN_ONLY
