#include "CastMotion.h"
#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimationPoseData.h"
#include "Recorded.inl"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"

void FTreadBinding::Set(USkeletalMeshComponent* Rider,USkeletalMeshComponent* Source,float Heading){
    check(IsInGameThread());
    if(Source==Horse.Get())return;
    if(Horse.IsValid())Rider->RemoveTickPrerequisiteComponent(Horse.Get());
    Horse.Reset();
    if(!Source)return;
    for(int J=0;J<6;J++){
        int Index=Source->GetBoneIndex(Bones[J]);
        if(Index<0)return;
        Bind[J]=FTransform(Source->GetSkeletalMeshAsset()->GetComposedRefPoseMatrix(Index)).Inverse();
    }
    Front=FRotator(0,Heading,0).Vector();
    Right=FVector::UpVector^Front;
    Horse=Source;
    Rider->AddTickPrerequisiteComponent(Source);
}

FTreadPose FTreadBinding::Read(USkeletalMeshComponent* Rider)const{
    check(IsInGameThread());
    FTreadPose Result;
    auto* Source=Horse.Get();
    if(!Source||!Rider)return Result;
    if(Source->IsRunningParallelEvaluation())Source->HandleExistingParallelEvaluationTask(true,true);
    // Mean skin weights and bearing surface of the steel treads, measured
    // from the rigged GLB. The horse has finished the current pose before
    // the rider's animation proxy snapshots both positions.
    const FTransform Local=Source->GetComponentTransform().GetRelativeTransform(Rider->GetComponentTransform());
    FTransform Skin[6];
    for(int J=0;J<6;J++)Skin[J]=Bind[J]*Source->GetSocketTransform(Bones[J],RTS_Component);
    auto Shift=[&](int Bone,Sand::RiderOffset P){
        const FVector Rest=Front*P.forward+Right*P.right+FVector::UpVector*P.up;
        const FVector Delta=Skin[Bone].TransformPosition(Rest)-Rest;
        return Sand::RiderOffset{float(Delta|Front),float(Delta|Right),float(Delta.Z)};
    };
    // Stable moves the component 72 cm plus the smoothed bounce.
    const float Bob=float(-Local.GetTranslation().Z-72.);
    Result.Support=Sand::SaddleMotion::warHorse(Bob,
        [&](auto P){return Shift(0,P);},[&](auto P){return Shift(1,P);});
    if(!Result.Support.valid())return FTreadPose{};
    for(int I=0;I<2;I++){
        const FVector Rest=Right*(I?-36.91:36.91)+Front*2.43+FVector::UpVector*82.4;
        const int Joints[]={0,1,I?4:2,I?5:3};
        constexpr double Weights[]={.456,.5076,.0209,.0155};
        FVector Point(0,0,0);
        for(int K=0;K<4;K++)Point+=Skin[Joints[K]].TransformPosition(Rest)*Weights[K];
        Result.Bearing[I]=Local.TransformPosition(Point)+FVector::UpVector*FTreadPose::Shortening;
        if(Result.Bearing[I].ContainsNaN()||Result.Bearing[I].SizeSquared()>10000.)return FTreadPose{};
    }
    Result.Valid=true;
    return Result;
}

