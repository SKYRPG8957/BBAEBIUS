// Included by FArenaRuntime only in development builds. -ArenaRingTest
// stages two fighters and turns the ordinary player camera with real input.
// File and framing checks cannot determine whether masonry is missing in a PNG.
// Independent geometry for this particular idle, right-shoulder fixture.
// Positions are in centimetres. Solve the wall intersection analytically
// instead of repeating Frame's ten-step binary search.
struct FRingOptics {
    float EyeError=0,AxisError=0;
    bool measured()const{return EyeError<.5f&&AxisError<.5f;}
    static FRingOptics Measure(const Sand::Game& G,float Support,Sand::V EyeCm,Sand::V Optical){
        using namespace Sand;
        const V Pivot=G.a.p*100+Up*(Support+13);
        const V Side=G.forward().right();
        const V Ray=G.forward()*cosf(G.elevation)-Up*sinf(G.elevation);
        const V Arm=Side*84-Ray*248;
        const double Wall=G.radius()*100.+55.;
        const double A=double(Arm.x)*Arm.x+double(Arm.y)*Arm.y;
        const double B=double(Arm.x)*Pivot.x+double(Arm.y)*Pivot.y;
        const double C=double(Pivot.x)*Pivot.x+double(Pivot.y)*Pivot.y-Wall*Wall;
        const float Fraction=cap(float((sqrt(B*B-A*C)-B)/A));
        // Compose retains 13% of the shoulder shift at the convergence
        // plane, 70% of the boom ahead of the pivot. The view ray therefore
        // cannot be compared directly with the fighter's horizontal heading.
        const float Lower=74*cap(1-sq(Ray.z/.42f));
        const V AimPoint=Pivot+Ray*(.70f*248)+Side*(.13f*dot(EyeCm-Pivot,Side))-cross(Ray,Side)*Lower;
        return {(Pivot+Arm*Fraction-EyeCm).len(),((AimPoint-EyeCm).unit()-Optical).len()*800};
    }
};
#if !defined(BBAEBIUS_RING_NATIVE)
bool RingTest=FParse::Param(FCommandLine::Get(),TEXT("ArenaRingTest"));
struct FRingSweep {
    enum class ESite { Center, Gate, Along, Back, Deck };
    struct FView { const TCHAR* Name; ESite Site; int Bearing; };
    static constexpr int Count=16,Pan=8,Settle=15,WriteLimit=120;
    int Index=0,Age=0,Wait=0,Failures=0,Shots=0,Files=0;
    Sand::V Requested{};
    bool Done=false;
    FString Pending;
    FDateTime Prior;
    const FView& Current()const{
        using S=ESite;
        static constexpr FView Views[]={
            {TEXT("01_Center_E"),S::Center,0}, {TEXT("02_Center_NE"),S::Center,1},
            {TEXT("03_Center_N"),S::Center,2}, {TEXT("04_Center_NW"),S::Center,3},
            {TEXT("05_Center_W"),S::Center,4}, {TEXT("06_Center_SW"),S::Center,5},
            {TEXT("07_Center_S"),S::Center,6}, {TEXT("08_Center_SE"),S::Center,7},
            {TEXT("09_Gate_E"),S::Gate,0},     {TEXT("10_Gate_W"),S::Gate,4},
            {TEXT("11_Wall_Left"),S::Along,1}, {TEXT("12_Wall_Right"),S::Along,5},
            {TEXT("13_Back_To_N"),S::Back,2},  {TEXT("14_Back_To_S"),S::Back,6},
            {TEXT("15_Bridge_E"),S::Deck,0},   {TEXT("16_Bridge_W"),S::Deck,4}
        };
        static_assert(sizeof(Views)/sizeof(*Views)==Count);
        return Views[Index];
    }
    void Require(bool Passed,const TCHAR* What){
        if(Passed)return;
        ++Failures;
        UE_LOG(LogTemp,Warning,TEXT("RING_CHECK case=%s age=%d failed=%s"),Current().Name,Age,What);
    }
    void Capture(){
        const FString Folder=FPaths::ProjectSavedDir()/TEXT("Ring");
        auto& IO=IFileManager::Get();
        IO.MakeDirectory(*Folder,true);
        Pending=Folder/FString::Printf(TEXT("%s.png"),Current().Name);
        Prior=IO.GetTimeStamp(*Pending);
        Wait=0;
        FScreenshotRequest::RequestScreenshot(Pending,false,false);
        ++Shots;
    }
    bool Written(){
        auto& IO=IFileManager::Get();
        if(IO.FileSize(*Pending)>1024&&IO.GetTimeStamp(*Pending)!=Prior){
            TArray<uint8> Data;
            // Wait for the complete file, including the PNG end marker.
            if(FFileHelper::LoadFileToArray(Data,*Pending)&&Data.Num()>32){
                const int End=Data.Num()-8;
                if(Data[0]==137&&Data[1]=='P'&&Data[2]=='N'&&Data[3]=='G'&&
                    Data[End]=='I'&&Data[End+1]=='E'&&Data[End+2]=='N'&&Data[End+3]=='D'){
                    ++Files;
                    UE_LOG(LogTemp,Display,TEXT("RING_SAVED case=%s bytes=%d file=%s"),Current().Name,Data.Num(),*Pending);
                    return true;
                }
            }
        }
        if(++Wait<WriteLimit)return false;
        Require(false,TEXT("fresh_png_timeout"));
        return true;
    }
} RingRun;

