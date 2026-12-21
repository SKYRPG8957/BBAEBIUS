"""Layer the mounted contact pose over the authored horse animation."""
def apply(root,adapt,add):
    add("ReinMotion.h","",(root/"Scripts/ReinMotion.h").read_text(encoding="utf8"))
    adapt("CastMotion.h",[
        ('#include "CastMotion.generated.h"', '''#include "CastMotion.generated.h"

struct FReinPose {
    int32 Neck[3]={INDEX_NONE,INDEX_NONE,INDEX_NONE};
    FVector LiftAxis=FVector::ForwardVector;
    float Tension=0;
};'''),
        ('    FBodyMotion Motion;', '    FBodyMotion Motion;\n    FReinPose Rein;')
    ])
    adapt("CastMotion.cpp",[
        ('    FBodyMotion Motion;', '    FBodyMotion Motion;\n    FReinPose Rein;'),
        ('Motion=State->Motion;', 'Motion=State->Motion;Rein=State->Rein;'),
        ('        if(Bank)Bank->Apply(Out,Motion);','''        if(Bank)Bank->Apply(Out,Motion);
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
        }''')
    ])
    adapt("Stable.inl",[
        ('struct FWarHorse{','#include "ReinMotion.h"\nstruct FWarHorse{\n    Sand::ReinMotion Reins;'),
        ('        Rest=Ref(Back);','''        Move->Rein.Neck[0]=Horse->GetBoneIndex("Neck1");
        Move->Rein.Neck[1]=Horse->GetBoneIndex("Neck2");
        Move->Rein.Neck[2]=Horse->GetBoneIndex("Neck3");
        Move->Rein.LiftAxis=FRotator(0,Facing,0).Vector()^FVector::UpVector;
        Rest=Ref(Back);'''),
        ('        float Speed=Ridden?Rider.speed:0;','''        float Speed=Ridden?Rider.speed:0;
        float FacingEnemy=Sand::dot((G.b.p-Rider.p).unit(),Rider.face);
        Move->Rein.Tension=Reins.update(Dt,G.distance(),FacingEnemy,Speed,Ridden&&G.b.hp>0);''')
    ])
