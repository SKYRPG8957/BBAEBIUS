#include "CastMotion.h"
#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimationPoseData.h"
#include "Recorded.inl"

struct FCastProxy final : FAnimInstanceProxy {
    const FRecordedBody* Bank=nullptr;
    FBodyMotion Motion;
    FReinPose Rein;
    float GuardLift=0;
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
        Bank=FRecordedBody::Get();Motion=State->Motion;Rein=State->Rein;GuardLift=State->GuardLift;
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
    void FloorLeg(FPoseContext& Out,int N,double Weight) const{
        auto Local=[&](int I)->FTransform&{return Out.Pose[FCompactPoseBoneIndex(I)];};
        const FTransform Parent=Local(1)*Local(0);
        FTransform Upper=Local(N)*Parent;
        FTransform Lower=Local(N+1)*Upper;
        const FTransform Ankle=Local(N+2)*Lower;
        FVector Hip=Upper.GetLocation(),Knee=Lower.GetLocation(),Foot=Ankle.GetLocation();
        double Minimum=FMath::Min(Ankle.TransformPosition(FVector(-6,0,-10.8)).Z,
                                  Ankle.TransformPosition(FVector(18,0,-10.8)).Z);
        double Raise=FMath::Max(5.7-Foot.Z,.75-Minimum);
        if(Raise<.01&&Motion.Shuffle<.001f)return;
        FVector Goal=Foot+FVector::UpVector*FMath::Clamp(Raise,0.,32.)*Weight;
        FQuat Sole=Ankle.GetRotation();
        if(Motion.Shuffle>.001f){
            // Foot phase travels by one pi per 44 cm. During contact, retreat
            // at precisely the component speed. Recover with matched end slopes.
            double Side=N==9?1.:-1.;
            double U=FMath::Fmod(Motion.FootPhase/(2.*UE_DOUBLE_PI)+(N==9?.5:0.),1.);
            constexpr double Stance=.34;
            double Swing=FMath::Clamp((U-Stance)/(1.-Stance),0.,1.);
            double Along=88.*(Stance*.5-U+Swing*Swing*(3.-2.*Swing));
            double Lift=FMath::Sin(UE_DOUBLE_PI*Swing);
            // Stagger feet fore and aft as they pass. Keep the support knee
            // on its own side of the body, even when direction is reversed.
            double Lateral=FMath::Max(5.,21.5+Side*Along*Motion.FootY);
            FVector Step(Along*Motion.FootX-Side*7.,Side*Lateral,11.65+9.*Lift*Lift);
            Goal=FMath::Lerp(Goal,Step,double(Motion.Shuffle));
            FQuat Flat=FQuat(FVector::UpVector,.11*Side+.19*Motion.FootY);
            Sole=FQuat::Slerp(Sole,Flat,double(Motion.Shuffle)).GetNormalized();
        }
        double ThighLength=(Knee-Hip).Size(),ShinLength=(Foot-Knee).Size();
        if(ThighLength<2||ShinLength<2)return;
        const FVector Line=(Goal-Hip).GetSafeNormal();
        double D=FMath::Clamp((Goal-Hip).Size(),FMath::Abs(ThighLength-ShinLength)+.1,ThighLength+ShinLength-.05);
        double X=(D*D+ThighLength*ThighLength-ShinLength*ShinLength)/(2*D);
        FVector Pole=FVector::VectorPlaneProject(Knee-Hip,(Foot-Hip).GetSafeNormal());
        if(Pole.SizeSquared()<1.)Pole=Parent.GetUnitAxis(EAxis::X);
        if(Motion.Shuffle>.001f)Pole=FMath::Lerp(Pole.GetSafeNormal(),FVector(1.,N==9?.19:-.19,0.),double(Motion.Shuffle));
        Pole=FVector::VectorPlaneProject(Pole,Line).GetSafeNormal();
        if(Pole.IsNearlyZero())return;
        FVector Bend=Hip+Line*X+Pole*FMath::Sqrt(FMath::Max(0.,ThighLength*ThighLength-X*X));
        if(Bend.Z<5.6){
            const FVector Elevated=FVector::VectorPlaneProject(FVector::UpVector,Line).GetSafeNormal();
            const double Radius=FMath::Sqrt(FMath::Max(.01,ThighLength*ThighLength-X*X));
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
        Local(N+2).SetRotation((Lower.GetRotation().Inverse()*Sole).GetNormalized());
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
            const double High=Motion.HighGrip;
            Reach(Out,6,FMath::Lerp(FVector(31,36,103),FVector(54,26,143),High),Ready,1);
            Reach(Out,13,FVector(36,-31,116),Ready,-1);
        }
        Reach(Out,13,FVector(48,-17,120+GuardLift*.68+FMath::Max(GuardLift,0.f)*.32),Brace,-1);
        if(Out.Pose.GetNumBones()==65 && Motion.Strength<.98f && Crowd<=0){
            auto& Chest=Out.Pose[FCompactPoseBoneIndex(2)];
            auto& Neck=Out.Pose[FCompactPoseBoneIndex(3)];
            auto& Head=Out.Pose[FCompactPoseBoneIndex(4)];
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
        if(Motion.Prone>.001f && Out.Pose.GetNumBones()==65){
            // The free hand plants while the sword hand is lifted to attack.
            // Twisting hips transfer each pull into the opposite shoulder.
            float Weight=Motion.Prone;
            double Pull=Motion.Gait*FMath::Sin(Motion.Phase);
            double Lift=Motion.Gait*FMath::Cos(Motion.Phase);
            double Strike=Motion.Attack;
            double Load=Motion.NoShield?1.:.62;
            auto Rotate=[&](int Id,double Pitch,double Roll,double Yaw){
                auto& Bone=Out.Pose[FCompactPoseBoneIndex(Id)];
                const FQuat Aim=FQuat(FVector::UpVector,Yaw)*FQuat(FVector::ForwardVector,Roll)
                    *FQuat(FVector::RightVector,Pitch);
                Bone.SetRotation(FQuat::Slerp(Bone.GetRotation(),Aim,double(Weight)).GetNormalized());
            };
            auto& Hips=Out.Pose[FCompactPoseBoneIndex(1)];
            FVector Pelvis(3+1.9*FMath::Abs(Lift),-2.8*Pull,17.9+1.1*FMath::Abs(Lift)+Motion.Impact*2);
            Hips.SetTranslation(FMath::Lerp(Hips.GetTranslation(),Pelvis,double(Weight)));
            Rotate(1,1.51,.024*Pull,.1*Pull);
            Rotate(2,-.244-.029*Motion.Inhale-.076*Strike,-.12*Pull-.13*Strike,-.065*Pull);
            Rotate(3,-.86+.055*Lift,0,-.12*Strike);
            Rotate(4,-.13-.064*Motion.Inhale,0,.036*Pull);
            for(int N:{9,16}){
                double Sign=N==9?1.:-1.;
                bool Disabled=N==9?Motion.NoRightLeg:Motion.NoLeftLeg;
                double Flex=Disabled?0.:FMath::Max(0.,Sign*Lift);
                Rotate(N,.035-.046*Flex,Sign*(.158+.34*Flex),.024*Pull);
                Rotate(N+1,.022+.25*Flex,Sign*(-.03-.25*Flex),0);
                Rotate(N+2,.52+.19*Flex,0,0);
            }
            if(!Motion.NoShield)Reach(Out,13,FVector(59+22*Pull*Load,-30+4*Strike,10+9*FMath::Max(0.,Lift)),Weight,-1);
            if(!Motion.NoSword)Reach(Out,6,FVector(64-20*Pull+34*Strike,32-11*Strike,14+12*FMath::Max(0.,-Lift)+8*Strike),Weight,1);
        }
        if(Seat>0 && Out.Pose.GetNumBones()==65){
            auto& Hips=Out.Pose[FCompactPoseBoneIndex(1)];
            Hips.SetTranslation(FMath::Lerp(Hips.GetTranslation(),FVector(0,0,88.2),double(Seat)));
            auto& Spine=Out.Pose[FCompactPoseBoneIndex(2)];
            Spine.SetRotation(FQuat(FVector::RightVector,(.11+.21*Lean)*Seat)*Spine.GetRotation());
            for(int N:{9,16}){
                double Sign=N==9?1:-1;
                auto& Leg=Out.Pose[FCompactPoseBoneIndex(N)];
                auto& Knee=Out.Pose[FCompactPoseBoneIndex(N+1)];
                auto& Foot=Out.Pose[FCompactPoseBoneIndex(N+2)];
                FQuat Thigh=FQuat(FVector::ForwardVector,.84*Sign)*FQuat(FVector::RightVector,-.71);
                Leg.SetRotation(FQuat::Slerp(Leg.GetRotation(),Thigh,Seat));
                Knee.SetRotation(FQuat::Slerp(Knee.GetRotation(),Thigh.Inverse()*FQuat(FVector::RightVector,.44),Seat));
                Foot.SetRotation(FQuat::Slerp(Foot.GetRotation(),FQuat(FVector::RightVector,-.36),Seat));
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
        if(Out.Pose.GetNumBones()==65&&(Motion.LookYaw||Motion.LookPitch)){
            for(int I:{3,4}){
                const double Weight=I==3?.36:.64;
                auto& Joint=Out.Pose[FCompactPoseBoneIndex(I)];
                const FQuat Look=FRotator(Motion.LookPitch*Weight,Motion.LookYaw*Weight,0).Quaternion();
                Joint.SetRotation((Joint.GetRotation()*Look).GetNormalized());
            }
        }
        if(Motion.ProtectSide>.001f&&!Motion.NoShield){
            Reach(Out,13,FVector(18,-43,114),Motion.ProtectSide,-1);
        }
        if(Motion.Extension>.001f){
            Reach(Out,6,FVector(Motion.ReachDepth,16+Motion.WristCross,Motion.WristHeight),Motion.Extension*.9f,1);
        }
        if(Motion.InheritArms>.001f&&Out.Pose.GetNumBones()==65){
            const auto Chest=Out.Pose[FCompactPoseBoneIndex(2)]*
                Out.Pose[FCompactPoseBoneIndex(1)]*Out.Pose[FCompactPoseBoneIndex(0)];
            auto Follow=[&](int Joint,const FVector& Local,double Side){
                FVector P=Chest.TransformPosition(Local);
                P.Z=FMath::Max(8.,P.Z);
                Reach(Out,Joint,P,Motion.InheritArms,Side);
            };
            if(!Motion.NoSword)Follow(6,Motion.LastRight,1);
            if(!Motion.NoShield)Follow(13,Motion.LastLeft,-1);
        }
        if(Out.Pose.GetNumBones()==65&&Crowd==0&&Seat==0&&(Motion.PalmR>0||Motion.PalmL>0)){
            // Keep the authored roll. Only brace once a wrist is close enough
            // to carry load, then release it as the knee and sole take over.
            auto Joint=[&](int I)->FTransform&{return Out.Pose[FCompactPoseBoneIndex(I)];};
            const auto Chest=Joint(2)*Joint(1)*Joint(0);
            auto BracePalm=[&](int I,float Palm,float Knee,float Foot,float Side){
                if(Palm<.001f)return;
                const auto Hand=Joint(I+2)*Joint(I+1)*Joint(I)*Joint(I-1)*Chest;
                auto At=Hand.GetLocation();
                const double Near=1.-FMath::SmoothStep(11.,24.,At.Z);
                const float Load=FMath::Min(1.f,1.6f*Palm+.32f*Knee)*(1-Foot);
                if(Near<=0||Load<=0)return;
                At.Z=FMath::Clamp(At.Z-6.,7.5,9.);
                Reach(Out,I,At,float(Load*Near),Side);
            };
            BracePalm(6,Motion.PalmR,Motion.KneeR,Motion.FootR,1);
            BracePalm(13,Motion.PalmL,Motion.KneeL,Motion.FootL,-1);
        }
        if(Motion.Gripping&&!Motion.NoSword&&Out.Pose.GetNumBones()==65){
            auto Joint=[&](int I)->FTransform&{return Out.Pose[FCompactPoseBoneIndex(I)];};
            const FTransform Lower=Joint(7)*Joint(6)*Joint(5)*Joint(2)*Joint(1)*Joint(0);
            Joint(8).SetRotation((Lower.GetRotation().Inverse()*Motion.RightGrip).GetNormalized());
        }
        if(Seat<=0 && Crowd<=0 && Out.Pose.GetNumBones()==65){
            if(Motion.Shuffle>.001f){
                auto& Root=Out.Pose[FCompactPoseBoneIndex(1)];
                FVector P=Root.GetLocation();
                P.Z=FMath::Lerp(P.Z,79.8+1.45*FMath::Cos(2.*Motion.FootPhase),double(Motion.Shuffle));
                P.Y=FMath::Lerp(P.Y,-2.7*FMath::Sin(Motion.FootPhase),double(Motion.Shuffle));
                Root.SetLocation(P);
            }
            if(!Motion.NoRightLeg)FloorLeg(Out,9,1);
            if(!Motion.NoLeftLeg)FloorLeg(Out,16,1);
        }
        return true;
    }
};
FAnimInstanceProxy* UCastMotion::CreateAnimInstanceProxy(){return new FCastProxy(this);}
void UCastMotion::DestroyAnimInstanceProxy(FAnimInstanceProxy* Proxy){delete static_cast<FCastProxy*>(Proxy);}