struct FCastProxy final : FAnimInstanceProxy {
    const FRecordedBody* Bank=nullptr;
    FBodyMotion Motion;
    FReinPose Rein;
    FTreadPose Treads;
    Sand::RiderBalance Balance;
    Sand::RiderPose Rider;
    int32 Branch=INDEX_NONE;
    TArray<FTransform> Frozen;
    UAnimSequence* A=nullptr;
    UAnimSequence* B=nullptr;
    float TimeA=0,TimeB=0,T=0,Down=0,Brace=0,Ready=0,Seat=0,Lean=0,Crawl=0,Drag=0,Tilt=0,Labor=0,Flinch=0,Crowd=0,Beat=0;
    explicit FCastProxy(UAnimInstance* In):FAnimInstanceProxy(In){}
    virtual void PreUpdate(UAnimInstance* In,float Dt) override{
        FAnimInstanceProxy::PreUpdate(In,Dt);
        auto* State=CastChecked<UCastMotion>(In);
        if(State->Branch!=INDEX_NONE){
            if(Branch!=State->Branch){Branch=State->Branch;Frozen=State->Snapshot;}
            return;
        }
        if(!State->Takes.IsValidIndex(State->Current))return;
        Bank=FRecordedBody::Get();Motion=State->Motion;Rein=State->Rein;
        Treads=State->Stirrups.Read(State->GetSkelMeshComponent());
#if !UE_BUILD_SHIPPING
        State->Evaluated=Treads;
#endif
        Rider=Motion.Drive.evaluate(Balance,Treads.Valid?&Treads.Support:nullptr);
        A=State->Takes[State->Current];B=State->Takes[State->Previous];
        TimeA=State->At;TimeB=State->From;T=State->Mix;Down=State->Down;Brace=State->Weight;Ready=State->Stride;Seat=State->Seat;Lean=State->Lean;Crawl=State->Crawl;Drag=State->Drag;Tilt=State->Tilt;Labor=State->Labor;Flinch=State->Flinch;Crowd=State->Crowd;Beat=State->Beat;
    }
    static void Sample(FPoseContext& Pose,UAnimSequence* Seq,float Time){
        Pose.ResetToRefPose();
        FAnimationPoseData Data(Pose);
        Seq->GetAnimationPose(Data,FAnimExtractContext(double(Time),false));
    }
    // Two-link correction on the Portrait24 rig. Work in model space and retain
    // the authored wrist, finger and shoulder motion outside the guard window.
    static void Reach(FPoseContext& Out,int Root,FVector Goal,float Weight,float Side){
        if(Weight<=.001f || Out.Pose.GetNumBones()!=65)return;
        auto Local=[&](int I)->FTransform&{return Out.Pose[FCompactPoseBoneIndex(I)];};
        FTransform Parent=Local(Root-1)*Local(2)*Local(1)*Local(0);
        FTransform Upper=Local(Root)*Parent, Lower=Local(Root+1)*Upper;
        FVector Shoulder=Upper.GetLocation(),Elbow=Lower.GetLocation();
        FVector Wrist=(Local(Root+2)*Lower).GetLocation();
        FVector Target=FMath::Lerp(Wrist,Goal,double(Weight));
        double A=(Elbow-Shoulder).Size(),B=(Wrist-Elbow).Size();
        if(A<1||B<1)return;
        double D=FMath::Clamp((Target-Shoulder).Size(),FMath::Abs(A-B)+.1,A+B-.15);
        FVector Along=(Target-Shoulder).GetSafeNormal();
        double X=(D*D+A*A-B*B)/(2*D);
        FVector Pole=FVector::VectorPlaneProject(FVector(-.25,Side*.74,-1),Along).GetSafeNormal();
        double Radius=FMath::Sqrt(FMath::Max(0.,A*A-X*X));
        FVector Pivot=Shoulder+Along*X;
        if(Pivot.Z+Pole.Z*Radius<6.5 && Radius>.01){
            FVector Highest=FVector::VectorPlaneProject(FVector::UpVector,Along).GetSafeNormal();
            double Cosine=FMath::Clamp((6.5-Pivot.Z)/FMath::Max(.01,Highest.Z*Radius),-1.,1.);
            FVector Wide=(Highest^Along).GetSafeNormal();
            double Sin=FMath::Sqrt(1.-Cosine*Cosine)*((Wide|Pole)<0?-1.:1.);
            Pole=Highest*Cosine+Wide*Sin;
        }
        FVector Bend=Pivot+Pole*Radius;
        auto Align=[](FTransform& Bone,FVector From,FVector To){
            Bone.SetRotation((FQuat::FindBetweenNormals(From.GetSafeNormal(),To.GetSafeNormal())*Bone.GetRotation()).GetNormalized());
        };
        Align(Upper,Elbow-Shoulder,Bend-Shoulder);
        Local(Root).SetRotation(Upper.GetRelativeTransform(Parent).GetRotation());
        Lower=Local(Root+1)*Upper;
        FVector Previous=(Local(Root+2)*Lower).GetLocation();
        Align(Lower,Previous-Lower.GetLocation(),Shoulder+Along*D-Lower.GetLocation());
        Local(Root+1).SetRotation(Lower.GetRelativeTransform(Upper).GetRotation());
    }
    // Interpolating two valid local poses can make a foot cross the plane.
    // Reproject the sole in component space and preserve its ankle rotation.
    static void PlaceFoot(FPoseContext& Out,int N,double Weight,const FTransform* Stirrup=nullptr){
        auto Local=[&](int I)->FTransform&{return Out.Pose[FCompactPoseBoneIndex(I)];};
        const FTransform Parent=Local(1)*Local(0);
        FTransform Upper=Local(N)*Parent;
        FTransform Lower=Local(N+1)*Upper;
        const FTransform Ankle=Local(N+2)*Lower;
        FVector Hip=Upper.GetLocation(),Knee=Lower.GetLocation(),Foot=Ankle.GetLocation();
        double Minimum=FMath::Min(Ankle.TransformPosition(FVector(-6,0,-10.8)).Z,
                                  Ankle.TransformPosition(FVector(18,0,-10.8)).Z);
        double Raise=FMath::Max(5.7-Foot.Z,.75-Minimum);
        if(!Stirrup&&Raise<.01)return;
        const FVector Goal=Stirrup?Stirrup->GetLocation():Foot+FVector::UpVector*FMath::Min(32.,Raise)*Weight;
        double A=(Knee-Hip).Size(),B=(Foot-Knee).Size();
        if(A<2||B<2)return;
        const FVector Line=(Goal-Hip).GetSafeNormal();
        double D=FMath::Clamp((Goal-Hip).Size(),FMath::Abs(A-B)+.1,A+B-.05);
        double X=(D*D+A*A-B*B)/(2*D);
        FVector Pole=FVector::VectorPlaneProject(Knee-Hip,(Foot-Hip).GetSafeNormal());
        if(Pole.SizeSquared()<1.)Pole=Parent.GetUnitAxis(EAxis::X);
        Pole=FVector::VectorPlaneProject(Pole,Line).GetSafeNormal();
        if(Pole.IsNearlyZero())return;
        FVector Bend=Hip+Line*X+Pole*FMath::Sqrt(FMath::Max(0.,A*A-X*X));
        if(!Stirrup&&Bend.Z<5.6){
            const FVector Elevated=FVector::VectorPlaneProject(FVector::UpVector,Line).GetSafeNormal();
            const double Radius=FMath::Sqrt(FMath::Max(.01,A*A-X*X));
            const double Cosine=FMath::Clamp((5.6-Hip.Z-Line.Z*X)/FMath::Max(.01,Elevated.Z*Radius),-1.,1.);
            FVector Outer=(Elevated^Line).GetSafeNormal();
            double Sign=(Outer|Pole)<0?-1.:1.;
            Bend=Hip+Line*X+(Elevated*Cosine+Outer*(Sign*FMath::Sqrt(1.-Cosine*Cosine)))*Radius;
        }
        Upper.SetRotation((FQuat::FindBetweenNormals((Knee-Hip).GetSafeNormal(),(Bend-Hip).GetSafeNormal())*Upper.GetRotation()).GetNormalized());
        Local(N).SetRotation(Upper.GetRelativeTransform(Parent).GetRotation());
        Lower=Local(N+1)*Upper;
        FVector Source=(Local(N+2)*Lower).GetLocation()-Lower.GetLocation();
        FVector Dest=Hip+Line*D-Lower.GetLocation();
        Lower.SetRotation((FQuat::FindBetweenNormals(Source.GetSafeNormal(),Dest.GetSafeNormal())*Lower.GetRotation()).GetNormalized());
        Local(N+1).SetRotation(Lower.GetRelativeTransform(Upper).GetRotation());
        Local(N+2).SetRotation((Stirrup?*Stirrup:Ankle).GetRelativeTransform(Lower).GetRotation().GetNormalized());
    }
    virtual bool Evaluate(FPoseContext& Out) override{
        if(Branch!=INDEX_NONE){
            Out.ResetToRefPose();
            if(Frozen.Num()!=Out.Pose.GetNumBones()||!Frozen.IsValidIndex(Branch))return true;
            // The same skin weights close around the branch pivot on the two
            // complementary meshes. Keep ancestor transforms at the pivot.
            for(FCompactPoseBoneIndex Bone:Out.Pose.ForEachBoneIndex())Out.Pose[Bone]=Frozen[Bone.GetInt()];
            Out.Pose[FCompactPoseBoneIndex(0)]=FTransform(FQuat::Identity,FVector::ZeroVector,FVector(.0001));
            Out.Pose[FCompactPoseBoneIndex(1)]=FTransform::Identity;
            if(Branch==11||Branch==18){
                Out.Pose[FCompactPoseBoneIndex(Branch-1)]=FTransform::Identity;
                Out.Pose[FCompactPoseBoneIndex(Branch-2)]=FTransform::Identity;
            }
            if(Branch==4||Branch==13||Branch==6){
                Out.Pose[FCompactPoseBoneIndex(2)]=FTransform::Identity;
                Out.Pose[FCompactPoseBoneIndex(Branch==4?3:Branch-1)]=FTransform::Identity;
            }
            Out.Pose[FCompactPoseBoneIndex(Branch)]=FTransform(FQuat::Identity,FVector::ZeroVector,FVector(10000));
            return true;
        }
        if(!A){Out.ResetToRefPose();return true;}
        Sample(Out,A,TimeA);
        if(B && T<.999f){
            FPoseContext Old(Out); Sample(Old,B,TimeB);
            for(FCompactPoseBoneIndex Bone:Out.Pose.ForEachBoneIndex()){
                FTransform Tmp;
                Tmp.Blend(Old.Pose[Bone],Out.Pose[Bone],T);
                Out.Pose[Bone]=Tmp;
            }
        }
        if(Bank)Bank->Apply(Out,Motion);
        // Only the horse sets neck indices. The proxy has its own copy,
        // so evaluation on animation threads never reads the live component.
        if(Rein.Tension>.0001f){
            const auto& Bones=Out.Pose.GetBoneContainer();
            for(int i=0;i<3;i++){
                if(Rein.Neck[i]==INDEX_NONE)continue;
                auto Joint=Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Rein.Neck[i]));
                if(Joint.GetInt()==INDEX_NONE)continue;
                FQuat Basis=FQuat::Identity;
                for(auto P=Bones.GetParentBoneIndex(Joint);P.GetInt()!=INDEX_NONE;P=Bones.GetParentBoneIndex(P))
                    Basis=Out.Pose[P].GetRotation()*Basis;
                // Distribute flexion from the withers toward the poll.
                const double Weight=Rein.Tension*(i==0?.26:i==1?.39:.35);
                FQuat Bend=FQuat(FVector::UpVector,-.51*Weight)*FQuat(Rein.LiftAxis,.146*Weight);
                auto& LocalJoint=Out.Pose[Joint];
                LocalJoint.SetRotation((Basis.Inverse()*Bend*Basis*LocalJoint.GetRotation()).GetNormalized());
            }
        }
        if(Out.Pose.GetNumBones()==65 && Motion.FoldLeg>0){
            // Scale transitional flexion only. Sensor traces own the timing,
            // the recorded support pose still determines the end position.
            for(int N:{9,16}){
                if(N==9?Motion.NoRightLeg:Motion.NoLeftLeg)continue;
                auto& Leg=Out.Pose[FCompactPoseBoneIndex(N)];
                auto& Shin=Out.Pose[FCompactPoseBoneIndex(N+1)];
                Leg.SetRotation(FQuat(FVector::RightVector,-.65*Motion.FoldLeg)*Leg.GetRotation());
                Shin.SetRotation(FQuat(FVector::RightVector,1.31*Motion.FoldLeg)*Shin.GetRotation());
            }
            for(int N:{7,14}){
                if(N==14 && Motion.NoShield)continue;
                auto& Arm=Out.Pose[FCompactPoseBoneIndex(N)];
                Arm.SetRotation(FQuat(FVector::RightVector,-.41*Motion.FoldArm)*Arm.GetRotation());
            }
        }
        if(Ready>.001f){
            Reach(Out,6,FVector(31,36,103),Ready,1);
            Reach(Out,13,FVector(36,-31,116),Ready,-1);
        }
        Reach(Out,13,FVector(46,Motion.GuardCross,Motion.GuardHeight),Brace,-1);
        if(Out.Pose.GetNumBones()==65 && Motion.Strength<.98f && Crowd<=0){
            auto& Chest=Out.Pose[FCompactPoseBoneIndex(2)];
            auto& Neck=Out.Pose[FCompactPoseBoneIndex(3)];
            auto& Head=Out.Pose[FCompactPoseBoneIndex(4)];
            // Clavicles rise with the upper ribs. Leave the weapon hand
            // alone during an extension and never drive a detached limb.
            const double Breathing=1.-Motion.Strength;
            Chest.AddToTranslation(FVector(.22,0,.14)*Motion.Expansion*Breathing);
            if(!Motion.NoShield)Out.Pose[FCompactPoseBoneIndex(12)].AddToTranslation(
                FVector(.16,-.17,.84)*(Motion.LeftLift*Breathing*(1.-Brace)));
            if(!Motion.NoSword)Out.Pose[FCompactPoseBoneIndex(5)].AddToTranslation(
                FVector(.16,.17,.84)*(Motion.RightLift*Breathing*(1.-Motion.Extension)));
            Chest.SetRotation((FQuat(FVector::RightVector,-.025*Motion.Inhale+Motion.Pitch)*Chest.GetRotation()).GetNormalized());
            Neck.SetRotation((FQuat(FVector::RightVector,.013*Motion.Inhale-.48*Motion.Pitch)*Neck.GetRotation()).GetNormalized());
            Head.SetRotation((FQuat(FVector::UpVector,Motion.Sway)*Head.GetRotation()).GetNormalized());
        }
        if((Labor>0||Flinch>0) && Out.Pose.GetNumBones()==65){
            auto& Chest=Out.Pose[FCompactPoseBoneIndex(2)];
            auto& Neck=Out.Pose[FCompactPoseBoneIndex(3)];
            Chest.SetRotation(FQuat(FVector::RightVector,Labor*(.12+.052*Drag))*Chest.GetRotation());
            Neck.SetRotation(FQuat(FVector::ForwardVector,.19*Flinch*Drag)*Neck.GetRotation());
        }
        if(Crowd>0 && Out.Pose.GetNumBones()==65){
            float Clap=FMath::Abs(FMath::Sin(Beat*5.3f));
            float Lift=FMath::Max(Lean,.23f+.22f*FMath::Sin(Beat*1.4f));
            float Gesture=FMath::Max(Lift,Labor);
            float Height=99+Lift*(80+14*Drag)+Labor*(16+12*Drag);
            float Gap=5+Clap*(19+Lean*17);
            Reach(Out,6,FVector(44+11*Labor*Drag,Gap,Height),Gesture,1);
            Reach(Out,13,FVector(43,-Gap,Height-28*Labor),Gesture,-1);
        }
        if(Motion.Recover>0 && Motion.Strength>.01f && Motion.Prone<.995f && Out.Pose.GetNumBones()==65){
            // Use the recorded wrist projection to retain the side of a
            // roll. Bring it down only during the palm support interval.
            auto Local=[&](int I)->FTransform&{return Out.Pose[FCompactPoseBoneIndex(I)];};
            for(int Side:{0,1}){
                const int N=Side?6:13;
                const auto& Support=Motion.Support.side[Side];
                if((Side?Motion.NoSword:Motion.NoShield)||Support.palm<=.001f)continue;
                const FTransform Parent=Local(N-1)*Local(2)*Local(1)*Local(0);
                FVector Hand=(Local(N+2)*Local(N+1)*Local(N)*Parent).GetLocation();
                const FVector Shoulder=(Local(N)*Parent).GetLocation();
                if(Shoulder.Z>64.||Hand.Z>60.)continue;
                float Press=FMath::Clamp(Support.palm*1.9f,0.f,1.f)*(1-Motion.Prone)*Motion.Strength;
                Press*=FMath::Clamp(Motion.Recover*9.f,0.f,1.f)*FMath::Clamp(float((64.-Shoulder.Z)/14.),0.f,1.f);
                Hand.Z=Side?9.6:8.5;
                Reach(Out,N,Hand,Press,Side?1.f:-1.f);
            }
        }
        if(Motion.Prone>.001f && Out.Pose.GetNumBones()==65){
            // The free hand plants while the sword hand is lifted to attack.
            // Twisting hips transfer each pull into the opposite shoulder.
            float Weight=Motion.Prone;
            double Pull=Motion.Gait*FMath::Sin(Motion.Phase);
            double Lift=Motion.Gait*FMath::Cos(Motion.Phase);
            double Strike=Motion.Attack;
            const auto& Left=Motion.Support.side[0];
            const auto& Right=Motion.Support.side[1];
            double Load=Motion.NoShield||Motion.NoSword?.34:.62;
            const double SupportLean=(Left.palm+Left.knee)-(Right.palm+Right.knee);
            const double GroundPush=FMath::Min(1.f,Left.palm+Right.palm+Left.knee+Right.knee);
            auto Rotate=[&](int Id,double Pitch,double Roll,double Yaw){
                auto& Bone=Out.Pose[FCompactPoseBoneIndex(Id)];
                const FQuat Aim=FQuat(FVector::UpVector,Yaw)*FQuat(FVector::ForwardVector,Roll)
                    *FQuat(FVector::RightVector,Pitch);
                Bone.SetRotation(FQuat::Slerp(Bone.GetRotation(),Aim,double(Weight)).GetNormalized());
            };
            auto& Hips=Out.Pose[FCompactPoseBoneIndex(1)];
            FVector Pelvis(3+1.9*FMath::Abs(Lift),-2.8*Pull-3.2*SupportLean,
                16.5+1.4*GroundPush+1.1*FMath::Abs(Lift)+Motion.Impact*2);
            Hips.SetTranslation(FMath::Lerp(Hips.GetTranslation(),Pelvis,double(Weight)));
            Rotate(1,1.51,.024*Pull+.039*SupportLean,.1*Pull);
            Rotate(2,-.244-.029*Motion.Inhale-.076*Strike,-.12*Pull-.13*Strike,-.065*Pull);
            Rotate(3,-.86+.055*Lift,0,-.12*Strike);
            Rotate(4,-.13-.064*Motion.Inhale,0,.036*Pull);
            for(int N:{9,16}){
                double Sign=N==9?1.:-1.;
                const auto& Support=N==9?Right:Left;
                bool Disabled=N==9?Motion.NoRightLeg:Motion.NoLeftLeg;
                double Force=Disabled?FMath::Clamp(double(Support.knee)*1.26,0.,.71):1.;
                double Flex=Force*FMath::Max(0.,Sign*Lift);
                Rotate(N,.035-.046*Flex,Sign*(.158+.34*Flex),.024*Pull);
                Rotate(N+1,.022+.25*Flex,Sign*(-.03-.25*Flex),0);
                Rotate(N+2,.52+.19*Flex,0,0);
            }
            if(!Motion.NoShield){
                // Rotation of the buckler follows the forearm. A prone guard
                // lifts both wrist and shield instead of attacking through it.
                FVector Hand(59+22*Pull*Load,-30+4*Strike,10-2*Left.palm+9*FMath::Max(0.,Lift));
                Reach(Out,13,FMath::Lerp(Hand,FVector(88,-13,31),double(Brace)),Weight,-1);
            }
            if(!Motion.NoSword)Reach(Out,6,FVector(64-20*Pull+34*Strike,32-11*Strike,
                13-3*Right.palm+12*FMath::Max(0.,-Lift)+8*Strike),Weight,1);
        }
        if(Seat>0 && Out.Pose.GetNumBones()==65){
            auto& Hips=Out.Pose[FCompactPoseBoneIndex(1)];
            // Compose the pelvis and upper spine separately. The desired foot
            // location stays relative to the saddle, never the displaced hips.
            auto Offset=[](const Sand::RiderTarget& P){return FVector(P.forward,P.right,P.up);};
            auto TiltBy=[](const Sand::RiderTarget& P){
                return FQuat(FVector::ForwardVector,-P.bank)*FQuat(FVector::RightVector,P.pitch);
            };
            // Centre leather is 167.7 cm high. Allow 5 cm between the
            // loaded leather and the hip pivot above a 72 cm ride origin.
            const FTransform SeatBase(FQuat::Identity,FVector(0,0,100.7));
            Hips.SetTranslation(SeatBase.GetTranslation()+Offset(Rider.pelvis));
            Hips.SetRotation(TiltBy(Rider.pelvis).GetNormalized());
            auto& Spine=Out.Pose[FCompactPoseBoneIndex(2)];
            const FQuat UpperTilt=FQuat(FVector::ForwardVector,-Treads.Support.bank)*
                FQuat(FVector::RightVector,Treads.Support.pitch*.64)*TiltBy(Rider.back)*FQuat(FVector::RightVector,.11);
            Spine.SetRotation((Hips.GetRotation().Inverse()*UpperTilt*Spine.GetRotation()).GetNormalized());
            for(int N:{9,16}){
                double Sign=N==9?1:-1;
                auto& Leg=Out.Pose[FCompactPoseBoneIndex(N)];
                auto& Knee=Out.Pose[FCompactPoseBoneIndex(N+1)];
                auto& Foot=Out.Pose[FCompactPoseBoneIndex(N+2)];
                FQuat Thigh=FQuat(FVector::ForwardVector,.84*Sign)*FQuat(FVector::RightVector,-.71);
                Leg.SetRotation(FQuat::Slerp(Leg.GetRotation(),Thigh,Seat));
                Knee.SetRotation(FQuat::Slerp(Knee.GetRotation(),Thigh.Inverse()*FQuat(FVector::RightVector,.44),Seat));
                Foot.SetRotation(FQuat::Slerp(Foot.GetRotation(),FQuat(FVector::RightVector,-.36),Seat));
                const auto& Goal=N==9?Rider.rightFoot:Rider.leftFoot;
                FTransform Stirrup=Foot*Knee*Leg*SeatBase;
                Stirrup.AddToTranslation(Offset(Goal));
                Stirrup.SetRotation((TiltBy(Goal)*Stirrup.GetRotation()).GetNormalized());
                Stirrup=Stirrup*Out.Pose[FCompactPoseBoneIndex(0)];
                if(Treads.Valid||Rider.contactWeight>0){
                    // The toe rests on the load-bearing bar. Retain the
                    // rider's ankle roll and pitch around this contact.
                    const FQuat Angle=FQuat(FVector::UpVector,.076*Sign)
                        *FQuat(FVector::RightVector,.047)
                        *TiltBy(Goal);
                    const auto& Rest=N==9?Sand::SaddleMotion::rightRest:Sand::SaddleMotion::leftRest;
                    const FVector Held=FVector(Rest.forward,Rest.right,82.4-72.+FTreadPose::Shortening)+Offset(Goal);
                    const FVector Sole=Treads.Valid?Treads.Bearing[N==9?0:1]:Held;
                    const FTransform Target(Angle.GetNormalized(),Sole-Angle.RotateVector(FTreadPose::Ball()));
                    Stirrup.BlendWith(Target,Rider.contactWeight);
                }
                PlaceFoot(Out,N,1.,&Stirrup);
            }
        }
        if(Motion.Hop>.001f && Out.Pose.GetNumBones()==65){
            // Transfer the hips over the remaining foot and load the knee
            // before each short ballistic flight. Never cycle a missing leg.
            const double Lift=FMath::Max(0.,FMath::Sin(double(Motion.HopStep)));
            const double Load=FMath::Max(0.,-FMath::Sin(double(Motion.HopStep)));
            const double Flex=.16+.42*Load+.17*Lift;
            auto& Hip=Out.Pose[FCompactPoseBoneIndex(1)];
            const int Stand=Motion.NoRightLeg?16:9;
            const double Side=Stand==9?1.:-1.;
            Hip.SetTranslation(FMath::Lerp(Hip.GetTranslation(),FVector(0,9*Side,88.2+9*Lift-9.5*Load),double(Motion.Hop)));
            auto Set=[&](int I,FQuat To){
                auto& B=Out.Pose[FCompactPoseBoneIndex(I)];
                B.SetRotation(FQuat::Slerp(B.GetRotation(),To,double(Motion.Hop)));
            };
            const auto Y=FVector::RightVector;
            Set(1,FQuat(FVector::ForwardVector,-.068*Side));
            Set(Stand,FQuat(FVector::ForwardVector,-.135*Side)*FQuat(Y,-Flex));
            Set(Stand+1,FQuat(Y,2*Flex));
            Set(Stand+2,FQuat(Y,-Flex+.37*Lift));
        }
        if(Down>0 && Out.Pose.GetNumBones()==65){
            Out.Pose[FCompactPoseBoneIndex(1)].AddToTranslation(FVector(0,0,-Down*23));
            for(int N:{9,16}){
                auto& Thigh=Out.Pose[FCompactPoseBoneIndex(N)];
                auto& Calf=Out.Pose[FCompactPoseBoneIndex(N+1)];
                Thigh.SetRotation(FQuat(FVector::RightVector,-.74*Down)*Thigh.GetRotation());
                Calf.SetRotation(FQuat(FVector::RightVector,1.44*Down)*Calf.GetRotation());
            }
        }
        // A bounded neck turn follows the eyes. Do not rotate the chest
        // or arm hierarchy when the opponent crosses the field of view.
        if(Out.Pose.GetNumBones()==65&&(Motion.LookYaw||Motion.LookPitch)){
            for(int I:{3,4}){
                const double Weight=I==3?.36:.64;
                auto& Joint=Out.Pose[FCompactPoseBoneIndex(I)];
                const FQuat Look=FRotator(Motion.LookPitch*Weight,Motion.LookYaw*Weight,0).Quaternion();
                Joint.SetRotation((Joint.GetRotation()*Look).GetNormalized());
            }
        }
        if(Motion.Extension>.001f){
            Reach(Out,6,FVector(68,16+Motion.WristCross,Motion.WristHeight),Motion.Extension*.9f,1);
        }
        if(Seat<=0 && Crowd<=0 && Out.Pose.GetNumBones()==65){
            if(!Motion.NoRightLeg)PlaceFoot(Out,9,1);
            if(!Motion.NoLeftLeg)PlaceFoot(Out,16,1);
        }
        return true;
    }
};
FAnimInstanceProxy* UCastMotion::CreateAnimInstanceProxy(){return new FCastProxy(this);}
void UCastMotion::DestroyAnimInstanceProxy(FAnimInstanceProxy* Proxy){delete static_cast<FCastProxy*>(Proxy);}
