# 조작과 시점 호출부 대조용 발췌

UE 5.9 개발판의 로컬 Stance에서 필요한 부분만 분리했다. 각 제목의 숫자는 해당 판의 줄 번호다. [인계 문서](../../Docs/ControlsHandoff.md)에서 호출 순서와 중복 주의점을 확인한다. 합본의 공통 소스와 스토리 흐름을 유지한다. 각 블록은 참조용이며 하나의 번역 단위로 컴파일할 수 없다.

## 직접 입력과 메뉴 복귀

원본 33–47행

```cpp
int ReadButtons(APlayerController* PC)
{
    using namespace Sand;
    int Result=0;
    auto Read=[&](const FKey& Key,int Bit){
        if(PC->IsInputKeyDown(Key)||PC->WasInputKeyJustPressed(Key))Result|=Bit;
    };
    Read(EKeys::H,Ride);Read(EKeys::LeftControl,Creep);Read(EKeys::W,Sand::Forward);Read(EKeys::A,Left);Read(EKeys::S,Back);Read(EKeys::D,Right);
    Read(EKeys::LeftMouseButton,Light);Read(EKeys::RightMouseButton,Heavy);
    Read(EKeys::F,Guard);Read(EKeys::MiddleMouseButton,Focus);Read(EKeys::Left,TurnLeft);Read(EKeys::Right,TurnRight);
    Read(EKeys::J,Light);Read(EKeys::K,Heavy);Read(EKeys::Q,Aim);
    Read(EKeys::LeftShift,Dodge);Read(EKeys::SpaceBar,Guard);Read(EKeys::E,Shove);
    Read(EKeys::One,One);Read(EKeys::Two,Two);Read(EKeys::Three,Three);Read(EKeys::R,Restart);
    return Result;
}
```

원본 528–630행

```cpp
    void Play(APlayerController* PC,float Dt){
#if !UE_BUILD_SHIPPING
        if(InputTest){Dt=1.f/60;TestController(PC);}
#endif
        auto Press=[&](const FKey& Key){return PC->WasInputKeyJustPressed(Key);};
        int Keys=ReadButtons(PC);
        if(!Video.Set||Press(EKeys::F5)){
            if(Video.Set)Video.Mode=(Video.Mode+1)%4;
            int32 Width,Height; PC->GetViewportSize(Width,Height);
            if(Width>0 && Height>0){
                if(!Video.Set&&Height<=1080)Video.Mode=1;
                Video.Apply({Width,Height});
            }
        }
        if(Press(EKeys::F6)){
            auto& WeatherState=Duel.climate;
            WeatherState.forced=WeatherState.forced>=2?-1:WeatherState.forced+1;
            WeatherState.sky=WeatherState.forced>=0?WeatherState.forced:0;
            WeatherState.next=15;
        }
        if(Press(EKeys::F3))ShowDebug=!ShowDebug;
        if(!Verify && !Reel){
            bool ClosingMenu=Title||Paused;
            if(Title && !Confirm && !Help && Press(EKeys::Tab)){
                Duel.veteran=!Duel.veteran;Duel.restart();Transition=true;
            }
            if(Press(EKeys::M))Muted=!Muted;
            if(Press(EKeys::F1)){
                Help=!Help;
                if(!Title)Paused=true;
            }
            if(Press(EKeys::Escape)||Press(EKeys::P)){
                if(Confirm)Confirm=false;
                else if(Help)Help=false;
                else if(Title)Confirm=true;
                else Paused=!Paused;
            }
            if(!Title && !InputTest && !FApp::HasFocus())Paused=true;
            if(Title||Paused){
                if(Press(EKeys::Left))Sens=FMath::Max(1,Sens-1);
                if(Press(EKeys::Right))Sens=FMath::Min(6,Sens+1);
                if(Paused && Press(EKeys::T)){Confirm=!Confirm;Help=false;}
                if(Press(EKeys::Enter)){
                    if(Confirm){
                        if(Title){PC->ConsoleCommand(TEXT("quit"));return;}
                        Duel.restart();Title=true;Paused=Confirm=false;
                    }else if(Help)Help=false;
                    else{
                        if(Title){Intro=1.5f;Transition=true;Entrance=0;}
                        Title=Paused=false;
                        Duel.prev=Keys;
                    }
                }
            }
            if(Press(EKeys::Enter) && !Paused && !Title && !ClosingMenu){
                Keys|=Sand::ContinueRun; Entrance=0;
            }
        }
#if !UE_BUILD_SHIPPING
        if(Verify){Dt=1.f/60;Keys=Tour?TourKeys():BladeStudy?BladeKeys():Kinetics?KineticKeys():Injury?InjuryKeys():TestInput();}
        if(Reel)Keys=ReelKeys();
#endif
        Duel.sounds=0;
        if(Paused)return;
        Clock+=Dt;
        if(Title){Duel.time+=Dt;return;}
        if(Entrance>0){
            if(Keys)Entrance=0;
            else{
                Entrance=FMath::Max(0.f,Entrance-Dt);
                return;
            }
        }
        float MouseX=0,MouseY=0;
        PC->GetInputMouseDelta(MouseX,MouseY);
        if(Duel.playerView){
            Director.Controls(Press(EKeys::V),int(Press(EKeys::MouseScrollUp))-int(Press(EKeys::MouseScrollDown)));
            Duel.firstView=Director.First;
            Duel.freeLook=PC->IsInputKeyDown(EKeys::LeftAlt)&&!Director.First;
            if(ViewTest){
                if(CheckFrame==94)MouseX=1.21f/(.001f*Sens);
                if(CheckFrame==128)MouseY=-.44f/(.001f*Sens);
                if(CheckFrame==155)MouseX=-1.21f/(.001f*Sens);
            }
        }
        if(!Verify && !Reel)Duel.rotateView(MouseX*.001f*Sens,-MouseY*.001f*Sens);
        int Before=Duel.phase;
        Duel.tick(Dt,Keys);
        if(!Verify && !InputTest){
            Slow=FMath::Max(0.f,Slow-Dt);
            if(Duel.sounds&Sand::Hit)Slow=.028f;
            if(Duel.perfect>.74f && (Duel.sounds&Sand::Clash))Slow=.12f;
        }
        Intro=FMath::Max(0.f,Intro-Dt);
        if(Duel.phase!=Before){
            Transition=true;
            if(Duel.phase==Sand::Fight){Intro=1.5f;Entrance=Reel?2.35f:0;Director.Fresh=true;}
            if(!Verify && !InputTest && !Reel && Duel.wins()>Best[Duel.veteran]){
                Best[Duel.veteran]=Duel.wins();
                FFileHelper::SaveStringToFile(FString::FromInt(Best[Duel.veteran]),*Record[Duel.veteran]);
            }
        }
    }
```

