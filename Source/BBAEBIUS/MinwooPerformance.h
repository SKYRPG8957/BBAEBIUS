#pragma once

#include "Scene.h"
#include "ArenaLocks.h"
#include "ArenaContact.h"
#include "Components/PoseableMeshComponent.h"
#include "Animation/AnimSequence.h"
#include "Animation/MorphTarget.h"
#include "Engine/SkeletalMesh.h"
#include "GroomComponent.h"
#include "GroomAsset.h"
#include "UObject/StrongObjectPtr.h"

// The duel clock owns playback. A hit-stop freezes both the evaluated skeleton
// and the equipment, including the exact frame from which a part breaks away.
struct FMinwooPerformance
{
    enum Take { Idle, Walk, Jog, Run, Cut, CrossCut, Finish, Hurt, Chop, Roll, Dash, Guard, Count };
    TStrongObjectPtr<UAnimSequence> Clips[Count];
    UPoseableMeshComponent* Body=nullptr;
    UGroomComponent* Hair=nullptr;
    FStrandMotion Silhouette;
    FArenaContact Contact;
    bool Rival=false;
    TArray<FTransform> CS,Previous;
    FQuat SoleRef[2];
    float Clock=0,Stride=0,Block=0,Flinch=0,LastPace=0,Lean=0;
    int LastAttack=0;
    bool Playing=false;
    struct FFoot {
        FVector Contact=FVector::ZeroVector;
        float Plant=0;
    } Feet[2];
    static FVector Cm(Sand::V V){return FVector(V.x,V.y,V.z)*100.;}
    static Sand::V Metres(FVector V){return {float(.01*V.X),float(.01*V.Y),float(.01*V.Z)};}
    bool Create(AActor* Owner,bool Opponent)
    {
        Rival=Opponent;
        auto* Mesh=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Headland/Cast/Littoral41/SK_Minwoo.SK_Minwoo"));
        if(!Mesh || Mesh->GetRefSkeleton().GetNum()!=65)return false;
        const TCHAR* Keys[]={TEXT("idle"),TEXT("walk"),TEXT("jog"),TEXT("run"),TEXT("attack"),
            TEXT("attack2"),TEXT("attack3"),TEXT("hurt"),TEXT("chop"),TEXT("roll"),TEXT("dash"),TEXT("guard")};
        for(int K=0;K<Count;++K){
            FString Path=FString::Printf(TEXT("/Game/Headland/Cast/%s/A_Minwoo_%s.A_Minwoo_%s"),
                K<Cut?TEXT("Portrait24"):TEXT("Littoral41"),Keys[K],Keys[K]);
            Clips[K].Reset(LoadObject<UAnimSequence>(nullptr,*Path));
            if(!Clips[K] || Clips[K]->GetSkeleton()!=Mesh->GetSkeleton())return false;
        }
        Body=NewObject<UPoseableMeshComponent>(Owner);
        Body->SetSkinnedAssetAndUpdate(Mesh);
        Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Body->SetReceivesDecals(false);
        Body->SetBoundsScale(1.4f);
        Body->MorphTargetWeights.SetNumZeroed(Mesh->GetMorphTargets().Num());
        Body->RegisterComponent();
        CS.SetNum(65);
        Contact.Create(Body,Mesh);
        for(int Side=0;Side<2;Side++)
            SoleRef[Side]=FTransform(Mesh->GetComposedRefPoseMatrix(Side?18:11)).GetRotation().Inverse();
        if(Rival){
            int HairSlot=Body->GetMaterialIndex(TEXT("Locks"));
            for(int32 L=0;L<Mesh->GetLODNum();++L)Body->ShowMaterialSection(HairSlot,HairSlot,false,L);
        }
        if(!Rival){
            auto* Groom=LoadObject<UGroomAsset>(nullptr,TEXT("/Game/Headland/Cast/G_Portrait29.G_Portrait29"));
            int Cards=Body->GetMaterialIndex(TEXT("Locks"));
            if(Groom && Cards!=INDEX_NONE){
                Hair=NewObject<UGroomComponent>(Owner);
                Hair->SetupAttachment(Body,TEXT("head"));
                Hair->SetRelativeTransform(FTransform(Mesh->GetComposedRefPoseMatrix(Body->GetBoneIndex(TEXT("head")))).Inverse());
                Hair->AttachmentName=TEXT("head");
                Hair->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Hair->SimulationSettings.bOverrideSettings=true;
                Hair->SimulationSettings.SolverSettings.bEnableSimulation=false;
                if(Silhouette.Init(*Groom))Hair->SetGroomSolver(Body);
                else UE_LOG(LogTemp,Warning,TEXT("Arena groom guide metadata unavailable"));
                Hair->SetGroomAsset(Groom);
                Hair->RegisterComponent();
                for(int32 L=0;L<Mesh->GetLODNum();++L)Body->ShowMaterialSection(Cards,Cards,false,L);
            }
        }
        UE_LOG(LogTemp,Display,TEXT("Arena cast %s bones=%d clips=%d groom=%d"),*Mesh->GetName(),Body->GetNumBones(),int(Count),Hair!=nullptr);
        return true;
    }
    void Shape(FName Key,float Amount)
    {
        int32 Index=INDEX_NONE;
        auto* Asset=CastChecked<USkeletalMesh>(Body->GetSkinnedAsset());
        auto* Morph=Asset->FindMorphTargetAndIndex(Key,Index);
        if(!Morph||!Body->MorphTargetWeights.IsValidIndex(Index))return;
        Body->MorphTargetWeights[Index]=FMath::Clamp(Amount,0.f,1.f);
        if(Amount>.001f)Body->ActiveMorphTargets.Add(Morph,Index);
        else Body->ActiveMorphTargets.Remove(Morph);
    }
    Sand::V Palm(bool Sword)const
    {
        const FVector Grip=CS[Sword?8:15].TransformPosition(FVector(1.55,Sword?-4.38:4.38,-7.35));
        return Metres(Body->GetComponentTransform().TransformPosition(Grip));
    }
    FTransform Sample(int Clip,int Index,float Phase)const
    {
        FTransform Result=FTransform::Identity;
        auto* Anim=Clips[Clip].Get();
        Anim->GetBoneTransform(Result,FSkeletonPoseBoneIndex(Index),
            FAnimExtractContext(double(FMath::Clamp(Phase,0.f,1.f))*Anim->GetPlayLength(),false),false);
        return Result;
    }
    static float Ease(float T){T=FMath::Clamp(T,0.f,1.f);return T*T*(3-2*T);}
    void Compose()
    {
        const FReferenceSkeleton& Ref=Body->GetSkinnedAsset()->GetRefSkeleton();
        for(int i=0;i<65;++i){
            CS[i]=Body->BoneSpaceTransforms[i];
            const int P=Ref.GetParentIndex(i);
            if(P!=INDEX_NONE)CS[i]*=CS[P];
        }
    }
    // Preserve the captured elbow or knee plane while hitting a world-space mark.
    void Reach(int Wrist,FVector Goal,float Weight)
    {
        if(Weight<=.001f)return;
        int A=Wrist-2,B=Wrist-1;
        const int Parent=Body->GetSkinnedAsset()->GetRefSkeleton().GetParentIndex(A);
        FVector Start=CS[A].GetLocation(),Elbow=CS[B].GetLocation(),End=CS[Wrist].GetLocation();
        double U=(Elbow-Start).Length(),V=(End-Elbow).Length();
        FVector D=FMath::Lerp(End,Goal,double(Weight))-Start;
        if(U<1||V<1||D.IsNearlyZero())return;
        double L=FMath::Clamp(D.Length(),FMath::Abs(U-V)+.5,U+V-.4);
        D.Normalize();
        FVector Pole=FVector::VectorPlaneProject(Elbow-Start,D).GetSafeNormal();
        if(Pole.IsNearlyZero())return;
        double Axial=(U*U-V*V+L*L)/(2*L);
        FVector Hinge=D*Axial+Pole*FMath::Sqrt(FMath::Max(0.,U*U-Axial*Axial));
        FQuat Upper=FQuat::FindBetweenNormals((Elbow-Start).GetSafeNormal(),Hinge.GetSafeNormal())*CS[A].GetRotation();
        FQuat Lower=FQuat::FindBetweenNormals((End-Elbow).GetSafeNormal(),(D*L-Hinge).GetSafeNormal())*CS[B].GetRotation();
        Body->BoneSpaceTransforms[A].SetRotation((CS[Parent].GetRotation().Inverse()*Upper).GetNormalized());
        Body->BoneSpaceTransforms[B].SetRotation((Upper.Inverse()*Lower).GetNormalized());
        Compose();
    }
    Sand::V Joint(int Index)const
    {
        return Metres(Body->GetComponentTransform().TransformPosition(CS[Index].GetLocation()));
    }
    void Perform(const Sand::Fighter& F,float Time,bool Title)
    {
        using namespace Sand;
        float Dt=FMath::Clamp(Time-Clock,0.f,.05f);
        if(Time<Clock){LastPace=Lean=Block=Flinch=Stride=0;Previous.Reset();Feet[0]={};Feet[1]={};}
        Clock=Time;
        const float Speed=F.speed;
        float Load=Dt>.0001f?(Speed-LastPace)/Dt:0;
        LastPace=Speed;
        Lean=FMath::FInterpTo(Lean,F.running?cap(.0038f*Load+.011f*Speed,-.095f,.14f):0.f,Dt,11.f);
        Stride+=Dt*Speed/(1.64f+1.31f*Ease((Speed-2.8f)/3.6f))*(dot(F.velocity,F.face)<0? -1:1);
        Stride-=FMath::FloorToFloat(Stride);
        float IdlePhase=FMath::Frac((Time+(Rival?.83f:0.f))/Clips[Idle]->GetPlayLength());
        float MoveWeight=Ease(Speed/.95f),JogWeight=Ease((Speed-1.6f)/1.15f);
        float RunWeight=Ease((Speed-3.35f)/1.4f);
        Block=FMath::FInterpConstantTo(Block,F.block?1.f:0.f,Dt,8.5f);
        if(F.flash>.16f)Flinch=.35f;
        else Flinch=FMath::Max(0.f,Flinch-Dt);
        auto Pose=F.stance(Time);
        const bool InAttack=F.swing>0||F.held!=0;
        if(InAttack&&!Playing)++LastAttack;
        Playing=InAttack;
        int Strike=Pose.action==Smash?Chop:Pose.action==Thrust?CrossCut:
            Pose.action==Bash?Guard:LastAttack%2?Cut:Finish;
        const float Draw=F.held?F.charging:F.windProgress();
        float AttackClock=F.held?.26f*Draw:F.untilHit()>0?.26f*F.drawStart+(.52f-.26f*F.drawStart)*Draw:
            .52f+.48f*(1-F.swing/Recovery);
        float Strength=InAttack?Ease(AttackClock*6)*Ease((1-AttackClock)*4.2f):0;
        float HurtPhase=1-Flinch/.35f;
        float Pain=Ease(HurtPhase*4)*Ease(3*(1-HurtPhase));
        float DodgeClock=1-F.dodge/.32f;
        float DodgeWeight=Ease(DodgeClock*6)*Ease((1-DodgeClock)*6);
        float Collapse=Ease(F.fall);
        auto& Bones=Body->BoneSpaceTransforms;
        for(int i=0;i<65;++i){
            FTransform T=Sample(Idle,i,IdlePhase);
            if(MoveWeight>0){
                FTransform Travel=Sample(Walk,i,Stride);
                if(JogWeight>0)Travel.BlendWith(Sample(Jog,i,Stride),JogWeight);
                if(RunWeight>0)Travel.BlendWith(Sample(Run,i,Stride),RunWeight);
                T.BlendWith(Travel,MoveWeight);
            }
            const bool LegBone=(i>=9&&i<=11)||(i>=16&&i<=18);
            float Layer=LegBone||i<=1?1-.82f*MoveWeight:1.f;
            if(Block>0)T.BlendWith(Sample(Guard,i,IdlePhase),Block*Layer);
            if(Strength>0)T.BlendWith(Sample(Strike,i,AttackClock),Strength*Layer);
            if(DodgeWeight>0)T.BlendWith(Sample(dot(F.dashDir,F.face)>.73f?Roll:Dash,i,DodgeClock),DodgeWeight);
            if(Pain>0)T.BlendWith(Sample(Hurt,i,HurtPhase),Pain*Layer);
            if(Collapse>0)T.BlendWith(Sample(Hurt,i,.62f),Collapse);
            if(Previous.Num()&&Dt>0)T.BlendWith(Previous[i],FMath::Exp(-Dt*(InAttack?66.f:31.f)));
            Bones[i]=T;
        }
        Previous=Bones;
        Compose();
        // Bend from the waist with each breath. The response is applied in
        // component space so it survives different local axes on the source rig.
        const float Strain=cap(1.f-F.breath*.01f+(F.lung?.48f:0));
        const float Lag=cap((100.f-F.warmth)*.012f);
        const float Gasp=FMath::Sin(Time*(F.lung?9.7f:3.35f));
        const float Bob=Ease(F.slow)*(1-Collapse)*FMath::Abs(FMath::Sin(F.step*.5f));
        const float Hunch=(Lean+.095f*Strain+.13f*Lag+.18f*float(F.broken>0)+.055f*Strain*Gasp);
        const float Twist=(F.severed?.085f:F.disarmed?-.085f:0.f)+Bob*.071f;
        auto Spine=FQuat(FVector::RightVector,Hunch)*FQuat(FVector::ForwardVector,Twist);
        Bones[2].SetRotation((CS[1].GetRotation().Inverse()*Spine*CS[2].GetRotation()).GetNormalized());
        Bones[1].AddToTranslation(Bones[0].GetRotation().Inverse().RotateVector(FVector(0,0,-5.2f*Bob)));
        Compose();
        if(!Rival&&!Reported){
            Reported=true;
            for(int J=0;J<65;++J)
                UE_LOG(LogTemp,Display,TEXT("CastJoint %d %s %s"),J,*Body->GetBoneName(J).ToString(),*CS[J].GetLocation().ToCompactString());
        }
        const float Tilt=F.headLost?Ease((F.fall-.3f)/.7f):Collapse;
        const float Hop=F.impaired()?FMath::Max(0.f,FMath::Sin(F.hop*8.38f))*(1-Collapse):0;
        FQuat Turn=Cm(F.face).Rotation().Quaternion();
        FQuat Lie=FQuat(FVector::RightVector,-1.56*double(Tilt));
        float Kneel=F.headLost?Ease(F.fall/.32f)*(1-Ease((F.fall-.33f)/.48f)):0;
        float RootHeight=17*Hop+20*Collapse-41*Kneel;
        FVector Origin=Cm(F.p)+FVector::UpVector*RootHeight;
        float Scale=Rival?1.056f:1.f;
        FTransform Frame(Turn*Lie,Origin,FVector(Scale));
        Body->SetWorldTransform(Frame);
        // Hold a low ankle at the point where it touched the sand. Let go
        // as soon as the next take lifts it or the step exceeds its reach.
        for(int Side=0;Side<2;Side++){
            int Foot=Side?18:11;
            FFoot& Pin=Feet[Side];
            FVector Ankle=CS[Foot].GetLocation();
            FVector Here=Frame.TransformPosition(Ankle);
            double Drift=FVector::Dist2D(Here,Pin.Contact);
            if(Collapse>0||DodgeWeight>0||F.impaired()||Drift>33.)Pin.Plant=0;
            if(Ankle.Z<12.8&&Pin.Plant<=0){
                Pin.Contact=Here;
                Pin.Contact.Z=FMath::Max(10.7*Scale,Here.Z);
                Drift=0;
            }
            float Hold=(Collapse||DodgeWeight||F.impaired())?0.f:
                Ease(float((16.2-Ankle.Z)/4.4))*Ease(float((33.-Drift)/16.));
            Pin.Plant=FMath::FInterpConstantTo(Pin.Plant,Hold,Dt,Hold>Pin.Plant?18.f:28.f);
            if(Pin.Plant>0){
                FQuat Sole=CS[Foot].GetRotation();
                Reach(Foot,Frame.InverseTransformPosition(Pin.Contact),Pin.Plant);
                Bones[Foot].SetRotation((CS[Foot-1].GetRotation().Inverse()*Sole).GetNormalized());
            }
        }
        if(Kneel>0){
            for(int Foot:{11,18}){
                if(Foot==11?F.rightLegLost:F.legLost)continue;
                FVector Target(-34.,Foot==11?17.:-17.,51.);
                Reach(Foot,Target,Kneel);
            }
        }
        if(F.impaired()&&!Collapse&&!(F.legLost&&F.rightLegLost)){
            int Foot=F.legLost?11:18;
            FVector Ground=CS[Foot].GetLocation();
            Ground.Y*=.32;
            Ground.X=FMath::Clamp(Ground.X,-8.,13.);
            Ground.Z=11.+4.*Hop;
            Reach(Foot,Ground,1);
        }
        if(!Title&&!F.disarmed){
            auto W=weaponPose(F,Pose);
            Reach(8,Frame.InverseTransformPosition(Cm(W.hand)),FMath::Lerp(.52f,1.f,Pose.strike)*(1-Collapse)*(1-DodgeWeight));
        }
        if(!Title&&!F.severed)Reach(15,Frame.InverseTransformPosition(Cm(Pose.shieldHand)),(.59f+.4f*Block)*(1-Collapse)*(1-DodgeWeight));
        if(F.disarmed)Bones[6].SetScale3D(FVector::ZeroVector);
        if(F.severed)Bones[13].SetScale3D(FVector::ZeroVector);
        if(F.legLost)Bones[16].SetScale3D(FVector::ZeroVector);
        if(F.rightLegLost)Bones[9].SetScale3D(FVector::ZeroVector);
        if(F.headLost)Bones[4].SetScale3D(FVector::ZeroVector);
        if(Hair)Hair->SetVisibility(!F.headLost);
        Body->SetVisibility(!Title||!Rival);
        Compose();
        // The enclosed great helm replaces the face on a rival. Keep the full
        // head pose in CS for the crest and physics, cull its interior skin.
        if(Rival)Bones[4].SetScale3D(FVector::ZeroVector);
        // Portrait24 has finger and facial correctives outside the 65-bone hierarchy.
        float Shut=Ease(1.f-FMath::Abs(FMath::Fmod(Time,4.19f)-1.79f)/.102f);
        float Blink=FMath::Max(Shut,FMath::Max(Pain*.77f,Collapse));
        float Breath=(.5f+.46f*FMath::Sin(Time*(F.lung?8.f:3.3f)))*(1-F.breath*.01f);
        Shape(TEXT("ClaspR"),F.disarmed?0.f:.88f+.09f*Strength);
        Shape(TEXT("ClaspL"),F.severed?0.f:.91f+.08f*Block);
        Shape(TEXT("BlinkL"),.045f+Blink);
        Shape(TEXT("BlinkR"),.052f+Blink*.99f);
        Shape(TEXT("JawOpen"),.032f+.23f*Breath+.18f*Strength+.31f*Pain);
        Shape(TEXT("LipsRound"),.09f*Strength+.14f*Breath);
        Body->MarkRefreshTransformDirty();
        Body->RefreshBoneTransforms();
        Body->UpdateChildTransforms();
        if(Hair&&!F.headLost)Silhouette.Pose(*Hair,Time,Dt);
    }
    // Collapse vertices outside the detached chain to its cut plane. An
    // epsilon scale keeps relative transforms invertible through the pelvis.
    UPoseableMeshComponent* Fragment(USceneComponent* Pivot,int Part)const
    {
        const int First=Part==Sand::Head?4:Part==Sand::Arm?13:Part==Sand::SwordArm?6:Part==Sand::Leg?16:9;
        auto* Piece=NewObject<UPoseableMeshComponent>(Pivot->GetOwner());
        Piece->SetSkinnedAssetAndUpdate(Body->GetSkinnedAsset());
        Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Piece->SetupAttachment(Pivot);
        Piece->SetRelativeTransform(Body->GetComponentTransform().GetRelativeTransform(Pivot->GetComponentTransform()));
        Piece->RegisterComponent();
        const auto& Ref=Body->GetSkinnedAsset()->GetRefSkeleton();
        TArray<FTransform> Slice=CS;
        for(int I=0;I<CS.Num();++I){
            bool Keep=I==First||Ref.BoneIsChildOf(I,First);
            if(!Keep)Slice[I]=FTransform(FQuat::Identity,CS[First].GetLocation(),FVector(.0001));
            const int P=Ref.GetParentIndex(I);
            Piece->BoneSpaceTransforms[I]=P==INDEX_NONE?Slice[I]:Slice[I].GetRelativeTransform(Slice[P]);
        }
        Piece->MorphTargetWeights=Body->MorphTargetWeights;
        Piece->ActiveMorphTargets=Body->ActiveMorphTargets;
        Piece->MarkRefreshTransformDirty();
        Piece->RefreshBoneTransforms();
        Piece->SetComponentTickEnabled(false);
        return Piece;
    }
    bool Reported=false;
};
