#include "ArenaMode.h"
#include "Scene.h"
#include "Standards.h"
#include "Terraces.h"
#include "ArenaAudio.h"
#include "Prologue.h"
#include "FolioControls.h"
#include "ImageUtils.h"
#include "Engine/Texture2D.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/SlateFontInfo.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "MediaPlayer.h"
#include "MediaTexture.h"
#include "MediaSoundComponent.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "CanvasItem.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Misc/FileHelper.h"
#include "Misc/App.h"
#include "UnrealClient.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "Sound/SoundWaveProcedural.h"

IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, BBAEBIUS, "BBAEBIUS");

namespace
{
FVector WorldPoint(Sand::V P){return FVector(P.x,P.y,P.z)*100.;}

int ReadButtons(APlayerController* PC)
{
    using namespace Sand;
    int Result=0;
    auto Read=[&](const FKey& Key,int Bit){
        if(PC->IsInputKeyDown(Key)||PC->WasInputKeyJustPressed(Key))Result|=Bit;
    };
    Read(EKeys::H,Ride);Read(EKeys::LeftControl,Creep);Read(EKeys::W,Sand::Forward);Read(EKeys::A,Left);Read(EKeys::S,Back);Read(EKeys::D,Right);
    Read(EKeys::LeftMouseButton,Light);Read(EKeys::RightMouseButton,Heavy);
    Read(EKeys::F,Focus);Read(EKeys::Left,TurnLeft);Read(EKeys::Right,TurnRight);
    Read(EKeys::J,Light);Read(EKeys::K,Heavy);Read(EKeys::Q,Aim);
    Read(EKeys::LeftShift,Dodge);Read(EKeys::SpaceBar,Guard);Read(EKeys::E,Shove);
    Read(EKeys::One,One);Read(EKeys::Two,Two);Read(EKeys::Three,Three);Read(EKeys::R,Restart);
    return Result;
}
}

#include "Performer.inl"
#include "Armory.inl"
#include "Forum.inl"
#include "Afterglow.inl"
#include "Stable.inl"
#include "Host.inl"
#include "FrontRow.inl"
#include "Gallery.inl"
#include "Weather.inl"
#include "Squall.inl"
#include "FieldCamera.inl"
struct FArenaRuntime
{
    struct FLooseEdge{
        Sand::EdgeSample Previous{};
        int Pass=-1;
        bool Valid=false;
        void Check(Sand::Game& G,FPerformer& Cast,FPerformer& Other,Sand::Fighter& Owner,Sand::Fighter& Victim,float Dt){
            if(!G.field||G.phase!=Sand::Fight||!Owner.trauma.descending()||Owner.weapon||Owner.mounted||Victim.mounted){
                Valid=false;Pass=-1;return;
            }
            auto M=[](FVector P){return Sand::V{float(P.X*.01),float(P.Y*.01),float(P.Z*.01)};};
            FVector Grip=Cast.Sword->GetComponentLocation(),Edge=Cast.Sword->GetUpVector();
            Sand::EdgeSample Current={M(Grip+Edge*11.5),M(Grip+Edge*114),
                {M(Other.Skin->GetSocketLocation("foot_l")),M(Other.Skin->GetSocketLocation("foot_r"))}};
            if(Valid && Pass!=Owner.trauma.sequence && !Victim.ankle && !Victim.legLost && Victim.dodge<=.08f){
                int Side=Sand::sweptContact(Previous,Current,Dt);
                if(Side>=0){
                    G.footHit(Owner,Victim,Side==1);
                    Pass=Owner.trauma.sequence;
                    UE_LOG(LogTemp,Display,TEXT("EDGE_CONTACT side=%d phase=%d"),Side,Pass);
                }
            }
            Previous=Current;Valid=true;
        }
    } EdgeA,EdgeB;
    FPerformer Hero, Rival;
    FFrontRow FrontRow;
    FGallery Gallery;
    FAfterglow FX;
    FHost Host;
    FWarHorse Steed;
    FHorseCoat Coat;
    FFieldCamera Director;
    FSquall Weather;
    FResolution Video;
    Sand::Spectacle Spectators;
    Sand::Mesh Banners,Petals;
    bool ShowDebug=false;
    Sand::Game Duel;
    Sand::Mesh Characters, Flags;
    float NextCloth=0,Entrance=0,Slow=0;
    TArray<FVector> Points,Normals;
    TArray<FColor> Colors;
    TArray<int32> Indices;
    Sand::ArenaAudio Mixer;
    TWeakObjectPtr<UAudioComponent> Output;
    bool Transition=false;

