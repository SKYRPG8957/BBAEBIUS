#include "ArenaMode.h"
#include "Scene.h"
#include "Standards.h"
#include "Terraces.h"
#include "CloseFoley.h"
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
#include "Audience.inl"
#include "Weather.inl"
#include "Squall.inl"
#include "Tracks.inl"
#include "FieldCamera.inl"
#include "FieldDress.inl"
#include "LancePlane.inl"
#include "EdgeRig.inl"
#include "FrameMeter.inl"
#include "ArenaCaptions.h"
struct FArenaRuntime
{
    FFallingWeapon EdgeA,EdgeB;
    FPerformer Hero, Rival;
    FEdgeRig ContactA,ContactB;
    FAudience Gallery;
    FAfterglow FX;
    FHost Host;
    FWarHorse Steed;
    FHorseCoat Coat;
    FFieldCamera Director;
    FFieldDress Dress;
    FSquall Weather;
    FFieldPrints Footprints;
    FResolution Video;
    Sand::Spectacle Spectators;
    Sand::Mesh Banners,Petals;
    FFrameMeter Meter;
    Sand::ArenaCaptions Captions;
    int CaptionMode=0;
    bool HeardBoo=false;
    void UpdateCaptions(float Dt){
        auto& G=Duel;
        using Kind=Sand::CaptionKind;
        using Wave=Sand::CrowdWave;
        if(Title||Entrance>0){Captions.reset();HeardBoo=false;return;}
        Captions.update(G,Dt);
        if(G.phase!=Sand::Fight){HeardBoo=false;return;}
        if(G.cues.hooves&&!G.a.mounted&&G.parkedHorse)
            Captions.sound(Kind::Hooves,0,G.parked);
        if(!HeardBoo&&Spectators.boo>.13f){
            float Intensity=0;
            int Arc=0;
            for(int A=0;A<Wave::Sectors;++A){
                auto Cell=Spectators.wave.at(A,0);
                if(Cell.level[Wave::Boo]>Intensity){
                    Intensity=Cell.level[Wave::Boo];
                    Arc=A;
                }
            }
            Captions.sound(Kind::Jeer,0,Sand::dir((Arc+.5f)*Sand::Tau/Wave::Sectors)*123.f);
            HeardBoo=true;
        }
        if(Spectators.boo<.05f)HeardBoo=false;
    }
    bool ShowDebug=false;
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
        if(Steed.Horse->IsPSOPrecaching())++Remaining;
        QuietFrames=Remaining>0?0:QuietFrames+1;
        const double Elapsed=FPlatformTime::Seconds()-WarmStart;
        // Give proxies a render-thread turn after the final request. The
        // global pool can include unrelated work in the editor.
        if(QuietFrames<4 && Elapsed<45.)return true;
        Loading=false;
        UE_LOG(LogTemp,Display,TEXT("ARENA_READY wait=%.3f pending=%u"),Elapsed,Remaining);
        return false;
    }
    Sand::ArenaSurface Ground;
    Sand::Game Duel;
    Sand::Mesh Characters, Flags;
    float NextCloth=0,Entrance=0,Slow=0;
    TArray<FVector> Points,Normals;
    TArray<FColor> Colors;
    TArray<int32> Indices;
    TArray<uint8> CloseSamples,StandSamples;
    Sand::CloseFoley Mixer;
    TWeakObjectPtr<UAudioComponent> Output;
    bool Transition=false;

    bool Title=true, Paused=false, Muted=false, Help=false, Confirm=false;
    int Best[2]={}, Sens=3;
    float Clock=0, Intro=0;
    FString Record[2]={FPaths::ProjectSavedDir()/TEXT("ArenaRecord.txt"),
                       FPaths::ProjectSavedDir()/TEXT("ArenaVeteran.txt")};

#if !UE_BUILD_SHIPPING
    bool Reel=FParse::Param(FCommandLine::Get(),TEXT("ArenaReel"));
    Sand::CloseFoley Recorded;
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
        Recorded.trigger(Duel,Spectators.boo,Spectators.cheer,Title,false,Transition,Entrance);
        int16 Samples[3200];
        Recorded.render(Samples,1600,Duel.cheer,Title,Duel.phase,false,false);
        Soundtrack.Append(reinterpret_cast<uint8*>(Samples),sizeof(Samples));
        if(CheckFrame>985||(Duel.phase!=Sand::Fight&&Duel.wait>2.6f)){
            FFileHelper::SaveArrayToFile(Soundtrack,*(Dir/TEXT("Soundtrack.pcm")));
            UE_LOG(LogTemp,Display,TEXT("ARENA_CAPTURE_END frames=%d phase=%d parries=%d"),CheckFrame-45,Duel.phase,Duel.parries);
            FPlatformMisc::RequestExit(false);
        }
    }
