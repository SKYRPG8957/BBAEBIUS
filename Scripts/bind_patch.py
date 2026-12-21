"""Fit reach to measure. Rebound the blade after a real guard sweep."""
from pathlib import Path
import shutil,sys
src=Path(sys.argv[1])/'Source/BBAEBIUS'
dst=Path(sys.argv[2])/'Source/BBAEBIUS'
if src.resolve()==dst.resolve():raise ValueError('Need separate snapshots')
shutil.copytree(src,dst,dirs_exist_ok=True)
def patch(name,old,new):
 p=dst/name
 s=p.read_text(encoding='utf8')
 assert s.count(old)==1,old
 p.write_text(s.replace(old,new),encoding='utf8',newline='\n')
patch('Recorded.h','float Extension=0,WristHeight','float ProtectSide=0,ReachDepth=68,Extension=0,WristHeight')
patch('CastMotion.cpp','Reach(Out,6,FVector(68,16+Motion.WristCross,Motion.WristHeight),Motion.Extension*.9f,1);',
'''Reach(Out,6,FVector(Motion.ReachDepth,16+Motion.WristCross,Motion.WristHeight),Motion.Extension*.9f,1);''')
patch('CastMotion.cpp','        if(Motion.Extension>.001f){','''        if(Motion.ProtectSide>.001f&&!Motion.NoShield){
            Reach(Out,13,FVector(18,-43,114),Motion.ProtectSide,-1);
        }
        if(Motion.Extension>.001f){''')
patch('Duel.h','float feint=0;', 'float feint=0,bind=0;')
patch('Duel.h','&recoil,&parry};','&recoil,&parry,&bind};')
patch('Duel.h','            if(timed && d==0){','''            if(sample&&sample->shield&&d==0&&!f.mounted&&!f.infantryLance&&f.move!=Bash){
                f.bind=.35f;
            }
            if(timed && d==0){''')
patch('Performer.inl','    float Saddle=0;', '    float Saddle=0,Measure=3;')
patch('Performer.inl','        if(F.legLost && F.hop>0 && !F.bothLegsLost && !F.trauma.falling()){','''        if(!F.mounted&&!F.infantryLance&&!F.prone()&&!F.disarmed&&F.move!=Bash&&(F.swing||F.bind)){
            // Keep the grip outside the far shield even at clinch distances.
            float Close=cap((2.02f-Measure)/.94f);
            float Pull=cap((F.swing-.37f)/.19f);
            M.ProtectSide=F.severed?0:cap(FMath::Max(Ease(F.swing*7)*Ease((F.wind+.38f-F.swing)*7),Ease(F.bind*8)));
            M.ReachDepth=FMath::Clamp(Measure*100.f-119.f,10.f,68.f);
            M.ReachDepth=FMath::Max(5.f,M.ReachDepth-Pull*21.f);
            M.Extension=FMath::Max(M.Extension,Close*1.28f*Ease((F.wind+.38f-F.swing)*7)*Ease(F.swing*6));
            M.WristCross+=Close*8.f;
            if(F.bind>0){
                float Return=cap((.35f-F.bind)*7.f);
                M.ReachDepth=FMath::Max(8.f,M.ReachDepth-Return*13.f);
                M.WristHeight=FMath::Lerp(F.target==Sand::Head?149.f:F.target==Sand::Leg?78.f:122.f,113.f,Return);
                M.WristCross=9+Return*18;
                M.Extension=1.08f*Ease(F.bind*6.f);
            }
            M.Extension=FMath::Min(1.10f,M.Extension);
        }
        if(F.legLost && F.hop>0 && !F.bothLegsLost && !F.trauma.falling()){''')
patch('Armory.inl','    if(F.trauma.descending()){\n        double U=F.trauma.low;', '''    if(!Spear&&!F.prone()&&F.move!=Sand::Bash&&(F.swing||F.bind)){
        // Cock the weapon out of the line of contact until the cut begins.
        // Deflection brings the edge back to guard with its full length.
        double Start=FMath::Clamp((F.swing-.38)/.155,0.,1.);
        double Catch=FMath::SmoothStep(0.,.16,double(F.bind));
        double Angle=1.39*Start;
        FVector Across=F.target==Sand::Leg?(Side-Up*.14).GetSafeNormal():(F.move==Sand::Thrust||F.weapon||F.force>.48f)?
            (Up+Side*.24).GetSafeNormal():(Side+Up*.36).GetSafeNormal();
        if(F.swing>.38f){
            FVector Draw=Front*FMath::Cos(Angle)+Across*FMath::Sin(Angle);
            double Blend=FMath::SmoothStep(0.,.6,Start);
            if(F.swing>.535f)Blend=1.;
            Axis=FMath::Lerp(Axis,Draw,Blend);
        }
        if(F.bind>0){
            double Lift=FMath::Clamp((.35-F.bind)/.12,0.,1.);
            double Bounce=1.19+.46*FMath::Sin(Lift*1.93);
            FVector Away=Front*FMath::Cos(Bounce)+Across*FMath::Sin(Bounce);
            Axis=FMath::Lerp(Axis,Away,Catch);
        }
    }
    if(F.trauma.descending()){
        double U=F.trauma.low;''')
patch('ArenaMode.cpp','    Hero.FreezeExpression=Runtime->PortraitStudy;', '''    Hero.Measure=Rival.Measure=Game.distance();
    Hero.FreezeExpression=Runtime->PortraitStudy;''')
p=dst/'ArenaMode.cpp'
s=p.read_text(encoding='utf8')
i=s.index('    if(Game.sounds&Sand::Clash){')
j=s.index('    Sand::spray(',i)
s=s[:i]+'    // Duel::resolve already emits sparks at the swept point on the rim.\n'+s[j:]
p.write_text(s,encoding='utf8',newline='\n')
patch('EdgeRig.inl','                G.resolve(A,B,&Hit);','''                const float At=A.swing;
                G.resolve(A,B,&Hit);''')
patch('EdgeRig.inl','Hit.shield,Hit.velocity,A.swing);','Hit.shield,Hit.velocity,At);')
patch('ArenaMode.cpp','N%70==41||N%70==47','N%70==41||N%70==44||N%70==47||N%70==54')

patch('ArenaMode.cpp','if(Width>0 && Height>0)Video.Apply({Width,Height});','''if(Width>0 && Height>0){
                if(!Video.Set&&Height<=1080)Video.Mode=1;
                Video.Apply({Width,Height});
            }''')