int RingKeys(){
    using namespace Sand;
    using Site=FRingSweep::ESite;
    auto& S=RingRun;
    if(S.Done)return 0;
    ++CheckFrame;
    if(!S.Pending.IsEmpty())return 0;
    const auto& View=S.Current();
    const float Turn=(S.Index&1)?-1.f:1.f;
    auto& G=Duel;
    if(!S.Age){
        Title=Paused=false;Entrance=Intro=0;
        Director.Fresh=true;
        G.field=G.playerView=true;G.requestEntry=false;
        G.series=View.Site==Site::Center?Series::Classic:Series::Story;
        G.level=View.Site==Site::Deck?8:1;
        G.climate.forced=Climate::Clear;
        G.round();
        const V Radius=dir(View.Bearing*Tau/8);
        V Facing=Radius,Origin{};
        switch(View.Site){
        case Site::Center:break;
        case Site::Gate:Origin=Radius*(G.radius()-10);break;
        case Site::Along:
            Origin=Radius*(G.radius()-6);
            Facing=(Radius*.34f-Radius.right()*(.94f*Turn)).unit();
            break;
        case Site::Back:
            // Put the player's shoulder boom against the real perimeter.
            Origin=Radius*(G.radius()-1.5f);Facing=Radius*(-1.f);break;
        case Site::Deck:Origin=Facing*(-4.f)+Up*DeckZ;break;
        }
        G.a.p=Origin;G.b.p=Origin+Facing*8;
        S.Requested=Facing;G.a.face=Facing;G.b.face=Facing*(-1.f);
        G.yaw=atan2f(Facing.y,Facing.x)-Turn*(2.5f*S.Pan/60.f);
        G.elevation=View.Site==Site::Gate?-.12f:-.07f;
    }
    ++S.Age;
    return S.Age<=S.Pan?(Turn>0?TurnRight:TurnLeft):0;
}