    bool Title=true, Paused=false, Muted=false, Help=false, Confirm=false;
    Sand::Prologue Story;
    bool OverStory=false;
    TSharedPtr<const FCompositeFont> BookFace;
    Folio::Link Hover=Folio::Link::NoneHere;
    Folio::Page Menu() const {
        using Page=Folio::Page;
        if(Confirm)return Page::Confirm;
        if(Help)return Page::Manual;
        if(Paused)return Page::Pause;
        if(Title)return Page::Front;
        if(Duel.wait<.85f)return Page::Outside;
        if(Duel.phase==Sand::Reward)return Page::Prize;
        if(Duel.phase==Sand::Champion)return Page::Crown;
        if(Duel.phase==Sand::Defeat)return Page::Defeat;
        return Page::Outside;
    }
    int BlockedButtons=0;
    void EnterDuel(int Held){
        Title=Paused=false;
        Intro=1.5f;Transition=true;Entrance=InputTest?0.f:2.35f;
        Duel.prev=Held;
    }
    int Best[2]={}, Sens=3;
    float Clock=0, Intro=0;
    FString Record[2]={FPaths::ProjectSavedDir()/TEXT("ArenaRecord.txt"),
                       FPaths::ProjectSavedDir()/TEXT("ArenaVeteran.txt")};

#if !UE_BUILD_SHIPPING
    bool Reel=FParse::Param(FCommandLine::Get(),TEXT("ArenaReel"));
    Sand::ArenaAudio Recorded;
    TArray<uint8> Soundtrack;
    int ReelKeys(){
        using namespace Sand;
        ++CheckFrame;
        if(CheckFrame==118){Title=false;Entrance=2.35f;Intro=1.5f;Transition=true;}
        if(Entrance>0||Title||Duel.phase!=Fight)return 0;
        int K=Duel.focused?0:Focus;
        if(Duel.distance()>1.65f)K|=Sand::Forward;
        if(Duel.distance()>4)return K;
        if(!Duel.parries && Duel.roundTime<6.6f){
            if(Duel.b.swing<.49f && Duel.b.swing>.35f)K|=Guard;
            return K;
        }
        if(Duel.a.target!=Head && !(Duel.prev&Aim))K|=Aim;
        if(Duel.a.freeToAct()&&!Duel.a.cool)K|=Light;
        return K;
    }
    void Capture(){
        if(CheckFrame<46)return;
        FString Dir=FPaths::ProjectSavedDir()/TEXT("Reel");
        if(CheckFrame==46)IFileManager::Get().MakeDirectory(*Dir,true);
        FString File=Dir/FString::Printf(TEXT("%05d.png"),CheckFrame-46);
        FScreenshotRequest::RequestScreenshot(File,false,false);
        Recorded.atmosphere(Spectators.boo,Spectators.cheer,Duel.climate.rain,Duel.climate.thunder,Duel.a.mounted?Duel.a.speed:0);
        Recorded.trigger(Duel.sounds,Duel.impact,Transition);
        int16 Samples[800];
        Recorded.render(Samples,800,Duel.cheer,Title,Duel.phase,false,false);
        Soundtrack.Append(reinterpret_cast<uint8*>(Samples),sizeof(Samples));
        if(CheckFrame>985||(Duel.phase!=Sand::Fight&&Duel.wait>2.6f)){
            FFileHelper::SaveArrayToFile(Soundtrack,*(Dir/TEXT("Soundtrack.pcm")));
            UE_LOG(LogTemp,Display,TEXT("ARENA_CAPTURE_END frames=%d phase=%d parries=%d"),CheckFrame-45,Duel.phase,Duel.parries);
            FPlatformMisc::RequestExit(false);
        }
    }
    bool Injury=FParse::Param(FCommandLine::Get(),TEXT("ArenaInjury"));
    bool Tour=FParse::Param(FCommandLine::Get(),TEXT("ArenaTour"));
    int TourKeys(){
        using namespace Sand;
        Title=false;Entrance=Intro=0;
        int N=++CheckFrame;
        auto& G=Duel;
        if(N==1||N==181||N==300||N==401){
            G.level=N==1?4:N==181?5:N==300?3:1;
            G.climate.forced=N==1?Climate::Clear:N==181?Climate::Storm:N==300?Climate::Winter:Climate::Clear;
            G.round();G.yaw=G.horseYaw=0;G.a.p={-117,0};G.a.face={1,0};
            G.b.p={-71,40};G.b.root=90;G.think=98;
            if(N>=300){G.a.p={0,0};G.b.p={2.7f,0};G.b.skill=.93f;}
        }
        if(N==32||N==227){Spectators.cheer=1;Spectators.cast(G.a.p,35);}
        if(N==239)G.climate.flash(G.a,G.b,{-96,3});
        if(N==452){G.b.push={-1,0};G.b.loseFoot(true);}
        if(N==560){
            UE_LOG(LogTemp,Display,TEXT("ARENA_TOUR_END prone=%d crawl=%d"),G.b.prone(),G.b.crawling());
            FPlatformMisc::RequestExit(false);
        }
        for(int Shot:{20,48,87,134,173,214,240,268,337,375,435,472,540})
            if(N==Shot)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Tour%d.png"),N),false,false);
        return (N>=65&&N<181)||(N>199&&N<300)?Sand::Forward:0;
    }
    bool Verify=Tour||Injury||FParse::Param(FCommandLine::Get(),TEXT("ArenaVerify"));
    int InjuryKeys(){
        using namespace Sand;
        Title=false;
        ++CheckFrame;
        auto& A=Duel.a;auto& B=Duel.b;
        Duel.think=99;Duel.focused=true;
        if(CheckFrame==55||CheckFrame==135||CheckFrame==158||CheckFrame==265){
            bool IsArm=CheckFrame==55;
            auto& Victim=CheckFrame==265?A:B;
            int Zone=IsArm?Arm:CheckFrame==265?Head:Leg;
            Victim.push=Victim.face*(-1);
            if(Victim.legLost)Victim.remainingLegInjury=1;
            else Victim.injury[Zone]=2;
            Victim.receive(Slash,Zone,1,1);
            Duel.detach(Victim,Victim.push);
        }
        if(CheckFrame==210||CheckFrame==344){
            int32 Total=Hero.Pieces+Rival.Pieces;
            UE_LOG(LogTemp,Display,TEXT("INJURY_PARTS frame=%d pieces=%d"),CheckFrame,Total);
        }
        if(CheckFrame==83||CheckFrame==149||CheckFrame==177||CheckFrame==224||CheckFrame==285||CheckFrame==352)
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Rig%d.png"),CheckFrame),false,false);
        if(CheckFrame==235||CheckFrame==345)Duel.restart();
        if(CheckFrame==365){
            UE_LOG(LogTemp,Display,TEXT("ARENA_INJURY_END hero=%d other=%d"),Hero.Pieces,Rival.Pieces);
            FPlatformMisc::RequestExit(false);
        }
        return CheckFrame>=65 && CheckFrame<95?Guard:0;
    }
    bool InputTest=FParse::Param(FCommandLine::Get(),TEXT("ArenaInputTest"));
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
        Pulse(EKeys::Tab,15);Pulse(EKeys::F1,24);Pulse(EKeys::Enter,45);Pulse(EKeys::Enter,58);
        Pulse(EKeys::W,65,12);Pulse(EKeys::F,66);Pulse(EKeys::Q,70);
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
    int TestInput(){
        using namespace Sand;
        auto& G=Duel;
        ++CheckFrame;
        auto Snap=[&](int Id){
            if(Id<=LastShot)return;
            LastShot=Id;
            UE_LOG(LogTemp,Display,TEXT("Arena verify %d : phase %d, round %d, wins %d"),Id,G.phase,G.level,G.wins());
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Arena%02d.png"),Id),false,false);
        };
        if(CheckFrame==90)Snap(0);
        if(CheckFrame==120){Title=false;Intro=1.5f;}
        if(CheckFrame==165||CheckFrame==182||CheckFrame==230||CheckFrame==376||CheckFrame==419){
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Action%d.png"),CheckFrame),false,false);
        }
        if(CheckFrame==188)Snap(1);
        if(CheckFrame==342)Snap(2);
        if(G.level==1 && G.phase==Reward && G.wait>.69f && G.wait<.71f && LastShot==2){
            UE_LOG(LogTemp,Display,TEXT("CHAOS DROP hip=%.1f head=%.1f"),Rival.Skin->GetSocketLocation("pelvis").Z,Rival.Skin->GetSocketLocation("head").Z);
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Fall.png"),false,false);
        }
        if(G.phase==Reward && G.wait>1){
            if(G.level==1)Snap(3);
            if(G.level==5)Snap(6);
            return G.wait>1.3f?One:0;
        }
        if(G.phase==Champion && G.wait>1){
            Snap(5);
            return G.wait>1.3f?ContinueRun:0;
        }
        if(G.phase==Defeat && G.wait>1){
            Snap(7);
            return G.wait>1.3f?Restart:0;
        }
        if(LastShot==7 && G.level==1 && G.phase==Fight){
            Snap(8);
            UE_LOG(LogTemp,Display,TEXT("ARENA_VERIFY_END"));
        }
        if(LastShot==8 || CheckFrame>14000){FPlatformMisc::RequestExit(false);return 0;}
        if(G.phase!=Fight || G.level>5)return 0;
        if(G.level==5 && G.elapsed>1)Snap(4);
        int Keys=G.focused?0:Focus;
        if(G.a.target!=Head && !(G.prev&Aim))Keys|=Aim;
        if((G.b.p-G.a.p).len()>1.7f)Keys|=Sand::Forward;
        if(G.level>=4 && G.b.swing>.38f && G.b.swing<.54f && G.distance()<2.5f)Keys|=Guard;
        else if(G.distance()<3.2f&&G.a.freeToAct()&&!G.a.cool&&(G.level<4||G.b.swing<=.38f))Keys|=Light;
        return Keys;
    }
#else
    static constexpr bool Verify=false,InputTest=false,Reel=false;
#endif
    void Play(APlayerController* PC,float Dt){
#if !UE_BUILD_SHIPPING
        if(InputTest){Dt=1.f/60;TestController(PC);}
#endif
        using Link=Folio::Link;
        Hover=Link::NoneHere;
        if(!Verify&&!InputTest&&!Reel&&Menu()!=Folio::Page::Outside){
            int32 ViewW=0,ViewH=0;
            float Mx=0,My=0;
            PC->GetViewportSize(ViewW,ViewH);
            if(PC->GetMousePosition(Mx,My))Hover=Folio::hit(Menu(),Mx,My,ViewW,ViewH);
        }
        const Link Click=PC->WasInputKeyJustPressed(EKeys::LeftMouseButton)?Hover:Link::NoneHere;
        auto Press=[&](const FKey& Key){
            if(PC->WasInputKeyJustPressed(Key))return true;
            switch(Click){
                case Link::Level:return Key==EKeys::Tab;
                case Link::Sound:return Key==EKeys::M;
                case Link::Help:return Key==EKeys::F1;
                case Link::Exit:case Link::Cancel:return Key==EKeys::Escape;
                case Link::Resume:return Key==EKeys::Enter;
                case Link::Home:return Key==EKeys::T;
                default:return false;
            }
        };
        int Keys=ReadButtons(PC);
        BlockedButtons&=Keys;
        if(Click!=Link::NoneHere)BlockedButtons|=Sand::Light;
        Keys&=~BlockedButtons;
        if(Click==Link::Sword)Keys|=Sand::One;
        if(Click==Link::Armour)Keys|=Sand::Two;
        if(Click==Link::Helm)Keys|=Sand::Three;
        if(Click==Link::Again)Keys|=Sand::Restart;
        if(!Video.Set||Press(EKeys::F5)){
            if(Video.Set)Video.Mode=(Video.Mode+1)%4;
            int32 Width,Height; PC->GetViewportSize(Width,Height);
            if(Width>0 && Height>0)Video.Apply({Width,Height});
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
                        if(Title)EnterDuel(Keys);
                        else{Paused=false;Duel.prev=Keys;}
                    }
                }
            }
            if(Press(EKeys::Enter) && !Paused && !Title && !ClosingMenu){
                Keys|=Sand::ContinueRun; Entrance=0;
            }
        }
