#include "Terraces.h"

// Include after RollingStones.inl. The arena owns both reference mesh batches.
// Keep the throw slots out of their instance arrays and the foot collision
// solver, including when the bridge temporarily appends a new gravel row.
struct FCrowdStoneView {
    struct FSlot {
        TWeakObjectPtr<UStaticMeshComponent> Part;
        FRollingStones::FShape Shape{};
        Sand::V LastRotation{};
        unsigned Serial=0;
        bool Sleeping=false;
        void Hide(){
            if(Serial)if(auto* Body=Part.Get())Body->SetVisibility(false);
            Serial=0;
        }
    };
    FSlot Slots[Sand::StandStones::Capacity]{};
    int Rendered=0;

    void Update(const Sand::Spectacle& Crowd,const FRollingStones& Gravel){
        Rendered=0;
        for(int I=0;I<Sand::StandStones::Capacity;++I){
            auto& Slot=Slots[I];
            // The same component follows the grasp and then the flight. The
            // reservation already names the eventual mesh, radius and serial.
            const auto& Shot=Crowd.stones.visible(I);
            if(!Shot.serial){Slot.Hide();continue;}
            auto* Source=Gravel.Batch[Shot.model];
            if(!Source||!Source->GetOwner()||!Source->GetStaticMesh()){Slot.Hide();continue;}
            auto* Body=Slot.Part.Get();
            if(Body&&Body->GetOwner()!=Source->GetOwner()){
                Body->DestroyComponent();
                Body=nullptr;
            }
            if(!Body){
                Body=NewObject<UStaticMeshComponent>(Source->GetOwner());
                Body->SetMobility(EComponentMobility::Movable);
                Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Body->SetGenerateOverlapEvents(false);
                Body->SetCanEverAffectNavigation(false);
                Body->SetVisibility(false);
                Slot.Part=Body;Slot.Serial=0;
            }
            auto& Shape=Slot.Shape;
            const auto& Rock=Shot.rock;
            const bool Fresh=Slot.Serial!=Shot.serial||Body->GetStaticMesh()!=Source->GetStaticMesh();
            if(Fresh){
                const FBox Box=Source->GetStaticMesh()->GetBoundingBox();
                if(!(Box.GetSize().GetMin()>.001)){Slot.Hide();continue;}
                Body->SetStaticMesh(Source->GetStaticMesh());
                for(int K=0;K<Source->GetNumMaterials();++K)Body->SetMaterial(K,Source->GetMaterial(K));
                Shape.Center=Box.GetCenter();
                Shape.Scale=FVector(218,188,176)*Rock.radius/Box.GetSize();
                Shape.Spin=FQuat(FVector::UpVector,Sand::AudienceSeats::angle(Shot.seat))*
                    FQuat(FVector::RightVector,.87);
                Slot.LastRotation={};Slot.Serial=Shot.serial;Slot.Sleeping=false;
            }
            ++Rendered;
            if(Slot.Sleeping&&!Rock.awake)continue;
            const Sand::V Delta=Rock.rotation-Slot.LastRotation;
            Slot.LastRotation=Rock.rotation;
            const double Angle=Delta.len();
            if(Angle>.000001)
                Shape.Spin=(FQuat(WorldPoint(Delta).GetSafeNormal(),Angle)*Shape.Spin).GetNormalized();
            Body->SetWorldTransform(Shape.Transform(Rock));
            if(!Body->IsRegistered())Body->RegisterComponent();
            if(Fresh)Body->SetVisibility(true);
            Slot.Sleeping=!Rock.awake;
        }
    }
};
