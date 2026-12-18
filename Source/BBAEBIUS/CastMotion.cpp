#include "CastMotion.h"
#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimationPoseData.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/PackageName.h"
#include "ProceduralMeshComponent.h"
#include "TwoBoneIK.h"
#include "Sandal.inl"
#include "GroundPose.inl"

struct FCastProxy final : FAnimInstanceProxy {
    TUniquePtr<FGroundPose> Footwork;
    Sand::BodyReaction Body;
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
        Body=State->Body;
        if(State->Ground.ShowSoles&&!Footwork)Footwork=MakeUnique<FGroundPose>();
        if(Footwork)Footwork->Prepare(State->GetSkelMeshComponent(),State->Ground,Dt);
        A=State->Takes[State->Current];B=State->Takes[State->Previous];
        TimeA=State->At;TimeB=State->From;T=State->Mix;Down=State->Down;Brace=State->Weight;Ready=State->Stride;Seat=State->Seat;Lean=State->Lean;Crawl=State->Crawl;Drag=State->Drag;Tilt=State->Tilt;Labor=State->Labor;Flinch=State->Flinch;Crowd=State->Crowd;Beat=State->Beat;
    }
    virtual void PostEvaluate(UAnimInstance* In) override{
        FAnimInstanceProxy::PostEvaluate(In);
        if(Footwork&&Branch==INDEX_NONE){
            Footwork->Finish(In->GetSkelMeshComponent());
            CastChecked<UCastMotion>(In)->GroundResult=Footwork->Result;
        }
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
        FVector Bend=Shoulder+Along*X+Pole*FMath::Sqrt(FMath::Max(0.,A*A-X*X));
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
            if(Branch==4||Branch==13){
                Out.Pose[FCompactPoseBoneIndex(2)]=FTransform::Identity;
                Out.Pose[FCompactPoseBoneIndex(Branch==4?3:12)]=FTransform::Identity;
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
        if(Ready>.001f){
            Reach(Out,6,FVector(31,36,103),Ready,1);
            if(!Body.active||Body.shieldArm)Reach(Out,13,FVector(36,-31,116),Ready,-1);
        }
        if(!Body.active||Body.shieldArm)Reach(Out,13,FVector(46,-10,135),Brace,-1);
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
        if(Crawl>0 && Out.Pose.GetNumBones()==65){
            auto& Hips=Out.Pose[FCompactPoseBoneIndex(1)];
            Hips.SetTranslation(FMath::Lerp(Hips.GetTranslation(),FVector(0,0,20+1.5*Drag),double(Crawl)));
            Hips.SetRotation(FQuat(FVector(-FMath::Sin(Tilt),FMath::Cos(Tilt),0),1.32*Crawl)*Hips.GetRotation());
            auto Curl=[&](int Id,double Angle){
                auto& B=Out.Pose[FCompactPoseBoneIndex(Id)];
                B.SetRotation(FQuat(FVector::RightVector,Angle*Crawl)*B.GetRotation());
            };
            Curl(2,-.24);Curl(3,-.78);
            Curl(9,.14*Drag);Curl(16,-.14*Drag);
            if(!Body.active||Body.shieldArm)Reach(Out,13,FVector(49+16*Drag,-23,9),Crawl,-1);
            Reach(Out,6,FVector(45-14*Drag,26,16),Crawl*(1-Ready*.2f),1);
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
        if(Down>0 && Out.Pose.GetNumBones()==65){
            Out.Pose[FCompactPoseBoneIndex(1)].AddToTranslation(FVector(0,0,-Down*23));
            for(int N:{9,16}){
                auto& Thigh=Out.Pose[FCompactPoseBoneIndex(N)];
                auto& Calf=Out.Pose[FCompactPoseBoneIndex(N+1)];
                Thigh.SetRotation(FQuat(FVector::RightVector,-.74*Down)*Thigh.GetRotation());
                Calf.SetRotation(FQuat(FVector::RightVector,1.44*Down)*Calf.GetRotation());
            }
        }
        if(Body.active&&Out.Pose.GetNumBones()==65){
            auto Twist=[&](int I,FVector Axis,float Angle){
                auto& Part=Out.Pose[FCompactPoseBoneIndex(I)];
                Part.SetRotation((FQuat(Axis,Angle)*Part.GetRotation()).GetNormalized());
            };
            auto& Hip=Out.Pose[FCompactPoseBoneIndex(1)];
            Hip.AddToTranslation(FVector(0,Body.oneLeg?6.:0.,(Body.hop*12-Body.drop)*(1-Crawl)*(1-Seat)));
            Twist(2,FVector::RightVector,Body.chestPitch);
            Twist(2,FVector::ForwardVector,Body.chestRoll+Body.shake);
            Twist(2,FVector::UpVector,Body.turn);
            Twist(3,FVector::RightVector,Body.head-Body.chestPitch*.37f);
            Twist(6,FVector::ForwardVector,-2*Body.shake);
            if(Body.oneLeg){
                Twist(9,FVector::RightVector,-.38f+.26f*Body.hop);
                Twist(10,FVector::RightVector,.77f-.53f*Body.hop);
                Twist(11,FVector::RightVector,-.39f+.27f*Body.hop);
                Twist(6,FVector::ForwardVector,.64f-.22f*Body.hop);
            }
            const double HandX=FMath::Cos(Tilt)*38;
            if(Body.shieldArm)Reach(Out,13,FVector(HandX,-36,8),Body.braceLeft,-1);
            Reach(Out,6,FVector(HandX,34,9),Body.braceRight,1);
        }
        if(Footwork)Footwork->Apply(Out.Pose);
        return true;
    }
};
FAnimInstanceProxy* UCastMotion::CreateAnimInstanceProxy(){return new FCastProxy(this);}
void UCastMotion::DestroyAnimInstanceProxy(FAnimInstanceProxy* Proxy){delete static_cast<FCastProxy*>(Proxy);}