#if !UE_BUILD_SHIPPING
        if(Verify){Dt=1.f/60;Keys=Tour?TourKeys():Injury?InjuryKeys():TestInput();}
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
            if(Duel.phase==Sand::Fight){Intro=1.5f;Entrance=Verify||InputTest?0:2.35f;}
            if(!Verify && !InputTest && !Reel && Duel.wins()>Best[Duel.veteran]){
                Best[Duel.veteran]=Duel.wins();
                FFileHelper::SaveStringToFile(FString::FromInt(Best[Duel.veteran]),*Record[Duel.veteran]);
            }
        }
    }


    void Upload(UProceduralMeshComponent* Geo,int32 Section,const Sand::Mesh& Mesh)
    {
        Points.SetNumUninitialized(Mesh.size);
        Normals.SetNumUninitialized(Mesh.size);
        Colors.SetNumUninitialized(Mesh.size);
        Indices.SetNumUninitialized(Mesh.size);
        for(int i=0;i<Mesh.size;++i){
            const auto& V=Mesh.data[i];
            Points[i]=WorldPoint(V.p);
            Normals[i]=FVector(V.n.x,V.n.y,V.n.z);
            auto C=V.color;
            FLinearColor L=FLinearColor::FromSRGBColor(FColor(C>>16,(C>>8)&255,C&255));
            L.A=(C==Sand::Gold||C==Sand::Brass||C==Sand::Silver||C==Sand::Iron)?.57f:0;
            Colors[i]=L.ToFColor(false);
            // Unreal uses clockwise triangle winding.
            Indices[i]=i%3==0?i:(i%3==1?i+1:i-1);
        }
        const auto* Old=Geo->GetProcMeshSection(Section);
        if(Old && Old->ProcVertexBuffer.Num()==Mesh.size)
            Geo->UpdateMeshSection(Section,Points,Normals,TArray<FVector2D>(),Colors,TArray<FProcMeshTangent>());
        else
            Geo->CreateMeshSection(Section,Points,Indices,Normals,TArray<FVector2D>(),Colors,TArray<FProcMeshTangent>(),false);
    }

    // Generate a small PCM stream. No commercial sound banks are required.
    void Audio(USoundWaveProcedural* Wave)
    {
        Mixer.atmosphere(Spectators.boo,Spectators.cheer,Duel.climate.rain,Duel.climate.thunder,Duel.a.mounted?Duel.a.speed:0);
        Mixer.trigger(Duel.sounds,Duel.impact,Transition);
        Transition=false;
        while(Wave->GetAvailableAudioByteCount()<3072){
            int16 Samples[512];
            Mixer.render(Samples,512,Duel.cheer,Title,Duel.phase,Paused,Muted);
            Wave->QueueAudio(reinterpret_cast<const uint8*>(Samples),sizeof(Samples));
        }
    }
};

