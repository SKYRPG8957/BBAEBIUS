// All coordinates in centimetres. Joint frames share the authored bind orientation.
#include "PhysicsEngine/PhysicsAsset.h"
#include "PhysicsEngine/SkeletalBodySetup.h"
#include "PhysicsEngine/PhysicsConstraintTemplate.h"
#include "PhysicsEngine/ConstraintInstance.h"
#include "PhysicsEngine/SphylElem.h"

static UPhysicsAsset* MakeImpactRig(USkeletalMesh* Model,UObject* Owner,const USkeletalMeshComponent* Release=nullptr)
{
    UPhysicsAsset* Rig = NewObject<UPhysicsAsset>(Owner);
    auto Ref=[&](FName Bone){
        const int32 Index=Model->GetRefSkeleton().FindBoneIndex(Bone);
        checkf(Index!=INDEX_NONE,TEXT("Required bone %s"),*Bone.ToString());
        return FTransform(Model->GetComposedRefPoseMatrix(Index));
    };
    auto Body=[&](FName Bone,FVector Start,FVector End,float Radius,FName Parent,
                  float Swing,float Flex,float Twist){
        FTransform Bind=Ref(Bone);
        USkeletalBodySetup* Part=NewObject<USkeletalBodySetup>(Rig);
        Part->BoneName=Bone;
        Part->PhysicsType=PhysType_Default;
        Part->CollisionTraceFlag=CTF_UseSimpleAsComplex;
        FKSphylElem Capsule;
        Capsule.Center=Bind.InverseTransformPosition((Start+End)*.5);
        Capsule.Rotation=FRotationMatrix::MakeFromZ(Bind.InverseTransformVectorNoScale(End-Start)).Rotator();
        Capsule.Radius=Radius;
        Capsule.Length=FMath::Max(1.,(End-Start).Length()-Radius*1.35);
        Part->AggGeom.SphylElems.Add(Capsule);
        Part->DefaultInstance.AngularDamping=3.6f;
        Part->DefaultInstance.LinearDamping=.4f;
        if(Release)Part->DefaultInstance.SetMaxDepenetrationVelocity(75.f);
        int32 Id=Rig->SkeletalBodySetups.Add(Part);
        if(Parent.IsNone())return;
        auto* Joint=NewObject<UPhysicsConstraintTemplate>(Rig);
        FConstraintInstance& C=Joint->DefaultInstance;
        C.JointName=Bone; C.ConstraintBone1=Bone; C.ConstraintBone2=Parent;
        FTransform Pivot(FQuat::Identity,Bind.GetLocation());
        C.SetRefFrame(EConstraintFrame::Frame1,Pivot.GetRelativeTransform(Bind));
        C.SetRefFrame(EConstraintFrame::Frame2,Pivot.GetRelativeTransform(Ref(Parent)));
        if(Release){
            // A kneeling leg can start far outside the upright swing cone.
            // Put both anchors on the actual pivot and centre the flexion
            // arc between the release pose and extension. Chaos should not
            // have to kick the knee straight on the first physics substep.
            FTransform A=Release->GetSocketTransform(Bone,RTS_Component);
            FTransform B=Release->GetSocketTransform(Parent,RTS_Component);
            // A heavier build only widens a bone. A hidden one is near zero.
            if(A.GetScale3D().GetAbsMin()>.5&&B.GetScale3D().GetAbsMin()>.5){
                A.SetScale3D(FVector::OneVector);B.SetScale3D(FVector::OneVector);
                const FQuat Now=(Pivot.GetRelativeTransform(Bind)*A).GetRotation();
                const FQuat Straight=(Pivot.GetRelativeTransform(Ref(Parent))*B).GetRotation();
                FQuat Arc=(Now*Straight.Inverse()).GetNormalized();
                Arc.EnforceShortestArcWith(FQuat::Identity);
                FVector Axis;
                double Angle=0;
                Arc.ToAxisAndAngle(Axis,Angle);
                const double Half=.5*Angle;
                const bool Bent=Angle>FMath::DegreesToRadians(12.);
                const FQuat Basis=Bent?FRotationMatrix::MakeFromY(Axis).ToQuat():Now;
                const FQuat Centre=Bent?FQuat(Axis,-Half)*Basis:Basis;
                const FVector Anchor=A.GetLocation();
                C.SetRefFrame(EConstraintFrame::Frame1,FTransform(Basis,Anchor).GetRelativeTransform(A));
                C.SetRefFrame(EConstraintFrame::Frame2,FTransform(Centre,Anchor).GetRelativeTransform(B));
                if(Bent)Flex=FMath::Max(Flex,float(FMath::RadiansToDegrees(Half)+4.));
            }
        }
        C.SetLinearXLimit(LCM_Locked,0);C.SetLinearYLimit(LCM_Locked,0);C.SetLinearZLimit(LCM_Locked,0);
        C.SetAngularSwing1Limit(ACM_Limited,Swing);
        C.SetAngularSwing2Limit(ACM_Limited,Flex);
        C.SetAngularTwistLimit(ACM_Limited,Twist);
        C.SetDisableCollision(true);
        Rig->ConstraintSetup.Add(Joint);
        for(int32 K=0;K<Id;K++)
            if(Rig->SkeletalBodySetups[K]->BoneName==Parent)Rig->DisableCollision(K,Id);
    };
    auto Pos=[&](FName B){return Ref(B).GetLocation();};
    const auto Up=FVector::UpVector;
    const auto Hip=Pos("pelvis"),Neck=Pos("neck_01"),Head=Pos("head");
    Body("pelvis",Hip-Up*8,Hip+Up*14,12,NAME_None,0,0,0);
    Body("spine_01",Hip+Up*16,Neck-Up*4,15,"pelvis",26,35,22);
    Body("head",Head-Up*3,Head+Up*14,10,"spine_01",38,36,30);
    for(bool Right:{true,false}){
        const FName Arm=Right?"upperarm_r":"upperarm_l", Elbow=Right?"lowerarm_r":"lowerarm_l";
        const FName Hand=Right?"hand_r":"hand_l",Leg=Right?"thigh_r":"thigh_l";
        const FName Knee=Right?"calf_r":"calf_l",Ankle=Right?"foot_r":"foot_l";
        Body(Arm,Pos(Arm),Pos(Elbow),6,"spine_01",76,80,76);
        Body(Elbow,Pos(Elbow),Pos(Hand),5,Arm,75,18,40);
        Body(Hand,Pos(Hand),Pos(Hand)+(Pos(Hand)-Pos(Elbow)).GetSafeNormal()*13,4.8f,Elbow,38,33,34);
        Body(Leg,Pos(Leg),Pos(Knee),8.4f,"pelvis",25,66,36);
        Body(Knee,Pos(Knee),Pos(Ankle),6.5f,Leg,9,80,10);
        Body(Ankle,Pos(Ankle)-FVector(5,0,3),Pos(Ankle)+FVector(17,0,-3),5.2f,Knee,12,28,14);
    }
    Rig->UpdateBodySetupIndexMap();
    Rig->UpdateBoundsBodiesArray();
    return Rig;
}