#include "Kinetics.inl"
#include "BladeStudy.inl"
#include "FieldStudy.inl"
#include "ImpactStudy.inl"
#include "FaceStudy.inl"
#include "SpillStudy.inl"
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
        if(N==32||N==227){Spectators.celebrate(G.a.p);}
        if(N==178||N==298){
            UE_LOG(LogTemp,Display,TEXT("FIELD_RIDE level=%d soles=%u hooves=%u"),G.level,Footprints.Trail.soles,Footprints.Trail.hooves);
        }
        if(N==239)G.climate.flash(G.a,G.b,{-96,3});
        if(N==452){G.b.push={-1,0};G.b.loseFoot(true);}
        if(N==560){
            UE_LOG(LogTemp,Display,TEXT("FIELD_MARKS soles=%u hooves=%u"),Footprints.Trail.soles,Footprints.Trail.hooves);
            UE_LOG(LogTemp,Display,TEXT("ARENA_TOUR_END prone=%d crawl=%d"),G.b.prone(),G.b.crawling());
            FPlatformMisc::RequestExit(false);
        }
        for(int Shot:{20,48,87,134,173,214,240,268,337,375,435,472,540})
            if(N==Shot)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Tour%d.png"),N),false,false);
        return (N>=65&&N<181)||(N>199&&N<300)?Sand::Forward:0;
    }
    bool Verify=Tour||FaceStudy||SpillStudy||ImpactStudy||FieldStudy||Injury||Kinetics||BladeStudy||FParse::Param(FCommandLine::Get(),TEXT("ArenaVerify"));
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
    bool ViewTest=FParse::Param(FCommandLine::Get(),TEXT("ArenaViewTest"));
    bool InputTest=ViewTest||FParse::Param(FCommandLine::Get(),TEXT("ArenaInputTest"));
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
        if(ViewTest){
            Pulse(EKeys::Enter,20);
            Pulse(EKeys::W,24,41);
            Pulse(EKeys::C,51);
            Pulse(EKeys::V,89);
            Pulse(EKeys::D,98,25);
            Pulse(EKeys::V,142);
            Pulse(EKeys::C,149);
            Pulse(EKeys::MouseScrollDown,153);
            Pulse(EKeys::F,162);
            if(CheckFrame==185){
                UE_LOG(LogTemp,Display,TEXT("ARENA_VIEW_END first=%d focused=%d distance=%.0f"),
                    int(Director.Controls.eyes),int(Duel.focused),Director.Controls.distance);
                FPlatformMisc::RequestExit(false);
            }
            return;
        }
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
        if(!G.b.prone()&&G.a.target!=Head && !(G.prev&Aim))Keys|=Aim;
        if(G.distance()>(G.b.prone()?1.15f:1.53f))Keys|=Sand::Forward;
        if(G.b.prone()&&!G.a.prone()&&!G.a.swing&&G.a.target!=Sand::Leg&&!(G.prev&Aim))Keys|=Aim;
        if(G.b.swing>.32f && G.b.swing<.56f && G.distance()<2.5f)Keys|=Guard;
        else if(G.distance()<(G.a.mounted?2.5f:2.f)&&G.a.freeToAct()&&!G.a.cool&&G.b.swing<=.38f)Keys|=Light;
        return Keys;
    }
#else
    static constexpr bool Verify=false,InputTest=false,Reel=false;
