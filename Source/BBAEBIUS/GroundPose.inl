struct FGroundPose {
    struct FLeg {
        FName Socket;
        int32 Ankle=INDEX_NONE;
        int32 Arm=INDEX_NONE;
        FTransform Offset=FTransform::Identity;
        Sand::Footing::Foot Plant;
        FLeatherSole Sole;
    } Legs[2];
    FArenaGroundFrame Frame;
    FArenaGroundResult Result;
    FTransform World=FTransform::Identity;
    FQuat Facing=FQuat::Identity;
    int32 NeckBone=INDEX_NONE,SpineBone=INDEX_NONE,HipBone=INDEX_NONE;
    float Dt=0;
    bool Bound=false;
    void Prepare(USkeletalMeshComponent* Skin,const FArenaGroundFrame& In,float Delta){
        Frame=In;Dt=Delta;Result={};
        if(!Bound){
            USkeletalMesh* Model=Skin->GetSkeletalMeshAsset();
            if(!Model)return;
            NeckBone=Skin->GetBoneIndex(TEXT("neck_01"));
            HipBone=Skin->GetBoneIndex(TEXT("pelvis"));SpineBone=Skin->GetBoneIndex(TEXT("spine_01"));
            if(NeckBone<0||HipBone<0||SpineBone<0)return;
            const int32 R=Skin->GetBoneIndex(TEXT("thigh_r")),L=Skin->GetBoneIndex(TEXT("thigh_l"));
            if(R<0||L<0)return;
            const FVector Side=FTransform(Model->GetComposedRefPoseMatrix(R)).GetLocation()-
                FTransform(Model->GetComposedRefPoseMatrix(L)).GetLocation();
            Facing=FRotationMatrix::MakeFromYZ(Side.GetSafeNormal2D(),FVector::UpVector).ToQuat();
            for(int I=0;I<2;++I){
                FLeg& Leg=Legs[I];
                Leg.Socket=I?TEXT("foot_r"):TEXT("foot_l");
                Leg.Ankle=Skin->GetBoneIndex(Leg.Socket);
                Leg.Arm=Skin->GetBoneIndex(I?TEXT("upperarm_r"):TEXT("upperarm_l"));
                if(Leg.Ankle<0||Leg.Arm<0)return;
                const FTransform Bind(Model->GetComposedRefPoseMatrix(Leg.Ankle));
                // Orient the tread in bind space, independent of the imported ankle axes.
                const double Depth=Model->GetRefSkeleton().GetNum()==65?11.3:FMath::Clamp(Bind.GetLocation().Z,5.,14.)+.42;
                Leg.Offset=FTransform(Bind.GetRotation().Inverse()*Facing,
                    Bind.InverseTransformVectorNoScale(FVector(0,0,-Depth)));
            }
            Bound=true;
        }
        if(!Frame.Active||FVector::DistSquared(Skin->GetComponentLocation(),World.GetLocation())>130*130){
            for(FLeg& Leg:Legs){
                Leg.Plant={};
                Leg.Sole.Sample({},FTransform::Identity,0,0);
            }
        }
        World=Skin->GetComponentTransform();
    }
    void Finish(USkeletalMeshComponent* Skin){
        if(Bound)for(FLeg& Leg:Legs)Leg.Sole.Draw(Skin,Leg.Socket,Leg.Offset,Frame.ShowSoles);
    }

    // No scene queries, UObjects or component writes in the parallel evaluation.
    void Apply(FCompactPose& Bones){
        if(!Bound||!Frame.Active)return;
        using Index=FCompactPoseBoneIndex;
        struct FChain { Index Thigh,Knee,Ankle,Arm; FTransform Foot; };
        FChain Chain[2];
        auto Compact=[&](int32 Id){return Bones.GetBoneContainer().MakeCompactPoseIndex(FMeshPoseBoneIndex(Id));};
        const Index Pelvis=Compact(HipBone),Spine=Compact(SpineBone),Neck=Compact(NeckBone);
        if(!Pelvis.IsValid()||!Spine.IsValid()||!Neck.IsValid())return;
        const Index Root=Bones.GetParentBoneIndex(Pelvis);
        if(!Root.IsValid())return;
        FTransform Hips=Bones[Pelvis]*Bones[Root];
        for(int I=0;I<2;++I){
            FLeg& Leg=Legs[I];
            FChain& C=Chain[I];
            C.Arm=Compact(Leg.Arm);C.Ankle=Compact(Leg.Ankle);
            if(!C.Arm.IsValid()||!C.Ankle.IsValid())return;
            C.Knee=Bones.GetParentBoneIndex(C.Ankle);
            if(!C.Knee.IsValid())return;
            C.Thigh=Bones.GetParentBoneIndex(C.Knee);
            if(!C.Thigh.IsValid()||Bones.GetParentBoneIndex(C.Thigh)!=Pelvis)return;
            C.Foot=Bones[C.Ankle]*Bones[C.Knee]*Bones[C.Thigh]*Hips;
            const FTransform Base=Leg.Offset*C.Foot*World;
            const FVector P=Base.GetLocation(),X=Base.GetUnitAxis(EAxis::X),Y=Base.GetUnitAxis(EAxis::Y);
            Sand::Footing::Contact Sample{float(P.X),float(P.Y),float(P.Z-World.GetLocation().Z),
                float(X.X),float(X.Y),float(X.Z),float(Y.Z)};
            Leg.Plant.step(Sample,Frame.Stones,Dt);
        }
        const auto& L=Legs[0].Plant;
        const auto& R=Legs[1].Plant;
        const auto& B=Frame.Balance;
        const float Flow=Frame.Shuffle?Sand::Footing::clamp(Frame.Speed/1.8f):0;
        const float Shift=(R.load-L.load)*Flow;
        const float Stagger=FMath::Clamp(B.step,-10.f,10.f);
        const double Sway=1.26*Shift+.36*Stagger;
        const double Lower=.42*(L.lift+R.lift)-.22*FMath::Abs(Stagger)-.54*FMath::Abs(Shift);
        Hips.AddToTranslation(Facing.RotateVector(FVector(-B.back*6,Sway,Lower)));
        Hips.SetRotation(FQuat(Facing.GetForwardVector(),-.026*Shift-.2*B.side)*Hips.GetRotation());
        Bones[Pelvis]=Hips.GetRelativeTransform(Bones[Root]);
        auto Turn=[&](Index Id,double Roll,double Pitch,double Yaw){
            auto& Bone=Bones[Id];
            const FQuat Q=FQuat(FVector::UpVector,Yaw)*FQuat(FVector::RightVector,Pitch)*
                FQuat(FVector::ForwardVector,Roll);
            FQuat Parent=FQuat::Identity;
            for(Index J=Bones.GetParentBoneIndex(Id);J.IsValid();J=Bones.GetParentBoneIndex(J))
                Parent=Bones[J].GetRotation()*Parent;
            const FQuat Basis=Parent.Inverse()*Facing;
            Bone.SetRotation((Basis*Q*Basis.Inverse()*Bone.GetRotation()).GetNormalized());
        };
        Turn(Spine,.017*Shift-B.side,-B.back,B.twist);
        Turn(Neck,B.side*.46,B.back*.38,-B.twist*.33);
        for(int I=0;I<2;++I){
            FChain& C=Chain[I];
            FLeg& Leg=Legs[I];
            const auto& P=Leg.Plant;
            const double Sign=I?1:-1;
            if(I||Frame.ShieldArm){
                const double Retract=FMath::Max(0.,B.twist*Sign);
                Turn(C.Arm,.45*B.side,-.52*Retract,.28*B.twist);
            }
            // Maintain the planted ankle while the pelvis moves. The free leg takes
            // a short recovery step in the direction of travel of the upper body.
            FTransform Thigh=Bones[C.Thigh]*Hips,Knee=Bones[C.Knee]*Thigh,Foot=Bones[C.Ankle]*Knee;
            FVector Target=C.Foot.GetLocation()+World.InverseTransformVectorNoScale(
                FVector(P.dx,P.dy,0)*(Frame.Shuffle?1.:0.));
            Target.Z+=P.lift;
            const double Catch=Frame.Shuffle?FMath::Max(0.,Stagger*Sign)*(1-P.load):0;
            Target+=Facing.RotateVector(FVector(0,Sign*Catch,.33*Catch));
            FVector Axis=(Foot.GetLocation()-Thigh.GetLocation()).GetSafeNormal();
            FVector Bend=FVector::VectorPlaneProject(Knee.GetLocation()-Thigh.GetLocation(),Axis);
            if(Bend.SizeSquared()<1.)Bend=Facing.RotateVector(FVector(1,Sign*.09,0));
            const FVector Pole=Knee.GetLocation()+Bend.GetSafeNormal()*45.;
            AnimationCore::SolveTwoBoneIK(Thigh,Knee,Foot,Pole,Target,false,1.,1.);
            Foot.SetRotation((FQuat(Facing.GetForwardVector(),P.roll)*FQuat(Facing.GetRightVector(),-P.pitch)*
                C.Foot.GetRotation()).GetNormalized());
            Bones[C.Thigh]=Thigh.GetRelativeTransform(Hips);
            Bones[C.Knee]=Knee.GetRelativeTransform(Thigh);
            Bones[C.Ankle]=Foot.GetRelativeTransform(Knee);
            const FTransform Base=Leg.Offset*Foot*World;
            Leg.Sole.Sample(Frame.Stones,Base,World.GetLocation().Z,P.load);
            Result.Forefoot[I]=Base.TransformPosition(FVector(11,Sign*2,0));
            Result.Load[I]=P.load;
            for(float D:Leg.Sole.Dent)Result.Dent[I]=FMath::Max(Result.Dent[I],D);
        }
        Result.Side=B.side;Result.Evaluated=true;
    }
};