## 메시 준비와 첫 화면 대기

원본 96–121행

```cpp
#include "Footfalls.inl"
    FFootfalls Footfalls[2];
    FPerformer Hero, Rival;
    double WarmStart=0;
    int32 QuietFrames=0;
    uint32 Remaining=0;
    bool Loading=true;
    bool Preparing(){
        if(!Loading)return false;
        // Wait for this arena's meshes. The global shader queue includes
        // low-priority startup work unrelated to the first playable frame.
        Remaining=Gallery.Pending();
        for(auto* Body:{Hero.Skin,Rival.Skin}){
            if(Body->IsPSOPrecaching()||!Body->GetSceneProxy())++Remaining;
        }
        const bool CastMissing=!Hero.Skin->GetSceneProxy()||!Rival.Skin->GetSceneProxy();
        if(Steed.Horse&&Steed.Horse->IsPSOPrecaching())++Remaining;
        QuietFrames=Remaining>0?0:QuietFrames+1;
        const double Elapsed=FPlatformTime::Seconds()-WarmStart;
        // Give proxies a render-thread turn after the final request. The
        // global pool can include unrelated work in the editor.
        if(CastMissing||(QuietFrames<4 && Elapsed<45.))return true;
        Loading=false;
        UE_LOG(LogTemp,Display,TEXT("ARENA_READY wait=%.3f pending=%u"),Elapsed,Remaining);
        return false;
    }
```

원본 840–844행

```cpp
    Runtime->Hero.Init(World,-1);
    Runtime->Rival.Init(World,Runtime->Duel.style());
    Runtime->Steed.Spawn(World);
    Runtime->Steed.Horse->SetVisibility(false);
    Runtime->WarmStart=FPlatformTime::Seconds();
```

원본 858–861행

```cpp
    if(!Runtime || !PlayerOwner)return;
    auto& Game=Runtime->Duel;
    if(Runtime->Preparing())return;
    Runtime->Play(PlayerOwner,DeltaSeconds);
```

원본 1243–1251행

```cpp
    if(R.Loading){
        DrawRect(C(.012f,.008f,.006f,1),0,0,W,H);
        Seal(720,351,1.58f);
        Text(TEXT("B B A E B I U S"),720,439,28,Paper);
        Text(TEXT("경기장 준비 중"),720,492,14,Ash);
        float A=.5f+.5f*FMath::Sin(float((FPlatformTime::Seconds()-R.WarmStart)*2.6));
        Line(678+52*A,522,710+52*A,522,Gold,2.f);
        return;
    }
```

## 시점과 자세 갱신

원본 772–780행

```cpp
    Runtime->Duel.field=true;
    Runtime->Duel.liveContacts=true;
#if !UE_BUILD_SHIPPING
    if((Runtime->InputTest&&!Runtime->ViewTest&&!Runtime->GateTest&&!Runtime->FootStudy)||Runtime->Injury)Runtime->Duel.field=false;
#endif
    Runtime->Duel.climate.random.seed=Runtime->Verify||Runtime->Reel?1926:FPlatformTime::Cycles();
    Runtime->Duel.playerView=!Runtime->Verify&&!Runtime->Reel&&Runtime->Duel.field;
    Runtime->Duel.requestEntry=Runtime->Duel.playerView&&!Runtime->ViewTest&&!Runtime->FootStudy;
    Runtime->Duel.restart();
```

원본 786–790행

```cpp
    UWorld* World=GetWorld();
    ViewCamera=World->SpawnActor<ACameraActor>();
    PlayerOwner->bAutoManageActiveCameraTarget=false;
    PlayerOwner->SetViewTarget(ViewCamera);
    PlayerOwner->SetInputMode(FInputModeGameOnly());
```

원본 870–944행