#endif
    void Play(APlayerController* PC,float Dt){
#if !UE_BUILD_SHIPPING
        if(InputTest){Dt=1.f/60;TestController(PC);}
#endif
        auto Press=[&](const FKey& Key){return PC->WasInputKeyJustPressed(Key);};
        const double Stamp=FPlatformTime::Seconds()*1000.;
        const auto BeforePos=Duel.a.p;
        const int PriorButtons=Duel.prev,OldZone=Duel.a.target,OldParries=Duel.parries;
        const bool OldFocus=Duel.focused;
        const float OldYaw=Duel.yaw,OldHeight=Duel.elevation;
        int Keys=ReadButtons(PC);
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
        if(Press(EKeys::F4))CaptionMode=(CaptionMode+1)%3;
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
                        if(Title){Intro=1.5f;Transition=true;Entrance=InputTest?0.f:2.35f;}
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
        if(Verify){Dt=1.f/60;Keys=Tour?TourKeys():SpillStudy?SpillKeys():FaceStudy?FaceKeys():ImpactStudy?ImpactKeys():FieldStudy?FieldKeys():BladeStudy?BladeKeys():Kinetics?KineticKeys():Injury?InjuryKeys():TestInput();}
        if(Reel)Keys=ReelKeys();
#endif
        Duel.sounds=0;Duel.cues={};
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
        if(Duel.playerCamera){
            Director.Input(Press(EKeys::V),Press(EKeys::C),
                int(Press(EKeys::MouseScrollUp))-int(Press(EKeys::MouseScrollDown)));
            Duel.firstView=Director.Controls.eyes;
            Duel.lookAround=PC->IsInputKeyDown(EKeys::LeftAlt)&&!Duel.firstView;
        }
        if(!Verify && !Reel)Duel.rotateView(MouseX*.001f*Sens,-MouseY*.001f*Sens);
        int Before=Duel.phase;
        Duel.tick(Dt,Keys);
        Meter.Mark(Stamp,Keys,PriorButtons,Duel,BeforePos,OldFocus,OldZone,OldYaw,OldHeight,OldParries,MouseX!=0||MouseY!=0);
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

    void LoadSounds(){
        const FString Field=FPaths::ProjectContentDir()/TEXT("Field");
        FFileHelper::LoadFileToArray(CloseSamples,*(Field/TEXT("Close.bin")));
        FFileHelper::LoadFileToArray(StandSamples,*(Field/TEXT("Stands.bin")));
        auto Load=[&](Sand::CloseFoley& Engine){
            Engine.load(CloseSamples.GetData(),CloseSamples.Num());
            Engine.stands.load(StandSamples.GetData(),StandSamples.Num());
        };
        Load(Mixer);
#if !UE_BUILD_SHIPPING
        if(Reel)Load(Recorded);
#endif
        UE_LOG(LogTemp,Display,TEXT("ARENA_AUDIO rate=%d stereo=1 close=%d stands=%d"),
            Sand::CloseFoley::Rate,int(Mixer.ready),int(Mixer.stands.loaded));
    }
    void Audio(USoundWaveProcedural* Wave)
    {
        Mixer.trigger(Duel,Spectators.boo,Spectators.cheer,Title,Paused,Transition,Entrance);
        Transition=false;
        // 42 to 53 ms queued. Timing is independent of the renderer's cadence.
        while(Wave->GetAvailableAudioByteCount()<8192){
            int16 Samples[1024];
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
    // Both skeletal components can finish parallel evaluation during
    // physics. Resolve blade sweeps and sole contacts from the same frame.
    PrimaryActorTick.TickGroup=TG_PostPhysics;
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bStartWithTickEnabled=true;
}

void AArenaHUD::BeginPlay()
{
    Super::BeginPlay();
    if(!PlayerOwner)return;
    Runtime=new FArenaRuntime;
    Runtime->Duel.field=true;
    Runtime->Duel.liveContacts=true;
    Runtime->Duel.ground=&Runtime->Ground;
#if !UE_BUILD_SHIPPING
    if((Runtime->InputTest&&!Runtime->ViewTest)||Runtime->Injury)Runtime->Duel.field=false;
#endif
    Runtime->Duel.climate.random.seed=Runtime->Verify||Runtime->Reel?1926:FPlatformTime::Cycles();
    Runtime->Duel.playerCamera=!Runtime->Verify&&!Runtime->Reel&&Runtime->Duel.field;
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
    PlayerOwner->SetInputMode(FInputModeGameOnly());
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
    Runtime->LoadSounds();
    CrowdSound=NewObject<USoundWaveProcedural>(this);
    CrowdSound->SetSampleRate(Sand::CloseFoley::Rate);
    CrowdSound->NumChannels=2;
    CrowdSound->Duration=INDEFINITELY_LOOPING_DURATION;
    Runtime->Audio(CrowdSound);
    Runtime->Output=UGameplayStatics::SpawnSound2D(this,CrowdSound);
    // Register skinned components before testing for outstanding PSOs.
    Runtime->Hero.Init(World,-1);
    Runtime->Rival.Init(World,0);
    Runtime->Steed.Spawn(World);
    Runtime->Steed.Horse->SetVisibility(false);
    Runtime->WarmStart=FPlatformTime::Seconds();
}

void AArenaHUD::EndPlay(const EEndPlayReason::Type Reason)
{
    if(Runtime && Runtime->Output.IsValid())Runtime->Output->Stop();
    if(Runtime)Runtime->Meter.Stop();
    delete Runtime;
    Runtime=nullptr;
    Super::EndPlay(Reason);
}

void AArenaHUD::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if(!Runtime || !PlayerOwner)return;
    auto& Game=Runtime->Duel;
    if(Runtime->Preparing())return;
    Runtime->Meter.Pump(GetWorld(),Game,Runtime->Verify||Runtime->InputTest||Runtime->Reel,
        Runtime->Paused||Runtime->Title||Runtime->Entrance>0,Runtime->ShowDebug||Runtime->Verify||Runtime->InputTest);
    Runtime->Play(PlayerOwner,DeltaSeconds);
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
#if !UE_BUILD_SHIPPING
    if(Runtime->FieldStudy&&Game.a.mounted&&Hero.Pose){
        auto Visible=Hero.Pose->Stirrups.Read(Hero.Skin);
        if(Visible.Valid)Runtime->MeasureFeet(Visible);
    }
#endif
    Hero.Saddle=Runtime->Steed.Update(GetWorld(),Game,Dt);
    Runtime->Coat.Animate(Runtime->Steed.Horse,Runtime->Steed.Facing,Runtime->Clock,Game,Dt);
    Runtime->Host.Update(GetWorld(),Game,Runtime->Clock,Dt,Runtime->Title);
    const float WetHero=Game.weather.wet[0],WetRival=Game.weather.wet[1];
    Hero.Update(GetWorld(),Game.a,-1,Runtime->Clock,Dt,Runtime->Title,Gear,Runtime->Steed.Pose(),WetHero,Game.respiration[0]);
    Hero.Pose->Stirrups.Set(Hero.Skin,Game.a.mounted?Runtime->Steed.Horse:nullptr,Runtime->Steed.Facing);
    Rival.Update(GetWorld(),Game.b,Game.style(),Runtime->Clock,Dt,Runtime->Title,0,{},WetRival,Game.respiration[1]);
    Rival.Skin->GetOwner()->SetActorHiddenInGame(Runtime->Title);
    Hero.ActFace(Game,Game.a,Rival.Skin->GetSocketLocation("head"),Dt,Runtime->Title);
    Rival.ActFace(Game,Game.b,Hero.Skin->GetSocketLocation("head"),Dt,Runtime->Title);
    bool Eyes=Game.firstView&&!Runtime->Title&&Runtime->Entrance<=0&&Game.phase==Sand::Fight;
    if(Hero.Hair&&!Hero.Head)Hero.Hair->SetVisibility(!Eyes,false);
    if(Hero.Helm&&!Hero.Head)Hero.Helm->SetVisibility(!Eyes,false);
    Hero.Tailor(Game.a,WetHero,Dt);
    Rival.Tailor(Game.b,WetRival,Dt);
    Hero.Weapons(Game.a,Game.b,Game.debris[3],&Rival);
    if(Game.a.mounted&&Game.a.swing&&!Game.a.disarmed)ClearMount(Hero,Runtime->Steed.Horse,Runtime->Coat);
    Rival.Weapons(Game.b,Game.a,Game.debris[7],&Hero);
    Runtime->ContactA.Check(Game,Hero,Rival,Game.a,Game.b,Dt);
    Runtime->ContactB.Check(Game,Rival,Hero,Game.b,Game.a,Dt);
    Hero.SocketWound(Game.a);
    Rival.SocketWound(Game.b);
    Runtime->EdgeA.Check(Game,Hero,Rival,Game.a,Game.b,Dt);
    Runtime->EdgeB.Check(Game,Rival,Hero,Game.b,Game.a,Dt);
    Runtime->Footprints.Imprint(Runtime->Weather.Ground,Game,Hero,Rival,Runtime->Steed,Dt,Runtime->Title);
    Runtime->Spectators.step(Game,Dt,Runtime->Title);
    Runtime->UpdateCaptions(Dt);
    Runtime->Gallery.React(Runtime->Clock,Runtime->Spectators,Game);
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
    Runtime->Dress.Track(Runtime->Steed.Horse,Runtime->Coat,Game.a.mounted);
    Runtime->Dress.Draw(Runtime->Characters,Hero.Skin,Runtime->Clock,WetHero,Game.a.mounted);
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
        Runtime->Director.Frame(Game,Dt,Hero.Skin->GetSocketLocation("head"),Hero.Saddle,Eye,Aim,Lens);
#if !UE_BUILD_SHIPPING
        if(Runtime->ViewTest){
            int N=Runtime->CheckFrame;
            if(N==44||N==82||N==113||N==136||N==157||N==178){
                UE_LOG(LogTemp,Display,TEXT("VIEW frame=%d first=%d side=%.0f distance=%.0f fov=%.2f"),
                    N,int(Eyes),Runtime->Director.Controls.shoulder,Runtime->Director.Controls.distance,Lens);
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("View%d.png"),N),false,false);
            }
        }