AArenaMode::AArenaMode()
{
    DefaultPawnClass=nullptr;
    HUDClass=AArenaHUD::StaticClass();
}

AArenaHUD::AArenaHUD()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bStartWithTickEnabled=true;
}

void AArenaHUD::BeginPlay()
{
    Super::BeginPlay();
    if(!PlayerOwner)return;
    Runtime=new FArenaRuntime;
    BookCanvasFont=NewObject<UFont>(this);
    BookCanvasFont->FontCacheType=EFontCacheType::Runtime;
    const FString Pages=FPaths::ProjectContentDir()/TEXT("Manuscript");
    Pigments=FImageUtils::ImportFileAsTexture2D(Pages/TEXT("Pigments.png"));
    const FString FontFile=Pages/TEXT("Chronicle.ttf");
    if(IFileManager::Get().FileExists(*FontFile))
        Runtime->BookFace=MakeShared<FCompositeFont>(FName(TEXT("Regular")),FontFile,EFontHinting::AutoLight,EFontLoadingPolicy::LazyLoad);
    if(!Pigments||!Runtime->BookFace)
        UE_LOG(LogTemp,Warning,TEXT("Manuscript art missing. Check Content/Manuscript staging."));
    Runtime->Duel.field=true;
#if !UE_BUILD_SHIPPING
    if(Runtime->InputTest||Runtime->Injury)Runtime->Duel.field=false;
#endif
    Runtime->Duel.climate.random.seed=Runtime->Verify||Runtime->Reel?1926:FPlatformTime::Cycles();
    Runtime->Duel.restart();
    FString Record;
    for(int Index=0;Index<2;++Index){
        if(!Runtime->Verify && !Runtime->Reel && FFileHelper::LoadFileToString(Record,*Runtime->Record[Index]))
            Runtime->Best[Index]=FCString::Atoi(*Record);
    }
    UWorld* World=GetWorld();
    ViewCamera=World->SpawnActor<ACameraActor>();
    PlayerOwner->bAutoManageActiveCameraTarget=false;
    PlayerOwner->SetViewTarget(ViewCamera);
    TitleCursor(!Runtime->Verify&&!Runtime->InputTest&&!Runtime->Reel);
    AActor* Stage=World->SpawnActor<AActor>();
    BuildForum(Stage);
    Runtime->Weather.Link(Stage);
    Geometry=NewObject<UProceduralMeshComponent>(Stage);
    Geometry->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Geometry->RegisterComponent();
    Geometry->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Game/BBAEBIUS/Generated/M_ArenaVertex.M_ArenaVertex")));
    {
        Sand::Mesh Stands;
        Runtime->Gallery.Build(Stage);Sand::battlefield(Stands);
        auto* Audience=NewObject<UProceduralMeshComponent>(Stage);
        Audience->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Audience->SetMaterial(0,Geometry->GetMaterial(0));
        Audience->SetCastShadow(false);
        Audience->RegisterComponent();
        Runtime->Upload(Audience,0,Stands);
        Runtime->Points.Empty();Runtime->Normals.Empty();Runtime->Colors.Empty();Runtime->Indices.Empty();
    }
    auto& Post=ViewCamera->GetCameraComponent()->PostProcessSettings;
    Post.bOverride_AutoExposureMinBrightness=Post.bOverride_AutoExposureMaxBrightness=true;
    Post.AutoExposureMinBrightness=Post.AutoExposureMaxBrightness=1.35f;
    Post.bOverride_AutoExposureBias=true;Post.AutoExposureBias=.48f;
    Post.bOverride_BloomIntensity=true;Post.BloomIntensity=.37f;
    Post.bOverride_VignetteIntensity=true;Post.VignetteIntensity=.49f;
    Post.bOverride_ColorSaturation=true;Post.ColorSaturation=FVector4(1,.98f,.98f,.91f);
    Post.bOverride_ColorContrast=true;Post.ColorContrast=FVector4(1,1,1,1.06f);
    Post.bOverride_DepthOfFieldFocalDistance=true;
    Post.bOverride_DepthOfFieldFstop=true;
    CrowdSound=NewObject<USoundWaveProcedural>(this);
    CrowdSound->SetSampleRate(Sand::ArenaAudio::Rate);
    CrowdSound->NumChannels=1;
    CrowdSound->Duration=INDEFINITELY_LOOPING_DURATION;
    Runtime->Audio(CrowdSound);
    Runtime->Output=UGameplayStatics::SpawnSound2D(this,CrowdSound);
}