void RingObserve(const FPerformer& Opponent,const FVector& Eye,const FVector& Aim,float Lens,
                 int ViewWidth=0,int ViewHeight=0){
    auto& S=RingRun;
    if(S.Done)return;
    auto Finish=[&](){
        S.Require(S.Shots==S.Count&&S.Files==S.Count,TEXT("complete_survey"));
        S.Done=true;
        UE_LOG(LogTemp,Display,TEXT("ARENA_RING_END failures=%d shots=%d frames=%d files=%d"),
            S.Failures,S.Shots,CheckFrame,S.Files);
        FPlatformMisc::RequestExitWithStatus(false,S.Failures?1:0);
    };
    if(CheckFrame>S.Count*(S.Pan+S.Settle+S.WriteLimit+2)+30){
        S.Require(false,TEXT("run_timeout"));Finish();return;
    }
    if(!S.Pending.IsEmpty()){
        if(!S.Written())return;
        S.Pending.Empty();
        if(S.Index+1==S.Count){Finish();return;}
        ++S.Index;S.Age=0;return;
    }
    if(S.Age<S.Pan+S.Settle)return;

    const auto& G=Duel;
    const bool Deck=S.Current().Site==FRingSweep::ESite::Deck;
    S.Require(!Title&&!Paused&&G.playerView&&G.field&&!Director.First&&!Arrival.active()&&
        G.phase==Sand::Fight&&G.a.hp>0&&G.b.hp>0&&!Team.Visible&&!G.card.teams(),TEXT("live_duel"));
    S.Require(G.card.bridge()==Deck&&bool(Bridge.Owner)==Deck&&G.a.p.z==(Deck?Sand::DeckZ:0.f)&&
        G.a.p.z==G.b.p.z,TEXT("floor"));
    const FVector Forward=(Aim-Eye).GetSafeNormal();
    FRotator View=Forward.Rotation();
    View.Roll=Director.Bank;
    const FVector Right=View.RotateVector(FVector::RightVector);
    const FVector Up=View.RotateVector(FVector::UpVector);
    S.Require(ViewWidth>0&&ViewHeight>0,TEXT("active_viewport"));
    const double Aspect=ViewWidth>0&&ViewHeight>0?double(ViewWidth)/ViewHeight:16./9.;
    const double HalfWidth=FMath::Tan(FMath::DegreesToRadians(Lens*.5f))*FMath::Clamp(Aspect,1.25,2.5)/1.77778;
    const double Height=Eye.Z-G.a.p.z*100.;
    const float Pitch=S.Current().Site==FRingSweep::ESite::Gate?-.12f:-.07f;
    S.Require((G.forward()-S.Requested).len()<.001f&&Sand::dot(G.a.face,S.Requested)>.99f&&
        FMath::Abs(G.elevation-Pitch)<.001f,TEXT("pan_input"));
    const auto Optics=FRingOptics::Measure(G,Director.Height,
        {float(Eye.X),float(Eye.Y),float(Eye.Z)},{float(Forward.X),float(Forward.Y),float(Forward.Z)});
    S.Require(Director.Mode==0&&Director.Shoulder==1&&Director.Distance==248&&
        Director.GateOffset.IsNearlyZero()&&FMath::Abs(Lens-80)<.1f&&Height>45&&Height<300&&
        Eye.Size2D()<=G.radius()*100.+56.&&Optics.measured(),TEXT("player_camera"));
    auto InFrame=[&](const FPerformer& Actor,bool LeftOfCentre){
        const auto* Skin=Actor.Skin;
        if(!Skin||!Skin->IsRegistered()||!Skin->IsVisible()||!Skin->GetOwner()||Skin->GetOwner()->IsHidden())return false;
        const FVector Point=Skin->GetSocketLocation(TEXT("head"))-Eye;
        const double Depth=Point|Forward;
        if(Depth<=1.)return false;
        const double X=(Point|Right)/(Depth*HalfWidth)-Director.GateOffset.X;
        const double Y=(Point|Up)*Aspect/(Depth*HalfWidth)-Director.GateOffset.Y;
        return FMath::Abs(X)<.98&&FMath::Abs(Y)<.98&&(LeftOfCentre?X<0:X>0);
    };
    S.Require(InFrame(Hero,true),TEXT("hero_in_frame"));
    S.Require(InFrame(Opponent,false),TEXT("rival_in_frame"));
    UE_LOG(LogTemp,Display,TEXT("RING_SHOT case=%s frame=%d yaw=%.3f eye_cm=%.1f,%.1f,%.1f lens=%.1f gap_m=%.2f eye_err_cm=%.3f axis_err_cm=%.3f"),
        S.Current().Name,CheckFrame,G.yaw,Eye.X,Eye.Y,Eye.Z,Lens,G.distance(),Optics.EyeError,Optics.AxisError);
    S.Capture();
}
#endif
