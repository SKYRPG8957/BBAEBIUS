#pragma once
#include "Duel.h"
#include "Engine/SkeletalMesh.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "PhysicsEngine/SkeletalBodySetup.h"
#include "Components/PoseableMeshComponent.h"

// Build kinematic shapes from the character's reference hierarchy. Ownership
// stays on the component, so the shared SK_Minwoo package is never modified.
struct FArenaContact
{
    UPhysicsAsset* Asset=nullptr;
    int Bone[Sand::ZoneCount]={};
    void Create(UPoseableMeshComponent* Body,USkeletalMesh* Mesh)
    {
        Asset=NewObject<UPhysicsAsset>(Body,NAME_None,RF_Transient);
        auto Add=[&](int Part,int Start,int End,double Radius,double From,double To){
            Bone[Part]=Start;
            USkeletalBodySetup* Setup=NewObject<USkeletalBodySetup>(Asset,NAME_None,RF_Transient);
            Setup->BoneName=Body->GetBoneName(Start);
            Setup->PhysicsType=PhysType_Kinematic;
            FTransform A(Mesh->GetComposedRefPoseMatrix(Start)),B(Mesh->GetComposedRefPoseMatrix(End));
            FVector Axis=A.InverseTransformPosition(B.GetLocation());
            auto& Capsule=Setup->AggGeom.SphylElems.AddDefaulted_GetRef();
            Capsule.Center=Axis*(.5*(From+To));
            Capsule.Length=float(Axis.Size()*(To-From));
            Capsule.Radius=float(Radius);
            Capsule.Rotation=FQuat::FindBetweenNormals(FVector::UpVector,Axis.GetSafeNormal()).Rotator();
            Asset->SkeletalBodySetups.Add(Setup);
        };
        Add(Sand::Chest,2,3,21,.13,.86);
        Add(Sand::Arm,13,14,10,.12,.92);
        Add(Sand::Leg,16,17,13,.14,.94);
        Add(Sand::Head,4,24,13,.19,.69);
        Add(Sand::SwordArm,6,7,10,.12,.92);
        Add(Sand::RearLeg,9,10,13,.14,.94);
        Asset->UpdateBodySetupIndexMap();
        Asset->UpdateBoundsBodiesArray();
        Body->SetPhysicsAsset(Asset,false);
    }
    void Publish(Sand::Fighter& F,const TArray<FTransform>& Pose,const FTransform& World)const
    {
        if(!Asset)return;
        for(int i=0;i<Sand::ZoneCount;++i){
            const auto& Shape=Asset->SkeletalBodySetups[i]->AggGeom.SphylElems[0];
            FTransform Frame=Pose[Bone[i]]*World;
            FVector Half=Shape.Rotation.RotateVector(FVector::UpVector)*(.5*Shape.Length);
            auto Offset=[&](FVector Local){
                FVector P=Frame.TransformPosition(Local)*.01;
                return Sand::V{float(P.X),float(P.Y),float(P.Z)}-F.p;
            };
            auto& Region=F.sockets.region[i];
            Region.a=Offset(Shape.Center-Half);
            Region.b=Offset(Shape.Center+Half);
            Region.radius=F.hasZone(i)?Shape.Radius*.01f*float(Frame.GetMaximumAxisScale()):0.f;
        }
    }
};