void AArenaHUD::TitleCursor(bool Visible)
{
    PlayerOwner->bShowMouseCursor=Visible;
    if(Visible){
        FInputModeGameAndUI Mode;
        Mode.SetHideCursorDuringCapture(false);
        PlayerOwner->SetInputMode(Mode);
    }else PlayerOwner->SetInputMode(FInputModeGameOnly());
}

void AArenaHUD::OpenPrologue()
{
    const FString Movie=FPaths::ConvertRelativePathToFull(
        FPaths::ProjectContentDir()/TEXT("Movies/BbaebiusPrologue.mp4"));
    if(IFileManager::Get().FileSize(*Movie)<1024){
        // An unhydrated LFS pointer isn't a playable movie.
        Runtime->Story.failed=true;
        return;
    }
    StoryPlayer=NewObject<UMediaPlayer>(this);
    StoryPlayer->SetDesiredPlayerName(FName(TEXT("ElectraPlayer")));
    StoryPlayer->PlayOnOpen=true;
    StoryPlayer->OnEndReached.AddDynamic(this,&AArenaHUD::PrologueEnded);
    StoryTexture=NewObject<UMediaTexture>(this);
    StoryTexture->NewStyleOutput=true;
    StoryTexture->AutoClear=true;
    StoryTexture->ClearColor=FLinearColor::Black;
    StoryTexture->SetMediaPlayer(StoryPlayer);
    StoryTexture->UpdateResource();
    StoryAudio=NewObject<UMediaSoundComponent>(this);
    StoryAudio->SetMediaPlayer(StoryPlayer);
    StoryAudio->RegisterComponent();
    StoryAudio->SetVolumeMultiplier(Runtime->Muted?0.f:1.f);
    StoryAudio->Start();
    Runtime->Story.failed=!StoryPlayer->OpenFile(Movie);
}

