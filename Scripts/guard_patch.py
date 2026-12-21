"""Measure actual shield intercepts using the normal player input path."""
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
patch('ArenaMode.cpp','bool FootStudy=PortraitStudy||','''bool GuardStudy=FParse::Param(FCommandLine::Get(),TEXT("ArenaGuardStudy"));
    bool FootStudy=GuardStudy||PortraitStudy||''')
patch('ArenaMode.cpp','            if(CheckFrame==30){\n                Duel.a.p=', '''            if(GuardStudy){
                using namespace Sand;
                if(CheckFrame<36)return;
                int Id=(CheckFrame-36)/70,Frame=(CheckFrame-36)%70;
                if(Id>=10){
                    if(Id==10&&!Frame){
                        UE_LOG(LogTemp,Display,TEXT("ARENA_GUARD_END"));
                        FPlatformMisc::RequestExit(false);
                    }
                    return;
                }
                if(!Frame){
                    Duel.level=1;Duel.round();Duel.climate.forced=Climate::Clear;
                    Duel.a.p={0,0};Duel.a.face={1,0};
                    Duel.b.p={Id==8?1.19f:1.54f,0};Duel.b.face={-1,0};Duel.b.root=90;Duel.think=98;
                    Duel.a.cool=Duel.a.stun=0;Duel.yaw=Id==7?3.14f:0;
                    Duel.elevation=Id==5?-.25f:Id==6?.47f:0;
                    Duel.b.target=Id==4||Id==6?Leg:Id==5?Head:Chest;
                    UE_LOG(LogTemp,Display,TEXT("GUARD_BEGIN id=%d"),Id);
                }
                if(Frame==16)Duel.b.start(Id==3||Id==9?Slash:Thrust,Id==9?.62f:.18f,true);
                if(Id>0)Pulse(EKeys::F,36+Id*70+(Id==2?38:3),Id==2?24:59);
                if(Frame==60){
                    UE_LOG(LogTemp,Display,TEXT("GUARD_RESULT id=%d target=%d zone=%d held=%d touched=%d hp=%.2f reserve=%.2f parries=%d"),
                        Id,Duel.b.target,Duel.a.guardZone,int(Duel.a.block),int(Duel.b.connected),
                        Duel.a.maxHp-Duel.a.hp,Duel.a.guard,Duel.parries);
                }
                return;
            }
            if(CheckFrame==30){
                Duel.a.p=''')
patch('ArenaMode.cpp','        }else if(Runtime->FootStudy){','''        }else if(Runtime->GuardStudy){
            int N=Runtime->CheckFrame-36;
            Eye=FVector(72,310,137);Aim=FVector(72,0,110);Lens=55;
            if(N>=0&&(N%70==41||N%70==47))
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Guard%d_%d.png"),N/70,N%70),false,false);
        }else if(Runtime->FootStudy){''')
patch('ArenaMode.cpp','    Runtime->ContactB.Check(Game,Rival,Hero,Game.b,Game.a,Dt);','''#if !UE_BUILD_SHIPPING
    if(Runtime->GuardStudy&&Game.b.swing<.57f&&Game.b.swing>.23f&&!Game.b.connected){
        FVector P=Hero.Shield->GetComponentLocation()+Hero.Shield->GetUpVector()*9;
        FVector Q=Rival.Sword->GetComponentLocation(),T=Q+Rival.Sword->GetUpVector()*114;
        UE_LOG(LogTemp,Display,TEXT("GUARD_POSE n=%d t=%.3f block=%d parry=%.3f P=(%.0f,%.0f,%.0f) H=(%.0f,%.0f,%.0f) T=(%.0f,%.0f,%.0f)"),
            (Runtime->CheckFrame-36)%70,Game.b.swing,int(Game.a.block),Game.a.parry,P.X,P.Y,P.Z,Q.X,Q.Y,Q.Z,T.X,T.Y,T.Z);
    }
#endif
    Runtime->ContactB.Check(Game,Rival,Hero,Game.b,Game.a,Dt);''')
