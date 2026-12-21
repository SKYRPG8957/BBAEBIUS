// Coordinates in centimetres. Captured bend axes are evaluated in the
// component-space bind pose of the 65-bone actor, then mirrored at the left.
#include "PhysicsEngine/BodyInstance.h"
struct FHarvestedLimit {
    float X,Y,Z,Center,Range,Side;
    FVector Axis(bool Right)const{return FVector(Right?X:-X,Y,Right?Z:-Z).GetSafeNormal();}
};
#include "JointRanges.inl"

#include "PhysicsEngine/PhysicsAsset.h"
#include "PhysicsEngine/SkeletalBodySetup.h"
#include "PhysicsEngine/PhysicsConstraintTemplate.h"
#include "PhysicsEngine/ConstraintInstance.h"
#include "PhysicsEngine/SphylElem.h"

static UPhysicsAsset* MakeImpactRig(USkeletalMesh* Model, UObject* Owner)
{
    UPhysicsAsset* Rig = NewObject<UPhysicsAsset>(Owner);
    auto Ref=[&](FName Bone){
        const int32 Index=Model->GetRefSkeleton().FindBoneIndex(Bone);
        checkf(Index!=INDEX_NONE,TEXT("Required bone %s"),*Bone.ToString());
        return FTransform(Model->GetComposedRefPoseMatrix(Index));
    };
    auto Body=[&](FName Bone,FVector Start,FVector End,float Radius,FName Parent,
                  float Swing,float Flex,float Twist,float Weight,const FHarvestedLimit* Profile=nullptr,bool Right=true){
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
        Part->DefaultInstance.SetMassOverride(Weight);
        Part->DefaultInstance.AngularDamping=2.75f;
        Part->DefaultInstance.LinearDamping=.4f;
        int32 Id=Rig->SkeletalBodySetups.Add(Part);
        if(Parent.IsNone())return;
        auto* Joint=NewObject<UPhysicsConstraintTemplate>(Rig);
        FConstraintInstance& C=Joint->DefaultInstance;
        C.JointName=Bone; C.ConstraintBone1=Bone; C.ConstraintBone2=Parent;
        FQuat Basis=FQuat::Identity,Offset=FQuat::Identity;
        if(Profile){
            // X is Chaos twist. Centre the parent's twist frame on the
            // recorded flexion arc, so the straight limb sits near one stop.
            const FVector Axis=Profile->Axis(Right);
            Basis=FRotationMatrix::MakeFromXZ(Axis,End-Start).ToQuat();
            Offset=FQuat(Axis,FMath::DegreesToRadians(Profile->Center));
            Twist=Profile->Range;
            Flex=Profile->Side;
        }
        FTransform Child(Basis,Bind.GetLocation()),Anchor(Offset*Basis,Bind.GetLocation());
        C.SetRefFrame(EConstraintFrame::Frame1,Child.GetRelativeTransform(Bind));
        C.SetRefFrame(EConstraintFrame::Frame2,Anchor.GetRelativeTransform(Ref(Parent)));
        C.SetLinearXLimit(LCM_Locked,0);C.SetLinearYLimit(LCM_Locked,0);C.SetLinearZLimit(LCM_Locked,0);
        C.SetAngularSwing1Limit(ACM_Limited,Swing);
        C.SetAngularSwing2Limit(ACM_Limited,Flex);
        C.SetAngularTwistLimit(ACM_Limited,Twist);
        // Small positional cleanup addresses loose links at high impact.
        C.SetProjectionParams(true,.18f,.025f,7.f,46.f);
        C.SetDisableCollision(true);
        Rig->ConstraintSetup.Add(Joint);
        for(int32 K=0;K<Id;K++)
            if(Rig->SkeletalBodySetups[K]->BoneName==Parent)Rig->DisableCollision(K,Id);
    };
    auto Pos=[&](FName B){return Ref(B).GetLocation();};
    const auto Up=FVector::UpVector;
    const auto Hip=Pos("pelvis"),Neck=Pos("neck_01"),Head=Pos("head");
    Body("pelvis",Hip-Up*8,Hip+Up*14,12,NAME_None,0,0,0,12.f);
    Body("spine_01",Hip+Up*16,Neck-Up*4,15,"pelvis",26,35,22,24.f);
    Body("head",Head-Up*3,Head+Up*14,10,"spine_01",38,36,30,5.8f);
    for(bool Right:{true,false}){
        const FName Arm=Right?"upperarm_r":"upperarm_l", Elbow=Right?"lowerarm_r":"lowerarm_l";
        const FName Hand=Right?"hand_r":"hand_l",Leg=Right?"thigh_r":"thigh_l";
        const FName Knee=Right?"calf_r":"calf_l",Ankle=Right?"foot_r":"foot_l";
        Body(Arm,Pos(Arm),Pos(Elbow),6,"spine_01",76,80,76,2.45f);
        Body(Elbow,Pos(Elbow),Pos(Hand),5,Arm,56,0,0,1.62f,&ElbowLimit,Right);
        Body(Hand,Pos(Hand),Pos(Hand)+(Pos(Hand)-Pos(Elbow)).GetSafeNormal()*13,4.8f,Elbow,38,33,34,.71f);
        Body(Leg,Pos(Leg),Pos(Knee),8.4f,"pelvis",32,76,49,7.9f);
        Body(Knee,Pos(Knee),Pos(Ankle),6.5f,Leg,9,0,0,3.92f,&KneeLimit,Right);
        Body(Ankle,Pos(Ankle)-FVector(5,0,3),Pos(Ankle)+FVector(17,0,-3),5.2f,Knee,12,28,14,1.38f);
    }
    Rig->UpdateBodySetupIndexMap();
    Rig->UpdateBoundsBodiesArray();
    return Rig;
}