void AArenaHUD::PrologueEnded()
{
    if(Runtime)Runtime->Story.ended=true;
}

void AArenaHUD::ClosePrologue()
{
    if(StoryAudio){
        StoryAudio->Stop();
        StoryAudio->SetMediaPlayer(nullptr);
        StoryAudio->DestroyComponent();
        StoryAudio=nullptr;
    }
    if(StoryTexture){
        StoryTexture->SetMediaPlayer(nullptr);
        StoryTexture=nullptr;
    }
    if(StoryPlayer){
        StoryPlayer->OnEndReached.RemoveDynamic(this,&AArenaHUD::PrologueEnded);
        StoryPlayer->Close();
        StoryPlayer=nullptr;
    }
}

bool AArenaHUD::TickPrologue(float DeltaSeconds)
{
    using StoryFlow=Sand::Prologue;
    auto& R=*Runtime;
    auto& Book=R.Story;
    const bool Automated=R.Verify||R.Reel||R.InputTest;
    const auto Press=[this](FKey Key){return PlayerOwner->WasInputKeyJustPressed(Key);};
    if(!Book.active()){
        if(!R.Title||Automated)return false;
        int32 ScreenW=0,ScreenH=0;
        float MouseX=0,MouseY=0;
        PlayerOwner->GetViewportSize(ScreenW,ScreenH);
        R.OverStory=!R.Help&&!R.Confirm&&PlayerOwner->GetMousePosition(MouseX,MouseY)
            &&StoryFlow::hit(MouseX,MouseY,ScreenW,ScreenH);
        bool Chosen=Press(EKeys::Enter)||(R.OverStory&&Press(EKeys::LeftMouseButton));
        if(!Book.start(R.Title,R.Help||R.Confirm,Automated,Chosen))return false;
        R.OverStory=false;
        TitleCursor(false);
        UGameplayStatics::SetGlobalTimeDilation(GetWorld(),1.f);
    }
    if(Press(EKeys::M))R.Muted=!R.Muted;
    if(StoryPlayer&&StoryPlayer->HasError())Book.failed=true;
    const double Position=StoryPlayer?StoryPlayer->GetTime().GetTotalSeconds():0.;
    const bool Skip=Press(EKeys::Enter)||Press(EKeys::Escape);
    const auto Event=Book.step(FMath::Clamp(DeltaSeconds,0.f,.25f),Position,Skip);
    if(Event==StoryFlow::Event::OpenMovie){
        if(R.Output.IsValid())R.Output->SetPaused(true);
        OpenPrologue();
    }else if(Event==StoryFlow::Event::BeginDuel){
        if(Book.failed)UE_LOG(LogTemp,Warning,TEXT("Prologue missing, failed or stalled at %.2fs. Starting duel."),Position);
        ClosePrologue();
        R.EnterDuel(0);
        CrowdSound->ResetAudio();
        if(R.Output.IsValid())R.Output->SetPaused(false);
    }
    float Gain=R.Muted?0.f:1.f-Book.darkness();
    if(StoryAudio)StoryAudio->SetVolumeMultiplier(Gain);
    if(Book.stage==StoryFlow::Stage::LeaveTitle){
        if(R.Output.IsValid())R.Output->SetVolumeMultiplier(Gain);
        R.Audio(CrowdSound);
    }
    // Rebuild both fighters and the entrance camera behind the fade from black.
    if(!Book.active()||Book.stage==StoryFlow::Stage::EnterArena){
        R.BlockedButtons=ReadButtons(PlayerOwner);
        if(R.Output.IsValid())R.Output->SetVolumeMultiplier(1.f-Book.darkness());
        return false;
    }
    return true;
}