#endif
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
    if(Runtime->BladeStudy){
        Runtime->ReadBlade();
        Aim=WorldPoint(Game.a.p)+FVector(85,0,Game.a.mounted?123.:95.);
        Eye=Aim+FVector(20,Game.a.mounted?544.:397.,26.);
        Lens=57;
        Post.DepthOfFieldFocalDistance=(Eye-Aim).Length();Post.DepthOfFieldFstop=16;
    }
    if(Runtime->Kinetics){
        Runtime->KineticReadout();
        FVector P=WorldPoint(Game.a.p);
        int Scene=(Runtime->CheckFrame-1)/165;
        Aim=P+FVector(Scene==6?95.:12.,0.,84.);
        Eye=Aim+FVector(70,Scene==6?420.:367.,23.);
        Lens=56;
        Post.DepthOfFieldFocalDistance=(Eye-Aim).Length();Post.DepthOfFieldFstop=15;
    }
    if(Runtime->SpillStudy)Runtime->InspectSpill(Eye,Aim,Lens);
    if(Runtime->FaceStudy){
        Runtime->InspectFaces(Eye,Aim,Lens);
        Post.DepthOfFieldFocalDistance=(Eye-Aim).Length();Post.DepthOfFieldFstop=13;
    }
    if(Runtime->ImpactStudy){
        Runtime->ReadImpact(Eye,Aim,Lens);
        Post.DepthOfFieldFocalDistance=(Eye-Aim).Length();Post.DepthOfFieldFstop=15;
    }
    if(Runtime->FieldStudy){
        Runtime->InspectField(Eye,Aim,Lens);
        Post.DepthOfFieldFocalDistance=(Eye-Aim).Length();Post.DepthOfFieldFstop=15;
    }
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
    Runtime->Weather.Render(Geometry,Game.atmosphere(Harness::Metres(Eye)),Eye,Aim,Runtime->Clock);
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