```cpp
    float Dt=Runtime->Verify?1.f/60:DeltaSeconds;
    auto& Hero=Runtime->Hero;
    auto& Rival=Runtime->Rival;
    const int Gear=(Game.upgrades[0]>0?1:0)|(Game.upgrades[1]>0?2:0)|(Game.upgrades[2]>0?4:0);
    Runtime->Passage.Pose(Game.entry.enabled,Game.entry.lift,Runtime->Clock);
    Hero.Saddle=Runtime->Steed.Update(GetWorld(),Game,Dt);
    Runtime->Coat.Animate(Runtime->Steed.Horse,Runtime->Steed.Facing,Runtime->Clock,Game.climate.water,Game.a.speed);
    const double TimeHost=FPlatformTime::Seconds();
    Runtime->Host.Update(GetWorld(),Game,Runtime->Clock,Dt,Runtime->Title);
    const double TimeFighters=FPlatformTime::Seconds();
#if !UE_BUILD_SHIPPING
    if(Runtime->FootStudy&&Hero.Skin&&Runtime->CheckFrame>=35){
        if(!Hero.Skin->GetSceneProxy()||Hero.Skin->IsPSOPrecaching()){
            UE_LOG(LogTemp,Error,TEXT("CAST_NOT_READY frame=%d"),Runtime->CheckFrame);
        }
        const FVector R=Hero.Skin->GetSocketLocation("foot_r"),L=Hero.Skin->GetSocketLocation("foot_l");
        const auto& M=Hero.Pose->Motion;
        UE_LOG(LogTemp,Display,TEXT("PLANT n=%d w=%.3f phase=%.4f rx=%.2f ry=%.2f rz=%.2f lx=%.2f ly=%.2f lz=%.2f base=%.2f"),
           Runtime->CheckFrame,M.Shuffle,M.FootPhase,R.X,R.Y,R.Z,L.X,L.Y,L.Z,Hero.Skin->GetComponentLocation().Y);
    }
#endif
    Hero.Measure=Rival.Measure=Game.distance();
    Hero.FreezeExpression=Runtime->PortraitStudy;
    Hero.Update(GetWorld(),Game.a,-1,Runtime->PortraitStudy?1.3f:Runtime->Clock,Dt,Runtime->Title,Gear);
#if !UE_BUILD_SHIPPING
    if(Runtime->FootStudy&&FParse::Param(FCommandLine::Get(),TEXT("OriginalFeet")))Hero.Pose->Motion.Shuffle=0;
#endif
    // Move the real grip into sight at rest. Yield to the attack pose,
    // to the captured fall and to the original mounted reach.
    auto& HandHeight=Runtime->Director.Grip;
    const bool Raised=Game.firstView&&!Runtime->Title&&!Game.a.mounted&&!Hero.Fallen&&
        !Game.a.prone()&&!Game.a.disarmed&&!Game.a.knock&&!Game.a.stun;
    HandHeight=FMath::FInterpConstantTo(HandHeight,Raised?1.f:0.f,Dt,6.f);
    if(Hero.Pose&&!Hero.Fallen&&!Game.a.mounted)
        Hero.Pose->Motion.HighGrip=HandHeight;
    Rival.Update(GetWorld(),Game.b,Game.style(),Runtime->Clock,Dt,Runtime->Title,0);
    // Let UE submit the final bone buffers, cloth and groom. Keep each
    // skinned component ordered after its input provider, including respawns.
    if(!Hero.Fallen)Hero.Skin->AddTickPrerequisiteActor(this);
    if(!Rival.Fallen)Rival.Skin->AddTickPrerequisiteActor(this);
    Runtime->HoofContacts(Dt);
    Runtime->Footfalls[0].Update(Game,Hero.Skin,0,Dt);
    Runtime->Footfalls[1].Update(Game,Rival.Skin,1,Dt);
    Rival.Skin->GetOwner()->SetActorHiddenInGame(Runtime->Title);
    Hero.Weapons(Game.a,Game.b,Game.debris[3],&Rival);
    if(Game.a.mounted&&Game.a.swing&&!Game.a.disarmed)ClearMount(Hero,Runtime->Steed.Horse,Runtime->Coat);
    Rival.Weapons(Game.b,Game.a,Game.debris[7],&Hero);
    if(!Runtime->PortraitStudy){
        auto Attention=[](FPerformer& Target,const Sand::Fighter& F){
            FVector P=Target.Skin->GetSocketLocation(TEXT("head"));
            if(F.swing>.35f&&!F.disarmed&&!F.connected&&Target.Sword){
                P=FMath::Lerp(P,Target.Sword->GetComponentLocation(),.69);
            }
            return P;
        };
        Hero.ActFace(Game,Game.a,Attention(Rival,Game.b),Dt,Runtime->Title);
        Rival.ActFace(Game,Game.b,Attention(Hero,Game.a),Dt,Runtime->Title);
    }
    Runtime->ContactA.Check(Game,Hero,Rival,Game.a,Game.b,Dt);
#if !UE_BUILD_SHIPPING
    if(Runtime->GuardStudy&&Game.b.swing<.57f&&Game.b.swing>.23f&&!Game.b.connected){
        FVector P=Hero.Shield->GetComponentLocation()+Hero.Shield->GetUpVector()*9;
        FVector Q=Rival.Sword->GetComponentLocation(),T=Q+Rival.Sword->GetUpVector()*114;
        UE_LOG(LogTemp,Display,TEXT("GUARD_POSE n=%d t=%.3f block=%d parry=%.3f P=(%.0f,%.0f,%.0f) H=(%.0f,%.0f,%.0f) T=(%.0f,%.0f,%.0f)"),
            (Runtime->CheckFrame-36)%70,Game.b.swing,int(Game.a.block),Game.a.parry,P.X,P.Y,P.Z,Q.X,Q.Y,Q.Z,T.X,T.Y,T.Z);
    }
#endif
    Runtime->ContactB.Check(Game,Rival,Hero,Game.b,Game.a,Dt);
#if !UE_BUILD_SHIPPING
    if(Runtime->GuardStudy&&Runtime->CheckFrame>=36&&Game.b.bind>0){
        const auto Edge=Rival.Sword->GetUpVector();
        UE_LOG(LogTemp,Display,TEXT("REBOUND t=%.4f x=%.5f y=%.5f z=%.5f"),
            Game.b.bind,Edge.X,Edge.Y,Edge.Z);
    }
#endif
```