// The evaluated pose is the source of motion at hand-off. Sample relative
// to the pelvis so a fast root translation is applied only once. Incomplete
// poses, teleports and sample gaps discard *all* momentum for the frame.
struct FImpactMotion {
    struct FLink {
        FName Name;
        FVector Point=FVector::ZeroVector;
        FQuat Orientation=FQuat::Identity;
        FVector Velocity=FVector::ZeroVector;
        FVector Spin=FVector::ZeroVector;
    };
    FLink Links[15]={{"pelvis"},{"spine_01"},{"head"},
        {"upperarm_r"},{"lowerarm_r"},{"hand_r"},{"thigh_r"},{"calf_r"},{"foot_r"},
        {"upperarm_l"},{"lowerarm_l"},{"hand_l"},{"thigh_l"},{"calf_l"},{"foot_l"}};
    bool First=true,Ready=false;
    FVector Travel=FVector::ZeroVector;
    void Sample(USkeletalMeshComponent* Body,float Dt){
        if(Dt<=.0001f)return;
        FTransform Pose[15];
        for(int I=0;I<15;++I){
            Pose[I]=Body->GetSocketTransform(Links[I].Name);
            if(Pose[I].ContainsNaN()){First=true;Ready=false;return;}
        }
        const FVector Delta=Pose[0].GetLocation()-Links[0].Point;
        Ready=!First&&Dt>=.002f&&Dt<=.10f&&Delta.Size()<FMath::Max(38.,2100.*Dt);
        First=false;
        Travel=Ready?(Delta/Dt).GetClampedToMaxSize(1320.):FVector::ZeroVector;
        for(int I=0;I<15;++I){
            auto& L=Links[I];
            FVector Relative=Pose[I].GetLocation()-L.Point-Delta;
            FQuat Change=Pose[I].GetRotation()*L.Orientation.Inverse();
            Change.EnforceShortestArcWith(FQuat::Identity);
            if(Ready&&Relative.Size()<FMath::Max(17.,1150.*Dt)){
                L.Velocity=FMath::Lerp(L.Velocity,(Relative/Dt).GetClampedToMaxSize(523.),.72);
                L.Spin=FMath::Lerp(L.Spin,(Change.ToRotationVector()/Dt).GetClampedToMaxSize(15.5),.68);
            }else L.Velocity=L.Spin=FVector::ZeroVector;
            L.Point=Pose[I].GetLocation();L.Orientation=Pose[I].GetRotation();
        }
    }
    void Release(USkeletalMeshComponent* Body,const Sand::Fighter& F,bool Riding){
        const FVector Push=WorldPoint(F.push.len()>.1f?F.push.unit():F.face*(-1));
        const double Drive=F.trauma.kick;
        const FVector Arrival=WorldPoint(F.trauma.arrival).GetClampedToMaxSize(Riding?1550.:880.);
        FVector Carry=Ready?FMath::Lerp(Arrival,Travel,.71):Arrival;
        Carry=Carry.GetClampedToMaxSize(Riding?1440.:950.);
        FVector Launch=Push*(1.23*Drive)+Carry*(Riding?.92:.79)+FVector(0,0,27);
        if(Riding){
            const FVector Right=WorldPoint(F.face.right()).GetSafeNormal();
            const double Side=(Right|Push)<0?-1.:1.;
            // Out of the stirrups. Keep forward momentum and separate
            // sideways before gravity brings the hips below the saddle.
            Launch+=Right*(Side*112.)+FVector(0,0,44);
        }
        Body->SetAllPhysicsLinearVelocity(Launch);
        int Count=0;
        float Fastest=0;
        for(const FLink& L:Links){
            FBodyInstance* Part=Body->GetBodyInstance(L.Name);
            if(!Part||!Part->IsInstanceSimulatingPhysics())continue;
            // Convert velocity at the tracked joint to centre-of-mass velocity.
            const FVector Arm=(Part->GetCOMPosition()-L.Point).GetClampedToMaxSize(32.);
            const FVector Spin=L.Spin*.75;
            const FVector Speed=Launch+(L.Velocity*.73+(Spin^Arm)).GetClampedToMaxSize(382.);
            Part->SetLinearVelocity(Speed,false);
            Part->SetAngularVelocityInRadians(Spin,false);
            Fastest=FMath::Max(Fastest,float(Speed.Size()));
            Count++;
        }
        FName Hit="spine_01";
        if(F.lastBone>=1&&F.lastBone<=18)Hit=Body->GetBoneName(F.lastBone);
        else if(F.lastZone==Sand::Head&&!F.headLost)Hit="head";
        else if(F.lastZone==Sand::Leg)Hit=F.missingLeg(true)?"thigh_l":"thigh_r";
        if(Hit=="neck_01")Hit="head";
        if(Hit=="clavicle_r"||Hit=="clavicle_l")Hit="spine_01";
        auto* Struck=Body->GetBodyInstance(Hit);
        if(!Struck||!Struck->IsInstanceSimulatingPhysics())Hit="spine_01";
        Body->AddImpulse(Push*(2.31*Drive)+FVector(0,0,34),Hit,true);
        UE_LOG(LogTemp,Display,TEXT("HANDOFF measured=%d active=%d fastest_cm_s=%.1f root_cm_s=%.1f bone=%s"),
               int(Ready),Count,Fastest,Carry.Size(),*Hit.ToString());
    }
};
