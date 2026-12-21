"""Start shield deflection at the measured blade angle and ease into recovery."""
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
patch('Performer.inl','    FVector CatchRight=', '''    FVector BoundEdge=FVector::ZeroVector,BoundNormal=FVector::ZeroVector;
    FVector CatchRight=''')
patch('EdgeRig.inl','                G.resolve(A,B,&Hit);','''                G.resolve(A,B,&Hit);
                if(Hit.shield&&A.bind>.349f){
                    // Keep a world-space contact pose while the hips finish turning.
                    Actor.BoundEdge=Actor.Sword->GetUpVector();
                    Actor.BoundNormal=WorldPoint(Hit.normal).GetSafeNormal();
                }''')
patch('Armory.inl','''            Axis=FMath::Lerp(Axis,Away,Catch);''','''            // At 60 Hz only a small fraction of the rebound fits into one tick.
            // Begin from the displayed edge and move back along the shield normal.
            if(!BoundEdge.IsNearlyZero()){
                const double Time=FMath::Clamp((.35-F.bind)/.15,0.,1.);
                const double Retreat=Time*(1.65-.65*Time);
                const double Skid=.19*FMath::Sin(UE_DOUBLE_PI*Time);
                const auto Rotation=FQuat::FindBetweenNormals(BoundEdge,Away.GetSafeNormal());
                const FVector Arc=FQuat::Slerp(FQuat::Identity,Rotation,Retreat).RotateVector(BoundEdge);
                Away=(Arc+BoundNormal*Skid).GetSafeNormal();
            }
            Axis=FMath::Lerp(Axis,Away,Catch);''')
patch(host,'    Runtime->ContactB.Check(Game,Rival,Hero,Game.b,Game.a,Dt);','''    Runtime->ContactB.Check(Game,Rival,Hero,Game.b,Game.a,Dt);
#if !UE_BUILD_SHIPPING
    if(Runtime->GuardStudy&&Runtime->CheckFrame>=36&&Game.b.bind>0){
        const auto Edge=Rival.Sword->GetUpVector();
        UE_LOG(LogTemp,Display,TEXT("REBOUND t=%.4f x=%.5f y=%.5f z=%.5f"),
            Game.b.bind,Edge.X,Edge.Y,Edge.Z);
    }
#endif''')

patch(host,'    bool GuardStudy=FParse::Param', '''    bool RangeStudy=FParse::Param(FCommandLine::Get(),TEXT("ArenaRangeStudy"));
    bool GuardStudy=RangeStudy||FParse::Param''')
patch(host,'                    UE_LOG(LogTemp,Display,TEXT("GUARD_BEGIN id=%d"),Id);','''                    if(RangeStudy){
                        // Sample two approach lines at five different reaches.
                        Duel.b.p={2.10f+.17f*(Id%5),Id>=5?.30f:0.f};
                        Duel.yaw=0;Duel.elevation=0;Duel.b.target=Chest;
                    }
                    UE_LOG(LogTemp,Display,TEXT("GUARD_BEGIN id=%d"),Id);''')
patch(host,'                if(Frame==16)Duel.b.start(Id==3', '''                if(RangeStudy){
                    Pulse(EKeys::F,36+Id*70+3,59);
                    if(Frame==16)Duel.b.start(Thrust,.18f,true);
                    if(Frame==60)UE_LOG(LogTemp,Display,TEXT("RANGE_RESULT id=%d contact=%d hp=%.2f"),
                        Id,int(Duel.b.connected),Duel.a.maxHp-Duel.a.hp);
                    return;
                }
                if(Frame==16)Duel.b.start(Id==3''')

patch('Performer.inl','for(int I=0;I<19;I++){','for(int I=0;I<Model->GetRefSkeleton().GetNum();I++){')
patch('CastMotion.cpp','FVector(46,-10,135+GuardLift)', 'FVector(48,-17,120+GuardLift*.68+FMath::Max(GuardLift,0.f)*.32)')
patch('Performer.inl','F.guardZone==Sand::Head?19.f:', 'F.guardZone==Sand::Head?34.f:')
patch('Arms.h','    m.rod(Up*.026f,Up*.07f,.333f,.342f,Dark,72);','''    m.rod(Up*.026f,Up*.07f,.333f,.342f,Dark,72);
    if(style<0){
        // Split ash planks on the side facing the bearer.
        const Tint boards[]={0x775038,0x906246,0x8b5a39,0x805336,0x966445,0x774833,0x82563d,0x8e5b3d};
        for(int plank=0;plank<8;++plank){
            for(int stripe=0;stripe<18;++stripe){
                float a=-.328f+.082f*(plank+stripe/18.f)+(stripe==0?.0012f:0);
                float b=-.328f+.082f*(plank+(stripe+1)/18.f)-(stripe==17?.0012f:0);
                float u=sqrtf(.329f*.329f-a*a),v=sqrtf(.329f*.329f-b*b);
                float z=.023f-(plank%3)*.00065f;
                float g=.93f+.075f*sinf(2.37f*stripe+plank);
                m.quad({-u,a,z},{-v,b,z},{v,b,z},{u,a,z},shade(boards[plank],g));
            }
        }
        for(float sign:{-1.f,1.f}){
            V x={sign*.105f,0,0};
            m.box(x+Up*.015f,{.015f,0,0},{0,.297f,0},Up*.007f,Leather);
            for(float y:{-.278f,-.14f,0.f,.14f,.278f}){
                V p=x+V{0,y,.009f};
                m.rod(p,p-Up*.008f,.0085f,.005f,Brass,12);
            }
            m.rod(x+Up*.018f,x-Up*.009f,.023f,.016f,Iron,16);
        }
        m.rod({-.107f,0,-.004f},{.107f,0,-.004f},.017f,.017f,Leather,18);
        for(int k=-8;k<=8;++k)
            m.rod({k*.011f,0,-.004f},{k*.011f+.002f,0,-.004f},.018f,.018f,0x30160d,14);
    }''')