원본 989–991행

```cpp
    const bool Eyes=Game.field&&Runtime->Director.First&&!Runtime->Title&&!Hero.Head;
    if(Hero.Hair)Hero.Hair->SetVisibility(!Eyes&&!Hero.Head,false);
    if(Hero.Helm)Hero.Helm->SetVisibility(!Eyes&&!Hero.Head,false);
```

원본 1044–1045행

```cpp
        Runtime->Director.Frame(Game,Dt,Hero.Skin->GetSocketLocation("head"),Hero.Saddle,Eye,Aim,Lens);
        Post.DepthOfFieldFocalDistance=800.f;Post.DepthOfFieldFstop=16.f;
```

원본 1172–1177행

```cpp
    FRotator Angle=(Aim-Eye).Rotation();
    if(!Runtime->Title&&Game.phase==Sand::Fight&&Runtime->Entrance<=0)Angle.Roll=Runtime->Director.Bank;
    ViewCamera->SetActorLocationAndRotation(Eye,Angle);
    int32 W,H;PlayerOwner->GetViewportSize(W,H);
    if(H>0)Camera->SetFieldOfView(2.f*FMath::RadiansToDegrees(FMath::Atan(
        FMath::Tan(FMath::DegreesToRadians(Lens*.5f))*FMath::Clamp(float(W)/H,1.25f,2.5f)/1.77778f)));
```

## 발소리와 타격 믹서

원본 160–189행

```cpp
    TArray<uint8> FoleyBytes,StandBytes;
    bool Lifted[4]={};
    float LastTouch[4]={};
    void HoofContacts(float Dt){
        static const FName Feet[]={TEXT("Front_Hoof_L"),TEXT("Front_Hoof_R"),TEXT("Hind_Hoof_L"),TEXT("Hind_Hoof_R")};
        Duel.hoofBeats=0;
        auto* Body=Steed.Horse;
        for(int I=0;I<4;I++){
            LastTouch[I]=FMath::Max(0.f,LastTouch[I]-Dt);
            if(!Body||!Duel.a.mounted||Duel.a.speed<.25f||!Duel.a.hp||Duel.phase!=Sand::Fight){
                Lifted[I]=false;
                continue;
            }
            int32 Joint=Body->GetBoneIndex(Feet[I]);
            if(Joint==INDEX_NONE)continue;
            double Base=Body->GetSkeletalMeshAsset()->GetComposedRefPoseMatrix(Joint).GetOrigin().Z;
            double H=Body->GetSocketLocation(Feet[I]).Z-Body->GetComponentLocation().Z-Base;
            if(H>5.)Lifted[I]=true;
            if(H<2.8&&Lifted[I]){
                Lifted[I]=false;
                if(LastTouch[I]<=0){
                    Duel.hoofBeats|=1u<<I;
                    LastTouch[I]=.145f;
                }
            }
        }
    }
    Sand::CloseFoley Mixer;
    TWeakObjectPtr<UAudioComponent> Output;
    bool Transition=false;
```

원본 724–734행

```cpp
    void Audio(USoundWaveProcedural* Wave)
    {
        Mixer.world(Duel,Spectators.boo,Spectators.cheer,Title,Paused);
        Mixer.trigger(Duel,Title,Paused,Transition);
        Transition=false;
        while(Wave->GetAvailableAudioByteCount()<8192){
            int16 Samples[1024];
            Mixer.render(Samples,512,Duel.cheer,Title,Duel.phase,Paused,Muted);
            Wave->QueueAudio(reinterpret_cast<const uint8*>(Samples),sizeof(Samples));
        }
    }
```

원본 754–764행

```cpp
    FFileHelper::LoadFileToArray(Runtime->FoleyBytes,*(FPaths::ProjectDir()/TEXT("Close.fol")));
    FFileHelper::LoadFileToArray(Runtime->StandBytes,*(FPaths::ProjectDir()/TEXT("Stands.fol")));
    const bool StandReady=Runtime->Mixer.stands.load(Runtime->StandBytes.GetData(),Runtime->StandBytes.Num());
    UE_LOG(LogTemp,Display,TEXT("FORUM_SOUND ready=%d takes=11 bytes=%d"),int(StandReady),Runtime->StandBytes.Num());
    const bool Ready=Runtime->Mixer.load(Runtime->FoleyBytes.GetData(),Runtime->FoleyBytes.Num());
#if !UE_BUILD_SHIPPING
    Runtime->Recorded.stands.load(Runtime->StandBytes.GetData(),Runtime->StandBytes.Num());
    Runtime->Recorded.load(Runtime->FoleyBytes.GetData(),Runtime->FoleyBytes.Num());
#endif
    UE_LOG(LogTemp,Display,TEXT("CLOSE_FOLEY ready=%d takes=%d rate=%d channels=2 bytes=%d"),
        int(Ready),Sand::CloseFoley::Count,Sand::CloseFoley::Rate,Runtime->FoleyBytes.Num());
```

