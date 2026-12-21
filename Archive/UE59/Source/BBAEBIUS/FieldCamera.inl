// A player-controlled shoulder rig with a separate spring for hand aim.
// Alt frees the view from the current stride. V, C and the wheel follow
// the team's player-camera prototype. F remains a persistent target lock.
#include "CameraControl.h"
struct FFieldCamera{
    Sand::CameraControl Controls;
    FVector Boom=FVector::ZeroVector,Focus=FVector::ZeroVector;
    float Fov=68,Bank=0,Height=160;
    bool Fresh=true;
    void Input(bool Toggle,bool Swap,int Wheel){
        bool Old=Controls.eyes;
        Controls.input(Toggle,Swap,Wheel);
        Fresh|=Old!=Controls.eyes;
    }
    void Frame(const Sand::Game& G,float Dt,FVector Head,float Saddle,
               FVector& Eye,FVector& Look,float& Lens){
        using namespace Sand;
        const auto& A=G.a;
        float Pace=cap(A.speed/(A.mounted?16:6.4f));
        float Near=cap((7.4f-G.distance())/5.2f);
        float Riding=A.mounted?1:0;
        FVector F=WorldPoint(G.forward())*.01,R=FVector::UpVector^F,Z=FVector::UpVector;
        const FVector Base=WorldPoint(A.p);
        auto Ease=[Dt](float Speed){return 1.-FMath::Exp(-Speed*Dt);};
        float HeadZ=FMath::Clamp(float(Head.Z-Base.Z),20.f,208.f+Saddle);
        if(Fresh||FMath::Abs(Height-HeadZ)>68.f)Height=HeadZ;
        else Height=FMath::Lerp(Height,HeadZ,float(Ease(Controls.eyes?22.f:11.f)));
        const float Side=Controls.shoulder;
        if(Controls.eyes){
            FVector Facing=WorldPoint(A.face)*.01;
            const float Pitch=G.elevation+(G.focused&&A.mounted?.25f:0.f);
            const FVector Ray=F*cosf(Pitch)-Z*sinf(Pitch);
            const FVector Actual=FVector(Head.X,Head.Y,Base.Z+Height+5.);
            // Stay in front of the visible face without hiding body bones.
            const FVector Pivot=(Actual-Base).Size2D()>112.?Base+Z*Height:Actual;
            Eye=Pivot+Facing*14+F*8+Ray*5;
            Eye.Z=FMath::Max(22.,Eye.Z);
            Look=Eye+Ray*800;
            Lens=91;Bank=0;Fresh=false;
            return;
        }
        float Ground=cap(A.trauma.low);
        float Rest=134+Saddle-Ground*70;
        FVector Anchor=Base+Z*FMath::Lerp(Rest,Height-14.f,.22f);
        Anchor.Z=FMath::Max(36.,Anchor.Z);
        float Pitch=.106f+G.elevation;
        float Bob=sinf(A.step)*Pace,Step=cosf(2*A.step)*Pace;
        float D=Controls.distance+Riding*162-Controls.distance*.17f*Pace+Near*16;
        float Offset=FMath::Min(74+Near*29,D*.28f)*Side;
        FVector Goal=Anchor-F*(D*cosf(Pitch))+Z*(D*sinf(Pitch)+32+Riding*38)+R*Offset;
        FVector Target=Anchor+F*(451*cosf(Pitch))-Z*(451*sinf(Pitch)+15)+R*(42*Side);
        if(G.focused){
            FVector Mid=FMath::Lerp(Anchor,WorldPoint(G.b.p)+Z*(115-G.b.trauma.low*62),.43);
            float Ratio=FMath::Clamp(Controls.distance/375.f,.74f,1.4f);
            FVector Flank=Anchor+(-F*(291+Riding*143)+R*((278+Riding*65)*Side)+Z*(64+Riding*54))*Ratio;
            Goal=FMath::Lerp(Goal,Flank,double(Near));
            Target=FMath::Lerp(Target,Mid,double(Near));
        }
        float Intended=66+Pace*10+Riding*3-Near*4-A.charging*6-G.shake*13;
        const float Lean=cap(Sand::dot(A.stride,G.forward().right()),-1,1)*Pace*1.65f;
        bool Snap=Fresh||(Goal-Boom).Length()>1600;
        Boom=Snap?Goal:FMath::Lerp(Boom,Goal,Ease(G.focused?10.f:19.f));
        Focus=Snap?Target:FMath::Lerp(Focus,Target,Ease(G.focused?13.f:30.f));
        Fov=Snap?Intended:FMath::Lerp(Fov,Intended,float(Ease(6)));
        Bank=FMath::Lerp(Bank,Lean+A.trauma.dizzy*1.25f*sinf(G.time*4.f),float(Ease(5)));
        if((Boom-Anchor).Size()<FMath::Min(179.f,D*.61f))Boom=Goal;
        Eye=Boom+Z*(Step*(1.9+Riding*1.7)+G.shake*11*sinf(G.time*109))+R*(Bob*2.7);
        Look=Focus+Z*(Step*1.12+G.shake*6*sinf(G.time*94))+R*(Bob*1.5);
        const FVector Arm=Eye-Anchor;
        auto Metres=[](const FVector& P){return V{float(P.X*.01),float(P.Y*.01),float(P.Z*.01)};};
        float Reach=CameraControl::fraction(Metres(Anchor),Metres(Arm),G.radius()+.58f);
        const FVector Shift=Arm*(1.f-Reach);
        Eye-=Shift;
        if(!G.focused)Look-=Shift;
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
