#include "ShieldSight.h"
#include "MotionComfort.h"
#include "LowFraming.h"

// The player owns yaw, pitch, shoulder, view distance and lens.
// Only the height of the support follows the animated pose.
struct FFieldCamera{
    float Distance=248.f,Shoulder=1.f,Bank=0.f,Height=158.f;
    bool Fresh=true,First=false;
    int Mode=0;
    Sand::ShieldSight Sight;
    Sand::MotionComfort Motion;
    Sand::LowFraming LowView;
    float Manual=0;
    bool BeginFrame(float Dt){
        const bool Cut=Fresh;
        Fresh=false;
        if(Cut){Sight.reset();Motion.reset();LowView.reset();}
        // Count down even when first person, free look or the gate skips Correction.
        Manual=fmaxf(0.f,Manual-Dt);
        return Cut;
    }
#ifndef BBAEBIUS_FIELD_INPUT_ONLY
    FVector2D GateOffset=FVector2D::ZeroVector;
    void Correction(const Sand::Game& G,const FPerformer& Hero,const FPerformer& Rival,UWorld* World,float Dt,
            float Aspect,FVector& Eye,FVector& Aim,float& Lens){
        const auto& A=G.a;
        GateOffset=FVector2D::ZeroVector;
        if(First||G.phase!=Sand::Fight||G.entry.holding()){
            Sight.reset();Motion.reset();LowView.reset();return;
        }
        const FVector Ray=(Aim-Eye).GetSafeNormal();
        const FVector Right=(FVector::UpVector^Ray).GetSafeNormal();
        const FVector Up=Ray^Right;
        const float Boom=Distance+G.saddleWeight()*75.f;
        // Converge on the player's own forward axis. A projection shift can
        // disappear in the player camera cache, so compose the actual view ray.
        // Never pull yaw toward a target or feed camera motion back into combat.
        double LowDrop=0.;
        auto Compose=[&](){
            const FVector Pivot=WorldPoint(A.p)+FVector::UpVector*(Height+13.);
            const FVector ToPivot=Pivot-Eye;
            const double Depth=FMath::Max(90.,ToPivot|Ray)+FMath::Clamp(.70*Boom,120.,230.);
            // Shorten convergence along the player's own aim line while
            // peeking past the wrist. A blocked boom receives less adjustment.
            const double LowBlend=FMath::Clamp(LowDrop/13.,0.,1.);
            const double Across=(.87+.32*LowBlend)*(ToPivot|Right);
            const double Lower=FMath::Min(74.,.30*Boom)*FMath::Clamp(1.-FMath::Square(Ray.Z/.42),0.,1.);
            const double Vertical=(ToPivot|Up)-Lower-LowDrop;
            const FVector Direction=(Depth*Ray+Across*Right+Vertical*Up).GetSafeNormal();
            Aim=Eye+Direction*800.;
        };
        auto Point=[](FVector P){return Sand::V{float(P.X*.01),float(P.Y*.01),float(P.Z*.01)};};
        auto Room=[&](FVector P,FVector V,double Max){
            FHitResult Hit;
            FCollisionQueryParams Query;
            Query.AddIgnoredActor(Hero.Skin->GetOwner());
            if(World->SweepSingleByChannel(Hit,P,P+V*Max,FQuat::Identity,ECC_Camera,
                FCollisionShape::MakeSphere(8.f),Query))return FMath::Max(0.,Max*Hit.Time-2.);
            return Max;
        };
        auto MakeRoom=[&](FVector Offset,bool Allowed){
            const auto Shift=LowView.step(A.posture,Dt,Boom,Shoulder,G.elevation,float(Offset|Right),Allowed);
            Offset+=Right*Shift.across+Up*Shift.rise;
            if(Offset.SizeSquared()>.01){
                const FVector Towards=Offset.GetSafeNormal();
                const double AllowedDistance=Room(Eye,Towards,Offset.Size());
                LowDrop=Shift.lower*AllowedDistance/Offset.Size();
                Eye+=Towards*AllowedDistance;
            }
            Compose();
        };
        if(G.freeLook){
            Sight.reset();Motion.reset();MakeRoom(FVector::ZeroVector,false);return;
        }
        const auto Front=Point(Ray*100);
        const auto Rel=G.b.p-A.p;
        const bool InFront=Sand::dot(Rel.unit(),G.forward())>.72f;
        const float Near=Sand::cap((6-G.distance())*.25f);
        const bool Guard=A.block||Hero.Pose->Weight>.1f;
        Sand::ShieldSight::Frame F;
        F.eye=Point(Eye);F.forward=Front;
        F.horizontalFov=2.f*atanf(tanf(Lens*Sand::Tau/720.f)*FMath::Clamp(Aspect,1.25f,2.5f)/1.77778f);
        F.aspect=Aspect;
        F.target=G.b.p+Sand::Up*(G.b.prone()?.44f:1.24f);
        F.halfHeight=G.b.prone()?.22f:.46f;
        F.halfWidth=.27f;
        auto Joint=[&](FName Name){return Point(Hero.Skin->GetSocketLocation(Name));};
        F.player={Joint("pelvis"),Joint("head"),.31f};
        F.keepPlayer=true;
        F.arm={Joint("upperarm_r"),Joint("hand_r"),.13f};
        if(Hero.Sword&&Hero.Sword->IsVisible()&&Hero.Sword->GetAttachParent()==Hero.Skin){
            Sand::FallingBlade::Frame Weapon;
            Sand::FallingBlade::weapon(Weapon,Hero.Kit,A.weapon!=0);
            const auto Edge=FFallingWeapon::Transform(Hero.Sword->GetComponentTransform(),Weapon.blade);
            F.spear={Joint("hand_r"),Edge.b,Edge.radius};
        }
        if(Rival.Skin&&G.b.hp>0&&!G.b.prone()&&InFront){
            F.threat={Point(Rival.Skin->GetSocketLocation("lowerarm_r")),
                Point(Rival.Skin->GetSocketLocation("hand_r")),.105f};
        }
        if(Hero.Shield&&!Hero.GroundShield.Released&&A.canBlock()&&Hero.Shield->IsVisible()){
            FVector Grip=Hero.Shield->GetComponentLocation()+Hero.Shield->GetUpVector()*8;
            F.shield={Point(Grip),Point(Grip),.354f};
        }
        if(A.mounted){
            F.horse={A.p+Sand::Up*1.18f,A.p+A.face*1.24f+Sand::Up*1.86f,.36f};
        }
        F.rightShoulder=Shoulder>0;
        F.focus=InFront&&(G.focused||Guard||Near>0||A.mounted);
        F.manual=Manual>0;
        // Stay on the chosen shoulder. Only a translation is allowed, and
        // its path is re-tested diagonally after the visibility search.
        const double MaxSide=FMath::Min(85.,Boom*.64-FMath::Min(84.f,Boom*.34f));
        F.leftRoom=Shoulder>0?0:float(Room(Eye,-Right,MaxSide)*.01);
        F.rightRoom=Shoulder<0?0:float(Room(Eye,Right,MaxSide)*.01);
        F.liftRoom=float(Room(Eye,Up,51)*.01);
        const auto Result=Sight.step(F,Dt);
        Sand::MotionComfort::Input Cue;
        Cue.yaw=G.yaw;Cue.pitch=G.elevation;Cue.phase=A.step;
        Cue.sprint=Sand::cap((A.speed-3.2f)/4);
        Cue.mounted=G.saddleWeight();Cue.sideways=Sand::dot(A.stride,G.forward().right());
        Cue.hit=Sand::cap(FMath::Max(A.flash*5,G.mount.startled*1.32f));Cue.thunder=Sand::cap(G.climate.thunder);
        Cue.reduction=.67f;
        const auto FX=Motion.step(Dt,Cue);
        FVector Offset=WorldPoint(Result.offset)+100.*(Ray*FX.localShift.x+Right*FX.localShift.y+Up*FX.localShift.z);
        MakeRoom(Offset,InFront&&!A.mounted&&!A.prone()&&!A.legLost&&A.hp>0&&Near>0);
        Bank=FX.roll;Lens+=FX.fovDelta;
    }
#endif
    void Controls(bool Toggle,int Wheel){
        // A fresh bout discards the previous bout's input. A view change below
        // keeps recent input and the mouse sample delivered after Controls.
        if(Fresh)Manual=0;
        if(Toggle){
            Mode=(Mode+1)%4;
            First=Mode==1;
            Shoulder=Mode==2?-1.f:1.f;
            Distance=Mode==3?385.f:248.f;
            Fresh=true;
        }
        if(Wheel>0){
            if(Distance<=110.f){First=true;Mode=1;Fresh=true;}
            else Distance=fmaxf(110.f,Distance-35.f);
        }else if(Wheel<0){
            if(First){First=false;Mode=0;Shoulder=1.f;Fresh=true;}
            else Distance=fminf(515.f,Distance+35.f);
        }
    }
#ifndef BBAEBIUS_FIELD_INPUT_ONLY
    void Frame(const Sand::Game& G,float Dt,const FVector& Head,float Saddle,FVector& Eye,FVector& Look,float& Lens){
        const bool Cut=BeginFrame(Dt);
        const auto& A=G.a;
        const FVector Z=FVector::UpVector;
        const FVector Base=WorldPoint(A.p),Front=WorldPoint(G.forward())*.01;
        const FVector Side=Z^Front;
        const FVector Ray=Front*FMath::Cos(G.elevation)-Z*FMath::Sin(G.elevation);
        const float Low=Sand::cap(A.trauma.low);
        const float Pose=FMath::Clamp(float(Head.Z-Base.Z),34.f,205.f+Saddle);
        const float Rest=158.f+Saddle-114.f*Low;
        const float Target=First?Pose:FMath::Lerp(Rest,Pose,.22f);
        if(Cut||FMath::Abs(Height-Target)>65.f)Height=Target;
        else Height=FMath::Lerp(Height,Target,1.f-FMath::Exp(-Dt*(First?22.f:12.f)));
        if(First){
            const FVector Body=WorldPoint(A.face)*.01;
            Eye=FVector(Head.X,Head.Y,Base.Z+Height+5.f)+Body*16.+Ray*6.;
            Lens=91.f;
        }else{
            const float Length=Distance+G.saddleWeight()*75.f;
            FVector Anchor=Base+Z*(Height+13.f);
            FVector Arm=-Ray*Length+Side*(Shoulder*FMath::Min(84.f,Length*.34f));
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
        Bank=0;
    }
#endif
};

#ifndef BBAEBIUS_FIELD_INPUT_ONLY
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
#endif