원본 833–839행

```cpp
    Post.bOverride_DepthOfFieldFstop=true;
    CrowdSound=NewObject<USoundWaveProcedural>(this);
    CrowdSound->SetSampleRate(Sand::CloseFoley::Rate);
    CrowdSound->NumChannels=2;
    CrowdSound->Duration=INDEFINITELY_LOOPING_DURATION;
    Runtime->Audio(CrowdSound);
    Runtime->Output=UGameplayStatics::SpawnSound2D(this,CrowdSound);
```

## 펄럭이는 천과 프레임 시간

원본 149–156행

```cpp
    Sand::Mesh Characters, Flags;
    UProceduralMeshComponent* Pennants[6]={};
    float NextCloth[6]={};
    bool Detailed[6]={};
    float Entrance=0,Slow=0;
    bool SampleCost=FParse::Param(FCommandLine::Get(),TEXT("ArenaCosts"));
    int CostFrame=0;
    double PreviousCost=0;
```

원본 633–698행

```cpp
    // Each source quad is two triangles. Reuse only vertices for which
    // position, shading normal and colour are identical. Never combine the
    // coincident points of a dormant blood spray or a folded cape.
    struct FIndexedCloth {
        TArray<int32> Original,Map,Triangles;
        TArray<FVector> Pos,Normal;
        TArray<FColor> Colour;
        bool Same(const Sand::Vertex& A,const Sand::Vertex& B)const{
            return A.color==B.color&&A.p.x==B.p.x&&A.p.y==B.p.y&&A.p.z==B.p.z&&
                A.n.x==B.n.x&&A.n.y==B.n.y&&A.n.z==B.n.z;
        }
        void Build(const Sand::Mesh& M){
            Map.Reset(M.size);Original.Reset(M.size);Triangles.Reset(M.size);
            // The shoulder panel has a permanent 128 by 24 grid and changes
            // dye across embroidered rows. Use a separate edge per dye.
            constexpr int Begin=360*3,End=Begin+128*24*6;
            int32 Grid[128][25][2]={};
            for(int32 I=0;I<M.size;I++){
                int32 Id=-1;
                if(I>=Begin&&I<End){
                    const int32 Cell=(I-Begin)/6,V=(I-Begin)%6;
                    const int32 U=(Cell/24+(V==2||V==4||V==5))%128;
                    const int32 J=Cell%24+(V==1||V==2||V==4);
                    // Each grid point belongs to no more than two row bands.
                    for(auto& Slot:Grid[U][J]){
                        if(!Slot){Slot=Original.Num()+1;break;}
                        if(Same(M.data[I],M.data[Original[Slot-1]])){Id=Slot-1;break;}
                    }
                }else if(I>=End){
                    const int Offset=I%6;
                    if(Offset>=3){
                        const int32 Start=I-Offset;
                        for(int J=Start;J<Start+3;J++)if(Same(M.data[I],M.data[J])){
                            Id=Map[J];break;
                        }
                    }
                }
                if(Id<0)Id=Original.Add(I);
                Map.Add(Id);
            }
            for(int I=0;I<M.size;I+=3){
                Triangles.Add(Map[I]);Triangles.Add(Map[I+2]);Triangles.Add(Map[I+1]);
            }
            Pos.SetNumUninitialized(Original.Num());Normal.SetNumUninitialized(Original.Num());Colour.SetNumUninitialized(Original.Num());
            UE_LOG(LogTemp,Display,TEXT("CLOTH_BUFFER in=%d unique=%d"),M.size,Original.Num());
        }
        void Submit(UProceduralMeshComponent* Geo,const Sand::Mesh& M){
            bool Init=Map.Num()!=M.size;
            // If a submerged seam reappears, split it before the draw.
            if(!Init)for(int I=0;I<M.size;I++){
                const int Source=Original[Map[I]];
                if(Source!=I&&!Same(M.data[Source],M.data[I])){Init=true;break;}
            }
            if(Init)Build(M);
            for(int I=0;I<Original.Num();I++){
                const auto& V=M.data[Original[I]];
                Pos[I]=WorldPoint(V.p);Normal[I]=FVector(V.n.x,V.n.y,V.n.z);
                auto C=V.color;
                FLinearColor L=FLinearColor::FromSRGBColor(FColor(C>>16,(C>>8)&255,C&255));
                L.A=(C==Sand::Gold||C==Sand::Brass||C==Sand::Silver||C==Sand::Iron)?.57f:0;
                Colour[I]=L.ToFColor(false);
            }
            if(Init)Geo->CreateMeshSection(0,Pos,Triangles,Normal,TArray<FVector2D>(),Colour,TArray<FProcMeshTangent>(),false);
            else Geo->UpdateMeshSection(0,Pos,Normal,TArray<FVector2D>(),Colour,TArray<FProcMeshTangent>());
        }
    } Woven;
```

