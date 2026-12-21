"""Integrate the team B2 support solver against our bilateral injury model."""
from pathlib import Path
import shutil,sys
src,dst=[Path(x)/'Source/BBAEBIUS' for x in sys.argv[1:3]]
if src.resolve()==dst.resolve():raise ValueError('Need separate snapshots')
shutil.copytree(src,dst,dirs_exist_ok=True)
def patch(name,old,new):
    path=dst/name
    code=path.read_text(encoding='utf8')
    assert code.count(old)==1,old
    path.write_text(code.replace(old,new),encoding='utf8',newline='\n')
host='ArenaMode.cpp'
team=Path(sys.argv[3])
if (team/'Commit.txt').read_text(encoding='ascii').strip()!='7e4ca8c4675156dc1d51c9d2df19b6e886c373954afa27024a099b64c737814e':
    raise ValueError("Expected the reviewed B2 source snapshot")
shutil.copy2(team/'Source/BBAEBIUS/RecoverySupport.h',dst/'RecoverySupport.h')
patch('RecoverySupport.h','''		if (f.legLost || f.bothLegsLost) in.usable[0].knee = in.usable[0].sole = false;
		if (f.bothLegsLost) in.usable[1].knee = in.usable[1].sole = false;
		if (f.ankle) in.usable[f.rightFoot ? 1 : 0].sole = false;''','''		in.usable[1].palm = !f.disarmed;
		for (int i=0;i<2;i++) {
			in.usable[i].knee = !f.missingLeg(i!=0);
			in.usable[i].sole = !f.missingFoot(i!=0);
		}''')
patch('Recorded.h','    bool Gripping=false;', '''    float PalmL=0,PalmR=0,KneeL=0,KneeR=0,FootL=0,FootR=0;
    bool Gripping=false;''')
patch('Performer.inl','struct FPerformer {','''#include "RecoverySupport.h"
struct FPerformer {
    Sand::RecoverySupport Support;
    int LastDrop=-1;
    float HandsFree=1;''')
patch('Performer.inl','        WasFalling=FallPose;', '''        if(!Extra){
            if(LastDrop!=Body.sequence){Support.reset();LastDrop=Body.sequence;}
            auto Input=SupportInput::from(F);
            Input.grounded=(FallPose&&!Body.descending())||Input.hopping;
            Input.interrupted=F.swing>0||F.dodge>0;
            const auto Weights=Support.update(Dt,Input);
            HandsFree=FMath::FInterpConstantTo(HandsFree,F.swing?0.f:1.f,Dt,9.f);
            const float Load=F.prone()?1.f:1.f-Ease((Body.recovering()-.44f)/.25f);
            const float Keep=Ease(HandsFree)*Load;
            M.PalmR=Keep*Weights.side[1].palm;
            M.PalmL=Keep*Weights.side[0].palm;
            M.KneeR=Keep*Weights.side[1].knee;
            M.KneeL=Keep*Weights.side[0].knee;
            M.FootR=Keep*Weights.side[1].sole;
            M.FootL=Keep*Weights.side[0].sole;
            if(Weights.stage!=RecoveryStage::Off&&!F.prone()&&!Input.hopping){
                const float Guard=FMath::Min(Weights.side[0].guardScale,Weights.side[1].guardScale);
                Pose->Weight*=FMath::Lerp(1.f,Guard,Keep);
            }
        }
        WasFalling=FallPose;''')
patch('CastMotion.cpp','        if(Motion.Gripping&&!Motion.NoSword&&Out.Pose.GetNumBones()==65){','''        if(Out.Pose.GetNumBones()==65&&Crowd==0&&Seat==0&&(Motion.PalmR>0||Motion.PalmL>0)){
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
        if(Motion.Gripping&&!Motion.NoSword&&Out.Pose.GetNumBones()==65){''')