void AArenaHUD::EndPlay(const EEndPlayReason::Type Reason)
{
    ClosePrologue();
    if(Runtime && Runtime->Output.IsValid())Runtime->Output->Stop();
    delete Runtime;
    Runtime=nullptr;
    Super::EndPlay(Reason);
}

void AArenaHUD::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if(!Runtime || !PlayerOwner)return;
    auto& Game=Runtime->Duel;
    if(TickPrologue(DeltaSeconds))return;
    if(!Runtime->Story.active())Runtime->Play(PlayerOwner,DeltaSeconds);
    const bool MouseMenu=!Runtime->Story.active()&&!Runtime->InputTest&&!Runtime->Verify&&!Runtime->Reel
        &&Runtime->Menu()!=Folio::Page::Outside;
    if(MouseMenu!=bool(PlayerOwner->bShowMouseCursor))TitleCursor(MouseMenu);
    float MotionRate=1;
    if(!Runtime->Verify && !Runtime->InputTest && !Runtime->Title){
        if(Runtime->Slow>0)MotionRate=.26f;
        if(Game.phase!=Sand::Fight)MotionRate=.34f+.66f*Sand::cap((Game.wait-.32f)*2);
        if(Runtime->Paused)MotionRate=.0001f;
    }
    UGameplayStatics::SetGlobalTimeDilation(GetWorld(),MotionRate);
    if(Runtime->Paused){Runtime->Audio(CrowdSound);return;}
    float Dt=Runtime->Verify?1.f/60:DeltaSeconds;
    auto& Hero=Runtime->Hero;
    auto& Rival=Runtime->Rival;
    const int Gear=(Game.upgrades[0]>0?1:0)|(Game.upgrades[1]>0?2:0)|(Game.upgrades[2]>0?4:0);
    Hero.Saddle=Runtime->Steed.Update(GetWorld(),Game,Dt);
    Runtime->Coat.Animate(Runtime->Steed.Horse,Runtime->Steed.Facing,Runtime->Clock,Game.climate.water,Game.a.speed);
    Runtime->Host.Update(GetWorld(),Game,Runtime->Clock,Dt,Runtime->Title);
    Hero.Update(GetWorld(),Game.a,-1,Runtime->Clock,Dt,Runtime->Title,Gear);
    Rival.Update(GetWorld(),Game.b,Game.style(),Runtime->Clock,Dt,Runtime->Title,0);
    Rival.Skin->GetOwner()->SetActorHiddenInGame(Runtime->Title);
    Hero.Weapons(Game.a,Game.b,Game.debris[3]);
    Rival.Weapons(Game.b,Game.a,Game.debris[7]);
    Runtime->EdgeA.Check(Game,Hero,Rival,Game.a,Game.b,Dt);
    Runtime->EdgeB.Check(Game,Rival,Hero,Game.b,Game.a,Dt);
    Runtime->Spectators.step(Game,Dt,Runtime->Title);
    Runtime->Gallery.React(Runtime->Clock,Runtime->Spectators);
    Runtime->FrontRow.Update(GetWorld(),Game,Runtime->Spectators,Runtime->Clock,Runtime->Title);
    if(Runtime->Spectators.thrown){
        Runtime->Spectators.petals(Runtime->Petals,Runtime->Clock);
        Runtime->Upload(Geometry,3,Runtime->Petals);
        if(Geometry->GetMaterial(3)!=Geometry->GetMaterial(0))Geometry->SetMaterial(3,Geometry->GetMaterial(0));
    }
    if(Runtime->Clock>=Runtime->NextCloth){
        Runtime->NextCloth=Runtime->Clock+.0416f;
        Sand::standards(Runtime->Flags,Runtime->Clock);
        Runtime->Upload(Geometry,1,Runtime->Flags);
        if(Geometry->GetMaterial(1)!=Geometry->GetMaterial(0))Geometry->SetMaterial(1,Geometry->GetMaterial(0));
    }
    if(Game.sounds&Sand::Clash){
        const auto* Defender=Game.a.recoil>=Game.b.recoil?Hero.Shield:Rival.Shield;
        const FVector Point=(Defender->GetComponentLocation()+Defender->GetUpVector()*14)*.01;
        for(auto& P:Game.dust){
            if(P.type==2 && P.life>.22f && P.p.z>.2f && P.v.z>.38f){
                P.p={float(Point.X),float(Point.Y),float(Point.Z)};
            }
        }
    }
    Sand::spray(Runtime->Characters,Game);
    Runtime->Upload(Geometry,0,Runtime->Characters);
    Sand::Camera Cam(Game);
    auto* Camera=ViewCamera->GetCameraComponent();
    auto& Post=Camera->PostProcessSettings;
    FVector Eye=WorldPoint(Cam.eye),Aim=WorldPoint(Cam.look);
    float Lens=Game.focused?62.f:69.f;
    Post.DepthOfFieldFstop=7;
    Post.DepthOfFieldFocalDistance=395;
    if(Runtime->Title){
        float Clock=Runtime->Clock;
        FVector Center=WorldPoint(Game.a.p);
        Eye=Center+FVector(164+7*cosf(Clock*.24f),-56+13*sinf(Clock*.23f),155+2*sinf(Clock*.51f));
        Aim=Center+FVector(-4,31,151);
        Lens=36;
        Post.DepthOfFieldFstop=2.2f;
        Post.DepthOfFieldFocalDistance=(Eye-Center-FVector(6,0,161)).Length();
    }else if(Runtime->Entrance>0){
        float T=1-Runtime->Entrance/2.35f;
        float Distance=542-178*T;
        FVector Axis=WorldPoint(Game.a.face)*.01,Side=FVector::UpVector^Axis;
        if(T<.46f){
            FVector Origin=WorldPoint(Game.b.p);
            Eye=Origin-Axis*(155+88*T)+Side*(48-130*T)+FVector(0,0,152-39*T);
            Aim=Origin+FVector(0,0,149-30*T);
            Lens=39+12*T;
        }else{
            float U=Sand::cap((T-.46f)/.54f);U=U*U*(3-2*U);
            FVector Origin=WorldPoint(Game.a.p);
            Eye=Origin-Axis*(Distance+270*(1-U))+Side*(345-257*U)+FVector(0,0,513-305*U+Hero.Saddle);
            Aim=Origin+Axis*282+FVector(0,0,118+Hero.Saddle);
            Lens=76-10*U;
        }
        Runtime->Director.Fresh=true;
        Post.DepthOfFieldFocalDistance=(Eye-Aim).Length();
        Post.DepthOfFieldFstop=4;
    }else if(Game.phase!=Sand::Fight){
        auto& Down=Hero.Fallen?Hero:Rival;
        FVector Center=WorldPoint(Hero.Fallen?Game.a.p:Game.b.p);
        FVector Direction=WorldPoint(Hero.Fallen?Game.a.push:Game.b.push).GetSafeNormal();
        if(Direction.IsNearlyZero())Direction=FVector::ForwardVector;
        float U=Sand::cap(Game.wait/.96f),T=U*U*(3-2*U);
        Eye=Center+(FVector::UpVector^Direction)*(305-40*T)+Direction*(97-154*T)+FVector(0,0,104-41*T);
        Aim=FMath::Lerp(Center+FVector(0,0,94),Down.Skin->GetSocketLocation("spine_01"),double(T));
        Lens=52;Post.DepthOfFieldFstop=3.5;
        Post.DepthOfFieldFocalDistance=(Eye-Aim).Length();
    }else if(Game.field){
        Runtime->Director.Frame(Game,Dt,Eye,Aim,Lens);
        Post.DepthOfFieldFocalDistance=FMath::Clamp(float((Eye-Aim).Length()),310.f,580.f);
        Post.DepthOfFieldFstop=11;
    }else{
        Lens-=Game.a.charging*6+Game.shake*15;
        Eye.Z-=Game.focused?40:14;
        if(Game.focused){
            Eye=FMath::Lerp(Aim,Eye,.98);
            Post.DepthOfFieldFocalDistance=(Eye-Aim).Length();
        }
    }
