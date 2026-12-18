// The player owns yaw, pitch, shoulder, view distance and lens.
// Only the height of the support follows the animated pose.
struct FFieldCamera{
    float Distance=248.f,Shoulder=1.f,Bank=0.f,Height=158.f,Grip=0.f,Peek=0.f;
    bool Fresh=true,First=false;
    int Mode=0;
    void Controls(bool Toggle,int Wheel){
        if(Toggle){
            Mode=(Mode+1)%4;
            First=Mode==1;
            Shoulder=Mode==2?-1.f:1.f;
            Distance=Mode==3?385.f:248.f;
            Fresh=true;
        }
        if(Wheel>0){
            if(Distance<=110.f){First=true;Mode=1;Fresh=true;}
            else Distance=FMath::Max(110.f,Distance-35.f);
        }else if(Wheel<0){
            if(First){First=false;Mode=0;Shoulder=1.f;Fresh=true;}
            else Distance=FMath::Min(515.f,Distance+35.f);
        }
    }
    void Frame(const Sand::Game& G,float Dt,const FVector& Head,float Saddle,FVector& Eye,FVector& Look,float& Lens){
        const auto& A=G.a;
        const FVector Z=FVector::UpVector;
        const FVector Base=WorldPoint(A.p),Front=WorldPoint(G.forward())*.01;
        const FVector Side=Z^Front;
        const FVector Ray=Front*FMath::Cos(G.elevation)-Z*FMath::Sin(G.elevation);
        const float Low=Sand::cap(A.trauma.low);
        const float Pose=FMath::Clamp(float(Head.Z-Base.Z),34.f,205.f+Saddle);
        const float Rest=158.f+Saddle-114.f*Low;
        const float Target=First?Pose:FMath::Lerp(Rest,Pose,.22f);
        if(Fresh||FMath::Abs(Height-Target)>65.f)Height=Target;
        else Height=FMath::Lerp(Height,Target,1.f-FMath::Exp(-Dt*(First?22.f:12.f)));
        const bool Watch=First&&A.block&&!A.mounted&&A.guardZone==Sand::Chest;
        Peek=FMath::FInterpTo(Peek,Watch?1.f:0.f,Dt,16.f);
        if(First){
            const FVector Body=WorldPoint(A.face)*.01;
            Eye=FVector(Head.X,Head.Y,Base.Z+Height+4.f)+Body*10.+Ray*2.;
            // Shift the eye to the sword side to sight past the shield.
            Eye+=(Side*10.+Z*4.5)*Peek;
            Lens=91.f;
        }else{
            const float Length=Distance+(A.mounted?75.f:0.f);
            FVector Anchor=Base+Z*(Height+8.f);
            FVector Arm=-Ray*Length+Side*(Shoulder*FMath::Min(53.f,Length*.27f));
            float Ratio=1.f;
            if(Arm.Z<0)Ratio=FMath::Clamp(float((Anchor.Z-23.)/-Arm.Z),0.f,1.f);
            // Stop the boom inside the arena wall. Never rotate the view to compensate.
            const double Wall=G.radius()*100.+55.;
            if((Anchor+Arm*Ratio).Size2D()>Wall){
                float Lo=0.f,Hi=Ratio;
                for(int N=0;N<10;++N){
                    float Mid=(Lo+Hi)*.5f;
                    if((Anchor+Arm*Mid).Size2D()<Wall)Lo=Mid;else Hi=Mid;
                }
                Ratio=Lo;
            }
            Ratio=FMath::Min(Ratio,G.entry.cameraFraction(
                float(Anchor.X*.01),float(Anchor.Y*.01),float(Anchor.Z*.01),
                float(Arm.X*.01),float(Arm.Y*.01),float(Arm.Z*.01)));
            Eye=Anchor+Arm*Ratio;
            Lens=80.f;
        }
        Eye.Z=FMath::Max(Eye.Z,20.);
        Look=Eye+Ray*800.;
        Bank=0;Fresh=false;
    }
};

#if ARENA_DLSS
#include "DLSSLibrary.h"
#endif
struct FResolution{
    int Mode=2;
    bool Active=false,Set=false;
    float Percent=100;
    FString Label=TEXT("TSR");
    void Apply(FIntPoint Size){
        Percent=100;Label=TEXT("TSR");Active=false;
#if ARENA_DLSS
        bool Supported=false,Fixed=false;float Low=0,High=0,Sharp=0;
        if(Mode && UDLSSLibrary::IsDLSSSupported()){
            UDLSSMode Modes[]={UDLSSMode::Off,UDLSSMode::DLAA,UDLSSMode::Quality,UDLSSMode::Balanced};
            UDLSSLibrary::GetDLSSModeInformation(Modes[Mode],FVector2D(Size),Supported,Percent,Fixed,Low,High,Sharp);
        }
        if(!Supported || Percent<=0 || Percent>100.01f){Mode=0;Percent=100;}
        if(UDLSSLibrary::IsDLSSSupported()){
            UDLSSLibrary::EnableDLSS(Mode!=0);
            Active=UDLSSLibrary::IsDLSSEnabled();
        }
        if(Active)Label=Mode==1?TEXT("DLAA"):Mode==2?TEXT("DLSS Quality"):TEXT("DLSS Balanced");
#endif
        if(!Active){Mode=0;Percent=100;}
        if(auto* Setting=IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage")))Setting->Set(Percent,ECVF_SetByCode);
        UE_LOG(LogTemp,Display,TEXT("ARENA_UPSCALER %s active=%d render=%.2f%% screen=%dx%d"),*Label,Active,Percent,Size.X,Size.Y);
        Set=true;
    }
};
