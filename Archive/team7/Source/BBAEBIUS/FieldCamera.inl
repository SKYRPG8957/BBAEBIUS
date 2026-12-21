// The shoulder rig follows acceleration at a different rate from hand aim.
struct FFieldCamera{
    FVector Boom=FVector::ZeroVector,Focus=FVector::ZeroVector;
    float Fov=68,Bank=0;
    bool Fresh=true;
    void Frame(const Sand::Game& G,float Dt,FVector& Eye,FVector& Look,float& Lens){
        using namespace Sand;
        const auto& A=G.a;
        float Pace=cap(A.speed/(A.mounted?16:6.4f));
        float Near=cap((7.4f-G.distance())/5.2f);
        float Riding=A.mounted?1:0;
        FVector F=WorldPoint(G.forward())*.01,R=FVector::UpVector^F,Z=FVector::UpVector;
        FVector Anchor=WorldPoint(A.p)+Z*(134+Riding*80-A.trauma.low*70);
        float Pitch=.106f+G.elevation;
        float Bob=sinf(A.step)*Pace, Step=cosf(2*A.step)*Pace;
        float D=375+Riding*186-76*Pace+Near*20;
        float Offset=74+Near*33;
        FVector Goal=Anchor-F*(D*cosf(Pitch))+Z*(D*sinf(Pitch)+32+Riding*38)+R*Offset;
        FVector Target=Anchor+F*451-Z*(451*tanf(Pitch)+15)+R*45;
        if(G.focused){
            FVector Mid=FMath::Lerp(Anchor,WorldPoint(G.b.p)+Z*(115-G.b.trauma.low*62),.43);
            FVector Flank=Anchor-F*(291+Riding*143)+R*(278+Riding*65)+Z*(64+Riding*54);
            Goal=FMath::Lerp(Goal,Flank,double(Near));
            Target=FMath::Lerp(Target,Mid,double(Near));
        }
        float Intended=66+Pace*10+Riding*3-Near*4-A.charging*6-G.shake*13;
        float Lean=cap(Sand::dot(A.stride,G.forward().right()),-1,1)*Pace*1.65f;
        bool Snap=Fresh||(Goal-Boom).Length()>1600;
        auto Ease=[Dt](float Speed){return 1.-FMath::Exp(-Speed*Dt);};
        Boom=Snap?Goal:FMath::Lerp(Boom,Goal,Ease(G.focused?10.f:19.f));
        Focus=Snap?Target:FMath::Lerp(Focus,Target,Ease(G.focused?13.f:30.f));
        Fov=Snap?Intended:FMath::Lerp(Fov,Intended,float(Ease(6)));
        Bank=FMath::Lerp(Bank,Lean+A.trauma.dizzy*1.25f*sinf(G.time*4.f),float(Ease(5)));
        // Prevent the spring from cutting through the player on abrupt reversals.
        if((Boom-Anchor).Size2D()<205)Boom=Goal;
        Eye=Boom+Z*(Step*(1.9+Riding*1.7)+G.shake*11*sinf(G.time*109))+R*(Bob*2.7);
        Eye.Z=FMath::Max(Eye.Z,46.);
        Look=Focus+Z*(Step*1.12+G.shake*6*sinf(G.time*94))+R*(Bob*1.5);
        Lens=Fov;Fresh=false;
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
