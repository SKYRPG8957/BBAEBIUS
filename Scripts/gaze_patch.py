"""Bind the original eye surface and character expressions to live duel geometry."""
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
p='Performer.inl'
patch(p,'    bool GuideVerified=false;', '''    bool GuideVerified=false;
    TWeakObjectPtr<UMaterialInstanceDynamic> Iris;
    bool FreezeExpression=false;
    float EyeX=0,EyeY=-.009f,Attention=0,NextBlink=0,Lid=0,AirCycle=0;
    FRandomStream ExpressionNoise;
    void Observe(const Sand::Fighter& Self,const Sand::Fighter& Other,const FPerformer& Actor,float Dt,bool Title){
        if(!Iris.IsValid()||Head||Fallen||Self.hp<=0||!Actor.Skin)return;
        FVector Target=Actor.Skin->GetSocketLocation(TEXT("head"));
        const bool Windup=Other.swing>.35f&&!Other.disarmed&&!Other.connected&&Actor.Sword;
        if(Windup){
            FVector Wrist=Actor.Sword->GetComponentLocation();
            Target=FMath::Lerp(Target,Wrist,.69);
        }
        FVector Delta=Target-Skin->GetSocketLocation(TEXT("head"));
        FVector Forward=Skin->GetForwardVector();
        float Depth=float(Delta|Forward),Side=float(Delta|Skin->GetRightVector());
        float X=0,Y=-.009f;
        if(!Title&&Depth>30&&Depth<1920&&!Actor.Head){
            // The source atlas maps positive horizontal displacements to anatomical left.
            float Factor=FMath::SmoothStep(.12f,.64f,float(Forward|Delta.GetSafeNormal()));
            X=-FMath::Clamp(Side/Depth*.078f,-.041f,.041f)*Factor;
            Y+=FMath::Clamp(float(Delta.Z)/Depth*.074f,-.022f,.021f)*Factor;
        }else if(Title){
            X=-.016f+.023f*FMath::SmoothStep(.47f,.65f,sinf(Attention*1.41f));
            Y-=.007f;
        }
        Attention+=Dt;
        const float Flick=FMath::SmoothStep(.72f,.9f,sinf(Attention*4.35f+Style*1.7f));
        X+=Flick*(Style<0?.0025f:-.002f);
        EyeX=FMath::FInterpConstantTo(EyeX,X,Dt,.56f);
        EyeY=FMath::FInterpConstantTo(EyeY,Y,Dt,.39f);
        Iris->SetVectorParameterValue(TEXT("EyeLine"),FLinearColor(EyeX,EyeY,0,0));
    }''')
patch(p,'        Pose=CastChecked<UCastMotion>(Skin->GetAnimInstance());','''        Pose=CastChecked<UCastMotion>(Skin->GetAnimInstance());
        if(!Extra){
            ExpressionNoise.Initialize(1094+47*Style);
            NextBlink=ExpressionNoise.FRandRange(1.3f,3.5f);
            AirCycle=Style<0?0:2.3f;
            int32 Slot=Skin->GetMaterialIndex(TEXT("Eye"));
            if(Slot!=INDEX_NONE)Iris=Skin->CreateDynamicMaterialInstance(Slot);
            FLinearColor Line;
            const bool Calibrated=Iris.IsValid()&&Iris->GetVectorParameterValue(FMaterialParameterInfo(TEXT("EyeLine")),Line);
            UE_LOG(LogTemp,Display,TEXT("CAST_GAZE outfit=%d ready=%d"),Style,int(Calibrated));
        }''')
patch(p,'''        float Grit=cap(Pain*3.4f+F.charging*.6f+F.swing*.32f),Blink=cap(1-fabsf(fmodf(T,3.78f)-2.21f)*13);
        Skin->SetMorphTarget("BlinkR",cap(Blink+Grit*.65f));
        Skin->SetMorphTarget("BlinkL",cap(Blink+Grit*.62f));
        Skin->SetMorphTarget("JawOpen",.045f+(.04f+.09f*(1-F.breath*.01f))*(1+sinf(T*3))+Grit*.32f);''','''        float Grit=cap(Pain*3.4f+F.charging*.6f+F.swing*.32f);
        const bool Still=FreezeExpression;
        float Effort=cap(1-F.breath*.01f);
        if(!Still){
            NextBlink-=Dt;
            if(NextBlink<=0&&!F.swing&&!F.block&&F.hp>0){
                Lid=.18f;NextBlink=ExpressionNoise.FRandRange(2.05f,5.1f);
            }
            Lid=FMath::Max(0.f,Lid-Dt);
            AirCycle=fmodf(AirCycle+Dt*(2.05f+2.75f*Effort+.25f*F.speed),6.283185f);
        }
        float Blink=FMath::SmoothStep(0.f,.11f,Lid)*(1-FMath::SmoothStep(.11f,.18f,Lid));
        Skin->SetMorphTarget("BlinkR",cap(Blink+Grit*.65f));
        Skin->SetMorphTarget("BlinkL",cap(Blink+Grit*.62f));
        Skin->SetMorphTarget("JawOpen",.034f+(.036f+.123f*Effort)*(1+sinf(AirCycle))+Grit*.32f);''')
patch('ArenaMode.cpp','    Runtime->ContactA.Check(Game,Hero,Rival,Game.a,Game.b,Dt);','''    if(!Runtime->PortraitStudy){
        Hero.Observe(Game.a,Game.b,Rival,Dt,Runtime->Title);
        Rival.Observe(Game.b,Game.a,Hero,Dt,Runtime->Title);
    }
    Runtime->ContactA.Check(Game,Hero,Rival,Game.a,Game.b,Dt);''')
patch('ArenaMode.cpp','    Hero.Update(GetWorld(),Game.a,-1,Runtime->PortraitStudy?', '''    Hero.FreezeExpression=Runtime->PortraitStudy;
    Hero.Update(GetWorld(),Game.a,-1,Runtime->PortraitStudy?''')