void AArenaHUD::DrawHUD()
{
    Super::DrawHUD();
    if(!Canvas || !Runtime)return;
    auto& R=*Runtime;
#if !UE_BUILD_SHIPPING
    if(R.Tour||R.Kinetics||R.BladeStudy||R.FieldStudy||R.ImpactStudy||R.FaceStudy||R.SpillStudy)return;
#endif
    const auto& G=R.Duel;
    float W=Canvas->SizeX,H=Canvas->SizeY,S=FMath::Min(W/1440.f,H/810.f);
    if(S<=0)return;
    float X0=(W-1440*S)*.5f, Y0=(H-810*S)*.5f;
    using C=FLinearColor;
    const C Paper(1,.92f,.75f),Gold(.88f,.64f,.32f),Ink(.011f,.009f,.013f,.94f),
        Ash(.68f,.65f,.61f),Red(.59f,.072f,.048f),Wine(.14f,.016f,.012f,.87f),Blue(.19f,.48f,.49f);
    auto Text=[&](const FString& T,float X,float Y,float Size,C Color,bool Center=true){
        auto Font=UEngine::GetLargeFont()->GetLegacySlateFontInfo();
        Font.Size=FMath::Max(8.f,Size*S);
        if(Size>=18)Font.TypefaceFontName=FName(TEXT("Bold"));
        FCanvasTextItem Item(FVector2D(X0+X*S,Y0+Y*S),FText::FromString(T),Font,Color);
        Item.bCentreX=Center;
        Item.bCentreY=true;
        Item.EnableShadow(C(0,0,0,.75f),FVector2D(1,1));
        Canvas->DrawItem(Item);
    };
    auto Box=[&](float X,float Y,float DX,float DY,C Color){
        DrawRect(Color,X0+X*S,Y0+Y*S,DX*S,DY*S);
    };
    auto Line=[&](float A,float B,float U,float V,C Color,float Size=1.5f){
        DrawLine(X0+A*S,Y0+B*S,X0+U*S,Y0+V*S,Color,Size*S);
    };
    auto Seal=[&](float X,float Y,float K){
        for(float D=-1;D<=1;D+=2){
            float A=X,B=Y+K*25;
            for(int I=0;I<10;++I){
                float T=.22f*(I+1);
                float U=X+D*K*31*sinf(T),V=Y+K*(30*cosf(T)-5);
                Line(A,B,U,V,Gold,1.6f*K);
                Line(U,V,U+D*K*(9*cosf(T)+6*sinf(T)),V+K*(7*cosf(T)-11*sinf(T)),Gold,3.6f*K);
                A=U;B=V;
            }
            Line(X,Y-20*K,X+D*10*K,Y,Gold,3*K);
            Line(X,Y+13*K,X+D*10*K,Y,Gold,3*K);
        }
    };
    if(R.Loading){
        DrawRect(C(.012f,.008f,.006f,1),0,0,W,H);
        Seal(720,351,1.58f);
        Text(TEXT("B B A E B I U S"),720,439,28,Paper);
        Text(TEXT("경기장 준비 중"),720,492,14,Ash);
        float A=.5f+.5f*FMath::Sin(float((FPlatformTime::Seconds()-R.WarmStart)*2.6));
        Line(678+52*A,522,710+52*A,522,Gold,2.f);
        return;
    }
    auto Panel=[&](float X,float Y,float DX,float DY){
        Box(X,Y,DX,DY,Ink);
        Box(X,Y,DX,2,Gold);Box(X,Y+DY-2,DX,2,Gold);
    };
    auto Settings=[&](float X,float Y){
        Text(FString::Printf(TEXT("M   소리 %s       ◀  감도 %d  ▶       F1   조작법"),R.Muted?TEXT("꺼짐"):TEXT("켜짐"),R.Sens),X,Y,13,Ash);
    };
    const TCHAR* Names[]={TEXT("마르쿠스 아틸리우스"),TEXT("켈라두스"),TEXT("우르비쿠스"),TEXT("힐라루스"),TEXT("플람마")};
    const TCHAR* CaptionSetting=R.CaptionMode==2?TEXT("꺼짐"):R.CaptionMode==1?TEXT("켜짐"):TEXT("무음 시");
    if(R.ShowDebug&&!R.Paused&&R.Meter.Frames.count){
        const auto& Perf=R.Meter.Frames;
        const TCHAR* Key[]={TEXT("이동"),TEXT("시점"),TEXT("주시"),TEXT("조준"),TEXT("방어")};
        FString Timings;
        for(int K=0;K<5;++K)if(R.Meter.Inputs[K].count)
            Timings+=FString::Printf(TEXT("   %s %.1f"),Key[K],R.Meter.Inputs[K].p95);
        Box(322,152,796,48,Ink);
        Text(FString::Printf(TEXT("프레임 p95  %.1f ms      하위 1%%  %.1f fps      F4   소리 자막 %s"),
            Perf.p95,Perf.lowFps,CaptionSetting),720,165,12,Paper);
        Text(Timings.IsEmpty()?FString(TEXT("입력 대기")):FString(TEXT("입력 → 렌더 준비 p95 (ms)"))+Timings,720,186,12,Ash);
    }
    if(R.ShowDebug||R.Paused){
        Text(FString::Printf(TEXT("F5  %s  %.0f%%     F6  %s     %.1f m/s"),*R.Video.Label,R.Video.Percent,
            G.climate.forced<0?TEXT("자동"):G.climate.sky==2?TEXT("눈"):G.climate.sky==1?TEXT("소나기"):TEXT("맑음"),G.a.speed),720,792,12,Paper);
    }
    const TCHAR* Zones[]={TEXT("가슴"),TEXT("방패 팔"),TEXT("다리"),TEXT("머리")};
    if(!R.Title && (R.Entrance>0 || (G.phase!=Sand::Fight && G.wait<.85f)) && !R.Paused){
        float Amount=Sand::cap((R.Entrance>0?R.Entrance:.85f-G.wait)*4);
        DrawRect(C::Black,0,0,W,H*.087f*Amount);
        DrawRect(C::Black,0,H*(1-.087f*Amount),W,H*.087f*Amount);
        if(R.Entrance>0){
            Text(FString::Printf(TEXT("결 투    %02d     /     %s"),G.level,Names[G.style()]),720,739,17,Paper);
            Text(TEXT("ENTER    건너뛰기"),1290,756,12,Ash);
        }
        return;
    }
    if(R.Title){
        for(int I=0;I<96;I++){
            float A=Sand::cap(1.34f-I*.016f)*.95f;
            float LeftX=roundf(I*W/96);
            DrawRect(C(.009f,.006f,.01f,A),LeftX,0,roundf((I+1)*W/96)-LeftX,H);
        }
        Seal(365,160,1.18f);
        Text(TEXT("A C T    I      /      C O L O S S E U M"),365,232,14,Gold);
        Text(TEXT("B B A E B I U S"),365,302,50,Paper);
        Line(126,366,604,366,Gold);
        Text(TEXT("배 민 우 의    콜 로 세 움"),365,405,21,Paper);
        Text(G.veteran?TEXT("같은 부위를 반복해서 노리면 반격당합니다"):TEXT("다섯 검투사를 꺾고 월계관을 차지하라"),365,465,15,Ash);
        Box(168,530,394,66,C(.045f,.036f,.029f,.63f));
        Line(168,529,562,529,Gold,1);Line(168,596,562,596,Gold,1);
        Text(TEXT("ENTER     결투 시작"),365,562,20,Paper);
        Text(FString::Printf(TEXT("TAB   %s        /        최고 기록   %02d 연승"),G.veteran?TEXT("상급"):TEXT("일반"),R.Best[G.veteran]),365,639,15,Gold);
        Settings(365,735);
        Text(TEXT("ESC    종료"),1330,762,13,Paper);
        Text(FString::Printf(TEXT("F5   %s     /     F6   날씨"),*R.Video.Label),365,773,11,Ash);
    }else{
        for(int I=0;I<42;I++){
            float Top=roundf(Y0+I*4*S);
            DrawRect(C(.008f,.005f,.01f,.86f*(1-I/42.f)),0,Top,W,roundf(Y0+(I+1)*4*S)-Top);
        }
        auto Bars=[&](const Sand::Fighter& F,float X,const FString& Name,bool RightSide){
            Text(Name,X+222,42,18,Paper);
            auto Fill=[&](float V,float Y,float DY,C Col){
                Box(X-2,Y-2,448,DY+4,Ink);
                Box(X+(RightSide?444*(1-V):0),Y,444*V,DY,Col);
            };
            Fill(F.hp/F.maxHp,68,13,Red);
            Fill(F.guard*.01f,87,7,Gold);
            Fill(F.breath*.01f,100,5,Blue);
            FString Status;
            if(F.crawling())Status+=TEXT("포복  ");
            else if(F.trauma.falling())Status+=TEXT("넘어짐  ");
            else if(F.trauma.grip>.53f&&!F.severed)Status+=TEXT("악력 저하  ");
            else if(F.trauma.dizzy>.53f)Status+=TEXT("휘청임  ");
            else if(F.trauma.limp>.53f&&!F.prone())Status+=TEXT("절뚝임  ");
            if(F.bleed)Status+=TEXT("출혈  ");
            if(F.lung)Status+=TEXT("호흡 곤란  ");
            if(F.severed)Status+=TEXT("방패 상실  ");
            if(F.ankle)Status+=TEXT("발목 손상  ");
            if(F.legLost)Status+=TEXT("균형 상실  ");
            if(F.broken)Status+=TEXT("가드 붕괴  ");
            if(F.block)Status+=TEXT("방어  ");
            if(F.stun)Status+=TEXT("기절  ");
            if(F.warmth<99)Status+=FString::Printf(TEXT("체온 %.0f%%"),F.warmth);
            if(!Status.IsEmpty()){
                Box(X,111,444,29,C(0,0,0,.56f));
                Text(Status,X+222,125,12,Paper);
            }
        };
        Bars(G.a,65,TEXT("배민우"),false);
        Bars(G.b,931,Names[G.style()],true);
        Text(G.endless?TEXT("ENDLESS"):G.veteran?TEXT("VETERAN"):TEXT("D U E L"),720,38,14,Gold);
        Text(FString::Printf(TEXT("%02d"),G.level),720,79,29,Paper);
        for(int I=0;I<5;I++)Box(661+I*25,111,18,3,I<=G.style()?Gold:Ink);
        if(G.phase==Sand::Fight){
            if(G.distance()>6){
                FVector2D Screen;
                if(PlayerOwner->ProjectWorldLocationToScreen(WorldPoint(G.b.p)+FVector(0,0,216),Screen)){
                    float X=(Screen.X-X0)/S,Y=(Screen.Y-Y0)/S;
                    for(int D:{-1,1})Line(X+7*D,Y-9,X,Y,Gold,2);
                    Text(FString::Printf(TEXT("%.0f m"),G.distance()),X,Y-25,13,Paper);
                }
            }
            if(G.horseUnlocked()){
                const bool Near=G.parkedHorse&&(G.a.p-G.parked).len()<=2.14f&&G.loose.speed<=2.5f;
                Text(G.a.mounted?TEXT("H   하마     Ctrl   천천히"):Near?TEXT("H   탑승"):
                     G.loose.called?TEXT("군마 접근 중"):TEXT("H   군마 호출"),180,673,15,Gold);
            }
            if(G.climate.thunder>0&&G.climate.struck)Text(G.climate.struck==1?TEXT("낙뢰 피격"):TEXT("상대 낙뢰 피격"),720,214,18,Paper);
            if(G.perfect>0)Text(TEXT("받아치기 성공"),720,175,20,Gold);
            else if(G.countered>0)Text(TEXT("읽힌 공격   /   Q로 부위 변경"),720,175,18,Paper);
            else if(G.b.swing>.38f){
                const TCHAR* Moves[]={TEXT("베기"),TEXT("찌르기"),TEXT("휘두르기"),TEXT("강타"),TEXT("밀기"),TEXT("넘어뜨리기"),TEXT("그물")};
                Box(584,158,272,43,Wine);
                Text(FString::Printf(TEXT("%s   /   %s"),Moves[G.b.move],Zones[G.b.target]),720,178,16,Paper);
                Box(584,199,272*(1-(G.b.swing-.38f)/G.b.wind),4,Gold);
            }else if(R.Intro>0){
                Text(G.level==Sand::FinalRound?TEXT("최종 결투"):TEXT("결투 시작"),720,181,22,Paper);
            }
            if(G.veteran && G.exposed==G.a.target && G.readCooldown<=0 && !G.b.severed && !G.opening){
                Box(42,666,294,39,Wine);
                Text(TEXT("상대가 이 부위를 경계 중"),189,685,14,Paper);
            }
            Sand::V Bearing=(G.b.p-G.a.p).unit();
            if(!G.focused && Sand::dot(G.forward(),Bearing)<.52f){
                float Side=Sand::dot(G.forward().right(),Bearing)>=0?1.f:-1.f;
                float X=720+Side*652;
                Line(X,395,X-Side*16,379,Gold,5);
                Line(X,395,X-Side*16,411,Gold,5);
                Box(X-49,427,98,31,Ink);
                Text(TEXT("F   주시"),X,442,13,Paper);
            }
            if(G.a.flash>0)DrawRect(C(.7f,.012f,0,G.a.flash*.59f),0,0,W,H);
            Box(42,708,294,65,Ink);
            Box(42,708,4,65,Gold);
            Text(FString::Printf(TEXT("Q    %s"),Zones[G.a.target]),64,729,16,Paper,false);
            Text(FString::Printf(TEXT("F    %s      V    %s      C    어깨"),G.focused?TEXT("적 주시 중"):TEXT("자유 시점"),
                G.firstView?TEXT("1인칭"):TEXT("3인칭")),64,754,13,Ash,false);
            Text(FString::Printf(TEXT("%.1f m"),(G.a.p-G.b.p).len()),271,729,15,Gold);
            if(R.CaptionMode==1||(R.CaptionMode==0&&R.Muted)){
                for(int J=0;J<int(R.Captions.count());++J){
                    auto* LineItem=R.Captions.line(J);
                    FString Words=UTF8_TO_TCHAR(Sand::ArenaCaptions::text(LineItem->kind));
                    FString Dir=UTF8_TO_TCHAR(LineItem->direction(G.a.p,G.forward()));
                    if(!Dir.IsEmpty())Words=Dir+TEXT("    ·    ")+Words;
                    float Height=708.f-J*31.f;
                    Box(567,Height-14,306,28,Ink);
                    Text(Words,720,Height,14,J?Ash:Paper);
                }
            }
            Box(521,735,398,40,Ink);
            if(G.a.charging>0){
                Box(521,735,398*G.a.charging,40,Wine);
                Text(FString::Printf(TEXT("힘 모으기    %.0f%%"),G.a.charging*100),720,754,15,Paper);
            }else Text(TEXT("좌클릭  베기     우클릭  찌르기     Space  방어"),720,754,13,Paper);
            Box(1120,735,280,40,Ink);Text(TEXT("F1  조작법      P  일시정지"),1260,754,13,Ash);
        }else if(G.wait>.85f){
            DrawRect(C(0,0,0,.35f),0,0,W,H);
            bool Won=G.phase==Sand::Reward, Crown=G.phase==Sand::Champion;
            Panel(198,220,1044,394);
            Seal(720,277,.85f);
            auto Outcome=(Won||Crown?G.b:G.a).trauma.ending;
            Text(Outcome==Sand::Condition::Immediate?TEXT("치명타"):Outcome==Sand::Condition::Delayed?
                TEXT("출혈로 쓰러짐"):TEXT("전투 불능"),720,373,13,Gold);
            Text(Won?TEXT("승리   /   장비 선택"):Crown?TEXT("콜로세움의 챔피언"):TEXT("패배"),720,344,30,Paper);
            Text(FString::Printf(TEXT("%d 연승      %02d분 %02d초      명중 %d      받아치기 %d"),G.wins(),int(G.elapsed)/60,int(G.elapsed)%60,G.hits,G.parries),720,403,16,Gold);
            if(Won){
                const TCHAR* Items[]={TEXT("검 연마"),TEXT("흉갑 보강"),TEXT("투구 강화")};
                const TCHAR* Perks[]={TEXT("공격력 +19%"),G.upgrades[1]>=6?TEXT("최대 체력 +12"):G.upgrades[1]==5?TEXT("피해 감소 +8%"):TEXT("피해 감소 +10%"),TEXT("최대 체력 +22")};
                for(int I=0;I<3;I++){
                    int X=400+I*320;
                    Box(X-148,452,296,102,C(.07f,.041f,.029f));
                    Text(FString::Printf(TEXT("%d    %s   +%d"),I+1,Items[I],G.upgrades[I]),X,482,17,Paper);
                    Text(Perks[I],X,522,14,Gold);
                }
                Text(TEXT("숫자 키로 한 가지를 고르면 부상이 회복되고 다음 결투가 시작됩니다"),720,582,13,Ash);
            }else{
                Text(Crown?TEXT("다섯 번째 문이 열렸다. 관중이 배민우의 이름을 외친다."):TEXT("상대의 공격 표시가 차오르는 순간 방패를 들어 빈틈을 만드세요."),720,465,16,Paper);
                Text(Crown?TEXT("ENTER   무한 도전          R   새 도전"):TEXT("R    처음부터 다시 도전"),720,546,21,Gold);
            }
        }
    }
    if(R.Paused||R.Help||R.Confirm){
        DrawRect(C(.002f,.002f,.002f,.68f),0,0,W,H);
        if(R.Confirm){
            Panel(340,279,760,240);
            Text(R.Title?TEXT("게임을 종료할까요?"):TEXT("이번 도전을 끝내고 돌아갈까요?"),720,352,23,Paper);
            Text(TEXT("ENTER    확인          ESC    취소"),720,447,16,Gold);
        }else{
            Panel(294,112,852,586);
            Text(R.Help?TEXT("결투 조작법"):TEXT("일시정지"),720,170,26,Paper);
            const TCHAR* Keys[]={TEXT("W A S D   /   마우스"),TEXT("F   /   Q"),TEXT("좌클릭 J   /   우클릭 K"),TEXT("Space"),TEXT("Shift   /   E"),TEXT("붉은색   /   금색   /   하늘색")};
            const TCHAR* Tips[]={TEXT("이동   /   시점 회전"),TEXT("적 주시 전환   /   공격 부위 변경"),TEXT("베기   /   찌르기    ·    길게 눌러 충전"),TEXT("방어    ·    맞기 직전에 눌러 받아치기"),TEXT("방향 회피   /   방패 밀기"),TEXT("체력   /   가드   /   호흡")};
            for(int I=0;I<6;I++){
                Text(Keys[I],355,243+49*I,15,Gold,false);
                Text(Tips[I],680,243+49*I,15,Paper,false);
            }
            Settings(720,568);
            Text(FString::Printf(TEXT("H   4전부터 승하마    Ctrl   걷기    F3   정보    F4   소리 자막 %s    F5   그래픽    F6   날씨"),CaptionSetting),720,601,12,Ash);
            if(R.Help)Text(TEXT("War Horse   /   vinish.dev   ·   CC BY 4.0   ·   Adapted coat, mane and riding"),720,703,12,Ash);
            Text(R.Help?TEXT("ENTER   닫기"):TEXT("ENTER   계속하기          T   첫 화면"),720,637,18,Paper);
        }
    }
}
