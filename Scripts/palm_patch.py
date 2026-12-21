"""Match the physical hilt to the aperture of the Portrait24 clasp morph."""
from pathlib import Path
import shutil,sys
src,dst=[Path(x)/'Source/BBAEBIUS' for x in sys.argv[1:]]
if src.resolve()==dst.resolve():raise ValueError('Need separate snapshots')
shutil.copytree(src,dst,dirs_exist_ok=True)
def patch(name,old,new):
    path=dst/name
    code=path.read_text(encoding='utf8')
    assert code.count(old)==1,old
    path.write_text(code.replace(old,new),encoding='utf8',newline='\n')
host='ArenaMode.cpp'
patch('Recorded.h','    float InheritArms=0,HighGrip=0;', '''    float InheritArms=0,HighGrip=0;
    bool Gripping=false;
    FQuat RightGrip=FQuat::Identity;''')
patch('Armory.inl','    Sword->SetRelativeLocation({4,-2,-5});','''    // Fitted to Portrait24 ClaspR at .68. The grip channel runs through
    // the curled fingers on a slope, not through the wrist joint origin.
    Sword->SetRelativeLocation({0,-4.82,-7.10});
    Sword->SetAbsolute(false,true,false);''')
patch('Armory.inl','    Sword->SetWorldRotation(FRotationMatrix::MakeFromZX(Axis,Side).Rotator());','''    Sword->SetWorldRotation(FRotationMatrix::MakeFromZX(Axis,Side).Rotator());
    if(Pose&&!Fallen&&!Extra&&!F.disarmed&&Axis.IsNormalized()){
        const auto Basis=Skin->GetComponentQuat().Inverse();
        const auto LocalAxis=Basis.RotateVector(Axis);
        const auto LocalSide=Basis.RotateVector(Side);
        // Keep thumb on the blade side of the crossguard. Blend to the
        // forearm normal as a lateral cut approaches the right axis.
        FVector PalmSide=FVector::VectorPlaneProject(LocalSide,LocalAxis);
        const double Near=FMath::SmoothStep(0.,.46,PalmSide.Size());
        PalmSide=PalmSide+Basis.RotateVector(Up)*((1.-Near)*.68);
        const auto BladeBasis=FRotationMatrix::MakeFromXY(LocalAxis,PalmSide).ToQuat();
        const auto Channel=FRotationMatrix::MakeFromXY(FVector(1,.027,-.214),FVector::RightVector).ToQuat();
        Pose->Motion.RightGrip=(BladeBasis*Channel.Inverse()).GetNormalized();
        Pose->Motion.Gripping=true;
    }''')
patch('Performer.inl','        for(FName N:{FName("ClaspL"),FName("ClaspR"),FName("FoldL"),FName("FoldR")})Skin->SetMorphTarget(N,.88f);','''        Skin->SetMorphTarget("ClaspL",Arm?0.f:.88f);
        Skin->SetMorphTarget("ClaspR",SwordArm?0.f:.68f);''')
patch('CastMotion.cpp','        if(Seat<=0 && Crowd<=0 && Out.Pose.GetNumBones()==65){','''        if(Motion.Gripping&&!Motion.NoSword&&Out.Pose.GetNumBones()==65){
            auto Joint=[&](int I)->FTransform&{return Out.Pose[FCompactPoseBoneIndex(I)];};
            const FTransform Lower=Joint(7)*Joint(6)*Joint(5)*Joint(2)*Joint(1)*Joint(0);
            Joint(8).SetRotation((Lower.GetRotation().Inverse()*Motion.RightGrip).GetNormalized());
        }
        if(Seat<=0 && Crowd<=0 && Out.Pose.GetNumBones()==65){''')
patch(host,'                const auto Hand=Basis.InverseTransformVector(','''                const auto Wrist=Hero.Skin->GetSocketTransform(TEXT("hand_r"));
                const FVector Actual=Wrist.TransformVectorNoScale(FVector(1,.027,-.214)).GetSafeNormal();
                const auto Palm=Wrist.TransformPosition(FVector(0,-4.82,-7.10));
                UE_LOG(LogTemp,Display,TEXT("GRIP frame=%d dot=%.5f gap=%.3f"),
                    N,Actual|Hero.Sword->GetUpVector(),(Palm-Hero.Sword->GetComponentLocation()).Size());
                const auto Hand=Basis.InverseTransformVector(''')

patch('FieldCamera.inl','Grip=0.f;', 'Grip=0.f,Peek=0.f;')
patch('FieldCamera.inl','        if(First){\n            const FVector Body=', '''        const bool Watch=First&&A.block&&!A.mounted&&A.guardZone==Sand::Chest;
        Peek=FMath::FInterpTo(Peek,Watch?1.f:0.f,Dt,16.f);
        if(First){
            const FVector Body=''')
patch('FieldCamera.inl','            Lens=91.f;', '''            // Shift the eye to the sword side to sight past the shield.
            Eye+=(Side*10.+Z*4.5)*Peek;
            Lens=91.f;''')