원본 808–813행

```cpp
        for(auto& Panel:Runtime->Pennants){
            Panel=NewObject<UProceduralMeshComponent>(Stage);
            Panel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Panel->SetMaterial(0,Geometry->GetMaterial(0));
            Panel->RegisterComponent();
        }
```

원본 956–981행

```cpp
    const double TimeFlags=FPlatformTime::Seconds();
    int BannerPoints=0;
    for(int Panel=0;Panel<6;Panel++){
        auto& Due=Runtime->NextCloth[Panel];
        if(Runtime->Clock+.0001f<Due)continue;
        bool Near=Runtime->Detailed[Panel];
        float Best=300;
        for(int I=Panel*8;I<Panel*8+8;++I)
            Best=FMath::Min(Best,(Sand::dir(I*Sand::Tau/48)*130.65f-Game.a.p).len());
        Near=Best<(Near?81.f:73.f);
        Runtime->Detailed[Panel]=Near;
        Sand::standards(Runtime->Flags,Runtime->Clock,Panel*8,Panel*8+8,!Near);
        BannerPoints+=Runtime->Flags.size;
        Runtime->Upload(Runtime->Pennants[Panel],0,Runtime->Flags);
        const float Interval=Near?1.f/30:1.f/20;
        if(!Due)Due=Runtime->Clock+(1+Panel%3)*(Interval/3);
        else Due=FMath::Max(Due+Interval,Runtime->Clock+.0001f);
    }
    const double TimeDress=FPlatformTime::Seconds();
    // Duel::resolve already emits sparks at the swept point on the rim.
    Sand::spray(Runtime->Characters,Game);
    Runtime->Dress.Track(Runtime->Steed.Horse,Runtime->Coat,Game.a.mounted);
    Runtime->Dress.Draw(Runtime->Characters,Hero.Skin,Runtime->Clock,Game.climate.water,Game.a.mounted);
    const double TimeStitch=FPlatformTime::Seconds();
    Runtime->Woven.Submit(Geometry,Runtime->Characters);
    const double TimeLens=FPlatformTime::Seconds();
```

원본 1141–1152행

```cpp
    const double TimeWeather=FPlatformTime::Seconds();
    Runtime->Weather.Render(Geometry,Game.climate,Eye,Aim,Runtime->Clock);
    if(Runtime->SampleCost){
        const double Stamp=FPlatformTime::Seconds();
        const double Span=Runtime->PreviousCost>0?(Stamp-Runtime->PreviousCost)*1000.:0.;
        Runtime->PreviousCost=Stamp;
        UE_LOG(LogTemp,Display,TEXT("ARENA_COST n=%d frame=%.3f mob=%.3f cast=%.3f flags=%.3f dress=%.3f stitch=%.3f buffer=%.3f lens=%.3f rain=%.3f verts=%d"),
            ++Runtime->CostFrame,Span,(TimeFighters-TimeHost)*1000,(TimeFlags-TimeFighters)*1000,
            (TimeDress-TimeFlags)*1000,(TimeWeather-TimeDress)*1000,
            (TimeStitch-TimeDress)*1000,(TimeLens-TimeStitch)*1000,(TimeWeather-TimeLens)*1000,
            (FPlatformTime::Seconds()-TimeWeather)*1000,BannerPoints);
    }
```

## 비출시판 입력 재생과 계측

원본 199–200행

```cpp
    Sand::CloseFoley Recorded;
    TArray<uint8> Soundtrack;
```

원본 300–435행

