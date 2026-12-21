"""Retain shoulder-to-hand continuity as a hit interrupts locomotion or an attack."""
from pathlib import Path
import shutil,sys
src,dst=[Path(x)/'Source/BBAEBIUS' for x in sys.argv[1:]]
if src.resolve()==dst.resolve():raise ValueError('Separate snapshots required')
shutil.copytree(src,dst,dirs_exist_ok=True)
def patch(name,old,new):
    path=dst/name
    code=path.read_text(encoding='utf8')
    assert code.count(old)==1,old
    path.write_text(code.replace(old,new),encoding='utf8',newline='\n')
patch('Recorded.h','    float LookYaw=0,LookPitch=0;', '''    float LookYaw=0,LookPitch=0;
    float InheritArms=0;
    FVector LastRight=FVector::ZeroVector,LastLeft=FVector::ZeroVector;''')
patch('Performer.inl','    float Saddle=0,Measure=3;', '''    float Saddle=0,Measure=3;
    float CatchElapsed=1;
    bool WasFalling=false;
    FVector CatchRight=FVector::ZeroVector,CatchLeft=FVector::ZeroVector;''')
patch('Performer.inl','        if(Body.contact && (Body.falling()||F.prone())){','''        const bool FallPose=Body.contact&&(Body.falling()||F.prone());
        if(FallPose&&!WasFalling&&!Extra&&!F.mounted){
            // Read the last *displayed* pose once on the game thread.
            // Keep positions relative to the chest so a shove carries both arms.
            const auto Chest=Skin->GetSocketTransform(TEXT("spine_01"),RTS_Component);
            CatchRight=Chest.InverseTransformPosition(Skin->GetSocketTransform(TEXT("hand_r"),RTS_Component).GetLocation());
            CatchLeft=Chest.InverseTransformPosition(Skin->GetSocketTransform(TEXT("hand_l"),RTS_Component).GetLocation());
            CatchElapsed=0;
        }
        WasFalling=FallPose;
        if(FallPose&&CatchElapsed<.125f&&!F.mounted){
            CatchElapsed+=Dt;
            M.InheritArms=1-Ease(CatchElapsed/.125f);
            M.LastRight=CatchRight;
            M.LastLeft=CatchLeft;
        }
        if(FallPose){''')
patch('CastMotion.cpp','        if(Seat<=0 && Crowd<=0 && Out.Pose.GetNumBones()==65){','''        if(Motion.InheritArms>.001f&&Out.Pose.GetNumBones()==65){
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
        if(Seat<=0 && Crowd<=0 && Out.Pose.GetNumBones()==65){''')
