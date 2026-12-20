// Offline capture mode for repeatable native play and editorial camera coverage.
// No input files, save imports, external paths, authored hits or forced results.
// Disabled for normal sessions, including interactive & network gameplay.
struct FArenaTake {
    int32 Scene=0,Angle=0,First=1,Last=270,Stride=1,Number=-60,Rate=30,Plan=0;
    FString Directory,Journal;
    TArray<uint8> Track;
    bool HUD=false;
    FVector Pivot=FVector::ZeroVector;
    bool Cut=true;
    bool Active()const{return Scene>0;}
    void Open(){
        const TCHAR* Cmd=FCommandLine::Get();
        if(GIsEditor||!FParse::Param(Cmd,TEXT("RenderOffscreen"))||!FParse::Param(Cmd,TEXT("unattended")))return;
        int32 Id=0;
        if(!FParse::Value(Cmd,TEXT("ArenaTake="),Id)||Id<1||Id>16)return;
        int32 Slate=0;
        FParse::Value(Cmd,TEXT("ArenaSlate="),Slate);
        FParse::Value(Cmd,TEXT("ArenaLens="),Angle);
        FParse::Value(Cmd,TEXT("ArenaFrom="),First);
        FParse::Value(Cmd,TEXT("ArenaTo="),Last);
        FParse::Value(Cmd,TEXT("ArenaStep="),Stride);
        FParse::Value(Cmd,TEXT("ArenaInput="),Plan);
        HUD=FParse::Param(Cmd,TEXT("ArenaHUD"));
        Rate=FParse::Param(Cmd,TEXT("ArenaSixty"))?60:30;
        if(Slate<1||Slate>99999||First<1||Last<First||Last>1800||Last-First>960||
                Stride<1||Stride>90||Angle<0||Angle>15||Plan<0||Plan>15)return;
        Directory=FPaths::ProjectSavedDir()/FString::Printf(TEXT("Dailies/Take%05d"),Slate);
        if(IFileManager::Get().DirectoryExists(*Directory)||!IFileManager::Get().MakeDirectory(*Directory,true)){
            FPlatformMisc::RequestExitWithStatus(false,4);return;
        }
        Scene=Id;
        FApp::SetFixedDeltaTime(1.0/Rate);FApp::SetUseFixedTimeStep(true);
        Journal=TEXT("frame,time,bout,phase,x1,y1,x2,y2,range,hp1,hp2,on1,on2,hits1,hits2,swing1,swing2,block1,block2,contact,parry,action1,action2,keys,weather,slot,armory,arrival,boss,cut,heroDamage,rivalDamage,blocked,heroClearanceMm,rivalClearanceMm\n");
    }
    // Buy the loadout through the normal settlement and order rules. The
    // player receives no more purchases than the preceding rounds allow.
    void Prepare(Sand::Game& G){
        using A=Sand::Armorer;
        constexpr int Levels[]={1,1,6,8,7,12,5,6,11,8,9,17,18,15,14,3};
        constexpr int Skies[]={0,0,0,1,0,0,1,0,0,1,0,0,0,2,0,0};
        constexpr int Tools[]={0,0,0,5,5,5,0,0,0,0,1,5,0,1,1,0};
        constexpr int Forms[]={0,0,1,2,0,1,1,2,0,2,2,2,1,1,0,2};
        const int N=Scene-1;
        G.series=(Scene==7||Scene==8||Scene==10)?Sand::Series::Infinite:Sand::Series::Story;
        G.climate.forced=Skies[N];G.climate.random.seed=86+Scene;
        G.rng.seed=5311u+43u*Plan+unsigned(Scene)*107u;
        G.restart();
        for(int I=1;I<Levels[N];++I){
            G.purse.settle(G.boutId,I,G.card.teams());
            const int Order=I==1?A::Cuirass:I==2?A::Shield:I==3?Tools[N]:
                (I%3==1?A::Cuirass:I%3==2&&G.purse.tier(A::Shield)<3?A::Shield:Tools[N]);
            const int Form=Order==A::Cuirass?(I==1?(Scene%2):Scene==13?2:0):
                Order==A::Shield?(Scene+1)%3:Forms[N];
            if(G.purse.gold>=G.purse.quote(Order,Form))
                G.purse.order(G.boutId,Order,G.purse.tier(Order)+1,G.upgrades,Form);
            G.nextBout();
        }
        Sand::Shop::fitPlayer(G);
    }
    template<class T> bool Begin(T& R){
        ++Number;
        if(Number==1){
            Prepare(R.Duel);
            R.EnterDuel(0);R.Director.Fresh=true;R.Paused=false;
            if(Scene==1)R.Arrival.begin(R.Duel);
        }
        if(Number>Last+2){
            const bool Ok=FFileHelper::SaveArrayToFile(Track,*(Directory/TEXT("sound.s16")))&&
                FFileHelper::SaveStringToFile(Journal,*(Directory/TEXT("frames.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
            FPlatformMisc::RequestExitWithStatus(false,Ok?0:5);
            return false;
        }
        if(Number>=First&&Number<=Last&&((Number-First)%Stride)==0)
            FScreenshotRequest::RequestScreenshot(Directory/FString::Printf(TEXT("f%05d.png"),Number),false,false);
        return true;
    }
    int Buttons(Sand::Game& G,float Dt,bool Shopping){
        using namespace Sand;
        if(Number<1)return 0;
        if(Shopping){
            if(!RoomAt)RoomAt=Number;
            const int F=(Number-RoomAt)*30/Rate;
            if(F<33)return Sand::Forward;
            if(F==36||F==177)return Shove;
            if(F==75||F==112)return Sand::Forward;
            if(F==142)return Right;
            return 0;
        }
        if(G.phase!=Fight)return 0;
        const auto& A=G.a;const auto& B=G.b;
        const float D=G.distance();
        const V To=(B.p-A.p).unit();
        const float Turn=atan2f(dot(To,G.forward().right()),dot(To,G.forward()));
        G.rotateView(cap(Turn,-Dt*4.8f,Dt*4.8f),0);
        const bool Pole=A.school==School::Hoplomachus;
        const bool Rush=A.mounted;
        const float Reach=Rush?(B.mounted?2.69f:1.96f):Pole?1.89f:1.34f;
        int K=D>Reach?Sand::Forward:0;
        if(Pole&&!Rush&&D<1.62f&&!A.swing&&!A.held)K=Back;
        const int Cycle=int(A.swingSerial)+Plan;
        if(!Rush&&D<2.85f&&!A.held&&!A.swing&&A.freeToAct()){
            if((B.swing>.38f&&B.swing<.505f&&Plan%4!=1)||(B.swing>.38f&&B.swing<.72f&&Plan%4==3))return Guard;
            if(Plan%5==4&&B.swing>.51f&&B.swing<.59f&&A.breath>=27&&!A.locked)return Dodge|Right;
        }
        if(Plan==6&&!Rush&&D<4.f&&D>2.5f&&A.speed>4.f)K|=Crouch;
        const float Approach=Rush?(B.mounted?4.3f:3.2f):Pole?2.53f:2.12f;
        if(A.held||(A.freeToAct()&&A.cool<=.08f&&D<Approach&&K!=Back)){
            const float Goal=Rush?.14f:Plan%3==1?.22f:Plan%3==2?.78f:.47f;
            const bool Strong=A.weapon?Cycle%2==0:Pole?Cycle%3!=1:Cycle%4==3;
            if(A.charging<Goal)K|=Strong?Heavy:Light;
            K|=Focus;
        }else if(!Rush&&D<Reach+.28f&&A.cool>.18f&&Plan%3==0)K|=Right;
        return K;
    }
    int Keys=0,RoomAt=0;
    void Drag(const Sand::Game& G,float& X,float& Y)const{
        X=Y=0;
        if(!(Keys&Sand::Focus))return;
        const int Part=(Plan+int(G.a.swingSerial))%5;
        if(G.a.weapon&&(Keys&Sand::Heavy)){Y=-26;return;}
        X=Part==0?24:Part==1?-25:Part==2?0:Part==3?-24:22;
        Y=Part==0?-22:Part==1?0:Part==2?-29:Part==3?-22:0;
    }
    // Record the visible weapon after deflection, independently of damage.
    // Millimetres, negative on overlap. 9999 means no eligible raised board.
    float Clearance[2]={9999,9999};
    static float Gap(FPerformer& A,FPerformer& B,const Sand::Fighter& F,const Sand::Fighter& T){
        if(!F.swing||!F.edgeDriven||F.gear.weaponBroken||!A.Sword||!A.Sword->IsVisible()||
           !FFallingWeapon::ShieldVisible(B,T)||(!T.block&&T.recoil<=0))return 9999;
        using Tool=Sand::FallingBlade;
        const bool Mace=Sand::BladeMount::mace(A.Equipment,A.Style);
        Tool::Frame Held;
        Tool::weapon(Held,F.edgeSchool(),Mace,F.fittings.hand==2);
        const auto Haft=Tool::haft(F.edgeSchool(),Mace);
        float Best=9999;
        for(int J=0;J<=Held.extras+int(Haft.radius>0);++J){
            const auto Edge=FFallingWeapon::Transform(A.Sword->GetComponentTransform(),J>Held.extras?Haft:Held.edge(J));
            if(Edge.radius<=0)continue;
            for(int I=0;I<9;++I){
                const auto Guard=FFallingWeapon::Transform(B.Shield->GetComponentTransform(),Tool::guard(T.boardSchool(),I));
                Best=FMath::Min(Best,1000.f*(sqrtf(Sand::closest(Edge,Guard).dist2)-Edge.radius-Guard.radius));
            }
        }
        return Best;
    }
    template<class T> void Audio(T& R){
        if(Number<=-60||Number>Last)return;
        int16 Buffer[1024];
        for(int Left=48000/Rate;Left>0;Left-=512){
            const int N=FMath::Min(Left,512);
            if(R.Curtain.active()){
                const int At=FMath::RoundToInt(R.Curtain.time*48000.0)+48000/Rate-Left;
                R.EndingAudio.Render(Buffer,N,At,R.Curtain,R.Paused,R.Muted,R.Track);
            }else{
                R.Mixer.render(Buffer,N,R.Duel.cheer,R.Title,R.Duel.phase,R.Paused,R.Muted);
                R.MixVoices(Buffer,N);
            }
            if(Number>=First)Track.Append(reinterpret_cast<const uint8*>(Buffer),N*4);
        }
        if(Number<First)return;
        auto& G=R.Duel;
        Journal+=FString::Printf(TEXT("%d,%.3f,%d,%d,%.3f,%.3f,%.3f,%.3f,%.3f,%.1f,%.1f,%d,%d,%d,%d,%u,%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%u,%u,%d,%.2f,%.2f\n"),
            Number,G.roundTime,G.level,G.phase,G.a.p.x,G.a.p.y,G.b.p.x,G.b.p.y,G.distance(),
            G.a.hp,G.b.hp,int(G.a.mounted),int(G.b.mounted),G.mount.hits,G.opposing.hits,G.a.swingSerial,G.b.swingSerial,
            int(G.a.block),int(G.b.block),G.contacts,G.deflections,G.a.move,G.b.move,Keys,G.climate.sky,G.b.slot,
            int(R.InArmory()),int(R.Arrival.active()),int(R.Boss.active()),int(G.a.cut),G.hurtHero,G.hurtRival,G.blocks,
            Clearance[0],Clearance[1]);
    }
    // Metres become camera centimetres only here. The director is a spectator:
    // combat continues to use the player's own yaw, evaluated sockets and hits.
    template<class T> void Camera(T& R,FVector& Eye,FVector& Aim,float& Lens,FPostProcessSettings& Post){
        if(!Angle||Number<1||R.Arrival.active()||R.Boss.active()||R.Curtain.active())return;
        auto& G=R.Duel;
        const FVector A=WorldPoint(G.a.p),B=WorldPoint(G.b.p);
        const FVector Side=FVector::RightVector,Front=FVector::ForwardVector,Z=FVector::UpVector;
        const double Tm=double(Number)/Rate;
        const double u=FMath::Clamp(Tm/8.0,0.0,1.0);
        const bool Mounted=G.a.mounted||G.b.mounted;
        const double Height=Mounted?156:103;
        const double Gap=FVector::Dist2D(A,B);
        FVector Subject=(A+B)*.5;
        if(Angle==2||Angle==5||Angle==7||Angle==9||Angle==12||Angle==14)Subject=A;
        if(Angle==3||Angle==6)Subject=B;
        if(Cut){Pivot=Subject;Cut=false;}
        Pivot=FMath::VInterpTo(Pivot,Subject,1.f/Rate,Angle==1?2.1f:Angle==4?9.f:18.f);
        Aim=Pivot+Z*Height;
        switch(Angle){
        case 1:{
            // High travelling establishing shot.
            const double T=.12*Tm-.61;
            const double Range=FMath::Max(1720.0+930*(1-u),.88*Gap);
            Eye=Pivot+(Side*FMath::Cos(T)+Front*FMath::Sin(T))*Range+Z*(1010+730*(1-u));
            Aim+=Z*260;Lens=66-7*float(u);break;}
        case 2:
            Eye=Pivot+Front*(420-110*u)-Side*(196+46*u)+Z*(64+38*u);
            Aim+=Front*62+Z*(Mounted?28:12);Lens=Mounted?61:49;break;
        case 3:
            Eye=Pivot-Front*(423-97*u)+Side*(202+96*u)+Z*(69+64*u);
            Aim-=Front*70;Aim+=Z*19;Lens=Mounted?61:48;break;
        case 4:{
            const double T=.155*Tm-.82;
            const double Range=FMath::Clamp(Gap*.91+210.0,Mounted?656.0:433.0,1900.0);
            Eye=Pivot+(Side*FMath::Cos(T)+Front*FMath::Sin(T))*Range+Z*(Mounted?87:G.card.bridge()?183:64+27*u);
            Lens=57;break;}
        case 5:
            Aim+=Front*126+Z*6;
            Eye=Pivot-Front*116-Side*(Mounted?570:398)+Z*(Mounted?65:44);
            Lens=Mounted?64:57;break;
        case 6:
            Aim+=Z*(Mounted?61:38)-Front*28;
            Eye=Pivot-Front*101-Side*(311-69*u)+Z*(Mounted?168:109);
            Lens=44;break;
        case 7:
            Aim+=Z*(Mounted?80:55);
            Eye=Pivot+Front*(173+45*u)+Side*(91-102*u)+Z*(Mounted?208:134);
            Lens=34;break;
        case 8:
            Aim+=Z*23;
            Eye=Pivot-Front*196-Side*(Mounted?522:387)+Z*(G.card.bridge()?209:191-119*u);
            Lens=59;break;
        case 9:
            Eye=Pivot-Front*180+Side*184+Z*21;
            Aim=Pivot+Front*26+Z*(35+51*u);Lens=44;break;
        case 11:{
            // A crane above the seating. Keep the arena centre fixed while
            // the near parapet passes beneath the camera.
            const double T=Tm*.04-.76;
            const double Distance=4220.-u*900.;
            Eye=(Side*FMath::Cos(T)+Front*FMath::Sin(T))*Distance+Z*(2670.-u*910.);
            Aim=Z*265+Pivot*.12;Lens=76;break;}
        case 12:
            // The lower edge of the shield enters above the tracked gait.
            Eye=Pivot+Front*(65+68*u)-Side*(Mounted?331:206)+Z*15;
            Aim=Pivot+Front*(Mounted?55:17)+Z*(Mounted?68:43);
            Lens=Mounted?47:41;break;
        case 13:{
            const double T=.075*Tm+.08;
            const double Dist=Mounted?483:304;
            Eye=Pivot+(Side*FMath::Cos(T)+Front*FMath::Sin(T))*Dist+Z*(Mounted?178:126);
            Aim=Pivot+Z*(Mounted?202:134);Lens=Mounted?48:45;break;}
        case 14:
            // High over the right shoulder, facing the direction of travel.
            Eye=Pivot-Front*(Mounted?423:268)-Side*(Mounted?137:78)+Z*(Mounted?273:173);
            Aim=Pivot+Front*350+Z*(Mounted?188:129);Lens=Mounted?50:56;break;
        case 15:{
            const double T=.35*Tm-.81;
            const double Dist=FMath::Clamp(Gap*.86+197.0,Mounted?539.:368.,1580.);
            Eye=Pivot+(Side*FMath::Cos(T)-Front*FMath::Sin(T))*Dist+Z*(Mounted?54:28);
            Aim=Pivot+Z*(Mounted?174:112);Lens=58;break;}
        default:
            Eye=Pivot+Z*FMath::Clamp(Gap*1.16+182,520.,2180.)-Side*158+Front*54;
            Lens=61;break;
        }
        Post.bOverride_DepthOfFieldFocalDistance=true;
        Post.bOverride_DepthOfFieldFstop=true;
        Post.DepthOfFieldFstop=(Angle==7||Angle==6||Angle==12||Angle==13)?3.2f:8.0f;
        Post.DepthOfFieldFocalDistance=float((Aim-Eye).Length());
    }
};