```cpp
    bool ViewTest=FParse::Param(FCommandLine::Get(),TEXT("ArenaViewTest"));
    bool GateTest=FParse::Param(FCommandLine::Get(),TEXT("ArenaGateTest"));
    bool PortraitStudy=FParse::Param(FCommandLine::Get(),TEXT("ArenaPortraitStudy"));
    bool RangeStudy=FParse::Param(FCommandLine::Get(),TEXT("ArenaRangeStudy"));
    bool GuardStudy=RangeStudy||FParse::Param(FCommandLine::Get(),TEXT("ArenaGuardStudy"));
    bool HandStudy=FParse::Param(FCommandLine::Get(),TEXT("ArenaHandStudy"));
    bool FootStudy=HandStudy||GuardStudy||PortraitStudy||FParse::Param(FCommandLine::Get(),TEXT("ArenaFootStudy"));
    bool InputTest=FootStudy||GateTest||ViewTest||FParse::Param(FCommandLine::Get(),TEXT("ArenaInputTest"));
    int CheckFrame=0, LastShot=-1;
    void TestController(APlayerController* PC){
        ++CheckFrame;
        auto Pulse=[&](const FKey& Key,int Frame,int Duration=2){
            if(CheckFrame==Frame || CheckFrame==Frame+Duration){
                const bool Pressed=CheckFrame==Frame;
                PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
                    Key,Pressed?IE_Pressed:IE_Released,Pressed?1.f:0.f,false,FPlatformTime::Cycles64()));
            }
        };
        if(FootStudy){
            Pulse(EKeys::Enter,20);
            if(HandStudy){
                Pulse(EKeys::V,30);
                if(CheckFrame==35||CheckFrame==153||CheckFrame==269){
                    Duel.level=1;Duel.round();Duel.climate.forced=Sand::Climate::Clear;
                    Duel.a.p={0,0};Duel.a.face={1,0};Duel.a.cool=Duel.a.stun=0;
                    Duel.b.p={CheckFrame==35?1.54f:1.43f,0};Duel.b.face={-1,0};
                    Duel.b.root=90;Duel.think=98;Duel.yaw=0;Duel.elevation=0;
                    Duel.b.target=Sand::Chest;
                }
                if(CheckFrame==63)Duel.b.start(Sand::Thrust,.18f,true);
                Pulse(EKeys::F,77,44);
                Pulse(EKeys::LeftMouseButton,177,10);
                Pulse(EKeys::D,292,42);
                if(CheckFrame==311)Duel.rotateView(.31f,.40f);
                if(CheckFrame==337)Duel.rotateView(-.31f,-.40f);
                if(CheckFrame==366){
                    UE_LOG(LogTemp,Display,TEXT("ARENA_HAND_END"));
                    FPlatformMisc::RequestExit(false);
                }
                return;
            }
            if(GuardStudy){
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
                    if(RangeStudy){
                        // Sample two approach lines at five different reaches.
                        Duel.b.p={2.10f+.17f*(Id%5),Id>=5?.30f:0.f};
                        Duel.yaw=0;Duel.elevation=0;Duel.b.target=Chest;
                    }
                    UE_LOG(LogTemp,Display,TEXT("GUARD_BEGIN id=%d"),Id);
                }
                if(RangeStudy){
                    Pulse(EKeys::F,36+Id*70+3,59);
                    if(Frame==16)Duel.b.start(Thrust,.18f,true);
                    if(Frame==60)UE_LOG(LogTemp,Display,TEXT("RANGE_RESULT id=%d contact=%d hp=%.2f"),
                        Id,int(Duel.b.connected),Duel.a.maxHp-Duel.a.hp);
                    return;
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
                Duel.a.p={0,0};Duel.b.p={7,0};Duel.b.root=100;Duel.think=100;
                Duel.yaw=0;Duel.a.face={1,0};
                Duel.climate.forced=Sand::Climate::Clear;
            }
            if(PortraitStudy){
                if(CheckFrame==180){
                    UE_LOG(LogTemp,Display,TEXT("ARENA_PORTRAIT_END"));
                    FPlatformMisc::RequestExit(false);
                }
                return;
            }
            Pulse(EKeys::F,40,195);
            Pulse(EKeys::D,55,78);Pulse(EKeys::A,143,78);
            Pulse(EKeys::W,246,30);Pulse(EKeys::LeftMouseButton,256,12);
            if(CheckFrame==307){
                UE_LOG(LogTemp,Display,TEXT("ARENA_FEET_END"));
                FPlatformMisc::RequestExit(false);
            }
            return;
        }
        if(GateTest){
            Pulse(EKeys::Enter,20);Pulse(EKeys::W,66,246);
            Pulse(EKeys::V,104);Pulse(EKeys::V,162);Pulse(EKeys::V,197);
            if(CheckFrame==334){
                UE_LOG(LogTemp,Display,TEXT("ARENA_GATE_END entered=%d stop=%d"),int(Duel.entry.entered),Duel.entry.impacts);
                FPlatformMisc::RequestExit(false);
            }
            return;
        }
        if(ViewTest){
            Pulse(EKeys::Enter,20);Pulse(EKeys::W,25,48);Pulse(EKeys::F,50,22);
            Pulse(EKeys::V,77);Pulse(EKeys::D,98,20);Pulse(EKeys::V,174);
            Pulse(EKeys::V,183);Pulse(EKeys::MouseScrollDown,188);Pulse(EKeys::V,201);
            if(CheckFrame==225){UE_LOG(LogTemp,Display,TEXT("ARENA_VIEW_END"));FPlatformMisc::RequestExit(false);}
            return;
        }
        Pulse(EKeys::Tab,15);Pulse(EKeys::F1,24);Pulse(EKeys::Enter,45);Pulse(EKeys::Enter,58);
        Pulse(EKeys::W,65,12);Pulse(EKeys::MiddleMouseButton,66);Pulse(EKeys::Q,70);
        Pulse(EKeys::LeftMouseButton,80,9);Pulse(EKeys::P,115);
        Pulse(EKeys::M,125);Pulse(EKeys::Right,131);Pulse(EKeys::P,147);
        if(CheckFrame==37||CheckFrame==137){
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/
                FString::Printf(TEXT("Controls%d.png"),CheckFrame),false,false);
        }
        if(CheckFrame==139){
            UE_LOG(LogTemp,Display,TEXT("ARENA_INPUT paused=%d mute=%d sens=%d focused=%d zone=%d hits=%d pos=%.2f veteran=%d"),
                int(Paused),int(Muted),Sens,int(Duel.focused),Duel.a.target,Duel.hits,Duel.a.p.x,int(Duel.veteran));
        }
        if(CheckFrame==160){
            UE_LOG(LogTemp,Display,TEXT("ARENA_INPUT_END title=%d paused=%d"),int(Title),int(Paused));
            FPlatformMisc::RequestExit(false);
        }
    }
```

원본 1046–1101행