#if !UE_BUILD_SHIPPING
    if(Runtime->Tour){
        int N=Runtime->CheckFrame;
        FVector P=WorldPoint(Game.a.p),Q=WorldPoint(Game.b.p);
        if(N<65){Eye=P+FVector(-222,-99,137);Aim=P+FVector(-512,32,147);Lens=65;}
        else if(N<300){
            Eye=P+FVector(331,-536,126);Aim=P+FVector(44,0,133);Lens=49;
        }else if(N<400){
            Aim=Rival.Skin->GetSocketLocation("head")+FVector(0,0,3);
            Eye=Aim+FVector(-128,N<360?0.:70.,3);Lens=29;
        }else{Eye=Q+FVector(-255,-305,95);Aim=Q+FVector(0,0,82);Lens=60;}
        Post.DepthOfFieldFocalDistance=(Eye-Aim).Length();Post.DepthOfFieldFstop=13;
    }
#endif
    Runtime->FX.Frame(Geometry,Game,Eye,Aim,Runtime->Clock);
    Runtime->Weather.Render(Geometry,Game.climate,Eye,Aim,Runtime->Clock);
    FRotator Angle=(Aim-Eye).Rotation();
    if(!Runtime->Title&&Game.phase==Sand::Fight&&Runtime->Entrance<=0)Angle.Roll=Runtime->Director.Bank;
    ViewCamera->SetActorLocationAndRotation(Eye,Angle);
    int32 W,H;PlayerOwner->GetViewportSize(W,H);
    if(H>0)Camera->SetFieldOfView(2.f*FMath::RadiansToDegrees(FMath::Atan(
        FMath::Tan(FMath::DegreesToRadians(Lens*.5f))*FMath::Clamp(float(W)/H,1.25f,2.5f)/1.77778f)));
#if !UE_BUILD_SHIPPING
    if(Runtime->Reel)Runtime->Capture();
#endif
    Runtime->Audio(CrowdSound);
}

#include "Manuscript.inl"