```cpp
#if !UE_BUILD_SHIPPING
        if(Runtime->PortraitStudy){
            const int N=Runtime->CheckFrame;
            const auto Base=WorldPoint(Game.a.p);
            Eye=Base+FVector(102,45,157);Aim=Base+FVector(0,0,149);Lens=41;
            if(N==64||N==113||N==166)
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Skin%d.png"),N),false,false);
        }else if(Runtime->HandStudy){
            const int N=Runtime->CheckFrame;
            for(int At:{52,73,82,91,96,113,135,170,184,194,201,209,218,229,252,306,322,355}){
                if(N!=At)continue;
                const auto Basis=FRotationMatrix::MakeFromX(Aim-Eye);
                const auto Wrist=Hero.Skin->GetSocketTransform(TEXT("hand_r"));
                const FVector Actual=Wrist.TransformVectorNoScale(FVector(1,.027,-.214)).GetSafeNormal();
                const auto Palm=Wrist.TransformPosition(FVector(0,-4.82,-7.10));
                UE_LOG(LogTemp,Display,TEXT("GRIP frame=%d dot=%.5f gap=%.3f"),
                    N,Actual|Hero.Sword->GetUpVector(),(Palm-Hero.Sword->GetComponentLocation()).Size());
                const auto Hand=Basis.InverseTransformVector(Hero.Skin->GetSocketLocation("hand_r")-Eye);
                const auto Hilt=Basis.InverseTransformVector(Hero.Sword->GetComponentLocation()-Eye);
                UE_LOG(LogTemp,Display,TEXT("HAND frame=%d eyes=%d locked=%d guard=%d swing=%.3f yaw=%.3f pitch=%.3f depth=%.2f side=%.2f up=%.2f error=%.2f"),
                    N,int(Eyes),int(Game.focused),int(Game.a.block),Game.a.swing,Game.yaw,Game.elevation,
                    Hand.X,Hand.Y,Hand.Z,(Hilt-Hand).Size());
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Hand%d.png"),N),false,false);
            }
        }else if(Runtime->GuardStudy){
            int N=Runtime->CheckFrame-36;
            Eye=FVector(72,310,137);Aim=FVector(72,0,110);Lens=55;
            if(N>=0&&(N%70==41||N%70==44||N%70==47||N%70==54))
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Guard%d_%d.png"),N/70,N%70),false,false);
        }else if(Runtime->FootStudy){
            const int N=Runtime->CheckFrame;
            if(N<238){
                const FVector P=WorldPoint(Game.a.p);
                Eye=P+FVector(252,146,79);Aim=P+FVector(0,0,93);Lens=67;
            }
            for(int Shot:{45,74,79,84,89,94,99,104,166,188,211,232,268,280}){
                if(N==Shot)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Plant%d.png"),N),false,false);
            }
        }
        if(Runtime->GateTest){
            int N=Runtime->CheckFrame;
            if(N==52||N==98||N==120||N==145||N==170||N==201||N==227||N==279||N==326){
                UE_LOG(LogTemp,Display,TEXT("GATE frame=%d first=%d x=%.3f lift=%.3f outside=%.3f rival=%.3f elapsed=%.2f"),
                    N,int(Eyes),Game.a.p.x,Game.entry.lift,Game.entry.outside,Game.b.p.x,Game.elapsed);
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Gate%d.png"),N),false,false);
            }
        }
        if(Runtime->ViewTest){
            int N=Runtime->CheckFrame;
            if(N==45||N==53||N==69||N==88||N==115||N==146||N==168||N==178||N==198||N==220){
                UE_LOG(LogTemp,Display,TEXT("VIEW frame=%d first=%d side=%.0f distance=%.0f yaw=%.4f pitch=%.4f lens=%.1f locked=%d guard=%d parry=%.3f"),
                    N,int(Eyes),Runtime->Director.Shoulder,Runtime->Director.Distance,Game.yaw,Game.elevation,Lens,int(Game.focused),int(Game.a.block),Game.a.parry);
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("View%d.png"),N),false,false);
            }
        }
#endif
```

원본 1178–1194행

```cpp
#if !UE_BUILD_SHIPPING
    if(Runtime->Reel)Runtime->Capture();
    if((Runtime->RangeStudy||Runtime->GateTest||(Runtime->Verify&&!Runtime->Kinetics&&!Runtime->Tour&&!Runtime->BladeStudy&&!Runtime->Injury))&&
       Runtime->CheckFrame>0&&Runtime->CheckFrame<=1200){
        auto& Trace=Runtime->Recorded;
        Trace.world(Game,Runtime->Spectators.boo,Runtime->Spectators.cheer,Runtime->Title,false);
        Trace.trigger(Game,Runtime->Title,false,Runtime->Transition);
        int16 Block[1600];
        Trace.render(Block,800,Game.cheer,Runtime->Title,Game.phase,false,false);
        Runtime->Soundtrack.Append(reinterpret_cast<uint8*>(Block),sizeof(Block));
        if(Game.steps||Game.contacts||Game.swishes)
            UE_LOG(LogTemp,Display,TEXT("FOL frame=%d steps=%d cut=%d contact=%d block=%d issued=%u right=%d"),
                Runtime->CheckFrame,Game.steps,Game.swishes,Game.contacts,Game.blocks,Trace.issued,Game.rightStep);
        if(Runtime->CheckFrame%180==0||Runtime->CheckFrame==334||Runtime->CheckFrame==735||Runtime->CheckFrame==1200)
            FFileHelper::SaveArrayToFile(Runtime->Soundtrack,*(FPaths::ProjectSavedDir()/TEXT("Close.pcm")));
    }
#endif
```
