#include "ArenaMode.h"
#include "BbaLanguage.h"
#include "PrologueWords.h"
#include "Scalability.h"
#include "GraphicsProfile.h"
#include "RHIGlobals.h"
#include "RHIStats.h"
#include "GlobalRenderResources.h"
#include "UObject/StrongObjectPtr.h"
#include "Scene.h"
#include "RivalRhythm.h"
#include "DefeatScene.h"
#include "ContactDrops.h"
#include "ImpactFlow.h"
#include "BloodPrint.h"
#include "SurfaceHit.h"
#include "SplashStrand.h"
#include "WoundJet.h"
#include "ImpactAcoustics.h"
#include "ImpactCadence.h"
#include "WoundSurface.h"
#include "BleedTrace.h"
#include "WoundPaint.h"
#include "Standards.h"
#include "Terraces.h"
#include "ArenaAudio.h"
#include "ArenaMix.h"
#include "SceneVoices.h"
#include "DuelVitals.h"
#include "LookTurn.h"
#include "StandSound.h"
#include "Prologue.h"
#include "FolioControls.h"
#include "RunSave.h"
#include "Misc/ScopeExit.h"
#include "PrivateLink.h"
#include "DirectRoom.h"
#include "PrivateName.h"
#include "Training.h"
#include "RenderCommandFence.h"
#include "HAL/PlatformApplicationMisc.h"
#include "FrameHistory.h"
#include "Misc/ConfigCacheIni.h"
#include "ImageUtils.h"
#include "UnrealEngine.h"
#if !UE_BUILD_SHIPPING
#include "ImageCore.h"
#endif
#include "Engine/Texture2D.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/SlateFontInfo.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "StoryEntrance.h"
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
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerInput.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "Sound/SoundWaveProcedural.h"

IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, BBAEBIUS, "BBAEBIUS");

void AArenaView::CalcCamera(float DeltaTime,FMinimalViewInfo& Out){
    Super::CalcCamera(DeltaTime,Out);
    Out.OffCenterProjectionOffset=GateOffset;
}

namespace
{
FVector WorldPoint(Sand::V P){return FVector(P.x,P.y,P.z)*100.;}

// A cut can expose a stand that the previous foreground fighter occluded.
// Let the renderer drop only that view's temporal visibility history.
void PlaceArenaCamera(APlayerController* PC,AArenaView* Camera,const FVector& Eye,
                      const FRotator& Facing,bool FramingCut=false){
    const double Shift=(Camera->GetActorLocation()-Eye).SizeSquared();
    const double Heading=FVector::DotProduct(Camera->GetActorForwardVector(),Facing.Vector());
    if((FramingCut||Shift>280.*280.||Heading<.32)&&PC&&PC->PlayerCameraManager)
        PC->PlayerCameraManager->SetGameCameraCutThisFrame();
    Camera->SetActorLocationAndRotation(Eye,Facing);
}

int ReadButtons(APlayerController* PC)
{
    using namespace Sand;
    int Result=0;
    auto Read=[&](const FKey& Key,int Bit){
        if(PC->IsInputKeyDown(Key)||PC->WasInputKeyJustPressed(Key))Result|=Bit;
    };
    Read(EKeys::G,CycleRival);Read(EKeys::H,Ride);Read(EKeys::LeftControl,Creep);Read(EKeys::W,Sand::Forward);Read(EKeys::A,Left);Read(EKeys::S,Back);Read(EKeys::D,Right);
    Read(EKeys::LeftMouseButton,Light);Read(EKeys::RightMouseButton,Heavy);
    Read(EKeys::F,Guard);Read(EKeys::MiddleMouseButton,Focus);Read(EKeys::Left,TurnLeft);Read(EKeys::Right,TurnRight);
    Read(EKeys::J,Light);Read(EKeys::K,Heavy);Read(EKeys::Q,Aim);
    Read(EKeys::LeftShift,Dodge);Read(EKeys::C,Sand::Crouch);
    Read(EKeys::SpaceBar,Sand::Jump);Read(EKeys::E,Shove);Read(EKeys::X,Sand::PassGrip);
    Read(EKeys::One,One);Read(EKeys::Two,Two);Read(EKeys::Three,Three);Read(EKeys::Four,Four);Read(EKeys::R,Restart);
    return Result;
}
}

#include "Performer.inl"
#include "ReactionProbe.inl"
#include "Armory.inl"
#include "PortraitAct.inl"
#include "CuirassContact.inl"
#include "SkinImpact.inl"
#include "SectionRim.inl"
#include "SectionView.inl"
#include "CourtPerformance.inl"
#include "WornContact.inl"
#include "ArcTransfer.inl"
#include "EdgeRig.inl"
#include "SteelPrint.inl"
#include "GuardSurface.h"
#include "PoleHookView.inl"
#include "DirectionLive.h"
#include "ContractSet.inl"
#include "ArmoryScene.inl"
#include "BossEntrance.h"
#include "Intermission.h"
#include "StoryEpilogueScene.inl"
#include "StoryEpilogueAudio.inl"
#include "GroundContact.inl"
#include "Forum.inl"
#include "../Studio/Prologue/WestGate.inl"
#include "MotionLab.inl"
#include "Afterglow.inl"
#include "Stable.inl"
#include "FrontRow.inl"
#include "Gallery.inl"
#include "Weather.inl"
#include "Squall.inl"
#include "FieldCamera.inl"
#include "ArenaStage.inl"
#include "FootTripView.inl"
#include "RollingStones.inl"
#include "CrowdStoneView.inl"
#include "ArenaTracks.inl"
#include "ArenaShade.inl"
#include "MountedContact.h"
#include "CameraTuning.h"
#include "Interlude.inl"
// Session controls use the same resolver as F5. A requested mode is never
// reported as active until the runtime has accepted it at this viewport size.
struct FArenaGraphics : Sand::DisplayProfile {
    bool Persistent=false, Testing=false, NoNGX=false;
    bool SaveInput=false,VSync=false;
    FIntPoint Size=FIntPoint::ZeroValue;
    float LiveFPS=0;
    double Since=0;
    int Observed=0;
    static constexpr const TCHAR* Section=TEXT("BBAEBIUS.Play");
    static const TCHAR* Name(int Id){
        static const TCHAR* Names[]={BBA_TEXT("성능","Performance"),BBA_TEXT("균형","Balanced"),BBA_TEXT("높음","High"),BBA_TEXT("시네마틱","Cinematic"),BBA_TEXT("초저사양","Low spec")};
        return Names[FMath::Clamp(Id,0,int(Lite))];
    }
    static int Preferred(int Level){return Level==Fast?3:Level==Cinema?1:2;}
    static void Number(const TCHAR* Name,float Value){
        if(auto* V=IConsoleManager::Get().FindConsoleVariable(Name))V->Set(Value,ECVF_SetByCode);
    }
    static void Integer(const TCHAR* Name,int Value){
        if(auto* V=IConsoleManager::Get().FindConsoleVariable(Name))V->Set(Value,ECVF_SetByCode);
    }
    FString PlayIni=GGameUserSettingsIni;
    int Read(const TCHAR* Key,int Default,int Lo,int Hi)const{
        int Value=Default;
        if(GConfig)GConfig->GetInt(Section,Key,Value,PlayIni);
        return FMath::Clamp(Value,Lo,Hi);
    }
    void Restore(Sand::CameraTuning& Tune,bool& Mute){
        const FString GPU=FPlatformMisc::GetPrimaryGPUBrand();
        const int Suggested=GRHIVendorId==0x8086&&GRHIDeviceIsIntegrated?Lite:
            GPU.Contains(TEXT("RTX 4060"))||GPU.Contains(TEXT("RTX 4050"))?Fast:Balanced;
        const int Saved=Read(TEXT("Preset"),Suggested,-1,Lite+1);
        Preset=Saved<Fast||Saved>Lite?Suggested:Saved;
        Requested=Read(TEXT("Reconstruction"),Preferred(Preset),0,Native);
        CapIndex=Read(TEXT("Limit"),2,0,Thirty);
        LiteSize=Read(TEXT("LiteSize"),AutoSize,0,4);
        LiteLimit=Read(TEXT("LiteLimit"),Thirty,0,Thirty);
        using T=Sand::CameraTuning;
        using K=T::Value;
        const int Old=T::legacy(Read(TEXT("Sensitivity"),3,-1,7));
        auto NumberOr=[&](K Field,const TCHAR* Key,int Default){
            return T::fromDisk(Field,Read(Key,Default,-1,1001),Default);
        };
        Tune.x=NumberOr(K::X,TEXT("LookX100"),Old);
        Tune.y=NumberOr(K::Y,TEXT("LookY100"),Tune.x);
        Tune.link(Read(TEXT("LookLinked"),1,0,1)!=0);
        Tune.flipX=Read(TEXT("InvertLookX"),0,0,1)!=0;
        Tune.flipY=Read(TEXT("InvertLookY"),0,0,1)!=0;
        Tune.tracking=NumberOr(K::Tracking,TEXT("TrackingPercent"),100);
        Tune.master=NumberOr(K::Master,TEXT("Volume"),100);
        Tune.score=NumberOr(K::Score,TEXT("Music"),100);
        Tune.foley=NumberOr(K::Foley,TEXT("Effects"),100);
        Tune.dialogue=NumberOr(K::Dialogue,TEXT("Movie"),100);
        VSync=Read(TEXT("VSync"),0,0,1)!=0;
        Mute=Read(TEXT("Mute"),0,0,1)!=0;
    }
    void Start(bool Test,Sand::CameraTuning& Tune,bool& Mute){
        const TCHAR* Cmd=FCommandLine::Get();
        Testing=Test;
        Persistent=!Test&&!FParse::Param(Cmd,TEXT("ArenaPortableCheck"))&&!GIsEditor;
        SaveInput=Persistent;
        if(Persistent)Restore(Tune,Mute);
        NoNGX=FParse::Param(Cmd,TEXT("ArenaNoDLSS"));
        if(FParse::Param(Cmd,TEXT("ArenaLaptop"))){Preset=Fast;Requested=3;Persistent=false;}
        if(FParse::Param(Cmd,TEXT("ArenaMax"))){Preset=Cinema;Requested=1;Persistent=false;}
        if(FParse::Param(Cmd,TEXT("ArenaFast"))){Preset=Fast;Requested=3;Persistent=false;}
        if(FParse::Param(Cmd,TEXT("ArenaHigh"))){Preset=High;Requested=2;Persistent=false;}
        if(FParse::Param(Cmd,TEXT("ArenaBalanced"))){Preset=Balanced;Requested=2;Persistent=false;}
        if(FParse::Param(Cmd,TEXT("ArenaNative"))){Requested=Native;Persistent=false;}
        if(FParse::Param(Cmd,TEXT("ArenaTSR"))||NoNGX){Requested=0;Persistent=false;}
        if(FParse::Param(Cmd,TEXT("ArenaDLSSQuality"))){Requested=2;Persistent=false;}
        if(FParse::Param(Cmd,TEXT("ArenaDLSSBalanced"))){Requested=3;Persistent=false;}
        if(FParse::Param(Cmd,TEXT("ArenaLite"))){
            Preset=Lite;NoNGX=true;Persistent=false;
        }
        ApplyQuality();
    }
    void Save(const Sand::CameraTuning& Tune,bool Mute)const{
        if(!SaveInput||!GConfig)return;
        auto Set=[&](const TCHAR* Key,int Value){GConfig->SetInt(Section,Key,Value,PlayIni);};
        if(Persistent){
            Set(TEXT("Preset"),Preset);
            Set(TEXT("Reconstruction"),Requested);
            Set(TEXT("Limit"),CapIndex);
            Set(TEXT("VSync"),int(VSync));
        }
        Set(TEXT("LiteSize"),LiteSize);
        Set(TEXT("LiteLimit"),LiteLimit);
        Set(TEXT("LookX100"),Tune.x);
        Set(TEXT("LookY100"),Tune.y);
        Set(TEXT("LookLinked"),int(Tune.linked));
        Set(TEXT("InvertLookX"),int(Tune.flipX));
        Set(TEXT("InvertLookY"),int(Tune.flipY));
        Set(TEXT("TrackingPercent"),Tune.tracking);
        Set(TEXT("Volume"),Tune.master);
        Set(TEXT("Music"),Tune.score);
        Set(TEXT("Effects"),Tune.foley);
        Set(TEXT("Movie"),Tune.dialogue);
        GConfig->SetInt(Section,TEXT("Mute"),int(Mute),PlayIni);
        GConfig->Flush(false,PlayIni);
    }
    void Limit()const{
        Number(TEXT("t.MaxFPS"),Testing?0.f:float(LimitFPS()));
        Integer(TEXT("r.VSync"),int(!Testing&&VSync));
    }
    void ApplyQuality()const{
        const bool Low=IsLite(), Economy=Preset==Fast||Low;
        const bool Max=Preset==Cinema;
        const int Level=Low?0:Preset+1;
        Scalability::FQualityLevels Q;
        Q.SetFromSingleQualityLevel(Level);
        // Keep fighter skeletons and sockets intact. Texture quality zero
        // forces the lowest mip, which also destroys menu portraits.
        Q.ViewDistanceQuality=Low?2:Max?4:3;
        Q.TextureQuality=Low?1:Max?4:3;
        Q.ShadowQuality=Low?0:Economy?1:Level;
        Q.ResolutionQuality=100.f;
        Scalability::SetQualityLevels(Q,true);
        // CheckUserSettings ignores runtime pool changes while fixed is set.
        Integer(TEXT("r.Streaming.UseFixedPoolSize"),0);
        Integer(TEXT("r.Streaming.PoolSize"),PoolMB());
        Integer(TEXT("r.MaxAnisotropy"),Low?2:16);
        Integer(TEXT("r.AntiAliasingMethod"),Low?1:4);
        Integer(TEXT("r.BloomQuality"),Low?0:Economy?4:5);
        Integer(TEXT("r.Shadow.Virtual.NonNanite.IncludeInCoarsePages"),0);
        const float Bias[]={1.25f,.55f,-.50f,-1.f,1.5f};
        Number(TEXT("r.Shadow.Virtual.ResolutionLodBiasDirectional"),Bias[Preset]);
        Number(TEXT("r.Shadow.Virtual.ResolutionLodBiasDirectionalMoving"),Bias[Preset]);
        Integer(TEXT("r.VolumetricFog.GridPixelSize"),Economy?24:Preset==Balanced?16:8);
        Integer(TEXT("r.VolumetricFog.GridSizeZ"),Economy?48:Preset==Balanced?64:128);
        // Fine grids also fog the cells hidden behind a fighter. Otherwise a lightning
        // flash leaves a pale outline wherever a body or the frame edge moves away.
        Integer(TEXT("r.VolumetricFog.ConservativeDepth"),int(Economy||Preset==Balanced));
        Number(TEXT("r.VolumetricFog.HistoryWeight"),Economy||Preset==Balanced?.9f:.8f);
        Integer(TEXT("r.SSR.Quality"),Low?0:Economy?1:Preset==Balanced?2:4);
        Limit();
        UE_LOG(LogTemp,Display,TEXT("ARENA_QUALITY preset=%d textures=%d shadow=%d ceiling=%d pool_mb=%d"),
            Preset,Q.TextureQuality,Q.ShadowQuality,Testing?0:LimitFPS(),PoolMB());
    }
    bool Available(int Mode)const{
        if(Mode==0||Mode==Native)return true;
#if ARENA_DLSS
        if(NoNGX||!UDLSSLibrary::IsDLSSSupported())return false;
        const UDLSSMode Modes[]={UDLSSMode::Off,UDLSSMode::DLAA,UDLSSMode::Quality,UDLSSMode::Balanced};
        return Mode>=1&&Mode<=3&&UDLSSLibrary::IsDLSSModeSupported(Modes[Mode]);
#else
        return false;
#endif
    }
    void Select(int Step){
        if(IsLite()){StepSize(Step);return;}
        for(int I=0;I<=Native;++I){
            Requested=(Requested+Step+Native+1)%(Native+1);
            if(Available(Requested))return;
        }
        Requested=0;
    }
    void Apply(FResolution& Video,int W,int H){
        if(W<16||H<16)return;
        Size={W,H};
        const bool Low=IsLite();
        if(!Low&&!Available(Requested))Requested=0;
        Video.Mode=Low||Requested==Native?0:Requested;
        Video.Apply(Size);
        if(Low){
            Video.Label=TEXT("FXAA");
            Video.Percent=Percentage(W,H);
            Number(TEXT("r.ScreenPercentage"),Video.Percent);
        }else if(!Video.Active){
            if(Requested!=Native)Requested=0;
            constexpr float Scale[]={62.5f,72.f,85.f,100.f};
            Video.Percent=Requested==Native?100.f:Scale[Preset];
            Number(TEXT("r.ScreenPercentage"),Video.Percent);
        }
        if(auto* V=IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage")))
            Video.Percent=V->GetFloat();
        UE_LOG(LogTemp,Display,TEXT("ARENA_RESOLVED mode=%d dlss=%d label=%s scale=%.2f output=%dx%d"),
            Requested,int(Video.Active),*Video.Label,Video.Percent,W,H);
    }
    void Count(bool Active,FResolution& Video){
        if(!Active){Observed=0;Since=0;PauseSampling();return;}
        const double Now=FPlatformTime::Seconds();
        if(!Since){Since=Now;return;}
        ++Observed;
        if(Now-Since>=.5){
            LiveFPS=float(Observed/(Now-Since));Observed=0;Since=Now;
            if(!Testing&&Video.Set&&Sample(LiveFPS)){
                Video.Percent=Percentage(Size.X,Size.Y);
                Number(TEXT("r.ScreenPercentage"),Video.Percent);
                UE_LOG(LogTemp,Display,TEXT("ARENA_LITE automatic height=%d pct=%.2f"),AutoHeight,Video.Percent);
            }
        }
    }
};

// A repeatable third-person fight. Only the simulation follows a fixed script.
// The timer covers complete, consecutive engine frames including render waits.
// No frame generation, screenshots, disk writes or assumed frame rate in the sample.
struct FArenaMeter {
    static constexpr int Warmup=180, Samples=720;
    bool Run=FParse::Param(FCommandLine::Get(),TEXT("ArenaBenchmark"));
    int Frame=0,Contacts=0,Restarts=0;
    int64 Draws=0,Primitives=0;
    double Last=0,Total=0;
    Sand::FrameHistory<Samples> History;
    static constexpr auto Lane=Sand::FrameSource::Scripted;
    void Reset(Sand::Game& Game){
        Game.series=Sand::Series::Story;
        Game.requestEntry=false;
        Game.climate.random.seed=1926;
        Game.climate.forced=Sand::Climate::Clear;
        Game.restart();
        Game.a.p={-4,0,0};Game.b.p={4,0,0};
        Game.parked=Game.a.p;
    }
    int Input(Sand::Game& Game){
        if(Game.phase!=Sand::Fight){
            ++Restarts;
            Reset(Game);
        }
        const float Gap=Game.distance();
        const int Beat=Frame%160;
        int Keys=Frame%75==1?Sand::Focus:0;
        if(Gap>1.85f)Keys|=Sand::Forward;
        else if(Beat>=105&&Beat<140)Keys|=(Frame/160)%2?Sand::Right:Sand::Left;
        if(Beat<47)Keys|=Sand::Guard;
        else if(Beat<78)Keys|=(Frame/160)%2?Sand::Light:Sand::Heavy;
        else if(Beat>=140)Keys|=Sand::Back;
        return Keys;
    }
    bool Wind=false;
    bool Observe(const Sand::Game& Game,const FResolution& Video,int W,int H){
        const double Now=FPlatformTime::Seconds();
        ++Frame;
        if(Frame>Warmup){
            Draws+=GNumDrawCallsRHI[0];
            Primitives+=GNumPrimitivesDrawnRHI[0];
            Contacts+=int(Game.contacts!=0);
            const double Ms=(Now-Last)*1000.;
            History.frame(Lane,Ms);Total+=Ms;
        }
        Last=Now;
        if(Frame!=Warmup+Samples)return false;
        const auto S=History.frames(Lane);
        const bool Valid=S.count==Samples&&Total>0&&W>0&&H>0&&Game.playerView&&Game.field;
        const FString Report=FString::Printf(TEXT("ARENA_PERF frames=%d width=%d height=%d elapsed_ms=%.3f fps=%.2f low1=%.2f p50_ms=%.3f p95_ms=%.3f p99_ms=%.3f worst_ms=%.3f over50=%d contacts=%d resets=%d wind=%d dlss=%d pct=%.2f method=\"%s\" gpu=\"%s\""),
            int(S.count),W,H,Total,Valid?1000.*Samples/Total:0.,S.lowFps,S.p50,S.p95,S.p99,S.worst,int(S.hitches),
            Contacts,Restarts,int(Wind),int(Video.Active),Video.Percent,*Video.Label,*FPlatformMisc::GetPrimaryGPUBrand());
        UE_LOG(LogTemp,Display,TEXT("ARENA_LOAD draws=%lld primitives=%lld peak_mb=%llu"),
            Draws/Samples,Primitives/Samples,uint64(FPlatformMemory::GetStats().PeakUsedPhysical>>20));
        UE_LOG(LogTemp,Display,TEXT("%s"),*Report);
        const bool Saved=Valid&&FFileHelper::SaveStringToFile(Report+LINE_TERMINATOR,*(FPaths::ProjectSavedDir()/TEXT("ArenaBenchmark.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        FPlatformMisc::RequestExitWithStatus(false,Saved?0:4);
        return true;
    }
};

// The HUD registers the rows it actually painted, in navigation order.
// Pointer and keyboard actions use the same rows, including on letterboxed displays.
struct FArenaPanel {
    using T=Sand::CameraTuning;
    using K=T::Value;
    enum class View { None, Root, Options, Guide, Leaving };
    enum class Task {
        Resume, SaveRun, Options, Guide, Leave, Return, Accept, Quality, Scale, Cap, Sync, Audio, Sky, Metrics, Defaults,
        Link, FlipX, FlipY, AimX, AimY, Tracking, Master, Score, Effects, Movie
    };
    static constexpr float TrackStart=321.f,TrackEnd=547.f,NumberStart=570.f;
    static bool Slider(Task What){return What>=Task::AimX&&What<=Task::Movie;}
    static K Channel(Task What){return static_cast<K>(int(What)-int(Task::AimX));}
    struct Row { Task Id; Folio::Area Box; float Left=0; };
    Row Rows[10]{};
    Folio::Area Tabs[3]{};
    int Count=0,Tab=0;
    View Drawn=View::None;
    Task Focus=Task::Resume;
    T::Editor Edit;
    bool Settings=false,Dragging=false;
    float LastX=-1,LastY=-1,X=0,Y=0;
    void SelectTab(int Index){
        Tab=(Index+3)%3;
        Focus=Tab==0?Task::Quality:Tab==1?Task::AimX:Task::Master;
        Dragging=false;
        Edit={};LastX=LastY=-1;
    }
    View Current(bool Pause,bool Help,bool Confirm)const{
        if(Confirm)return View::Leaving;
        if(Help)return View::Guide;
        return !Pause?View::None:Settings?View::Options:View::Root;
    }
    void Begin(View Page){
        Count=0;
        if(Page==Drawn)return;
        LastX=LastY=-1;
        Edit={};Dragging=false;
        if(Page==View::Options)SelectTab(Tab);
        else if(Page==View::Leaving||Page==View::Guide)Focus=Task::Return;
        else if(Drawn==View::Options)Focus=Task::Options;
        else if(Drawn==View::Guide)Focus=Task::Guide;
        else if(Drawn==View::Leaving)Focus=Task::Leave;
        else Focus=Task::Resume;
        Drawn=Page;
    }
    bool Add(Task Id,Folio::Area Box,float Left=0){
        check(Count<int(UE_ARRAY_COUNT(Rows)));
        Rows[Count++]={Id,Box,Left};
        return Focus==Id;
    }
    void Move(int Step){
        for(int I=0;I<Count;++I)if(Rows[I].Id==Focus){
            Focus=Rows[(I+Step+Count)%Count].Id;
            return;
        }
    }
    float Fraction()const{return (X-TrackStart)/(TrackEnd-TrackStart);}
    int Pointer(float RawX,float RawY,int W,int H,bool Click){
        const float S=FMath::Min(W/1440.f,H/810.f);
        if(S<=0)return 0;
        X=(RawX-(W-1440*S)*.5f)/S;
        Y=(RawY-(H-810*S)*.5f)/S;
        const bool Moved=LastX>=0&&(LastX!=X||LastY!=Y);
        LastX=X;LastY=Y;
        if(Dragging||(!Moved&&!Click)||(!Click&&Edit.active))return 0;
        if(Click&&Drawn==View::Options){
            for(int I=0;I<3;++I)if(Tabs[I].contains(X,Y)){
                SelectTab(I);
                return 0;
            }
            Edit={};
        }
        for(int I=0;I<Count;++I){
            const auto& Item=Rows[I];
            if(!Item.Box.contains(X,Y))continue;
            Focus=Item.Id;
            if(!Click)return 0;
            if(Slider(Focus)){
                if(X>=NumberStart)return 1;
                if(X>=TrackStart-10.f&&X<=TrackEnd+10.f)Dragging=true;
                return 0;
            }
            return Item.Left>0&&X<Item.Left?-1:1;
        }
        return 0;
    }
    void Close(){*this=FArenaPanel{};}
};

// Opt in to an unattended input replay. It uses the real player controller,
// a synthetic pointer location only for offscreen rendering, and no save writes.
struct FArenaPauseProbe {
    bool LowCheck=FParse::Param(FCommandLine::Get(),TEXT("ArenaLiteTest"));
    int FullSeats=0;
    bool HadStrands=false;
    int Frame=(LowCheck||FParse::Param(FCommandLine::Get(),TEXT("ArenaPauseTest")))&&
        FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))&&
        FParse::Param(FCommandLine::Get(),TEXT("unattended"))?0:-1;
    float X=-1,Y=-1,Time=0;
    int Gold=0,Checks=0,Failures=0,Mode=0;
    bool RTX=false;
    FString Failed;
    void Test(bool OK){
        ++Checks;
        if(!OK){++Failures;Failed+=FString::Printf(TEXT("_%d"),Frame);}
    }
    static void Capture(const TCHAR* Name){
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("CP02%s.png"),Name),false,false);
    }
};

#include "PrivatePortraits.inl"
#include "PrivateLobby.inl"
#include "PrivateCast.inl"
#include "TrainingSession.inl"
#include "TrialScene.inl"
#if !UE_BUILD_SHIPPING
#include "PrivateCheck.inl"
#endif
#include "ArenaTake.inl"
#include "RunJournal.inl"
struct FArenaRuntime
{
    FArenaTake Dailies;
    FPrivateLobby Lounge;
    FTrainingSession Practice;
    FTrialScene TrialScene;
    TUniquePtr<FPrivateCast> MatchCast,Primed;
#if !UE_BUILD_SHIPPING
    FPrivateCheck RoomTest;
#endif
    FArenaPanel Panel;
    FArenaPauseProbe Probe;
    FArenaMeter Meter;
    FFallingWeapon EdgeA,EdgeB;
    Sand::DirectionLive Blade;
    Sand::ImpactAcoustics Impacts;
    Sand::ImpactCadence Cadence;
    FPerformer Hero, Rival;
    FFighterFace HeroFace,FoeFace;
    TWeakObjectPtr<USkeletalMeshComponent> PoseSources[2];
    FCourtPerformance HeroPerformance,OtherPerformance;
    FTeamPerformers Team;
    FFootTrips Trips;
    FPoleHookView PoleHook;
#if !UE_BUILD_SHIPPING
    const bool TestTrips=FParse::Param(FCommandLine::Get(),TEXT("ArenaFootTripCheck"))||
        FParse::Param(FCommandLine::Get(),TEXT("ArenaRivalTripCheck"));
#else
    static constexpr bool TestTrips=false;
#endif
    unsigned GearScene=0;
    void RetireGear(){
        for(auto& Edge:Steel)Edge.Reset();
        Hero.ResetGearView();
        Rival.ResetGearView();
        for(auto& Soldier:Team.Member)Soldier.ResetGearView();
        EdgeA.Live.cut();
        EdgeB.Live.cut();
        GearScene=0;
    }
    void ResolveGear(FFallingWeapon& Edge,FPerformer& OwnerCast,FPerformer& TargetCast,
                     Sand::Fighter& Wielder,Sand::Fighter& Victim){
        using Surface=Sand::ImpactRoute::Surface;
        auto& Tool=Wielder.gear;
        auto& Guard=Victim.gear;
        const auto GearHit=Edge.Live.takeGear(Blade.poseTick,Tool.weaponId,Guard.shieldId);
        if(!GearHit.touch.valid()||GearHit.bout!=Duel.boutId||
            GearHit.owner!=Tool.owner||GearHit.victim!=Guard.owner)return;
        const auto Result=Tool.strike(Guard,GearHit);
        if(!Result.accepted)return;
        Wielder.applyGearDamage();
        Victim.applyGearDamage();
        const unsigned Serial=static_cast<unsigned>(Blade.poseTick);
        OwnerCast.WeaponView.Contact(Tool.bout,Tool.weaponId,Serial,Result,
            Edge.Live.gearWorldVelocity,Edge.Live.gearWorldNormal);
        TargetCast.ShieldView.Contact(Guard.bout,Guard.shieldId,Serial,Result,0.f);
        Impacts.panels.set(Duel,Victim,GearHit.material==Sand::GearStress::Material::Metal?
                          Surface::Metal:Surface::Wood,Result);
        FGuardSurface::Resolve(Impacts.panels,Duel,Victim,TargetCast,GearHit.touch.point);
#if !UE_BUILD_SHIPPING
        if(FractureCheck){
            const auto Facing=Impacts.panels.get(Sand::ImpactRoute::owner(Duel,Victim),Duel.boutId,Victim.touchSerial);
            UE_LOG(LogTemp,Display,TEXT("ARENA_GUARD_SURFACE serial=%u fitted=%d material=%d at=%.3f,%.3f,%.3f"),
                Victim.touchSerial,int(Facing.fitted),int(Facing.surface),Facing.point.x,Facing.point.y,Facing.point.z);
        }
        if(FractureCheck && &Wielder==&Duel.a)Fracture.Watch(GearHit,Result);
#endif
        if(Result.weaponBroke||Result.shieldBroke){Edge.Live.cut();Edge.Sweep.reset();}
    }
    FRaisedBridge Bridge;
    FRollingStones Gravel;
    FArenaTracks Tracks;
    int LastSlot=-1;
    Sand::Mesh Flight;
    FSlingFlight SlingDisplay;
    Sand::Cordage::Snare Snare;
    Sand::Footing::Terrain Terrain;
    Sand::V Standards[172]{};
    FGroundContact Footwork[2];
#if WITH_EDITOR
    TUniquePtr<FMotionLab> Lab;
#endif
    FFrontRow FrontRow;
    FGallery Gallery;
    FForumDetail Forum;
    FArenaShade Shade;
    FAfterglow FX;
    FWarHorse Steed,ChallengerSteed;
    FHorseCoat Coat,ChallengerCoat;
    FFieldCamera Director;
    Sand::LastBlow Closing;
    Sand::VictoryLens LastView;
    TArray<TWeakObjectPtr<UPrimitiveComponent>> InsertMatte;
    void ClearInsert(APlayerController* Owner){
        for(auto Component:InsertMatte)Owner->HiddenPrimitiveComponents.Remove(Component);
        InsertMatte.Reset();
    }
    void ClearSight(APlayerController* Owner,UPrimitiveComponent* Piece){
        if(!Piece)return;
        const TWeakObjectPtr<UPrimitiveComponent> Component(Piece);
        if(!Owner->HiddenPrimitiveComponents.Contains(Component)){
            Owner->HiddenPrimitiveComponents.Add(Component);
            InsertMatte.Add(Component);
        }
        for(USceneComponent* Child:Piece->GetAttachChildren())
            if(auto* Part=Cast<UPrimitiveComponent>(Child))ClearSight(Owner,Part);
    }
    Sand::DefeatScene Loss;
    FWestGate Passage;
    FSquall Weather;
    FResolution Video;
    FArenaGraphics Graphics;
    Sand::Spectacle Spectators;
    Sand::Mesh Petals;
    bool ShowDebug=false;
    int PortableFrame=FParse::Param(FCommandLine::Get(),TEXT("ArenaPortableCheck"))&&
        FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))?0:-1;
    Sand::Game Duel;
    Sand::RivalRhythm Rhythm;
    Sand::Mesh Characters;
    Sand::Mesh LoosePatch;
    Sand::ContactDrops Drops;
    Sand::ImpactFlow Flow;
    Sand::WoundJet Jets;
    Sand::BloodPrint Prints;
    FArcTransfer ArcTransfer;
    FSteelPrint Steel[FPrivateCast::Count]{};
    Sand::BleedTrace Trace;
    FCuirassContact Cuirass;
    FSkinImpact SkinImpact;
    unsigned TraceBout=0;
    float Entrance=0,Slow=0;
    TArray<FVector> Points,Normals;
    TArray<FColor> Colors;
    TArray<int32> Indices;
    TArray<uint8> FoleyBytes;
    Sand::ArenaMix Mixer;
    FArmoryScene Store;
    Sand::BossEntrance Boss;
    Sand::Intermission Pages;
    const char* PageShown=nullptr;
    Sand::DuelVitals Vitals;
    Sand::StoryEpilogue Curtain;
    FInterludeStage Tale;
    Sand::BoutResult Outcome;
    FStoryEpilogueScene Ending;
    FStoryEpilogueAudio EndingAudio;
    FPerformer EndingMinwoo;
    FVector FallenFocus=FVector::ZeroVector;
    unsigned FallenBout=0;
    Sand::StoryEpilogue::LastMotion LastFall;
    bool ShowEpilogue=false;
#if !UE_BUILD_SHIPPING
#include "VaultCheck.inl"
    const bool NoonCheck=VaultCheck||FParse::Param(FCommandLine::Get(),TEXT("ArenaNoonCheck"));
    int NoonFrame=0;
#else
    static constexpr bool NoonCheck=false;
#endif
    Sand::Shop::Visit Visit;
    float ReturnFade=0;
    float VictorySpan() const {
#if !UE_BUILD_SHIPPING
        // Keep the live camera on the full collapse. The accelerated shop
        // transition otherwise skips the end of the technical capture.
        if(StandEncore||Technical)return 2.65f;
        if(Verify||NoonCheck||Reel||InputTest||TeamTest||Meter.Run||Probe.Frame>=0)return .85f;
#endif
        return Closing.owns(Duel)?Closing.span:2.65f;
    }
    bool InArmory() const {
        return !Title&&Duel.phase==Sand::Reward&&Duel.wait>VictorySpan()&&!Arrival.active();
    }
    TWeakObjectPtr<UAudioComponent> Output;
    bool Transition=false;

    bool Title=true, Paused=false, Muted=false, Help=false, Confirm=false, LeaveResult=false;
    Sand::Prologue Story;
    Sand::StoryEntrance Arrival;
    FContractSet Chamber;
#include "StoryCamera.inl"
#include "SoundStage.inl"
    TSharedPtr<const FCompositeFont> BookFace;
    Folio::Link Hover=Folio::Link::NoneHere;
    static constexpr Folio::Area TitleSettings{258,699,152,46};
    bool OverSettings=false;
    Folio::StartBook StartMenu;
    bool PlayFilm=false,OpenRoom=false,CanContinue=false;
    FString SaveLabel;
    Folio::Page Menu() const {
        using Page=Folio::Page;
        const bool Busy=Story.active()||((Arrival.active()||Curtain.active()||Boss.active()||Pages.active())&&!Paused)||Verify||Reel||InputTest||TeamTest;
        const auto Base=Folio::menu(Busy,Title,Paused,Help,Confirm);
        if(Busy||Base!=Page::Outside||Duel.wait<=.85f||Closing.playing(Duel)||
           Loss.playing(Duel)||(ShowEpilogue&&(Closing.owns(Duel)||Loss.owns(Duel))))return Base;
        if(Duel.phase==Sand::Champion)return Page::Crown;
        if(Duel.phase==Sand::Defeat)return Page::Defeat;
        return Base;
    }
    int BlockedButtons=0;
    void EnterDuel(int Held){
        Title=Paused=false;
        Intro=1.5f;Transition=true;Entrance=(Duel.playerView||InputTest)?0.f:2.35f;
        Duel.prev=Held;
    }
    uint64 Best[6]={};
    static constexpr Folio::Area TrialChoice[]={{1046,378,612,64},{1046,453,612,64},{1046,528,612,64}};
    int TrialOver=0,TrialHover=-1;
    unsigned TrialBout=0;
    bool ChoosingTrial()const{
        return InArmory()&&!Verify&&!InputTest&&!Reel&&!TeamTest&&!NoonCheck&&!Meter.Run&&Probe.Frame<0&&Duel.trialOffer()>=0;
    }
#if !UE_BUILD_SHIPPING
    bool TrialReview=FParse::Param(FCommandLine::Get(),TEXT("ArenaTrialsTest"));
    int TrialFrame=0,TrialChecks=0;
    void TrialShow(){
        const int Event=(TrialFrame-1)/58,Part=(TrialFrame-1)%58;
        if(TrialFrame==1){Title=Paused=Help=Confirm=false;Entrance=ReturnFade=Intro=0;}
        if(Event>=5){
            UE_LOG(LogTemp,Display,TEXT("TRIALS_END choices=%d"),TrialChecks);
            FPlatformMisc::RequestExitWithStatus(false,TrialChecks==5?0:4);return;
        }
        if(Part==0){
            constexpr int Rounds[]={1,3,6,8,11};
            Duel.series=Sand::Series::Infinite;Duel.field=Duel.playerView=true;
            Duel.level=Rounds[Event];Duel.round();Duel.b.finish(Sand::Condition::Incapacitated);
            Duel.tick(.01f,0);Duel.wait=3.f;
            Visit.begin(Duel,0);
        }
        if(Part==20||Part==50)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/
            FString::Printf(TEXT("MP53-Trial-%d-%d.png"),Event,Part),false,false);
        if(Part==48&&Duel.trials.answered&&Duel.trialOffer()<0){
            ++TrialChecks;
            UE_LOG(LogTemp,Display,TEXT("TRIALS event=%d next=%d gold=%d"),Event,Duel.trials.pending,Duel.purse.gold);
        }
    }
#else
    static constexpr bool TrialReview=false;
#endif
    Sand::CameraTuning Tune;
    int RecordIndex()const{return 2*int(Duel.series)+int(Duel.veteran);}
    float Clock=0, Intro=0,FrameStep=1.f/60;
    // Keep the title interactive while the close-up streams its skin maps.
    // Only the 3D image fades in. No blocking flush or delay on the controls.
    float PortraitAge=0,PortraitFade=0;
    int PortraitFrames=0;
    TArray<TWeakObjectPtr<UTexture>> PortraitMaps;
    void OpenPortrait(USkeletalMeshComponent* Body,float Dt){
        if(!Body||PortraitFade>=1.f)return;
        if(PortraitFrames++==0&&!Graphics.IsLite()){
            Body->PrestreamTextures(4.f,true);
            TArray<UTexture*> Maps;
            Body->GetUsedTextures(Maps,GetCachedScalabilityCVars().MaterialQualityLevel);
            for(auto* Map:Maps)if(Map)PortraitMaps.Add(Map);
        }
        PortraitAge+=FMath::Min(Dt,.05f);
        bool Ready=true;
        for(auto& Map:PortraitMaps)if(Map.IsValid()&&!Map->IsFullyStreamedIn()){Ready=false;break;}
        if(PortraitFade>0.f||(Ready&&PortraitFrames>=12&&PortraitAge>=.23f)||PortraitAge>=1.35f){
            PortraitFade=FMath::Min(1.f,PortraitFade+FMath::Min(Dt,.05f)*2.65f);
            if(PortraitFade>=1.f)PortraitMaps.Reset();
        }
    }
    FString Record[6]={FPaths::ProjectSavedDir()/TEXT("ArenaRecord.txt"),
                       FPaths::ProjectSavedDir()/TEXT("ArenaVeteran.txt"),
                       FPaths::ProjectSavedDir()/TEXT("StoryRecord.txt"),
                       FPaths::ProjectSavedDir()/TEXT("StoryVeteran.txt"),
                       FPaths::ProjectSavedDir()/TEXT("EndlessRecord.txt"),
                       FPaths::ProjectSavedDir()/TEXT("EndlessVeteran.txt")};

#if !UE_BUILD_SHIPPING
#include "TeamCheck.inl"
#include "ReplayCheck.inl"
    bool Reel=FParse::Param(FCommandLine::Get(),TEXT("ArenaReel"));
    TArray<uint8> Soundtrack;
    int ReelKeys(){
        using namespace Sand;
        ++CheckFrame;
        if(CheckFrame==118){Title=false;Entrance=2.35f;Intro=1.5f;Transition=true;}
        return Entrance>0||Title?0:FReplayCheck::ReelKeys(Duel);
    }
    void Capture(){
        if(CheckFrame<46)return;
        FString Dir=FPaths::ProjectSavedDir()/TEXT("Reel");
        if(CheckFrame==46)IFileManager::Get().MakeDirectory(*Dir,true);
        FString File=Dir/FString::Printf(TEXT("%05d.png"),CheckFrame-46);
        if(!Replay.Request(File,CheckFrame-46,Duel,CheckFrame,true))return;
    }
    void CaptureSound(){
        if(CheckFrame<46||Replay.Done||Replay.Shots!=CheckFrame-45)return;
        const FString Dir=FPaths::ProjectSavedDir()/TEXT("Reel");
        // Preserve the legacy 24 kHz mono film format, but downsample the
        // same 1,600 stereo frames the live game would have played.
        int16 Stereo[1024],Mono[800];
        int Written=0;
        for(int Left=1600;Left>0;Left-=512){
            const int N=FMath::Min(Left,512);
            Mixer.render(Stereo,N,Duel.cheer,Title,Duel.phase,Paused,Muted);
            MixVoices(Stereo,N);
            for(int J=0;J<N*2;J+=4)
                Mono[Written++]=int16((int32(Stereo[J])+Stereo[J+1]+Stereo[J+2]+Stereo[J+3])/4);
        }
        Soundtrack.Append(reinterpret_cast<const uint8*>(Mono),sizeof(Mono));
        if(Duel.phase!=Sand::Fight&&Duel.wait>2.6f){
            if(!InArmory()||!Replay.Complete(Duel,true,CheckFrame)){
                Replay.Fail("reel_outcome",Duel,CheckFrame,true);
                return;
            }
            const FString ReelPath=Dir/TEXT("Soundtrack.pcm");
            if(Soundtrack.Num()!=Replay.Shots*1600||!FFileHelper::SaveArrayToFile(Soundtrack,*ReelPath)||
                IFileManager::Get().FileSize(*ReelPath)!=Soundtrack.Num())Replay.Fail("soundtrack",Duel,CheckFrame,true);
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
        if(N==32||N==227)Spectators.applaud(G.a.p,CrowdWave::Reach::Local);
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
    // Isolated mono analysis in TechnicalTest. Film uses the live mixer.
    Sand::ArenaAudio Recorded;
#include "TechnicalTest.inl"
#include "ArenaCards.inl"
#include "ChapterCheck.inl"
#include "RingCheck.inl"
#include "ArmoryCheck.inl"
#include "ImpactCheck.inl"
#include "ShieldCheck.inl"
#include "FootTripCheck.inl"
#include "FractureCheck.inl"
#include "SurfaceCheck.inl"
#include "PoleCheck.inl"
#include "StandCheck.inl"
#include "SectionCheck.inl"
    bool Verify=SectionTest||TestTrips||PoleCheck||SurfaceCheck||FractureCheck||StandCheck||ShopTest||RingTest||Chapters||Cards||Technical||Tour||Injury||ImpactCheck||ShieldCheck||FParse::Param(FCommandLine::Get(),TEXT("ArenaVerify"));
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
    bool GateTest=FParse::Param(FCommandLine::Get(),TEXT("ArenaGateTest"));
    // FArenaRuntime development replay. The target is held in place between hits.
    // Inputs travel through APlayerController and the measured blade. Never synthesize a hit.
    const bool StepFilm=FParse::Param(FCommandLine::Get(),TEXT("ArenaStepFilm"));
    const bool TripFilm=TestTrips&&RivalTripCheck&&FParse::Param(FCommandLine::Get(),TEXT("ArenaTripFilm"));
    const bool ContactFilm=(PoleCheck!=SurfaceCheck)&&FParse::Param(FCommandLine::Get(),TEXT("ArenaContactFilm"));
    int ContactFrame=0;
    const TCHAR* ContactFolder()const{return PoleCheck?TEXT("PoleFilm"):TEXT("SurfaceFilm");}
    static void PhysicsShot(const TCHAR* Series,int Frame){
        const auto Dir=FPaths::ProjectSavedDir()/Series;
        if(!Frame)IFileManager::Get().MakeDirectory(*Dir,true);
        FScreenshotRequest::RequestScreenshot(Dir/FString::Printf(TEXT("Frame%05d.png"),Frame),false,false);
    }
    void FilmContact(bool Finished,FString& Pending,int CaseIndex,int Age){
        if(!ContactFilm)return;
        // The last reset is consumed by the scenario validator. Never append
        // an audio-only frame after RequestExitWithStatus.
        if(Finished){
            SaveProofAudio(ContactFolder());
            UE_LOG(LogTemp,Display,TEXT("ARENA_CONTACT_FILM frames=%d bytes=%d"),ContactFrame,ProofAudio.Num());
            return;
        }
        if(ContactFrame>=4800){FPlatformMisc::RequestExitWithStatus(false,7);return;}
        if(!Pending.IsEmpty()){
            UE_LOG(LogTemp,Display,TEXT("ARENA_CONTACT_KEY index=%d case=%d age=%d name=%s"),
                ContactFrame,CaseIndex,Age,*FPaths::GetCleanFilename(Pending));
            // UE has a single screenshot queue. Keep validating the actual
            // file on disk, with the sequential name the movie will use.
            Pending=FPaths::ProjectSavedDir()/ContactFolder()/FString::Printf(TEXT("Frame%05d.png"),ContactFrame);
        }
        PhysicsShot(ContactFolder(),ContactFrame++);
    }
    bool FootActionCheck=StepFilm||FParse::Param(FCommandLine::Get(),TEXT("ArenaFootActionCheck"));
    static constexpr int StepSpan=146;
    unsigned StepLast=0;
    int StepMask=0,StepZones=0;
    int StepCase()const{return (CheckFrame-23)/StepSpan;}
    int StepFrame()const{return (CheckFrame-23)%StepSpan;}
    template<class TPress>
    void StepKeys(TPress&& Pulse){
        Pulse(EKeys::Enter,20,2);
        if(CheckFrame<23)return;
        const int Test=StepCase(),N=StepFrame(),Start=CheckFrame-N;
        if(Test>=5){
            UE_LOG(LogTemp,Display,TEXT("ARENA_STEP_END actions=%d zones=%d"),StepMask,StepZones);
            FPlatformMisc::RequestExit(false);return;
        }
        if(!N){
            Tune.resetMouse();Duel.round();
            // Match the active frames, not the end of each skid. Wet sand
            // limits sprint speed even though it extends the eventual stop.
            constexpr float Distances[]={1.39f,7.44f,6.09f,1.39f,4.15f};
            float Gap=Distances[Test];
            if(!Test)FParse::Value(FCommandLine::Get(),TEXT("ArenaStepCrouch="),Gap);
            if(Test==3)FParse::Value(FCommandLine::Get(),TEXT("ArenaStepJump="),Gap);
            if(Test==1)FParse::Value(FCommandLine::Get(),TEXT("ArenaStepDry="),Gap);
            if(Test==2)FParse::Value(FCommandLine::Get(),TEXT("ArenaStepWet="),Gap);
            if(FParse::Param(FCommandLine::Get(),TEXT("ArenaStepMiss")))Gap+=2.6f;
            Duel.a.p={-FMath::Clamp(Gap,1.1f,12.f),0,0};Duel.b.p={0,0,0};
            Duel.a.face={1,0,0};Duel.b.face={-1,0,0};
            Duel.yaw=Duel.elevation=Duel.orbit=0;Duel.think=90;
            Duel.b.hp=Duel.b.maxHp=600;Duel.b.armor=.35f;Duel.b.root=30;
            Duel.climate.forced=Test==2?Sand::Climate::Storm:Sand::Climate::Clear;
            Duel.climate.season(Duel.level);Duel.climate.water=Test==2?1.f:0.f;
            Duel.travel=Duel.drift={};Director.Fresh=true;Intro=0;StepLast=0;
        }
        auto Key=[&](const FKey& K,int At,int Hold){Pulse(K,Start+At,Hold);};
        if(!Test){
            Key(EKeys::C,12,94);Key(EKeys::F,26,10);Key(EKeys::LeftMouseButton,61,8);
        }else if(Test<=2){
            Key(EKeys::W,8,64);Key(EKeys::LeftControl,68,41);
            Key(EKeys::LeftMouseButton,69,5);
        }else if(Test==3){
            Key(EKeys::SpaceBar,35,10);Key(EKeys::LeftMouseButton,36,6);
        }else{
            Key(EKeys::W,14,80);Key(EKeys::LeftMouseButton,31,13);
        }
    }
    void StepObserve(FVector& Eye,FVector& Aim,float& Lens){
        if(CheckFrame<23||StepCase()>=5||!Hero.Skin||!Hero.Pose)return;
        const auto& Player=Duel.a;
        const auto& Ground=Hero.Pose->GroundResult;
        const auto& Stance=Player.posture.pose;
        const int Test=StepCase(),N=StepFrame();
        FReactionProbe::Observe(Rival,Duel.b,Test,N,FrameStep,StepSub);
        const FVector Root=Hero.Skin->GetComponentLocation();
        auto Bone=[&](const FName& Name){return Hero.Skin->GetSocketLocation(Name)-Root;};
        const FVector L=Bone(TEXT("foot_l")),R=Bone(TEXT("foot_r")),H=Bone(TEXT("pelvis"));
        UE_LOG(LogTemp,Display,TEXT("ARENA_STEP c=%d f=%d x=%.4f speed=%.3f air=%d slide=%d duck=%.3f low=%.3f lift=%.3f loads=%.2f,%.2f pelvis=%.1f legs=%.1f,%.1f,%.1f,%.1f heels=%.2f,%.2f toes=%.2f,%.2f cut=%d swing=%.3f block=%d scrape=%d"),
            Test,N,Player.p.x,Player.speed,int(Player.posture.airborne()),int(Player.sliding()),
            Stance.duck,Stance.slide,Player.posture.height,Ground.Load[0],Ground.Load[1],H.Z,L.X,L.Z,R.X,R.Z,
            Ground.Heel[0].Z,Ground.Heel[1].Z,Ground.ToeBox[0].Z,Ground.ToeBox[1].Z,
            int(Player.cut),float(Player.swing),int(Player.block),Player.posture.abrasions);
        if(Hero.Sword&&Hero.Shield){
            const auto Held=FFallingWeapon::Attachment(Hero.Sword);
            Sand::FallingBlade::Frame Model;
            Sand::MeasuredStrike::handShape(Model,Hero.Kit,Sand::BladeMount::mace(Hero.Equipment,Hero.Style),
                Player.gear.weaponBroken);
            const auto Tip=Held.origin+Held.z*Model.blade.b.z;
            if(Test<3&&N>=55&&N<120){
                auto Read=[&](FName Name){return FRollingStones::Metric(Hero.Skin->GetSocketLocation(Name))-Player.p;};
                const auto T=Read(TEXT("thigh_r")),K=Read(TEXT("calf_r")),A=Read(TEXT("foot_r"));
                const auto U=Read(TEXT("upperarm_r")),E=Read(TEXT("lowerarm_r")),W=Read(TEXT("hand_r"));
                const auto P=Held.origin-Player.p;
                UE_LOG(LogTemp,Display,TEXT("ARENA_THIGH c=%d f=%d thigh=%.5f,%.5f,%.5f k=%.5f,%.5f,%.5f foot=%.5f,%.5f,%.5f upper=%.5f,%.5f,%.5f elbow=%.5f,%.5f,%.5f wrist=%.5f,%.5f,%.5f grip=%.5f,%.5f,%.5f axis=%.5f,%.5f,%.5f"),
                    Test,N,T.x,T.y,T.z,K.x,K.y,K.z,A.x,A.y,A.z,U.x,U.y,U.z,E.x,E.y,E.z,W.x,W.y,W.z,P.x,P.y,P.z,Held.z.x,Held.z.y,Held.z.z);
            }
            if(Test<3&&N>=55&&N<110){
                const Sand::Segment Edge{Held.origin+Held.z*Model.blade.a.z,Tip,Model.blade.radius};
                auto Joint=[&](const FName& Name){return FRollingStones::Metric(Hero.Skin->GetSocketLocation(Name))-Player.p;};
                const auto Upper=Joint(TEXT("upperarm_r")),Elbow=Joint(TEXT("lowerarm_r")),Wrist=Joint(TEXT("hand_r"));
                auto Clearance=[&](bool Right){
                    const auto Knee=Hero.Skin->GetSocketLocation(Right?TEXT("calf_r"):TEXT("calf_l"));
                    const auto Ankle=Hero.Skin->GetSocketLocation(Right?TEXT("foot_r"):TEXT("foot_l"));
                    const Sand::Segment Shin{FRollingStones::Metric(Knee),FRollingStones::Metric(Ankle),.065f};
                    const auto Dist=Sand::closest(Edge,Shin);
                    const auto Palm=Sand::closest({Held.origin,Held.origin,0},Shin);
                    const auto Guard=Sand::closest({Held.origin,Edge.a,0},Shin);
                    const auto A=Shin.a-Player.p,B=Shin.b-Player.p,P=Held.origin-Player.p;
                    const auto Base=Edge.a-Player.p;
                    UE_LOG(LogTemp,Display,TEXT("ARENA_KNEE c=%d f=%d right=%d k=%.5f,%.5f,%.5f foot=%.5f,%.5f,%.5f grip=%.5f,%.5f,%.5f start=%.5f,%.5f,%.5f axis=%.5f,%.5f,%.5f u=%.4f v=%.4f hand_cm=%.3f handle_cm=%.3f upper=%.5f,%.5f,%.5f elbow=%.5f,%.5f,%.5f wrist=%.5f,%.5f,%.5f"),
                        Test,N,int(Right),A.x,A.y,A.z,B.x,B.y,B.z,P.x,P.y,P.z,Base.x,Base.y,Base.z,
                        Held.z.x,Held.z.y,Held.z.z,Dist.u,Dist.v,100.f*(sqrtf(Palm.dist2)-Shin.radius),
                        100.f*(sqrtf(Guard.dist2)-Shin.radius),Upper.x,Upper.y,Upper.z,Elbow.x,Elbow.y,Elbow.z,Wrist.x,Wrist.y,Wrist.z);
                    return 100.f*(sqrtf(Dist.dist2)-Edge.radius-Shin.radius);
                };
                UE_LOG(LogTemp,Display,TEXT("ARENA_SELF_EDGE c=%d f=%d left_cm=%.3f right_cm=%.3f"),
                    Test,N,Clearance(false),Clearance(true));
            }
            double Rim=999.;
            const auto Board=Hero.Shield->GetComponentTransform();
            for(const FVector& Loc:Hero.GroundShield.Hull)
                Rim=FMath::Min(Rim,Board.TransformPosition(Loc).Z-Player.p.z*100.);
            UE_LOG(LogTemp,Display,TEXT("ARENA_STEP_EDGE c=%d f=%d hand=%.3f,%.3f,%.3f tip=%.3f,%.3f,%.3f lower=%.3f rim=%.2f active=%d grounded=%d"),
                Test,N,Held.origin.x,Held.origin.y,Held.origin.z,Tip.x,Tip.y,Tip.z,
                Tip.z-Model.blade.radius-Player.p.z,Rim,int(Player.edgeDriven&&!Player.edgeClosed&&Player.swing>0),
                int(EdgeA.Live.grounded()));
        }
        if(Player.swing>0)StepMask|=1<<Test;
        const bool Fresh=StepLast!=Duel.b.touchSerial;
        if(Fresh){
            StepLast=Duel.b.touchSerial;
            const auto& Touch=Duel.b.touch(StepLast);
            if(Touch.measured.valid()&&!Touch.measured.shield&&
               ((Test<3&&Touch.zone==Sand::Leg)||(Test==3&&Touch.zone==Sand::Head)))StepZones|=1<<Test;
            UE_LOG(LogTemp,Display,TEXT("ARENA_STEP_HIT c=%d f=%d serial=%u measured=%d zone=%d bone=%d shield=%d height=%.3f"),
                Test,N,StepLast,int(Touch.measured.valid()),Touch.zone,Touch.measured.bone,int(Touch.measured.shield),Touch.measured.point.z);
        }
        if(StepLast){
            const auto& Touch=Duel.b.touch(StepLast);
            const auto At=Touch.measured.point;
            int Active=0;
            float Spread=0;
            for(const auto& Drop:Flow.arcs){
                if(Drop.owner!=Duel.b.slot+1||!(Drop.width>0&&Drop.age>=0))continue;
                ++Active;
                Spread=FMath::Max(Spread,(Drop.point(Drop.age)-At).len());
            }
            UE_LOG(LogTemp,Display,TEXT("ARENA_STEP_RESPONSE c=%d f=%d slot=%d zone=%d right=%d guarded=%d action=%d load=%.4f depth=%.4f plate=%.3f slow=%.3f flash=%.4f events=%u emission=%u drops=%d reach_cm=%.3f landed=%u"),
                Test,N,Duel.b.slot,Touch.zone,int(Touch.right),int(Touch.guarded),Touch.action,Touch.load,Touch.depth,
                Touch.protection,Duel.b.slow,Duel.b.flash,Flow.events,Flow.emitted,Active,100.f*Spread,Flow.landed);
        }
        const bool Slide=Test==1||Test==2;
        const bool Observe=Slide?(N>=62&&N<=110&&N%6==2):
            !Test?(N==8||N==31||N==60||N==71||N==79||N==86||N==99||N==124):
            (N>=20&&N<=100&&N%10==0);
        const FVector Focus=WorldPoint(Player.p)+FVector(58,0,Test==3?125.:88.);
        if(!FParse::Param(FCommandLine::Get(),TEXT("ArenaStepPOV"))){
            const double Side=FParse::Param(FCommandLine::Get(),TEXT("ArenaStepGrip"))?1.:-1.;
            Aim=Focus;Eye=Aim+FVector(-94,Side*506,30);Lens=56;
        }
        if(StepFilm){
            PhysicsShot(TEXT("StepFilm"),CheckFrame-23);
        }else if(StepSub){
            if(Fresh)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/
                FString::Printf(TEXT("FootAct%d_%03d_half.png"),Test,N),false,false);
        }else if(Observe||Fresh||(FParse::Param(FCommandLine::Get(),TEXT("ArenaStepDetail"))&&StepLast&&
                 (N%2==0)&&Duel.b.flash>0))FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/
            FString::Printf(TEXT("FootAct%d_%03d.png"),Test,N),false,false);
    }
    bool DirectionTest=FootActionCheck||FParse::Param(FCommandLine::Get(),TEXT("ArenaDirectionTest"));
    bool InputTest=GateTest||ViewTest||DirectionTest||FParse::Param(FCommandLine::Get(),TEXT("ArenaInputTest"));
    int DirectionFailures=0;
    // The input sequence is expressed in 60 Hz key times. In the high-rate
    // pass advance poses twice but never repeat the press, reset or release.
    const bool Step120=FootActionCheck&&!StepFilm&&FParse::Param(FCommandLine::Get(),TEXT("ArenaStep120"));
    int StepSub=0;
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
        if(FootActionCheck){StepKeys(Pulse);return;}
        if(DirectionTest){
            Pulse(EKeys::Enter,20);
            if(CheckFrame==23){
                Tune.resetMouse();
                Duel.a.p={-.69f,0,0};Duel.b.p={.69f,0,0};
                Duel.a.face={1,0,0};Duel.b.face={-1,0,0};
                Duel.yaw=.2f;Duel.orbit=0;Duel.think=120;
                Duel.b.block=false;Duel.b.hp=Duel.b.maxHp=600;Duel.b.armor=.4f;
                Duel.travel=Duel.drift={};Director.Fresh=true;Intro=0;
            }
            // The first two strokes face a raised guard. For the following
            // sequence the same opponent lowers it. Both use real socket sweeps.
            if(CheckFrame>=23){
                Duel.scriptedOpponent=true;
                Duel.b.block=CheckFrame<194;
                Duel.b.parry=0;
            }
            Pulse(EKeys::MiddleMouseButton,26);Pulse(EKeys::Q,35);
            Pulse(EKeys::MiddleMouseButton,40,44);Pulse(EKeys::LeftMouseButton,52,16);
            Pulse(EKeys::V,121);Pulse(EKeys::LeftMouseButton,134,16);
            Pulse(EKeys::LeftMouseButton,218,16);Pulse(EKeys::LeftMouseButton,284,16);
            Pulse(EKeys::RightMouseButton,354,14);
            if(CheckFrame==430){
                if(!Duel.hits||Duel.hits>5||Duel.a.swingSerial!=5)++DirectionFailures;
                UE_LOG(LogTemp,Display,TEXT("ARENA_DIRECTION_END swings=%u hits=%d failures=%d"),
                    Duel.a.swingSerial,Duel.hits,DirectionFailures);
                FPlatformMisc::RequestExitWithStatus(false,DirectionFailures?5:0);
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
        Pulse(EKeys::Down,118);Pulse(EKeys::Enter,121);Pulse(EKeys::M,125);
        Pulse(EKeys::Tab,128);Pulse(EKeys::Enter,131);Pulse(EKeys::Four,134);Pulse(EKeys::Enter,137);
        Pulse(EKeys::Escape,143);Pulse(EKeys::P,147);
        if(CheckFrame==37||CheckFrame==137){
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/
                FString::Printf(TEXT("Controls%d.png"),CheckFrame),false,false);
        }
        if(CheckFrame==141){
            UE_LOG(LogTemp,Display,TEXT("ARENA_INPUT paused=%d mute=%d sens=%.3g focused=%d zone=%d hits=%d pos=%.2f veteran=%d"),
                int(Paused),int(Muted),double(Tune.x)/100.,int(Duel.focused),Duel.a.target,Duel.hits,Duel.a.p.x,int(Duel.veteran));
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
            Replay.Request(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Arena%02d.png"),Id),Id,G,CheckFrame,false);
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
        // Verify submits deterministic purchases directly. Still let the
        // room animate before recording it, including after the champion.
        if(InArmory()){
            Visit.advance(G,1.f/60,0);
            if(Visit.age<.45f)return 0;
        }
        if(G.phase==Reward && G.wait>1){
            if(G.level==1)Snap(3);
            if(G.level==5)Snap(6);
        }
        if(G.phase==Champion && G.wait>1){
            Snap(5);
        }
        if(G.phase==Defeat && G.wait>1){
            Snap(7);
        }
        if(LastShot==7 && G.level==1 && G.phase==Fight){
            Snap(8);
            if(!Replay.Complete(G,false,CheckFrame))Replay.Fail("verify_outcome",G,CheckFrame,false);
            return 0;
        }
        if(G.phase==Fight&&G.level==5&&G.elapsed>1)Snap(4);
        return FReplayCheck::VerifyKeys(G);
    }
#else
    static constexpr bool Step120=false;
    static constexpr bool Verify=false,PoleCheck=false,SurfaceCheck=false,FractureCheck=false,InputTest=false,Reel=false,ViewTest=false,GateTest=false,Technical=false,TeamTest=false,ShopTest=false,DirectionTest=false;
#endif
    void WeatherStep(int Step){
        auto& Sky=Duel.climate;
        Sky.forced=(Sky.forced+1+Step+4)%4-1;
        Sky.sky=FMath::Max(0,Sky.forced);
        Sky.next=15;
    }
    float GameGain()const{return Muted?0.f:Tune.master*.01f;}
    float MovieGain()const{return GameGain()*.32f*Tune.dialogue*.01f;}
    void ApplySound(){
        Mixer.bed.channels(Tune.score,Tune.foley);
        if(Output.IsValid()&&!Story.active())Output->SetVolumeMultiplier(GameGain());
    }
    void SoundToggle(){
        Muted=!Muted;
        ApplySound();
        Graphics.Save(Tune,Muted);
    }
    void PanelInput(APlayerController* PC,int W,int H){
        using Task=FArenaPanel::Task;
        using View=FArenaPanel::View;
        const auto Press=[&](const FKey& Key){return PC->WasInputKeyJustPressed(Key);};
        const bool Click=Press(EKeys::LeftMouseButton);
        int Side=0;
        float X=0,Y=0;
        if(Probe.Frame>=0){
            if(Probe.X>=0){
                const float S=FMath::Min(W/1440.f,H/810.f);
                Side=Panel.Pointer((W-1440*S)*.5f+Probe.X*S,(H-810*S)*.5f+Probe.Y*S,W,H,Click);
            }
        }else if(PC->GetMousePosition(X,Y))Side=Panel.Pointer(X,Y,W,H,Click);

        auto Resume=[&](){
            Paused=Help=Confirm=LeaveResult=false;
            Duel.prev=0;
            Panel.Close();
        };
        auto Back=[&](){
            if(Confirm&&LeaveResult){Resume();return;}
            if(Confirm)Confirm=false;
            else if(Help)Help=false;
            else if(Panel.Settings){Panel.Settings=false;if(Title)Paused=false;}
            else Resume();
            if(Title&&!Paused)Panel.Close();
        };
        auto SaveInput=[&](){ApplySound();Graphics.Save(Tune,Muted);};
        using T=Sand::CameraTuning;
        using K=T::Value;
        auto& Edit=Panel.Edit;
        const bool Shift=PC->IsInputKeyDown(EKeys::LeftShift)||PC->IsInputKeyDown(EKeys::RightShift);
        const bool Escape=Press(EKeys::Escape)||Press(EKeys::P);
        if(Panel.Dragging){
            const K Key=Panel.Channel(Panel.Focus);
            if(!Escape&&(Click||PC->IsInputKeyDown(EKeys::LeftMouseButton))){
                Tune.set(Key,T::position(Key,Panel.Fraction()));
                ApplySound();
            }else{
                Panel.Dragging=false;
                SaveInput();
            }
            return;
        }
        if(Edit.active){
            if(Escape){Edit={};return;}
            if(Press(EKeys::Enter)){
                if(Edit.commit(Tune))SaveInput();
                return;
            }
            if(Press(EKeys::BackSpace))Edit.erase();
            if(Press(EKeys::Delete)){Edit.selected=true;Edit.erase();}
            if(Press(EKeys::A)&&(PC->IsInputKeyDown(EKeys::LeftControl)||PC->IsInputKeyDown(EKeys::RightControl)))
                Edit.selected=true;
            static const FKey MainKeys[]={EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,
                EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
            static const FKey NumberPad[]={EKeys::NumPadZero,EKeys::NumPadOne,EKeys::NumPadTwo,EKeys::NumPadThree,
                EKeys::NumPadFour,EKeys::NumPadFive,EKeys::NumPadSix,EKeys::NumPadSeven,EKeys::NumPadEight,EKeys::NumPadNine};
            for(int I=0;I<10;++I)if(Press(MainKeys[I])||Press(NumberPad[I]))Edit.append(char('0'+I));
            if(Press(EKeys::Decimal)||Press(EKeys::Period)||Press(EKeys::Comma))Edit.append('.');
            return;
        }
        if(Escape){Back();return;}
        if(Panel.Drawn==View::Options){
            if(Press(EKeys::Tab)){Panel.SelectTab(Panel.Tab+(Shift?-1:1));return;}
            if(Panel.Tab&&(Press(EKeys::R)||(Panel.Focus==Task::Defaults&&(Side||Press(EKeys::Enter))))){
                if(Panel.Tab==1)Tune.resetMouse();
                else{Tune.resetSound();Muted=false;}
                SaveInput();return;
            }
        }
        if(Press(EKeys::M)){SoundToggle();return;}
        if(Press(EKeys::F1)&&!Confirm){
            Help=!Help;
            if(!Help&&Title&&!Paused)Panel.Close();
            return;
        }
        if(Press(EKeys::T)&&Paused&&Panel.Drawn==View::Root){Confirm=true;return;}
        const int Nav=int(Press(EKeys::Down)||Press(EKeys::MouseScrollDown))
                     -int(Press(EKeys::Up)||Press(EKeys::MouseScrollUp));
        const int Arrow=int(Press(EKeys::Right))-int(Press(EKeys::Left));
        if(Nav){Panel.Move(Nav);return;}
        if(Arrow&&Panel.Drawn==View::Leaving){Panel.Move(Arrow);return;}
        if(Panel.Drawn==View::Options&&Panel.Slider(Panel.Focus)){
            const K Key=Panel.Channel(Panel.Focus);
            if(Side||Press(EKeys::Enter)){Edit.begin(Key,Tune);return;}
            if(Press(EKeys::Home))Tune.set(Key,T::low(Key));
            else if(Press(EKeys::End))Tune.set(Key,T::high(Key));
            else if(Arrow)Tune.set(Key,Tune.read(Key)+Arrow*(Shift?10:1));
            else return;
            SaveInput();return;
        }
        if(!Side&&!Press(EKeys::Enter)&&!(Arrow&&Panel.Drawn==View::Options&&Panel.Focus!=Task::Return))return;
        const int Step=Side?Side:Arrow?Arrow:1;
        switch(Panel.Focus){
        case Task::Defaults:return;
        case Task::Resume: Resume();return;
        case Task::SaveRun: SaveProgress(true);return;
        case Task::Options: Panel.Settings=true;return;
        case Task::Guide: Help=true;return;
        case Task::Leave: Confirm=true;return;
        case Task::Return: Back();return;
        case Task::Accept:
            if(!Confirm)return;
            if(Title){PC->ConsoleCommand(TEXT("quit"));return;}
            if(Arrival.active())Arrival.finish(Duel);
            Store.Close();
            Visit={};ReturnFade=Entrance=Slow=Intro=0;
            Ending.Close();Curtain=Sand::StoryEpilogue{};Boss=Sand::BossEntrance{};Pages=Sand::Intermission{};
            Duel.restart();Director.Fresh=true;Transition=true;Title=true;StartMenu.flip(false);
            Resume();return;
        case Task::Quality:
            Graphics.StepQuality(Step);
            if(Video.Active&&!Graphics.IsLite())Graphics.Requested=FArenaGraphics::Preferred(Graphics.Preset);
            Graphics.ApplyQuality();
            Gallery.Actors.SetReduced(Graphics.IsLite());
            Forum.Apply(Graphics.IsLite());
            // Pausing also stops the next pose update. Swap cards and strands
            // immediately so the frozen preview reflects the selected preset.
            if(IsValid(Hero.Skin)){
                Hero.FitHair(Graphics.IsLite());
                if(Hero.Hair&&Director.First&&Duel.field&&!Title)Hero.Hair->SetVisibility(false,false);
            }
            if(!Graphics.IsLite()&&Shade.Part)Shade.Part->SetVisibility(false);
            Graphics.Apply(Video,W,H);
            break;
        case Task::Scale: Graphics.Select(Step);Graphics.Apply(Video,W,H);break;
        case Task::Cap: Graphics.StepLimit(Step);Graphics.Limit();break;
        case Task::Audio: SoundToggle();return;
        case Task::Sync: Graphics.VSync=!Graphics.VSync;Graphics.Limit();break;
        case Task::Link: Tune.link(!Tune.linked);break;
        case Task::FlipX: Tune.flipX=!Tune.flipX;break;
        case Task::FlipY: Tune.flipY=!Tune.flipY;break;
        case Task::AimX: case Task::AimY: case Task::Tracking:
        case Task::Master: case Task::Score: case Task::Effects: case Task::Movie:return;
        case Task::Sky: WeatherStep(Step);return;
        case Task::Metrics: ShowDebug=!ShowDebug;return;
        }
        Graphics.Save(Tune,Muted);
    }
    // -ArenaPauseTest -RenderOffscreen -unattended. Use the HUD's real row
    // bounds instead of a second list of screen coordinates in the driver.
    void ReplayPanel(APlayerController* PC){
        using Task=FArenaPanel::Task;
        using View=FArenaPanel::View;
        const int Frame=++Probe.Frame;
        Probe.X=-1;
        auto Pulse=[&](const FKey& Key,int At,int Duration=2){
            if(Frame!=At&&Frame!=At+Duration)return;
            const bool Down=Frame==At;
            PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
                Key,Down?IE_Pressed:IE_Released,Down?1.f:0.f,false,FPlatformTime::Cycles64()));
        };
        auto Pick=[&](Task Id,int At,bool Minus=false,int Duration=2){
            Pulse(EKeys::LeftMouseButton,At,Duration);
            if(Frame!=At&&Frame!=At+1)return;
            for(int I=0;I<Panel.Count;++I)if(Panel.Rows[I].Id==Id){
                const auto& Row=Panel.Rows[I];
                Probe.X=Row.Box.x+(Minus?-.4f:.4f)*Row.Box.w;
                Probe.Y=Row.Box.y;
                return;
            }
            if(Frame==At)Probe.Test(false);
        };
        if(Frame==12){
            // Use a unique standalone fixture, never the player's preferences.
            FArenaGraphics SavedState;
            SavedState.PlayIni=FConfigCacheIni::NormalizeConfigIniPath(FPaths::ConvertRelativePathToFull(
                FPaths::ProjectSavedDir()/(TEXT("Tuning-")+FGuid::NewGuid().ToString()+TEXT(".ini"))));
            const FString Legacy=TEXT("[BBAEBIUS.Play]\nSensitivity=4\nLookX100=-7\nVolume=340\n");
            const bool Written=FFileHelper::SaveStringToFile(Legacy,*SavedState.PlayIni,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
            Probe.Test(Written&&SavedState.PlayIni!=GGameUserSettingsIni);
            if(Written&&GConfig&&SavedState.PlayIni!=GGameUserSettingsIni){
                Sand::CameraTuning Example;
                bool Silent=false;
                GConfig->LoadFile(SavedState.PlayIni);
                SavedState.Restore(Example,Silent);
                Probe.Test(Example.x==400&&Example.y==400&&Example.master==100);
                Example.x=237;Example.y=609;Example.linked=false;Example.flipY=true;
                Example.tracking=63;Example.master=42;Example.score=36;Example.foley=51;Example.dialogue=32;
                SavedState.SaveInput=SavedState.Persistent=true;
                SavedState.VSync=true;SavedState.CapIndex=1;
                SavedState.Preset=FArenaGraphics::Lite;
                SavedState.LiteSize=2;SavedState.LiteLimit=0;
                SavedState.Save(Example,true);
                GConfig->UnloadFile(SavedState.PlayIni);
                GConfig->LoadFile(SavedState.PlayIni);
                FArenaGraphics Reloaded;
                Reloaded.PlayIni=SavedState.PlayIni;
                Sand::CameraTuning Copy;
                Reloaded.Restore(Copy,Silent);
                Probe.Test(Reloaded.IsLite()&&Reloaded.LiteSize==2&&Reloaded.LimitFPS()==60);
                Probe.Test(Silent&&Reloaded.VSync&&Reloaded.CapIndex==1&&Copy.x==237&&Copy.y==609&&
                    !Copy.linked&&Copy.flipY&&Copy.tracking==63&&Copy.master==42&&Copy.score==36&&Copy.foley==51&&Copy.dialogue==32);
                GConfig->UnloadFile(SavedState.PlayIni);
            }
        }
        if(Frame==55)Probe.Capture(TEXT("Fight"));
        Pulse(EKeys::Escape,65);
        if(Frame==74){
            Probe.Test(Paused&&Panel.Drawn==View::Root&&Panel.Focus==Task::Resume);
            Probe.Time=Duel.roundTime;Probe.Gold=Duel.purse.gold;
            Probe.RTX=Video.Active;Probe.Mode=Graphics.Requested;
            Probe.Capture(TEXT("Pause"));
        }
        Pulse(EKeys::Down,78);Pulse(EKeys::Enter,83);
        if(Frame==92){
            Probe.Test(Panel.Drawn==View::Options&&Panel.Focus==Task::Quality);
            Probe.FullSeats=Gallery.Actors.Population;
            Probe.HadStrands=Hero.Strands;
            Probe.Capture(TEXT("Settings"));
        }
        Pulse(EKeys::Left,96);
        if(Frame==101)Probe.Test(Graphics.Preset==FArenaGraphics::Fast);
        if(Probe.LowCheck){
            Pulse(EKeys::Left,104);
            if(Frame==119){
                Probe.Test(Graphics.IsLite()&&Graphics.LimitFPS()==30&&Graphics.LiteSize==1);
                Probe.Test(!Video.Active&&Video.Label==TEXT("FXAA")&&!Hero.Strands);
                Probe.Test(Gallery.Actors.Population==Probe.FullSeats&&Gallery.Actors.InFront>0&&
                    Gallery.Actors.InFront<Probe.FullSeats/6);
                Probe.Test(FMath::IsNearlyEqual(Video.Percent,Graphics.Percentage(Graphics.Size.X,Graphics.Size.Y),.01f));
                Probe.Capture(TEXT("Lite"));
            }
            Pick(Task::Scale,124,true);Pick(Task::Cap,132);
            if(Frame==139)Probe.Test(Graphics.LiteSize==0&&Graphics.LimitFPS()==60);
            Pick(Task::Quality,142);
            if(Frame==158){
                Probe.Test(Graphics.Preset==FArenaGraphics::Fast&&Graphics.LimitFPS()==120);
                Probe.Test(Gallery.Actors.InFront==Probe.FullSeats&&Video.Label!=TEXT("FXAA"));
                Probe.Test(Probe.RTX==Video.Active&&Probe.HadStrands==Hero.Strands);
                Probe.Test(Duel.purse.gold==Probe.Gold&&Duel.roundTime==Probe.Time);
            }
            Pick(Task::Quality,164,true);
            if(Frame==174)Probe.Test(Graphics.IsLite()&&Graphics.LiteSize==0&&Graphics.LimitFPS()==60);
            Pulse(EKeys::Escape,178);Pulse(EKeys::Escape,188);
            if(Frame==220){
                Probe.Test(!Paused&&!Title&&Duel.roundTime>Probe.Time);
                Probe.Capture(TEXT("LiteFight"));
            }
            if(Frame==240){
                UE_LOG(LogTemp,Display,TEXT("ARENA_LOW_CHECK checks=%d failures=%d failed=%s"),
                    Probe.Checks,Probe.Failures,Probe.Failed.IsEmpty()?TEXT("none"):*Probe.Failed);
                FPlatformMisc::RequestExitWithStatus(false,Probe.Failures?5:0);
            }
            return;
        }
        Pulse(EKeys::Right,104);
        if(Frame==110)Probe.Test(Graphics.Preset==FArenaGraphics::Balanced);
        Pick(Task::Cap,113,true);
        if(Frame==119)Probe.Test(Graphics.CapIndex==1);
        Pulse(EKeys::M,122);
        if(Frame==134)Probe.Test(Muted&&Tune.x==300);
        Pulse(EKeys::M,136);
        Pick(Task::Scale,139);
        if(Frame==142)Probe.Test(Graphics.Requested!=Probe.Mode);
        if(Probe.RTX)Pick(Task::Scale,143);
        if(Frame==146)Probe.Test(!Video.Active&&Graphics.Requested==FArenaGraphics::Native&&Video.Percent==100.f);
        if(Probe.RTX)Pick(Task::Scale,147,true);
        Pick(Task::Scale,151,true);
        if(Frame==156)Probe.Test(Graphics.Requested==Probe.Mode&&Video.Active==Probe.RTX);
        Pulse(EKeys::Tab,159);
        if(Frame==164)Probe.Test(Panel.Tab==1&&Panel.Focus==Task::AimX);
        Pick(Task::AimX,166);
        Pulse(EKeys::Two,170);Pulse(EKeys::Period,174);Pulse(EKeys::Three,178);Pulse(EKeys::NumPadSeven,182);
        if(Frame==185)Probe.Test(Panel.Edit.active&&Tune.x==300);
        Pulse(EKeys::Enter,186);
        if(Frame==190)Probe.Test(!Panel.Edit.active&&Tune.x==237&&Tune.y==237);
        Pick(Task::Link,192);
        Pick(Task::FlipY,196);
        if(Frame==199)Probe.Test(!Tune.linked&&Tune.flipY);
        auto Drag=[&](Task What,int At,float Target){
            Pulse(EKeys::LeftMouseButton,At,7);
            if(Frame<At||Frame>At+8)return;
            for(int I=0;I<Panel.Count;++I)if(Panel.Rows[I].Id==What){
                const float Portion=Frame<=At+1?.14f:Target;
                Probe.X=Panel.TrackStart+Portion*(Panel.TrackEnd-Panel.TrackStart);
                Probe.Y=Panel.Rows[I].Box.y+(Frame<=At+1?0.f:133.f);
                return;
            }
            if(Frame==At)Probe.Test(false);
        };
        Drag(Task::AimY,201,.60f);
        if(Frame==211)Probe.Test(Tune.y==600&&Tune.x==237&&!Panel.Dragging);
        Pulse(EKeys::Left,212);
        Pulse(EKeys::LeftShift,216,6);Pulse(EKeys::Right,218);
        if(Frame==224){
            Probe.Test(Tune.y==609&&Tune.x==237&&Tune.look(1,2,false).pitch>0);
            Probe.Capture(TEXT("Mouse"));
        }
        Pulse(EKeys::Enter,226);Pulse(EKeys::BackSpace,230);Pulse(EKeys::Enter,234);
        if(Frame==238)Probe.Test(Panel.Edit.active&&Panel.Edit.invalid&&Tune.y==609);
        Pulse(EKeys::Escape,239);
        if(Frame==243)Probe.Test(!Panel.Edit.active&&Tune.y==609&&Paused);
        Pulse(EKeys::R,245);
        if(Frame==249)Probe.Test(Tune.x==300&&Tune.y==300&&Tune.linked&&!Tune.flipY);
        Pulse(EKeys::LeftMouseButton,250);
        if(Frame==250||Frame==251){Probe.X=Panel.Tabs[2].x;Probe.Y=Panel.Tabs[2].y;}
        if(Frame==254)Probe.Test(Panel.Tab==2&&Panel.Focus==Task::Master);
        Drag(Task::Master,255,.36f);
        Drag(Task::Score,266,.67f);
        if(Frame==277){
            // Score ownership mutes the legacy oscillator, not the music slider.
            Probe.Test(Tune.master==36&&Tune.score==67&&FMath::IsNearlyEqual(Track.music,.67f,1.e-6f)&&
                       FMath::IsNearlyEqual(Mixer.bed.music,Track.ownsMusic()?0.f:.67f,1.e-6f)&&
                       FMath::IsNearlyEqual(GameGain(),.36f,1.e-6f));
            Probe.Capture(TEXT("Audio"));
        }
        Pick(Task::Audio,280);
        if(Frame==284)Probe.Test(Muted&&GameGain()==0.f&&MovieGain()==0.f);
        Pick(Task::Defaults,285);
        if(Frame==289)Probe.Test(!Muted&&Tune.master==100&&Tune.score==100&&GameGain()==1.f);
        Pulse(EKeys::Tab,291);
        if(Frame==296)Probe.Test(Panel.Tab==0&&Panel.Focus==Task::Quality);
        Pulse(EKeys::Escape,302);
        Pick(Task::Guide,308);
        if(Frame==315){
            Probe.Test(Panel.Drawn==View::Guide&&Help);
            Probe.Capture(TEXT("Guide"));
        }
        Pulse(EKeys::Enter,319);
        Pick(Task::Leave,326);
        if(Frame==333){
            Probe.Test(Panel.Drawn==View::Leaving&&Panel.Focus==Task::Return);
            Probe.Capture(TEXT("Confirm"));
        }
        Pulse(EKeys::Enter,336);
        Pulse(EKeys::LeftMouseButton,339);
        if(Frame==339||Frame==340){Probe.X=1190;Probe.Y=590;}
        if(Frame==342){
            Probe.Test(Panel.Drawn==View::Root&&!Confirm&&Paused&&!Title);
            Probe.Test(!Muted&&Duel.roundTime==Probe.Time&&Duel.purse.gold==Probe.Gold);
        }
        Pick(Task::Resume,344,false,10);
        if(Frame==350)Probe.Test(!Paused&&!Title&&Duel.roundTime>Probe.Time&&
            !(Duel.prev&Sand::Light)&&(BlockedButtons&Sand::Light));
        if(Frame==360)Probe.Test(!(BlockedButtons&Sand::Light));
        Pulse(EKeys::P,364);Pulse(EKeys::T,370);
        Pick(Task::Accept,378);
        if(Frame==385)Probe.Test(Title&&!Paused&&!Confirm&&Duel.wins()==0);
        Pulse(EKeys::F10,388);
        if(Frame==392)Probe.Test(Title&&Paused&&Panel.Drawn==View::Options);
        Pulse(EKeys::Escape,394);
        if(Frame==401){
            Probe.Test(Title&&!Confirm&&!Help);
            Meter.Reset(Duel);Title=false;
            Probe.Test(Arrival.begin(Duel));
        }
        Pulse(EKeys::Escape,413);
        if(Frame==420){
            Probe.Test(Paused&&Arrival.active()&&Panel.Drawn==View::Root);
            Probe.Time=Arrival.age();
            Probe.Capture(TEXT("Court"));
        }
        Pulse(EKeys::Enter,425);
        if(Frame==431)Probe.Test(!Paused&&Arrival.active()&&Arrival.age()>Probe.Time);
        Pulse(EKeys::SpaceBar,435);
        if(Frame==446){
            Probe.Test(!Arrival.active()&&!Paused&&!Title);
            int W=0,H=0;PC->GetViewportSize(W,H);
            const FString Report=FString::Printf(TEXT("ARENA_PAUSE checks=%d failures=%d frames=%d width=%d height=%d dlss=%d failed=%s"),
                Probe.Checks,Probe.Failures,Frame,W,H,int(Probe.RTX),Probe.Failed.IsEmpty()?TEXT("none"):*Probe.Failed);
            UE_LOG(LogTemp,Display,TEXT("%s"),*Report);
            const bool Saved=FFileHelper::SaveStringToFile(Report+LINE_TERMINATOR,*(FPaths::ProjectSavedDir()/TEXT("ArenaPauseTest.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
            FPlatformMisc::RequestExitWithStatus(false,Saved&&!Probe.Failures?0:5);
        }
    }
#include "RunResume.inl"
#if !UE_BUILD_SHIPPING
#include "RunCheck.inl"
    bool LostFocus()const{return !JournalPass&&!FApp::HasFocus();}
#else
    bool LostFocus()const{return !FApp::HasFocus();}
#endif
    void Play(APlayerController* PC,float Dt){
#if !UE_BUILD_SHIPPING
        if(TrialReview){++TrialFrame;TrialShow();}
        if(InputTest){
            Dt=Step120?1.f/120:1.f/60;
            StepSub=Step120&&CheckFrame&&StepSub==0?1:0;
            if(!StepSub)TestController(PC);
        }
        if(TeamTest&&!Arrival.active()){Dt=1.f/60;TeamInput(PC);}
#endif
#if !UE_BUILD_SHIPPING
        if(VaultCheck){Dt=1.f/30;VisitCheck(++NoonFrame);}
        else if(NoonCheck){
            Dt=1.f/30;
            const int N=++NoonFrame;
            auto Round=[&](int Bout){
                Title=Paused=false;Intro=Entrance=ReturnFade=0;
                Boss=Sand::BossEntrance{};Curtain=Sand::StoryEpilogue{};Ending.Close();
                Duel.level=Bout;Duel.round();Director.Fresh=true;
            };
            if(N==1)Round(2);
            if(N==47)Probe.Capture(TEXT("Boss"));
            if(N==66){
                UE_LOG(LogTemp,Display,TEXT("CP03_BOSS active=%d clock=%f"),int(Boss.active()),Duel.roundTime);
                Round(1);
                Duel.b.finish(Sand::Condition::Incapacitated);
            }
            if(N==110){
                UE_LOG(LogTemp,Display,TEXT("CP03_SHOP room=%d catalog=%d lodging=%d"),int(InArmory()&&Store.Room),int(Visit.catalog),int(Visit.lodging));
                Visit.position={-1.63f,0,0};Visit.blend=Visit.reach=1;Visit.stage=Sand::Shop::Visit::Inspect;
                Visit.display=Visit.wanted=Sand::Armorer::Spear;
            }
            if(N==132)Probe.Capture(TEXT("Goods"));
            if(N==148){
                Visit.stage=Sand::Shop::Visit::Explore;Visit.sold=true;Visit.position={-2.95f,.84f,0};Visit.next(Sand::Shop::Visit::Recline);
            }
            if(N==164)Probe.Capture(TEXT("Bed"));
            if(N==190){Round(4);Duel.a.finish(Sand::Condition::Immediate);}
            if(N==267){
                UE_LOG(LogTemp,Display,TEXT("CP03_DEFEAT film=%d won=%d line=%d tracked=%d"),int(Curtain.active()),int(Curtain.won),int(Curtain.subtitle()!=nullptr),int(FallenBout==Duel.boutId));
                Probe.Capture(TEXT("Defeat"));
            }
            if(N==285){Round(Sand::NoonLength);Duel.b.finish(Sand::Condition::Incapacitated);}
            if(N==365){
                UE_LOG(LogTemp,Display,TEXT("CP03_END film=%d won=%d actor=%d"),int(Curtain.active()),int(Curtain.won),int(Ending.Lead!=nullptr));
                Probe.Capture(TEXT("Ending"));
            }
            if(N==388){Curtain.time=10.4;}
            if(N==412)Probe.Capture(TEXT("Supper"));
            if(N==432){Curtain.time=14.;}
            if(N==453)Probe.Capture(TEXT("Plea"));
            if(N==477){Curtain.time=21.48;}
            if(N==488){
                UE_LOG(LogTemp,Display,TEXT("CP03_EXIT film=%d closed=%d phase=%d"),int(Curtain.active()),int(!Ending.Set&&!Ending.Lead),Duel.phase);
                FPlatformMisc::RequestExitWithStatus(false,0);
            }
        }
#endif
        if(Probe.Frame>=0)ReplayPanel(PC);
        using Link=Folio::Link;
        const auto Page=Menu();
        Hover=Link::NoneHere;
        OverSettings=false;
        if(Page!=Folio::Page::Outside){
            int32 ViewW=0,ViewH=0;
            float Mx=0,My=0;
            PC->GetViewportSize(ViewW,ViewH);
            if(PC->GetMousePosition(Mx,My)){
                Hover=Folio::hit(Page,Mx,My,ViewW,ViewH);
                const float Scale=FMath::Min(ViewW/1440.f,ViewH/810.f);
                if(Page==Folio::Page::Front&&Hover!=Link::Exit)Hover=Link::NoneHere;
                if(Page==Folio::Page::Front&&Scale>0)
                    OverSettings=TitleSettings.contains((Mx-(ViewW-1440*Scale)*.5f)/Scale,(My-(ViewH-810*Scale)*.5f)/Scale);
            }
        }
        const Link Click=PC->WasInputKeyJustPressed(EKeys::LeftMouseButton)?Hover:Link::NoneHere;
        auto Press=[&](const FKey& Key){
            if(PC->WasInputKeyJustPressed(Key))return true;
            switch(Click){
                case Link::InfiniteMode:return Key==EKeys::Two||Key==EKeys::Enter;
                case Link::ClassicMode:return Key==EKeys::Three||Key==EKeys::Enter;
                case Link::Exit:case Link::Cancel:return Key==EKeys::Escape;
                case Link::Resume:return Key==EKeys::Enter;
                case Link::Home:return Key==EKeys::T;
                default:return false;
            }
        };
        int Keys=Dailies.Active()?0:ReadButtons(PC);
        // Handle the title pages before the legacy keyboard-only verification route.
        using Start=Folio::StartBook;
        const bool UserTitle=Title&&!Paused&&!Confirm&&!Help&&!Verify&&!InputTest&&!TeamTest&&
            !Reel&&!Meter.Run&&Probe.Frame<0&&!Dailies.Active()&&!Practice.Reviewing;
        bool Learn=Press(EKeys::Five);
        if(UserTitle){
            StartMenu.point(Lounge.MouseX,Lounge.MouseY,CanContinue,PC->WasInputKeyJustPressed(EKeys::LeftMouseButton));
            if(Press(EKeys::Down)||Press(EKeys::Up)||Press(EKeys::Right)||Press(EKeys::Left))
                StartMenu.move(Press(EKeys::Down)||Press(EKeys::Right)?1:-1,CanContinue);
            auto Chosen=StartMenu.action(PC->WasInputKeyJustPressed(EKeys::LeftMouseButton),PC->WasInputKeyJustPressed(EKeys::Enter),CanContinue);
            if((StartMenu.open||StartMenu.loading||StartMenu.choosing)&&(PC->WasInputKeyJustPressed(EKeys::Escape)||Press(EKeys::BackSpace)))Chosen=Start::Back;
            if(StartMenu.choosing){
                if(Press(EKeys::One))Chosen=Start::Easy;
                if(Press(EKeys::Two))Chosen=Start::Normal;
                if(Press(EKeys::Three))Chosen=Start::Hard;
            }else if(!StartMenu.loading){
                if(Press(EKeys::One)&&StartMenu.open)Chosen=Start::Story;
                if(Press(EKeys::Two))Chosen=Start::Infinite;
                if(Press(EKeys::Three))Chosen=Start::Classic;
            }
            if(Chosen!=Start::Nothing)BlockedButtons=Keys;
            if(Chosen==Start::NewRun||Chosen==Start::Back){StartMenu.flip(Chosen==Start::NewRun||StartMenu.choosing);return;}
            if(Chosen==Start::ContinueSave&&CanContinue){
                if(Journal.Has(0)&&Journal.Has(1)){
                    StartMenu.flip(false);StartMenu.loading=true;StartMenu.selected=Journal.Latest();
                }else RestoreRun(Journal.Latest(),Keys);
                return;
            }
            if(Chosen==Start::Manual||Chosen==Start::Automatic){
                RestoreRun(Chosen==Start::Manual?0:1,Keys);return;
            }
            if(Chosen==Start::Multiplayer){OpenRoom=true;return;}
            if(Chosen==Start::Training)Learn=true;
            if(Chosen==Start::Story){StartMenu.pickDifficulty();return;}
            if(Chosen>=Start::Easy&&Chosen<=Start::Hard){
                Duel.difficulty=Chosen==Start::Hard?Sand::StoryDifficulty::Hard:
                    Chosen==Start::Easy?Sand::StoryDifficulty::Easy:Sand::StoryDifficulty::Normal;
                StartMenu.flip(false);
                Duel.selectSeries(Sand::Series::Story);
                Practice.Start(*this,Keys,true);
                return;
            }
            if(Chosen==Start::Infinite||Chosen==Start::Classic){
                Duel.selectSeries(Chosen==Start::Infinite?Sand::Series::Infinite:Sand::Series::Classic);
                StartMenu.flip(false);EnterDuel(Keys);
                return;
            }
        }
        bool EndPractice=Practice.Course.active&&(Press(EKeys::Escape)||Press(EKeys::P)||
            ((Practice.Complete()||Practice.Course.atRack())&&Press(EKeys::Enter)));
#if !UE_BUILD_SHIPPING
        if(Practice.Reviewing){
            EndPractice=Practice.TestExit(Duel);Learn=Practice.Frame==20;
        }
#endif
        const bool ToFilm=Practice.BeforeStory&&(Press(EKeys::SpaceBar)||(Practice.Complete()&&Press(EKeys::Enter)));
        if(EndPractice||ToFilm){
            Practice.End(*this,Keys);
            if(ToFilm){StartMenu.flip(false);PlayFilm=true;}
            return;
        }
        if(Title&&!Paused&&!Confirm&&!Help&&Learn&&!Verify&&!InputTest&&!TeamTest&&!Reel&&!Meter.Run&&Probe.Frame<0){
            Practice.Start(*this,Keys);return;
        }
        int32 OutputW=0,OutputH=0;
        PC->GetViewportSize(OutputW,OutputH);
        const bool Quick=!Meter.Run&&!Panel.Edit.active&&!Panel.Dragging;
        if(!Title&&Quick&&Press(EKeys::F9)&&LocalSession()&&!Practice.Course.active){SaveProgress(true);return;}
        const bool NextMode=Press(EKeys::F5)&&Quick;
        if(NextMode)Graphics.Select(1);
        if(!Video.Set||NextMode||Graphics.Size!=FIntPoint(OutputW,OutputH)){
            Graphics.Apply(Video,OutputW,OutputH);
            if(NextMode)Graphics.Save(Tune,Muted);
        }
        if(Quick&&Press(EKeys::F6))WeatherStep(1);
        if(Quick&&Press(EKeys::F3))ShowDebug=!ShowDebug;
        if(Panel.Count&&Panel.Drawn==Panel.Current(Paused,Help,Confirm)){
            Duel.clearAudioEvents();
            BlockedButtons=Keys;
            PanelInput(PC,OutputW,OutputH);
            return;
        }
        if(Title&&!Paused&&!Confirm&&!Help&&(Press(EKeys::F10)||(OverSettings&&Press(EKeys::LeftMouseButton)))){
            BlockedButtons=Keys;Panel.Settings=true;Paused=true;return;
        }
        if(!Title&&!Verify&&!Meter.Run&&!Reel&&Probe.Frame<0&&Duel.extendedStory){
            if(Outcome.bout!=Duel.boutId){
                Outcome.reset(Duel.boutId);ShowEpilogue=false;
                if(Boss.bout!=Duel.boutId)Boss.live=false;
                Pages.cancel();
            }
            if(!Paused&&!Arrival.active()&&!Story.active()){
                const auto Start=Outcome.take(Duel);
                if(Start.started())ShowEpilogue=Start.grandmother||Start.phase==Sand::Champion;
                if(ShowEpilogue&&!Closing.playing(Duel)&&!Loss.playing(Duel)&&Curtain.begin(Duel,PC->IsInputKeyDown(EKeys::SpaceBar)))ShowEpilogue=false;
                // A page of the story comes before the rival's own entrance.
                bool Turn=!NoonCheck&&!Dailies.Active();
#if !UE_BUILD_SHIPPING
                Turn|=Dailies.Active()&&FParse::Param(FCommandLine::Get(),TEXT("ArenaPages"));
#endif
                if(Turn&&!Curtain.active()&&!Boss.active())Pages.begin(Duel);
                if(!Pages.active()&&Duel.a.hp>0&&Duel.b.hp>0)Boss.present(Duel);
            }
            if((Curtain.active()||Boss.active()||Pages.active())&&!Paused){
                BlockedButtons=Keys;Duel.clearAudioEvents();
                if(Press(EKeys::M))SoundToggle();
                if(Press(EKeys::Escape)||Press(EKeys::P)||(!NoonCheck&&!Dailies.Active()&&LostFocus())){
                    Paused=true;return;
                }
                Clock+=Dt;
                const bool Skip=Press(EKeys::SpaceBar);
                if(Curtain.active()){
                    Curtain.advance(Duel,Dt,Skip||PC->IsInputKeyDown(EKeys::SpaceBar),false);
                    if(!Curtain.active()){Ending.Close();Director.Fresh=true;Duel.prev=Keys;}
                }else if(Pages.active()){
                    Pages.advance(Dt,Skip);
                    if(!Pages.active()){
                        Track.voices.stop();Director.Fresh=true;Intro=0;Duel.prev=Keys;
                        // The rival enters on this very frame, or the bare match flashes up.
                        if(Duel.a.hp>0&&Duel.b.hp>0)Boss.present(Duel);
                    }
                }else{
                    Boss.advance(Dt,Skip);
                    if(Boss.footfalls&&Mixer.ready)Mixer.play(6+3*(int(Boss.time*2)&1),3,.32f,0,.92f);
                    if(!Boss.active()){Director.Fresh=true;Intro=0;Duel.prev=Keys;}
                }
                return;
            }
        }
        if(Arrival.active()){
            // Do not forward held attacks, movement or skip to the first live frame.
            BlockedButtons=Keys;
            if(Press(EKeys::M))SoundToggle();
            if(Press(EKeys::P)||Press(EKeys::Escape))Paused=!Paused;
            // The offscreen shop check has no focused window during the
            // morning walk back to the gate. Interactive play still pauses.
            if(!ShopTest&&!TeamTest&&!NoonCheck&&Probe.Frame<0&&!Dailies.Active()&&LostFocus())Paused=true;
            if(Paused)return;
            Clock+=Dt;
            Arrival.advance(Duel,FMath::Clamp(Dt,0.f,.12f),Press(EKeys::SpaceBar));
            if(Arrival.horn)Mixer.bed.signal();
            if(Arrival.seal&&Mixer.ready)Mixer.play(31,1,.26f,0,.80f);
            if(!Arrival.active()){
                if(!Arrival.returning)Boss.bout=Duel.boutId;
                else if(!Verify)Boss.present(Duel); // The verification loop never advances rival cards.
                Director.Fresh=true;Intro=Arrival.returning?0.f:2.4f;
                Mixer.bed.callFrame=-1;
            }
            return;
        }
        BlockedButtons=Folio::blocked(Page,BlockedButtons,Keys,Sand::Light|Sand::Heavy);
        Keys&=~BlockedButtons;
        if(!Verify && !Reel && !Meter.Run){
            if(Page==Folio::Page::Defeat&&Press(EKeys::T)){
                // Share the pause menu's leave confirmation and cancel.
                BlockedButtons|=Keys;Blade.cancel();Duel.clearAudioEvents();
                Paused=Confirm=LeaveResult=true;Panel.Settings=false;Help=false;
                return;
            }
            bool ClosingMenu=Title||Paused;
            if(Title&&!Confirm&&!Help&&!InputTest&&!UserTitle){
                if(Press(EKeys::Down)||Press(EKeys::Up)){
                    using Type=Sand::Series;
                    const Type Order[]={Type::Story,Type::Infinite,Type::Classic};
                    int Selected=Duel.series==Type::Story?0:Duel.series==Type::Infinite?1:2;
                    Duel.selectSeries(Order[(Selected+(Press(EKeys::Down)?1:2))%3]);
                }
                if(Press(EKeys::One))Duel.selectSeries(Sand::Series::Story);
                if(Press(EKeys::Two))Duel.selectSeries(Sand::Series::Infinite);
                if(Press(EKeys::Three))Duel.selectSeries(Sand::Series::Classic);
            }
            if(Title && !UserTitle && !Confirm && !Help && Press(EKeys::Tab)){
                Duel.veteran=!Duel.veteran;Duel.restart();Transition=true;
            }
            if(Press(EKeys::M))SoundToggle();
            if(!Practice.Course.active&&Press(EKeys::F1)){
                Help=!Help;
                if(!Title)Paused=true;
            }
            if(Press(EKeys::Escape)||Press(EKeys::P)){
                if(Confirm)Confirm=false;
                else if(Help)Help=false;
                else if(Title)Confirm=true;
                else Paused=!Paused;
            }
            if(!Title&&!InputTest&&!TeamTest&&Probe.Frame<0&&!NoonCheck&&!Dailies.Active()&&LostFocus()&&!Practice.Course.active&&!TrialReview)Paused=true;
            if(Practice.Course.active&&!Practice.Reviewing&&LostFocus()){
                Duel.clearAudioEvents();Blade.cancel();BlockedButtons=Keys;return;
            }
            if(Title||Paused){

                if(Paused && Press(EKeys::T)){Confirm=!Confirm;Help=false;}
                if(Press(EKeys::Enter)){
                    if(Confirm){
                        if(Title){PC->ConsoleCommand(TEXT("quit"));return;}
                        Ending.Close();Curtain=Sand::StoryEpilogue{};Boss=Sand::BossEntrance{};Pages=Sand::Intermission{};
                        Duel.restart();Title=true;Paused=Confirm=false;StartMenu.flip(false);
                    }else if(Help)Help=false;
                    else{
                        if(Title)EnterDuel(Keys);
                        else{Paused=false;Duel.prev=Keys;}
                    }
                }
            }
            if(!Paused&&!Title&&!ClosingMenu){
                if(Press(EKeys::Enter))Keys|=Sand::ContinueRun;
                if(Click==Link::Again)Keys|=Sand::Restart;
            }
        }
#if !UE_BUILD_SHIPPING
        if(Verify){Dt=1.f/60;Keys=SectionTest?SectionKeys():TestTrips?TripKeys():PoleCheck?PoleKeys():SurfaceCheck?SurfaceKeys():FractureCheck?FractureKeys():StandCheck?StandKeys():ShopTest?ShopKeys():RingTest?RingKeys():Chapters?ChapterKeys():ShieldCheck?ShieldKeys():ImpactCheck?ImpactKeys():Cards?CardKeys():Technical?TrialKeys():Tour?TourKeys():Injury?InjuryKeys():TestInput();}
        if(Reel)Keys=ReelKeys();
#endif
        if(Meter.Run)Keys=Meter.Input(Duel);
        if(Dailies.Active())Keys=Dailies.Keys=Dailies.Buttons(Duel,Dt,InArmory());
        Duel.clearAudioEvents();
        if(Paused||Curtain.active()||Boss.active()||Pages.active()){Blade.cancel();return;}
        Clock+=Dt;
        if(Title){Blade.cancel();Duel.time+=Dt;return;}
        if(Entrance>0){
            if(Press(EKeys::SpaceBar)){
                Entrance=0;BlockedButtons|=Keys;return;
            }
            else{
                Entrance=FMath::Max(0.f,Entrance-Dt);
                return;
            }
        }
        float MouseX=0,MouseY=0;
        PC->GetInputMouseDelta(MouseX,MouseY);
        if(Duel.playerView&&Duel.phase==Sand::Fight){
            Director.Controls(Press(EKeys::V),(Keys&Sand::Focus)?0:
                int(Press(EKeys::MouseScrollUp))-int(Press(EKeys::MouseScrollDown)));
            Duel.firstView=Director.First;
            Duel.freeLook=PC->IsInputKeyDown(EKeys::LeftAlt)&&!Director.First;
#if !UE_BUILD_SHIPPING
            if(FractureCheck)FractureMouse(MouseX,MouseY);
            if(SurfaceCheck){MouseX=SurfaceRun.mouseX();MouseY=0;}
            if(PoleCheck)MouseX=MouseY=0;
            if(FootActionCheck)MouseX=MouseY=0;
            else if(DirectionTest){
                MouseX=MouseY=0;
                if(CheckFrame==45)MouseX=24;
                if(CheckFrame==60)MouseY=-32;
                if(CheckFrame==135)MouseX=22;
                if(CheckFrame==144)MouseX=-50;
                if(CheckFrame==221){MouseX=-15;MouseY=-23;}
                if(CheckFrame==287){MouseX=15;MouseY=-23;}
            }
            if(ViewTest){
                // ViewTest follows a fixed camera arc. Log a separate real sample below.
                if(CheckFrame==94)MouseX=1.21f/.0045f;
                if(CheckFrame==128)MouseY=-.44f/(.003f);
                if(CheckFrame==155)MouseX=-1.21f/.0045f;
            }
#endif
        }
        if(Practice.Course.active)Practice.Before(*this,Dt,Keys,MouseX,MouseY);
        if(Dailies.Active())Dailies.Drag(Duel,MouseX,MouseY);
        const auto Look=Tune.look(MouseX,MouseY,Duel.phase==Sand::Fight&&!!(Keys&Sand::Focus));
        const bool LiveBlade=(!Verify||FractureCheck||SurfaceCheck||PoleCheck)&&!Reel&&!Meter.Run&&(!InputTest||DirectionTest)&&
            !TeamTest&&!NoonCheck&&Probe.Frame<0;
        const float GestureScale=(Keys&Sand::Focus)?Tune.tracking*.01f:1.f;
        const bool Selecting=Blade.input(Duel,Keys,Dt,MouseX*GestureScale,MouseY*GestureScale,LiveBlade);
        if(!Verify && !Reel&&!Meter.Run&&Duel.phase==Sand::Fight){
            if(Selecting||FMath::Abs(MouseX)+FMath::Abs(MouseY)>.1f)Director.Manual=.17f;
            const float LookShare=Sand::chargeLook(Selecting,Duel.a.held||bool(Keys&(Sand::Light|Sand::Heavy)));
            if(LookShare>0){
                const float Yaw=Sand::lookTurn(Look.yaw*LookShare);
#if !UE_BUILD_SHIPPING
                if(ViewTest&&(CheckFrame==94||CheckFrame==128||CheckFrame==155))
                    UE_LOG(LogTemp,Display,TEXT("ARENA_TURN frame=%d raw=%.6f turn=%.6f pitch=%.6f"),CheckFrame,Look.yaw,Yaw,Look.pitch);
#endif
                Duel.rotateView(Yaw,Look.pitch*LookShare);
            }
        }
        const int Before=Duel.phase;
        const int PressedHere=Keys;
        ReturnFade=FMath::Max(0.f,ReturnFade-Dt);
        bool Leaving=false;
        // Only headless simulation fixtures can submit a selection directly.
        // All physical input, including held attacks from the killing blow,
        // goes through the same approach, dialogue and delivery sequence.
        if(Loss.playing(Duel)){
            if(Press(EKeys::SpaceBar)&&Loss.skip(Duel))ShowEpilogue=false;
            BlockedButtons|=PressedHere;
            Keys=0;
        }else if(Closing.playing(Duel)&&!InArmory()){
            if(Press(EKeys::SpaceBar))Closing.skip(Duel);
            // A skip can only close the shot, never continue the campaign,
            // purchase an item or dismiss the following story scene.
            BlockedButtons|=PressedHere;
            Keys=0;
        }else if(Before==Sand::Reward&&(!Verify||ShopTest)){
            float Turn=Dailies.Active()?Dailies.InspectTurn():Look.yaw,Pitch=Look.pitch;
            int Wheel=int(Press(EKeys::MouseScrollDown))-int(Press(EKeys::MouseScrollUp));
#if !UE_BUILD_SHIPPING
            if(ShopTest){Turn=ShopTurn;Pitch=0;Wheel=0;}
            if(VaultCheck){Keys=RackKeys(NoonFrame,Turn);Pitch=0;Wheel=0;}
#endif
            if(ChoosingTrial()){
                if(TrialBout!=Duel.boutId){TrialBout=Duel.boutId;TrialOver=0;TrialHover=-1;}
                int Row=-1;
                for(int I=0;I<3;++I)if(Lounge.Point(TrialChoice[I]))Row=I;
                if(Row>=0&&Row!=TrialHover)TrialOver=Row;
                TrialHover=Row;
                if(Press(EKeys::Up)||Press(EKeys::W)||Wheel<0)TrialOver=(TrialOver+2)%3;
                if(Press(EKeys::Down)||Press(EKeys::S)||Wheel>0)TrialOver=(TrialOver+1)%3;
                int Choice=Press(EKeys::One)?0:Press(EKeys::Two)?1:Press(EKeys::Three)?2:
                    Press(EKeys::Enter)?TrialOver:
                    Press(EKeys::LeftMouseButton)&&!(BlockedButtons&Sand::Light)?Row:-1;
#if !UE_BUILD_SHIPPING
                if(TrialReview){
                    const int I=(TrialFrame-1)/58;
                    TrialOver=I%3;
                    Choice=(TrialFrame-1)%58==35?TrialOver:-1;
                }
#endif
                if(Choice>=0&&Duel.chooseTrial(Choice))BlockedButtons|=PressedHere;
            }else if(InArmory()){
                using Market=Sand::Shop::Market;
                int Command=Market::NoHit;
                Visit.hover=Market::NoHit;
                if(Visit.shopping()&&!Verify&&!Dailies.Active()){
                    int32 W=0,H=0;float X=0,Y=0;
                    PC->GetViewportSize(W,H);
                    if(Visit.detail()<.1f&&PC->GetMousePosition(X,Y))
                        Visit.hover=Market::pointer(Visit.display,X,Y,W,H,Visit.supplies);
                    if(Press(EKeys::LeftMouseButton)&&!(BlockedButtons&Sand::Light))Command=Visit.hover;
                    if(Press(EKeys::Tab))Command=Market::FirstTab+(Visit.tab()+1)%Market::Tabs;
                    Keys&=~Sand::Light;
                }
#if !UE_BUILD_SHIPPING
                if(Dailies.Active()&&Dailies.Drill==66&&Dailies.Number-Dailies.RoomAt==76)
                    Command=Market::FirstTab+Market::PrepTab;
                if(Dailies.Active()&&Dailies.Drill==76&&Dailies.RoomAt){
                    const int Index=Dailies.Number-Dailies.RoomAt;
                    switch(Index){
                        case 90: case 245: case 350:Command=Market::Buy;break;
                        case 178:case 201:case 217:case 320:Command=Market::Improve;break;
                        case 231:Command=Market::FirstTab+2;break;
                        case 338:Command=Market::FirstTab+1;break;
                        case 438:Command=Market::FirstTab+3;break;
                        case 482:Command=Market::Leave;break;
                    }
                }
#endif
                Leaving=Visit.advance(Duel,Dt,Keys,Turn,Pitch,Wheel,Command);
#if !UE_BUILD_SHIPPING
                if(Dailies.Active()&&Dailies.Drill==76&&
                   (Visit.cue!=Sand::Shop::Visit::Quiet||Dailies.Number%30==0))
                    UE_LOG(LogTemp,Display,TEXT("ARENA_ORDER frame=%d stage=%d item=%d tier=%d gold=%d result=%d"),
                        Dailies.Number,int(Visit.stage),Visit.display,Duel.purse.tier(Visit.display),Duel.purse.gold,int(Visit.receipt));
                if(Dailies.Active()&&Dailies.Drill==66&&Visit.shopping()&&
                   (Visit.cue!=Sand::Shop::Visit::Quiet||Dailies.Number%20==0))
                    UE_LOG(LogTemp,Display,TEXT("ARENA_SUPPLIES frame=%d tab=%d item=%d packed=%u gold=%d cue=%d"),
                        Dailies.Number,Visit.tab(),Visit.supply,Duel.packed.mask,Duel.purse.gold,int(Visit.cue));
#endif
            }
            else if(!Verify&&Duel.wait>.55f&&Press(EKeys::SpaceBar)){
                Duel.wait=FMath::Max(Duel.wait,VictorySpan()-.28f);
                BlockedButtons|=PressedHere;
            }
            Keys=0;
        }
        // A title choice or retry can begin a bout after the cinematic
        // check above. Never advance its first combat step under the menu.
        const bool LiveIntro=Duel.extendedStory&&!Verify&&!InputTest&&!TeamTest&&!Reel&&
            !Meter.Run&&Probe.Frame<0&&!Arrival.active()&&!Story.active();
        if(LiveIntro&&Before==Sand::Fight&&Duel.roundTime==0&&Boss.present(Duel)){
            BlockedButtons|=PressedHere;
            Duel.clearAudioEvents();
            return;
        }
        // Consume a fresh retry in exactly one update. A second 90 Hz
        // substep would advance roundTime before Boss.present can run.
        const bool Retry=LiveIntro&&(Before==Sand::Defeat||Before==Sand::Champion)&&
            (Keys&Sand::Restart)&&!(Duel.prev&Sand::Restart)&&
            !(Before==Sand::Champion&&(Keys&Sand::ContinueRun));
        if(Retry)Duel.tick(FMath::Min(Dt,1.f/90),Keys);
        else Duel.tick(Dt,Keys);
        if(Before==Sand::Fight&&Duel.phase!=Sand::Fight){
            Closing.settle(Duel);
            Loss.settle(Duel);
            LastView={};
        }
#if !UE_BUILD_SHIPPING
        if(DirectionTest&&!FootActionCheck){
            using L=Sand::BladeLine;
            const int N=CheckFrame;
            auto Expect=[&](L Expected,bool First){
                const auto Choice=Blade.display(Duel.a);
                if(Choice!=Expected||Director.First!=First)++DirectionFailures;
                UE_LOG(LogTemp,Display,TEXT("ARENA_DIRECTION frame=%d first=%d line=%d held=%d yaw=%.4f pitch=%.4f hits=%d"),
                    N,int(Director.First),int(Choice),Duel.a.held,Duel.yaw,Duel.elevation,Duel.hits);
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/
                    FString::Printf(TEXT("Direction%03d.png"),N),false,false);
            };
            if(N==39&&(Duel.a.target!=Sand::Chest||FMath::Abs(Duel.yaw)>.001f))++DirectionFailures;
            // Verify view motion before release, not just the final angle:
            // pitch in third person, then yaw across centre in first person.
            if(N==65&&(!Duel.a.held||FMath::Abs(Duel.elevation)<.001f))++DirectionFailures;
            if(N==139&&(!Duel.a.held||Duel.yaw<=.001f))++DirectionFailures;
            if(N==147&&(!Duel.a.held||Duel.yaw>=-.001f))++DirectionFailures;
            if(N==54)Expect(L::FromRight,false);
            if(N==65||N==79)Expect(L::High,false);
            if(N==90&&(FMath::Abs(Duel.yaw)>.001f||FMath::Abs(Duel.elevation)<.001f))++DirectionFailures;
            if(N==139)Expect(L::FromLeft,true);
            if(N==147||N==161)Expect(L::FromRight,true);
            if(N==230||N==245)Expect(L::ChopRight,true);
            if(N==296||N==311)Expect(L::ChopLeft,true);
            if(N==363||N==379)Expect(L::Point,true);
        }
#endif
        if(InArmory()&&Visit.bout!=Duel.boutId){
            Visit.begin(Duel,PressedHere);
            if(Duel.extendedStory){Visit.openCatalog(Duel);Visit.enterRoom(Duel);}
        }
        if(Leaving&&Duel.leaveArmory()){
            if(Duel.extendedStory)Sand::Shop::fitPlayer(Duel);
            BlockedButtons|=PressedHere;
            ReturnFade=Duel.extendedStory&&Arrival.revisit(Duel)?0.f:.36f;
        }
        Rhythm.step(Duel,Dt);
        if(!Verify && !InputTest){
            Slow=FMath::Max(0.f,Slow-Dt);
            if(Duel.sounds&Sand::Hit)Slow=.028f;
            if(Duel.perfect>.74f && (Duel.sounds&Sand::Clash))Slow=.12f;
        }
        Intro=FMath::Max(0.f,Intro-Dt);
        if(Duel.phase!=Before){
            Transition=true;
            if(Duel.phase==Sand::Fight){Intro=1.5f;Entrance=Reel?2.35f:0;Director.Fresh=true;}
            if(!Dailies.Active()&&!Practice.Course.active&&!TrialReview&&!Verify&&!InputTest&&!TeamTest&&!Reel&&!Meter.Run&&!NoonCheck&&Probe.Frame<0&&Duel.totalWins()>Best[RecordIndex()]){
                Best[RecordIndex()]=Duel.totalWins();
                FFileHelper::SaveStringToFile(FString::Printf(TEXT("%llu"),Best[RecordIndex()]),*Record[RecordIndex()]);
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
            if(C>>24)L.A=float(C>>24)/255.f;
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

    // Retain the bank until the last voice has finished. The listener and
    // directions come from the same simulation step used for the camera.
    void Audio(USoundWaveProcedural* Wave)
    {
        SceneSound();
        if(Dailies.Active()&&Curtain.active()){Dailies.Audio(*this);return;}
        if(EndingAudio.Pump(Wave,Curtain,Paused,Muted,Track))return;
        Mixer.bed.scene(Mixer.ready,Arrival.active()?Arrival.age():-1.f);
        if(InArmory()){
            Mixer.atmosphere(0,0,0,0,0);
            Mixer.bed.gravel(0,0);
            Mixer.bed.shelter=1;
            using State=Sand::Shop::Visit;
            if(!Paused&&Mixer.ready)switch(Visit.cue){
                case State::Foot:Mixer.play(6+3*(int(Visit.pace)&1),3,.19f,0,.86f);break;
                case State::Slide:Mixer.play(12,4,.21f,0,.71f);break;
                case State::Coins:
                    Mixer.play(26,2,.19f,-.16f,1.52f,0,.92f,-1,125);
                    Mixer.play(26,2,.14f,.14f,1.84f,.12f,.96f,-1,160);
                    break;
                case State::Refuse:Mixer.play(31,1,.11f,0,.83f,0,.40f,-1,130);break;
                case State::Take:Mixer.play(12,4,.23f,.16f,.86f);Mixer.play(26,2,.08f,.16f,1.12f,.16f);break;
                case State::Latch:Mixer.play(31,1,.21f,0,.71f);break;
                default:break;
            }
            Visit.cue=State::Quiet;
        }else{
            Mixer.atmosphere(Spectators.waveBoo,Spectators.waveCheer,Duel.climate.rain,Duel.climate.thunder,Duel.audibleHorse());
            if(!Paused)Mixer.bed.gravel(Gravel.Loud,Gravel.Rumble);
            Impacts.trigger(Mixer,Duel,Title,Paused,Transition,Track.voices.active());
            if(MatchCast&&MatchCast->Nearby.size&&Mixer.ready&&!Paused&&!Title){
                Impacts.post(Mixer,MatchCast->Nearby,Duel.a.p+Sand::Up*1.56f,Duel.forward().right(),Track.voices.active());
                MatchCast->Nearby={};
            }
        }
        Transition=false;
        if(Dailies.Active()){Dailies.Audio(*this);return;}
#if !UE_BUILD_SHIPPING
        if(Reel){CaptureSound();return;}
        if(StandMix())return;
        if(FractureCheck){FractureMix();return;}
        if(RideFilm){RideMix();return;}
        const bool ImpactMovie=ImpactCheck&&ImpactFilm&&CheckFrame>0&&CheckFrame<=3*ImpactFrames;
        const bool ShieldMovie=ShieldCheck&&ShieldFilm&&CheckFrame>0;
        const bool ShopMovie=ShopTest&&ShopFilm&&CheckFrame>0&&CheckFrame<=840;
        const bool StepMovie=StepFilm&&CheckFrame>=23&&CheckFrame<23+5*StepSpan;
        const bool TripMovie=TripFilm&&CheckFrame>0&&CheckFrame<=2*FTripReview::Span;
        const bool FilmMix=ContactFilm&&ContactFrame>0&&!PoleDone&&!SurfaceDone&&
            ProofAudio.Num()==(ContactFrame-1)*3200;
        const bool VaultMovie=VaultFilm&&NoonFrame>=1&&NoonFrame<=VaultEnd;
        if(VaultCheck||TeamTest||ImpactMovie||ShieldMovie||ShopMovie||StepMovie||TripMovie||FilmMix){
            // -nosound has no device pulling the queue. Run the same stereo
            // mixer into a bounded buffer and verify the horn has a signal.
            int16 ProbePCM[1024];
            const bool EntryMovie=TeamTest&&EntryFilm&&SawStory&&!Story.active()&&ControlFrames<46;
            const int Frames=VaultCheck||(EntryMovie&&ControlFrames==0)?1600:
                Arrival.active()?FMath::Clamp(FMath::RoundToInt(FrameStep*48000),1,5760):800;
            for(int Remain=Frames;Remain>0;Remain-=512){
                const int N=FMath::Min(Remain,512);
                Mixer.render(ProbePCM,N,Duel.cheer,Title,Duel.phase,Paused,Muted);
                MixVoices(ProbePCM,N);
                if(VaultMovie||EntryMovie||ImpactMovie||ShieldMovie||ShopMovie||StepMovie||TripMovie||FilmMix)
                    ProofAudio.Append(reinterpret_cast<const uint8*>(ProbePCM),4*N);
                if(Arrival.shot==Sand::StoryEntrance::Shot::Horn){
                    TeamSamples+=N;
                    for(int I=0;I<2*N;++I)StereoPeak=FMath::Max(StereoPeak,FMath::Abs(int(ProbePCM[I])));
                }
            }
            if(VaultMovie&&NoonFrame==VaultEnd)SaveProofAudio(TEXT("VaultFilm"));
            if(StepMovie&&CheckFrame==22+5*StepSpan)SaveProofAudio(TEXT("StepFilm"));
            if(TripMovie&&CheckFrame==2*FTripReview::Span)SaveProofAudio(TEXT("TripFilm"));
            if(ShopMovie&&CheckFrame==840)SaveProofAudio(TEXT("ShopFilm"));
            if(ImpactMovie&&CheckFrame==3*ImpactFrames)SaveProofAudio(TEXT("ImpactFilm"));
            if(ShieldMovie&&CheckFrame==4*ShieldSpan)SaveProofAudio(TEXT("ShieldFilm"));
            if(EntryFilm&&TeamTest&&ControlFrames==46){
                UE_LOG(LogTemp,Display,TEXT("ARENA_ENTRY_FILM frames=%d"),MovieFrames);
                SaveProofAudio(TEXT("EntryFilm"));
            }
            return;
        }
#endif
        if(SilentDevice){
            MixVoices(nullptr,Step120?400:Verify||InputTest?800:FMath::RoundToInt(FrameStep*48000));
            return;
        }
        const int32 Target=Mixer.targetBytes(float(FApp::GetDeltaTime()),Wave->GetAvailableAudioByteCount());
        while(Wave->GetAvailableAudioByteCount()<Target){
            int16 Samples[1024];
            Mixer.render(Samples,512,Duel.cheer,Title,Duel.phase,Paused,Muted);
            MixVoices(Samples,512);
            Wave->QueueAudio(reinterpret_cast<const uint8*>(Samples),sizeof(Samples));
        }
    }
};

#include "PrivateTick.inl"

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
    FString LanguageTag=FPlatformMisc::GetDefaultLanguage();
    if(!FParse::Value(FCommandLine::Get(),TEXT("language="),LanguageTag))
        FParse::Value(FCommandLine::Get(),TEXT("culture="),LanguageTag);
    Sand::Language::english=Sand::Language::useEnglish(*LanguageTag);
    UE_LOG(LogTemp,Display,TEXT("ARENA_LANGUAGE ui=%s speech=ko"),BBA_TEXT("ko","en"));
    if(!PlayerOwner)return;
    Runtime=new FArenaRuntime;
    Runtime->Dailies.Open();
#if !UE_BUILD_SHIPPING
    // The network regression harness also runs with -nullrhi. Cooked static
    // meshes cannot initialize render resources without an RHI.
    if(Runtime->RoomTest.Enabled()&&!FApp::CanEverRender())return;
#endif
    Runtime->Meter.Run&=!Runtime->InputTest&&!Runtime->TeamTest&&!Runtime->Verify&&!Runtime->Reel;
    const bool Test=Runtime->NoonCheck||Runtime->Verify||Runtime->InputTest||Runtime->Reel||Runtime->TeamTest||Runtime->Meter.Run;
    if(Test)Runtime->Probe.Frame=-1;
    Runtime->Graphics.Start(Test||Runtime->Probe.Frame>=0||Runtime->Dailies.Active(),Runtime->Tune,Runtime->Muted);
    if(Runtime->Dailies.Active()&&!FParse::Param(FCommandLine::Get(),TEXT("ArenaScore")))
        Runtime->Tune.score=0;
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
    if((Runtime->InputTest&&!Runtime->ViewTest&&!Runtime->GateTest&&!Runtime->DirectionTest)||Runtime->Injury)Runtime->Duel.field=false;
#endif
    Runtime->Duel.climate.random.seed=Runtime->Verify||Runtime->Reel?1926:FPlatformTime::Cycles();
    Runtime->Duel.playerView=!Runtime->Verify&&!Runtime->Reel&&Runtime->Duel.field;
    Runtime->Duel.requestEntry=Runtime->Duel.playerView&&!Runtime->ViewTest&&!Runtime->DirectionTest;
    if(!Runtime->Verify&&!Runtime->Reel&&!Runtime->InputTest)Runtime->Duel.series=Sand::Series::Story;
    Runtime->Duel.extendedStory=!Runtime->Verify&&!Runtime->Reel&&!Runtime->InputTest&&!Runtime->TeamTest&&
        !Runtime->Meter.Run&&Runtime->Probe.Frame<0;
    Runtime->Duel.restart();
#if !UE_BUILD_SHIPPING
    Runtime->ConfigureJournalTest();
#endif
    if(Runtime->LocalSession()){Runtime->Journal.Scan();Runtime->ShowRecords();}
    if(Runtime->Meter.Run||Runtime->Probe.Frame>=0){
        Runtime->Title=false;
        Runtime->Meter.Reset(Runtime->Duel);
        if(Runtime->Probe.Frame>=0){Runtime->Duel.a.p={-1.35f,0,0};Runtime->Duel.b.p={1.35f,0,0};}
    }
    FString Record;
    for(int Index=0;Index<6;++Index){
        if(!Runtime->Verify && !Runtime->Reel && FFileHelper::LoadFileToString(Record,*Runtime->Record[Index]))
            Runtime->Best[Index]=Record.TrimStartAndEnd().StartsWith(TEXT("-"))?0:FCString::Strtoui64(*Record,nullptr,10);
    }
    UWorld* World=GetWorld();
    ViewCamera=World->SpawnActor<AArenaView>();
    PlayerOwner->bAutoManageActiveCameraTarget=false;
    PlayerOwner->SetViewTarget(ViewCamera);
    TitleCursor(!Runtime->Verify&&!Runtime->InputTest&&!Runtime->Reel);
#if WITH_EDITOR
    if(FParse::Param(FCommandLine::Get(),TEXT("ArenaMotionLab"))){
        Runtime->Lab=MakeUnique<FMotionLab>();
        if(!Runtime->Lab->Start(World,ViewCamera)){
            UE_LOG(LogTemp,Error,TEXT("MOTION_LAB requires the UE 5.9 high quality third person template."));
            FPlatformMisc::RequestExitWithStatus(false,2);
        }
        return;
    }
#endif
    AActor* Stage=World->SpawnActor<AActor>();
    BuildForum(Stage,Runtime->Terrain,Runtime->Forum,Runtime->Graphics.IsLite());
    if(Runtime->Duel.requestEntry)Runtime->Passage.Build(World);
    Runtime->Weather.Link(Stage);
    Geometry=NewObject<UProceduralMeshComponent>(Stage);
    Geometry->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Geometry->SetCastShadow(false);
    Geometry->RegisterComponent();
    Geometry->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Game/BBAEBIUS/Generated/M_ArenaVertex.M_ArenaVertex")));
    // Separate the immutable banner buffers from the frequently rebuilt dust
    // sections. Deformation stays on the GPU even while the camera moves.
    {
        auto* Standards=NewObject<UProceduralMeshComponent>(Stage);
        Standards->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Standards->SetCanEverAffectNavigation(false);
        Standards->SetMobility(EComponentMobility::Static);
        Standards->SetCastShadow(false);
        Standards->SetBoundsScale(1.08f);
        UMaterialInterface* Fabric=nullptr;
        if(FPackageName::DoesPackageExist(TEXT("/Game/BBAEBIUS/Generated/M_StandardWind")))
            Fabric=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/BBAEBIUS/Generated/M_StandardWind.M_StandardWind"));
        Standards->SetMaterial(0,Fabric?Fabric:Geometry->GetMaterial(0));
        Sand::Mesh Rest;
        Sand::standards(Rest,0);
        Runtime->Upload(Standards,0,Rest);
        Standards->RegisterComponent();
        Runtime->Meter.Wind=Fabric!=nullptr;
        UE_LOG(LogTemp,Display,TEXT("ARENA_WEAVE vertices=%d wind=%d"),Rest.size,int(Fabric!=nullptr));
        Runtime->Points.Empty();Runtime->Normals.Empty();Runtime->Colors.Empty();Runtime->Indices.Empty();
    }
    {
        Sand::Mesh Stands;
        Runtime->Gallery.Build(Stage,Runtime->Graphics.IsLite());Sand::battlefield(Stands,Runtime->Standards);
        Runtime->Duel.posts=Runtime->Standards;
        Runtime->Duel.mountedContact=&Sand::resolveMounted;
        Runtime->Duel.horsePairContact=&Sand::RidePair::clearance;
        Runtime->Gravel.Build(Stage,Runtime->Terrain,Runtime->Standards);
        for(const auto& Pole:Runtime->Standards){
            auto* Contact=NewObject<UBoxComponent>(Stage);
            Contact->SetMobility(EComponentMobility::Static);
            Contact->InitBoxExtent(FVector(5.8,5.8,Pole.z*50));
            Contact->SetWorldLocation(FVector(Pole.x*100,Pole.y*100,Pole.z*50));
            Contact->SetCollisionProfileName(TEXT("BlockAll"));
            Contact->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
            Contact->SetGenerateOverlapEvents(false);
            Contact->RegisterComponent();
        }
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
    Post.bOverride_VignetteIntensity=true;Post.VignetteIntensity=.265f;
    Post.bOverride_ColorSaturation=true;Post.ColorSaturation=FVector4(.975f,1,1,.92f);
    Post.bOverride_ColorContrast=true;Post.ColorContrast=FVector4(1,1,1,.995f);
    Post.bOverride_DepthOfFieldFocalDistance=true;
    Post.bOverride_DepthOfFieldFstop=true;
    CrowdSound=NewObject<USoundWaveProcedural>(this);
    FString Bank=FPaths::Combine(FPlatformProcess::BaseDir(),TEXT("Close.fol"));
#if WITH_EDITOR
    Bank=FPaths::ProjectDir()/TEXT("Source/Studio/Foley/Close.fol");
#endif
    auto& Bytes=Runtime->FoleyBytes;
    if(FFileHelper::LoadFileToArray(Bytes,*Bank)&&Runtime->Mixer.load(Bytes.GetData(),Bytes.Num())){
        UE_LOG(LogTemp,Display,TEXT("ARENA_FOLEY takes=%d hz=%d"),Sand::CloseFoley::Count,Sand::CloseFoley::Rate);
    }else{UE_LOG(LogTemp,Warning,TEXT("No valid Close.fol - using the procedural bed."));}
    Runtime->LoadTracks();
#if WITH_EDITOR
    Runtime->EndingAudio.Load(FPaths::ProjectSavedDir()/TEXT("Voice"));
#else
    Runtime->EndingAudio.Load(FPlatformProcess::BaseDir());
#endif
    CrowdSound->SetSampleRate(Sand::CloseFoley::Rate);
    CrowdSound->NumChannels=2;
    CrowdSound->Duration=INDEFINITELY_LOOPING_DURATION;
    Runtime->ApplySound();
    Runtime->Audio(CrowdSound);
    Runtime->Output=UGameplayStatics::SpawnSound2D(this,CrowdSound,Runtime->GameGain());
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
    StoryAudio->SetVolumeMultiplier(Runtime->MovieGain());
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
        if(!R.Title||R.Paused||Automated)return false;
        bool Chosen=R.PlayFilm;
        R.PlayFilm=false;
#if !UE_BUILD_SHIPPING
        if(R.TeamTest)Chosen=++R.LobbyFrames>=18;
#endif
        if(!Book.start(R.Title,R.Help||R.Confirm,Automated,Chosen))return false;
        R.Hover=Folio::Link::NoneHere;
        TitleCursor(false);
        UGameplayStatics::SetGlobalTimeDilation(GetWorld(),1.f);
    }
    if(Press(EKeys::M))R.SoundToggle();
    if(StoryPlayer&&StoryPlayer->HasError())Book.failed=true;
    const double Position=StoryPlayer?StoryPlayer->GetTime().GetTotalSeconds():0.;
    bool Skip=Press(EKeys::SpaceBar);
#if !UE_BUILD_SHIPPING
    if(R.TeamTest){
        if(R.FullBook){
            for(int Cue:{5,10,25,43,51,61,66,75}){
                if(R.Decoded<Cue&&Position>=Cue)
                    FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/
                        FString::Printf(TEXT("Book%d.png"),Cue),false,false);
            }
        }
        R.Decoded=FMath::Max(R.Decoded,Position);
        Skip=!R.FullBook&&Position>=1.6;
    }
#endif
    const auto Event=Book.step(FMath::Clamp(DeltaSeconds,0.f,.25f),Position,Skip);
    if(Event==StoryFlow::Event::OpenMovie){
        if(R.Output.IsValid())R.Output->SetPaused(true);
        OpenPrologue();
    }else if(Event==StoryFlow::Event::BeginDuel){
        if(Book.failed)UE_LOG(LogTemp,Warning,TEXT("Prologue missing, failed or stalled at %.2fs. Starting duel."),Position);
        ClosePrologue();
        R.EnterDuel(0);
        R.Arrival.begin(R.Duel);
        R.Transition=false;R.Intro=R.Entrance=0;
#if !UE_BUILD_SHIPPING
        if(R.TeamTest)R.SawStory=true;
#endif
        CrowdSound->ResetAudio();
        if(R.Output.IsValid())R.Output->SetPaused(false);
    }
    const float Gain=R.GameGain()*(1.f-Book.darkness());
    if(StoryAudio)StoryAudio->SetVolumeMultiplier(R.MovieGain()*(1.f-Book.darkness()));
    if(Book.stage==StoryFlow::Stage::LeaveTitle){
        if(R.Output.IsValid())R.Output->SetVolumeMultiplier(Gain);
        R.Audio(CrowdSound);
    }
    // Rebuild both fighters and the entrance camera behind the fade from black.
    if(!Book.active()||Book.stage==StoryFlow::Stage::EnterArena){
        R.BlockedButtons=ReadButtons(PlayerOwner);
        if(R.Output.IsValid())R.Output->SetVolumeMultiplier(Gain);
        return false;
    }
    return true;
}

void AArenaHUD::EndPlay(const EEndPlayReason::Type Reason)
{
    ClosePrologue();
    if(Runtime && Runtime->Output.IsValid())Runtime->Output->Stop();
    if(Runtime&&Runtime->Primed)Runtime->Primed->End(*Runtime);
    if(Runtime&&Runtime->MatchCast)Runtime->MatchCast->End(*Runtime);
    if(Runtime){Runtime->TrialScene.Close();Runtime->RetireGear();Runtime->EndingAudio.Stop(CrowdSound);Runtime->Ending.Close();Runtime->Store.Close();}
    delete Runtime;
    Runtime=nullptr;
    Super::EndPlay(Reason);
}

void AArenaHUD::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if(!Runtime)return;
#if !UE_BUILD_SHIPPING
    if(Runtime->Replay.BeforeTick(Runtime->Duel,Runtime->CheckFrame,Runtime->Reel))return;
#endif
    if(!PlayerOwner)return;
#if WITH_EDITOR
    if(Runtime->Lab){Runtime->Lab->Step();return;}
#endif
    auto& Game=Runtime->Duel;
    if(Runtime->Meter.Run||Runtime->Probe.Frame>=0)DeltaSeconds=.01f;
    if(Runtime->TeamTest&&Runtime->Arrival.active()&&!Runtime->Story.active())
        DeltaSeconds=1.f/30;
    if(Runtime->Step120)DeltaSeconds=1.f/120;
#if !UE_BUILD_SHIPPING
    if(Runtime->Practice.Reviewing)DeltaSeconds=1.f/60;
    if(Runtime->JournalPass){
        DeltaSeconds=1.f/30;
        Runtime->CheckJournal(PlayerOwner);
    }
#endif
    if(Runtime->Dailies.Active()){
        DeltaSeconds=Runtime->Closing.pace(Runtime->Duel)/Runtime->Dailies.Rate;
        if(!Runtime->Dailies.Begin(*Runtime))return;
    }
    Runtime->FrameStep=FMath::Clamp(DeltaSeconds,0.f,.12f);
    if(Runtime->Dailies.Active()||!TickPrivateRoom(*Runtime,PlayerOwner,GetWorld(),DeltaSeconds)){
        if(!Runtime->Dailies.Active()&&TickPrologue(DeltaSeconds))return;
        if(!Runtime->Story.active())Runtime->Play(PlayerOwner,DeltaSeconds);
        Runtime->SaveProgress(false);
    }
#if !UE_BUILD_SHIPPING
    if(Runtime->RoomTest.Enabled()&&!FApp::CanEverRender())return;
#endif
    if(Runtime->TrialScene.Trainer&&!Runtime->ChoosingTrial())Runtime->TrialScene.Close();
    auto* PrivateCast=Runtime->MatchCast.Get();
    const bool OutOfField=Runtime->Title||Runtime->InArmory()||Runtime->Curtain.active()||
        Runtime->Arrival.active()||Runtime->Boss.active()||Runtime->Pages.active();
    if(Runtime->GearScene&&(Runtime->GearScene!=Game.boutId||OutOfField)){
        Runtime->RetireGear();
    }
    if(!OutOfField)Runtime->GearScene=Game.boutId;
    Runtime->Graphics.Count(!Runtime->Paused&&!OutOfField,Runtime->Video);
    const bool MouseMenu=Runtime->Lounge.Active()?Runtime->Lounge.WantsCursor():
        Runtime->ChoosingTrial()||Runtime->Menu()!=Folio::Page::Outside||
        (Runtime->InArmory()&&Runtime->Visit.shopping()&&!Runtime->Verify&&Runtime->Visit.detail()<.1f);
    if(MouseMenu!=bool(PlayerOwner->bShowMouseCursor))TitleCursor(MouseMenu);
    float MotionRate=1;
    if(!Runtime->Verify && !Runtime->InputTest && !Runtime->Title){
        if(Runtime->Slow>0&&!Game.playerView)MotionRate=.26f;
        if(Game.playerView&&!Runtime->MatchCast)MotionRate=Runtime->Closing.pace(Game);
        if(!Game.playerView&&Game.phase!=Sand::Fight)MotionRate=.34f+.66f*Sand::cap((Game.wait-.32f)*2);
        if(Runtime->Paused)MotionRate=.0001f;
    }
    UGameplayStatics::SetGlobalTimeDilation(GetWorld(),MotionRate);
    if(Runtime->Paused){
        Runtime->Trips.Clear();
        for(auto& Lane:Runtime->PoleHook.Lanes)Lane.Cut();
        Runtime->Audio(CrowdSound);return;
    }
    float Dt=Runtime->Verify?1.f/60:DeltaSeconds;
#if !UE_BUILD_SHIPPING
    // Offline film stage: play one scene file instead of the match.
    static const FString TaleFile=[]{FString F;FParse::Value(FCommandLine::Get(),TEXT("ArenaScene="),F);return F;}();
    if(Runtime->Dailies.Active()&&!TaleFile.IsEmpty()){
        auto& Tale=Runtime->Tale;
        if(!Tale.Active()){
            FString Text;
            const bool Read=FFileHelper::LoadFileToString(Text,*TaleFile);
            if(!Read||!Tale.Open(GetWorld(),Sand::Interlude::parse(TCHAR_TO_UTF8(*Text)),Runtime->Weather.Sun,Runtime->Weather.Fog,false)){
                FPlatformMisc::RequestExitWithStatus(false,9);return;
            }
            FParse::Value(FCommandLine::Get(),TEXT("ArenaSceneAt="),Tale.Time);
        }
        int32 Width,Height;PlayerOwner->GetViewportSize(Width,Height);
        if(Tale.Scene.has("set","rain")){
            // Rain is drawn around the last lens position with the match sprites.
            const FVector Here=ViewCamera->GetActorLocation(),There=Here+ViewCamera->GetActorForwardVector()*100;
            Game.climate.rain=Tale.Read("set","rain");Game.climate.snow=Tale.Read("set","snow");Game.climate.water=1;
            Runtime->Weather.Render(Geometry,Game,Here,There,float(Tale.Time),0,false);
        }
        Tale.Frame(GetWorld(),ViewCamera,*Runtime,Runtime->Dailies.Number<Runtime->Dailies.First?0.f:1.f/Runtime->Dailies.Rate,
            Height>0?float(Width)/Height:1.77778f);
        Runtime->Audio(CrowdSound);return;
    }
#endif
    if(Runtime->Pages.active()&&!Runtime->Title){
        auto& Tale=Runtime->Tale;
        const auto& Shot=Runtime->Pages.showing();
        if(Runtime->PageShown!=Shot.script){
            Runtime->PageShown=Shot.script;
            if(!Tale.Open(GetWorld(),Sand::Interlude::parse(Shot.script),Runtime->Weather.Sun,Runtime->Weather.Fog,Runtime->Graphics.IsLite()))
                Runtime->Pages.cancel();
            Tale.Time=Shot.from;
        }
        if(Tale.Active()){
            int32 Width,Height;PlayerOwner->GetViewportSize(Width,Height);
            Tale.Frame(GetWorld(),ViewCamera,*Runtime,FMath::Min(Dt,.12f),Height>0?float(Width)/Height:1.77778f);
            Runtime->Audio(CrowdSound);return;
        }
    }else if(Runtime->PageShown){
        // Hand the sun, the fog and the lens back to the arena.
        Runtime->Tale.Close(Runtime->Weather.Sun,Runtime->Weather.Fog);
        Runtime->PageShown=nullptr;Runtime->Director.Fresh=true;
    }
    if(Runtime->Curtain.active()){
        int32 Width,Height;PlayerOwner->GetViewportSize(Width,Height);
        if(Runtime->Ending.Frame(GetWorld(),ViewCamera,*Runtime,Game,Runtime->Curtain,
            Height>0?float(Width)/Height:1.77778f,&Runtime->EndingMinwoo)){
            if(!Runtime->Curtain.won&&Runtime->Hero.Skin){
                // Chaos can move the body metres beyond its last simulation position.
                const FVector Chest=Runtime->Hero.Skin->GetSocketLocation(TEXT("spine_01"));
                const FVector Neck=Runtime->Hero.Skin->GetSocketLocation(TEXT("neck_01"));
                const FVector Target=FMath::Lerp(Chest,Neck,.32);
                if(!Target.ContainsNaN()){
                    Runtime->FallenFocus=Runtime->FallenBout==Game.boutId
                        ?FMath::VInterpTo(Runtime->FallenFocus,Target,Dt,7.f):Target;
                    Runtime->FallenBout=Game.boutId;
                    auto Point=[](const FVector& V){return Sand::V{float(V.X*.01),float(V.Y*.01),float(V.Z*.01)};};
                    Sand::V Extents[10]{};
                    int Count=0;
                    auto AddPoint=[&](const FVector& Where){
                        if(!Where.ContainsNaN()&&Count<10)Extents[Count++]=Point(Where);
                    };
                    auto* Body=Runtime->Hero.Skin;
                    for(FName Bone : {FName("pelvis"),FName("spine_01"),FName("neck_01"),FName("head"),
                            FName("hand_l"),FName("hand_r"),FName("foot_l"),FName("foot_r")}){
                        if(Body->DoesSocketExist(Bone)&&!Body->IsBoneHiddenByName(Bone))
                            AddPoint(Body->GetSocketLocation(Bone));
                    }
                    for(auto* Item:{Runtime->Hero.Sword,Runtime->Hero.Shield})
                        if(Item&&Item->IsVisible())AddPoint(Item->GetComponentLocation());
                    const auto Shot=Runtime->Curtain.follow(Game,Point(Runtime->FallenFocus),Extents,Count);
                    const FVector ShotEye=WorldPoint(Shot.eye);
                    PlaceArenaCamera(PlayerOwner,ViewCamera,ShotEye,(WorldPoint(Shot.aim)-ShotEye).Rotation());
                }
            }
            Runtime->Audio(CrowdSound);return;
        }
    }
    if(Runtime->InArmory()){
        int32 Width,Height;PlayerOwner->GetViewportSize(Width,Height);
        const float Aspect=Height>0?float(Width)/Height:1.77778f;
        Runtime->Store.Frame(GetWorld(),ViewCamera,Runtime->Visit,Aspect);
        if(Runtime->ChoosingTrial())Runtime->TrialScene.Show(GetWorld(),ViewCamera,Aspect,Runtime->Clock,Dt);
        Runtime->Mixer.listen(Game,Runtime->Spectators.wave,Dt,{},Runtime->Visit.direction(),true);
#if !UE_BUILD_SHIPPING
        if(Runtime->Reel)Runtime->Capture();
        if(Runtime->ShopTest)Runtime->ShopObserve();
        if(Runtime->Chapters)Runtime->ChapterObserve(Runtime->Rival);
#endif
        Runtime->Audio(CrowdSound);
        return;
    }
    if(Runtime->Store.Room)Runtime->Store.Close();
    auto& Hero=Runtime->Hero;
    Runtime->Bridge.Set(GetWorld(),Game.card.bridge());
    auto& Rival=PrivateCast?PrivateCast->Seats[PrivateCast->Other].Actor:Runtime->Team.Select(Game,Runtime->Rival);
    if(Runtime->LastSlot!=Game.b.slot){
        Runtime->LastSlot=Game.b.slot;
        Runtime->EdgeA={};Runtime->EdgeB={};
    }
    const auto& Hall=Runtime->Lounge;
    const bool Dressing=Hall.Selecting&&Hall.Link&&Hall.Link->Match.joined();
    const auto* Contest=(PrivateCast||Runtime->Primed||Dressing)&&Hall.Link&&Hall.Link->Match.joined()?
        &Hall.Link->Match:nullptr;
    const auto* Choice=Contest?&Contest->room.seats[Contest->local]:nullptr;
    Sand::Fighter Portrait;
    if(Dressing&&Choice){
        Portrait.p=Game.a.p;// Turn the long spear in towards the lens, keeping the live grip and wrist pose.
        Portrait.face=Sand::dir(Hall.PoseAngle-(Choice->weapon==2?.61f:0.f));
        Portrait.school=Choice->weapon==2?Sand::School::Hoplomachus:Sand::School::Open;
        Portrait.weapon=int(Choice->weapon==1);
    }
    Runtime->ClearInsert(PlayerOwner);
    const bool FinalView=!PrivateCast&&!OutOfField&&!Dressing&&Runtime->Closing.playing(Game);
    const bool LossView=!PrivateCast&&!OutOfField&&!Dressing&&Runtime->Loss.owns(Game);
    Sand::LastBlow::Gesture Coda;
    if(FinalView){
        Portrait=Game.a;
        Coda=Runtime->Closing.pose(Game,Portrait);
    }
    const auto& ShownHero=Dressing||FinalView?Portrait:Game.a;
    const int Gear=Choice?FPrivateCast::Gear(*Choice):Runtime->Title?Sand::ArenaKit::pack(Sand::ArenaKit::Minwoo,0):
        Game.a.fittings.outfit((Game.purse.mace?16:Game.upgrades[0]>0?1:0)|(Game.upgrades[1]>0?2:0)|(Game.upgrades[2]>0?4:0));
    Runtime->Passage.Pose(Game.entry.enabled,Game.entry.lift,Runtime->Clock);
    Hero.Saddle=Runtime->Steed.Update(GetWorld(),Game,Dt);
    Runtime->Coat.Animate(Runtime->Steed.Horse,Runtime->Steed.Facing,Runtime->Clock,Game.climate.water,Game.horseSpeed(),Runtime->Steed.Coat());
    auto& OtherHorse=Runtime->ChallengerSteed;
    Rival.Saddle=OtherHorse.Update(GetWorld(),Game,Dt,true);
    Runtime->ChallengerCoat.Animate(OtherHorse.Horse,OtherHorse.Facing,Runtime->Clock,Game.climate.water,
        Game.enemyHorseSpeed(),OtherHorse.Coat());
    Runtime->Team.Update(GetWorld(),Game,Runtime->Terrain,Runtime->Clock,Dt,Runtime->Graphics.IsLite());
    const bool AtCourt=Runtime->Arrival.court();
    const bool ShowingBoss=Runtime->Boss.active();
    const auto BossView=Runtime->Boss.frame(Game);
    Sand::LastBlow::Gesture Reply;
    if(LossView){
        Portrait=Game.b;
        Reply=Runtime->Loss.pose(Game,Portrait);
    }
    const auto& ShownRival=ShowingBoss?BossView.rival:LossView?Portrait:Game.b;
    // A hop of relief once the rival is down. The closing shot places it after
    // the winner's call. Elsewhere it waits for the slow motion to pass.
    const bool Won=(Game.phase==Sand::Reward||Game.phase==Sand::Champion)&&Game.wait>.95f&&Game.wait<Runtime->VictorySpan();
    Hero.Joy=Runtime->Title||AtCourt||ShowingBoss||LossView||Dressing||Game.a.mounted||Game.a.hp<=0?0.f:
        Runtime->Closing.owns(Game)?Runtime->Closing.joy(Game):Won?Game.wait-.95f:0.f;
    Hero.Update(GetWorld(),ShownHero,Choice?FPrivateCast::Style(*Choice,true):-1,Runtime->Clock,Dt,Runtime->Title||AtCourt,Gear,Runtime->Steed.Pose(),nullptr,Contest&&!Dressing,Runtime->Graphics.IsLite());
    if(Runtime->Title&&!Dressing)Runtime->OpenPortrait(Hero.Skin,Dt);
    Hero.Pose->Stirrups.Set(Hero.Skin,Game.a.mounted&&Game.a.hp>0?Runtime->Steed.Horse:nullptr,Runtime->Steed.Facing);
    Hero.Pose->Oath=0;
    Hero.Pose->Coda=Coda;
    if(Coda.rest>0)Hero.Pose->Stride=FMath::Min(Hero.Pose->Stride,.85f*(1.f-Coda.rest));
    if(Hero.Locks)Hero.Locks->SetScalarParameterValue(TEXT("Wetness"),Game.climate.water);
    if(AtCourt){
        auto King=Game.b;
        King.p={Sand::StoryEntrance::TableX+.55f,0,0};
        King.school=Sand::School::Open;
        Rival.Update(GetWorld(),King,5,Runtime->Clock,Dt,true,8,{},nullptr,false,Runtime->Graphics.IsLite());
    }else if(PrivateCast){
        const Sand::Custom::Seat Opponent=Contest&&PrivateCast->Other>=0&&PrivateCast->Other<FPrivateCast::Count?
            Contest->room.seats[PrivateCast->Other]:Sand::Custom::Seat{};
        Rival.Update(GetWorld(),Game.b,FPrivateCast::Style(Opponent),Runtime->Clock,Dt,false,FPrivateCast::Gear(Opponent),{},PrivateCast->FieldBody.Get(),true,Runtime->Graphics.IsLite());
        PrivateCast->Others(*Runtime,GetWorld(),Dt);
    }else{
        Rival.Update(GetWorld(),ShownRival,Game.card.teams()?Runtime->Team.Costume(Game.b.slot):Game.style(),
            Runtime->Clock,Runtime->Closing.gestureTime(Game,Dt),Runtime->Title,
            Game.longStory()&&!Game.card.teams()&&Sand::storyBoss(Game.level)?32:0,OtherHorse.Pose(),nullptr,false,Runtime->Graphics.IsLite());
        if(Rival.Pose)Rival.Pose->Stirrups.Set(Rival.Skin,Game.b.mounted&&Game.b.hp>0?OtherHorse.Horse:nullptr,OtherHorse.Facing);
        if(Rival.Pose)Rival.Pose->Coda=Reply;
        if(ShowingBoss&&Rival.Pose)Runtime->Boss.bind(*Rival.Pose);
    }
    // A mesh can finish its parallel pose after TG_DuringPhysics. Wait on the
    // two combatants only, otherwise consecutive sweeps can read the same
    // bone buffer twice. Keep the horse -> rider prerequisite intact.
    auto WaitForPose=[&](int Lane,USkeletalMeshComponent* Mesh){
        auto& Previous=Runtime->PoseSources[Lane];
        if(Previous.Get()==Mesh)return;
        if(auto* Old=Previous.Get())RemoveTickPrerequisiteComponent(Old);
        if(Mesh)AddTickPrerequisiteComponent(Mesh);
        Previous=Mesh;
    };
    WaitForPose(0,Hero.Skin);WaitForPose(1,Rival.Skin);
    if(!Runtime->Title&&!Runtime->Arrival.active()&&!ShowingBoss&&Game.phase==Sand::Fight){
        auto RefineContact=[](FPerformer& Actor,const Sand::Fighter& F){
            if(!Actor.Pose||Actor.Fallen||!F.touchSerial||F.hp<=0)return;
            const auto& Event=F.touch(F.touchSerial);
            if(Event.serial==F.touchSerial&&!Event.guarded&&!Event.parried&&
               Event.depth>0&&Event.measured.valid())
                Actor.Pose->Body.refine(F,Sand::HitMark::measured(Event.measured,Event.depth));
        };
        RefineContact(Hero,Game.a);
        RefineContact(Rival,Game.b);
    }
    // The mixer owns the breath clock. Read its last completed sample
    // for both actors, including when playback is muted.
    if(!Runtime->Title&&!Runtime->Arrival.active()&&Game.phase==Sand::Fight){
        auto Breathe=[&](FPerformer& Actor,const Sand::Fighter& F,int I){
            const auto& Sample=Runtime->Mixer.field.breaths[I];
            if(!Actor.Pose||!Actor.Pose->Body.active||F.prone()||F.mounted||Sample.frequency<=0)return;
            const float Load=Sand::cap((65.f-F.breath)/54.f);
            const float Chest=Sand::cap(Sample.expansion/.025f);
            Actor.Pose->Drag=2*Chest-1;
            Actor.Pose->Labor=Sand::cap(Actor.Pose->Labor+Load*.33f);
            auto& Body=Actor.Pose->Body;
            Body.chestPitch+=Load*(.061f+.085f*Chest-Body.breathing);
            Body.head+=Load*(.066f-.072f*Chest);
            Body.breathing=Chest*.085f;
        };
        Breathe(Hero,Game.a,0);Breathe(Rival,Game.b,1);
    }
    Runtime->Footwork[0].Update(Hero,FinalView?ShownHero:Game.a,Rival,Game.b,Runtime->Terrain,Game,Dt,Runtime->Title||AtCourt);
    auto& Footwork=PrivateCast?PrivateCast->Seats[PrivateCast->Other].Ground:
        Game.card.teams()?Runtime->Team.Ground[Game.b.slot]:Runtime->Footwork[1];
    Footwork.Update(Rival,ShownRival,Hero,Game.a,Runtime->Terrain,Game,Dt,Runtime->Title||AtCourt);
    Runtime->Gravel.Step(Game,Hero,Rival,Runtime->Team,Runtime->Steed,Dt,Runtime->Title||Runtime->Arrival.active());
    Runtime->Weather.Follow(Game.a.p);
    if(!Runtime->Title&&!Runtime->Arrival.active()&&Runtime->Weather.Ground&&Runtime->Weather.HasTracks)
        Runtime->Tracks.Update(Game,Runtime->Weather.Ground,Hero,Rival,Runtime->Team,Runtime->Gravel,Dt);
    Rival.Skin->GetOwner()->SetActorHiddenInGame(Runtime->Title||Runtime->Practice.Course.active||Runtime->Arrival.corridor()||
        (PrivateCast&&PrivateCast->Other==FPrivateCast::Count));
    if(Runtime->Chamber.Room&&!AtCourt){
        Hero.Sword->SetVisibility(true);Hero.Shield->SetVisibility(true);
    }
    if(Game.traceMelee&&!AtCourt&&!ShowingBoss&&!Runtime->Title){
        if(Hero.Pose)Hero.Pose->Cue.kick=Runtime->Blade.kick(Game,Game.a);
        if(Rival.Pose)Rival.Pose->Cue.kick=Runtime->Blade.kick(Game,Game.b);
    }
    Hero.Weapons(ShownHero,Game.b,Game.debris[3]);
    if(Game.extendedStory&&Hero.Skin&&Hero.Fallen){
        Runtime->LastFall.release(Game,Hero.Skin->IsSimulatingPhysics(TEXT("pelvis")),Runtime->Paused,
            [&](const char* BoneName,Sand::V Velocity){
                const FName Site(BoneName);
                if(Hero.Skin->IsSimulatingPhysics(Site))
                    Hero.Skin->AddImpulse(WorldPoint(Velocity),Site,true);
            });
    }
    // During the held pose C08a still owns the attachment. Turn the held
    // weapon with the same C04 cue as the wrist. No sweep before release.
    if(Game.traceMelee&&!Runtime->Title&&!AtCourt&&!ShowingBoss&&Game.a.held&&
       Game.a.cut!=Sand::BladeLine::Free&&!Game.a.mounted&&Hero.Pose&&Hero.Skin&&
       Hero.Sword&&Hero.Sword->IsVisible()&&Hero.Sword->GetAttachParent()==Hero.Skin&&
       Game.a.armed()&&!Game.a.passing&&
       (Game.a.lostArm(Game.a.leftGrip)||Hero.Skin->DoesSocketExist(Game.a.leftGrip?TEXT("hand_r"):TEXT("hand_l")))){
        const auto Motion=HeldMotion(Hero,Game.a);
        const auto Pivot=FFallingWeapon::Point(Hero.Sword->GetComponentLocation());
        const auto Other=Game.a.lostArm(Game.a.leftGrip)?Sand::V{}:
            FFallingWeapon::Point(Hero.Skin->GetSocketLocation(Game.a.leftGrip?TEXT("hand_r"):TEXT("hand_l")));
        const auto Grip=FitHeldBlade(Game.a,Motion,Sand::BladeMount::mace(Hero.Equipment,Hero.Style),Pivot,Other,Hero.Skin);
        if(Grip.ready)Hero.Sword->SetWorldRotation(FRotationMatrix::MakeFromZX(WorldPoint(Grip.z),WorldPoint(Grip.x)).Rotator());
    }
    if(!AtCourt)Rival.Weapons(ShownRival,Game.a,PrivateCast?PrivateCast->Seats[PrivateCast->Other].Drop:Game.shieldFor(Game.b));
    if(Game.traceMelee&&!PrivateCast&&!AtCourt&&!ShowingBoss&&!Runtime->Title&&!Game.trainingPell){
        FFallingWeapon::BraceWrist(Game,Hero,Rival,Game.a,Game.b);
        FFallingWeapon::BraceWrist(Game,Rival,Hero,Game.b,Game.a);
    }
    Runtime->Chamber.Update(GetWorld(),Runtime->Arrival,Hero,Rival,Runtime->Paused?0.f:Dt);
    Runtime->HeroPerformance.Update(Hero,Game.a,Dt,Runtime->Arrival);
    Runtime->OtherPerformance.Update(Rival,Game.b,Dt,Runtime->Arrival);
    if(!Runtime->Title&&!Runtime->Arrival.active()){
        FLooseGuards Free;
        auto CollectShield=[&](FPerformer& Man){Man.CollectGear(Free);};
        auto StepOver=[&](FPerformer& Man,const Sand::Fighter& F){
            Man.Contacts.Step(F,Man.Pose->GroundResult,Free,Dt,Man.Skin);
        };
        CollectShield(Hero);
        if(Game.card.teams()){
            for(auto& Member:Runtime->Team.Member)CollectShield(Member);
            for(auto& Lane:Game.lanes){
                StepOver(Runtime->Team.Member[Lane.ally.slot],Lane.ally);
                StepOver(Runtime->Team.Member[Lane.rival.slot],Lane.rival);
            }
        }else CollectShield(Rival);
        StepOver(Hero,Game.a);StepOver(Rival,Game.b);
    }
    // A caught foot can interrupt a cut before the live edge is sampled.
    const bool LiveTrips=!PrivateCast&&!OutOfField&&!AtCourt&&!ShowingBoss&&!Runtime->Reel&&
        !Runtime->Meter.Run&&!Runtime->NoonCheck&&Runtime->Probe.Frame<0&&
        !Runtime->InputTest&&!Runtime->TeamTest&&(!Runtime->Verify||Runtime->TestTrips);
    // An object already carried from the previous physics step cannot plant a foot.
    // A fresh catch requires a moving, non-grounded body, so never postpone foot
    // interruptions until after a potentially lethal melee sweep.
    Runtime->Trips.Step(Game,Hero,Rival,Runtime->Team,Dt,LiveTrips,Game.a.sliding(),
        [&](auto* Shape){return Runtime->PoleHook.Held(Shape);});
    if(Game.missile.flying()||Game.a.root>0){
        Runtime->SlingDisplay.Draw(Runtime->Flight,Game,Rival);
        if(Game.a.root>0){
            auto Form=NetForm(Hero,Game.a);
            Runtime->Snare.wrap(Runtime->Flight,Form,Game.a.root,Dt);
        }else Runtime->Snare.reset();
        Runtime->Upload(Geometry,6,Runtime->Flight);
        if(Geometry->GetMaterial(6)!=Geometry->GetMaterial(0))Geometry->SetMaterial(6,Geometry->GetMaterial(0));
    }else if(Runtime->Flight.size){
        Runtime->Snare.reset();
        Runtime->Flight.size=0;Geometry->ClearMeshSection(6);
    }
    if(Runtime->TraceBout!=Game.boutId){
        Runtime->Trace.reset(Game.boutId);
        Runtime->Cuirass.Reset();
        Runtime->SkinImpact.Reset();
        Runtime->TraceBout=Game.boutId;
    }
    // Right here both live sockets and pre-hit armour are available. The
    // blade and the accidental falling-edge checks below share one ledger.
    if(Runtime->Practice.Course.active)Game.b.p=Sand::Training::Anchor;
    const Sand::Fighter PreHero=Game.a,PreRival=Game.b;
    unsigned Measured=0;
    if(!Runtime->Title&&!AtCourt&&!ShowingBoss&&!Runtime->Arrival.active()&&Game.traceMelee){
        const float PoseDt=(Runtime->DirectionTest||Runtime->PoleCheck||Runtime->SurfaceCheck)?(Runtime->Step120?1.f/120:1.f/60):Dt;
        const unsigned Accepted=Runtime->Blade.sample(Game,Runtime->EdgeA,Runtime->EdgeB,Hero,Rival,PoseDt);
        Measured=Accepted;
        if((Accepted&1u)&&!Game.trainingPell)Runtime->ResolveGear(Runtime->EdgeA,Hero,Rival,Game.a,Game.b);
        if(Accepted&2u)Runtime->ResolveGear(Runtime->EdgeB,Rival,Hero,Game.b,Game.a);
        if(!PrivateCast&&Game.phase==Sand::Fight){
            Runtime->Closing.record(Game,PreRival,Accepted);
            Runtime->Loss.record(Game,PreHero,Accepted);
        }
    }else Runtime->Blade.cancel();
    if(Runtime->Practice.Course.active){
        auto& Training=Runtime->Practice;
        Training.After(Game,Dt);
        const auto Step=Training.Course.step;
        Training.Post.Place(Geometry,Game,Dt,
            Step==FTrainingSession::Lesson::Block||Step==FTrainingSession::Lesson::Escape);
    }
    const bool LiveImpact=!OutOfField&&!AtCourt&&!ShowingBoss&&!Runtime->Paused&&Game.traceMelee&&
        (!Runtime->Verify||Runtime->FractureCheck||Runtime->SurfaceCheck||Runtime->PoleCheck)&&(!Runtime->InputTest||Runtime->DirectionTest)&&
        !Runtime->Reel&&!Runtime->TeamTest&&!Runtime->Meter.Run;
    Runtime->Cadence.step(Game,Dt,Runtime->Director.Mode,LiveImpact,
        Runtime->Blade.shift(Game),Hero.Pose,Rival.Pose,Runtime->Impacts.panels);
    const float Punch=Runtime->Cadence.accent.advance(float(FApp::GetDeltaTime()));
    if(Punch<1.f&&!PrivateCast&&!Runtime->Dailies.Active()&&!Runtime->Verify&&!Runtime->InputTest&&
       !Runtime->Practice.Reviewing&&!Runtime->Meter.Run&&Game.phase==Sand::Fight)
        UGameplayStatics::SetGlobalTimeDilation(GetWorld(),Punch);
    if(!PrivateCast&&!Game.trainingPell){
        Runtime->EdgeA.Check(Game,Hero,Rival,Game.a,Game.b,Dt);
        Runtime->EdgeB.Check(Game,Rival,Hero,Game.b,Game.a,Dt);
    }
    // Do not feed the visible guard rebound back through either melee sweep.
    Runtime->Cadence.apply<FFallingWeapon,Sand::BladeMount>(Game,Hero,Rival);
    if(Runtime->Dailies.Active()){
#if !UE_BUILD_SHIPPING
        Runtime->Dailies.ObserveGrip(Hero,Rival,Game);
#endif
        Runtime->Dailies.Clearance[0]=FArenaTake::Gap(Hero,Rival,Game.a,Game.b);
        Runtime->Dailies.Clearance[1]=FArenaTake::Gap(Rival,Hero,Game.b,Game.a);
    }
    Runtime->PoleHook.Step(Game,Hero,Rival,Dt,LiveImpact);
    // The skeletal head is deliberately scaled to zero under a visible
    // cast face. Keep both contact and playback in that face's frame.
    auto HasFace=[](const FPerformer& Actor,int Zone,const Sand::Fighter& F){
        return Zone==Sand::Head&&!F.headLost&&Actor.CastHead&&Actor.CastHead->IsVisible();
    };
    auto RecordContact=[&](FPerformer& Actor,const Sand::Fighter& Before,const Sand::Fighter& After){
        if(!Actor.Skin||Before.slot!=After.slot||After.touchSerial==Before.touchSerial)return;
        const auto& Hit=After.touch(After.touchSerial);
        auto Local=Hit.measured;
        if(!Local.valid())return;
        if(!Local.shield){
            if(Local.bone<1||Local.bone>=Actor.Skin->GetNumBones())return;
            const auto Frame=HasFace(Actor,Local.zone,Before)?Actor.CastHead->GetComponentTransform():
                Actor.Skin->GetSocketTransform(Actor.Skin->GetBoneName(Local.bone));
            auto Metres=[](FVector P){return Sand::V{float(P.X*.01),float(P.Y*.01),float(P.Z*.01)};};
            Local.point=Metres(Frame.InverseTransformPositionNoScale(WorldPoint(Local.point)));
            Local.normal=Metres(Frame.InverseTransformVectorNoScale(WorldPoint(Local.normal)));
            Local.relative=Metres(Frame.InverseTransformVectorNoScale(WorldPoint(Local.relative)));
        }
        const auto Mark=Runtime->Trace.record(Game,Game.boutId,Hit.serial,Before,After,Local,
            Sand::Move(Hit.action),Hit.depth,Hit.load,Hit.protection);
        if(!Actor.Extra&&!(Actor.Equipment&8))Actor.RefreshArmor(After);
        Runtime->Cuirass.Strike(Game,Actor,After,Mark,(&After==&Game.a)?&Rival:&Hero);
        Runtime->SkinImpact.Strike(Game,Actor,After,Mark);
#if !UE_BUILD_SHIPPING
        if(Runtime->DirectionTest||Runtime->ImpactCheck)
            UE_LOG(LogTemp,Display,TEXT("ARENA_MARK hero=%d serial=%u bone=%d shield=%d type=%d exposed=%d"),
                int(&After==&Game.a),Hit.serial,Local.bone,int(Local.shield),int(Mark.kind),int(Hit.detached));
#else
        (void)Mark;
#endif
    };
    if(!Game.trainingPell){
        RecordContact(Hero,PreHero,Game.a);
        RecordContact(Rival,PreRival,Game.b);
    }
    // The chest mark is now projected onto the actual outer mesh. Respond
    // only to this swing's confirmed point. Blocks, haft blows, missed
    // attacks and the training post keep their own presentation.
    auto SeatPoint=[&](int I,FPerformer& Striker,FPerformer& Victim,const Sand::Fighter& F,
                       const Sand::Fighter& Target,const Sand::Fighter& Before){
        auto& Brake=Runtime->Cadence.points[I];
        auto* Tool=Striker.Sword;
        if(!LiveImpact||Game.trainingPell||!F.intactPole()||Striker.Kit!=F.school||
           !Striker.Pose||!Striker.Skin||!Tool||!Tool->IsVisible()||!Tool->IsUsingAbsoluteRotation()||
           Tool->GetAttachParent()!=Striker.Skin||Tool->GetAttachSocketName()!=TEXT("hand_r")||
           !Victim.Skin||Striker.Fallen||Victim.Fallen){Brake={};return;}
        const auto Blade=FFallingWeapon::Attachment(Tool);
        if((Measured&(1u<<I))&&Target.touchSerial!=Before.touchSerial&&Before.slot==Target.slot){
            Brake={};
            const auto Owner=FCuirassContact::Owner(Game,Target);
            if(Owner!=INDEX_NONE){
                const auto& Track=Runtime->Cuirass.Tracks[Owner];
                if(Track.Count&&Track.Skin.Get()==Victim.Skin){
                    const auto& Site=Track.Seen[0];
                    const bool Metal=Site.layer==Sand::WoundLayer::Plate;
                    if(Site.serial==Target.touchSerial&&Site.kind==Sand::WoundKind::Puncture&&
                       (Metal||Site.layer==Sand::WoundLayer::Leather)&&
                       Site.bone>0&&Site.bone<Victim.Skin->GetNumBones()){
                        const auto Frame=Victim.Skin->GetSocketTransform(Victim.Skin->GetBoneName(Site.bone));
                        const auto Point=Frame.TransformPositionNoScale(WorldPoint(Site.point));
                        Brake.begin(Game,F,Target,FFallingWeapon::Point(Point),Blade.z,Metal);
                    }
                }
            }
        }
        if(!Brake.swing)return;
        Sand::FallingBlade::Frame Shape;
        Sand::FallingBlade::weapon(Shape,F.school,false);
        const auto Tip=Blade.origin+Blade.z*Shape.blade.b.z;
        const float Slide=Brake.follow(Game,F,Target,Tip,Blade.z,Dt,Striker.Pose->Cue.spear);
        if(Slide>.0001f){
            Tool->SetWorldLocation(WorldPoint(Blade.origin-Blade.z*Slide));
            Striker.Pose->PoleSlide=true;
        }
    };
    SeatPoint(0,Hero,Rival,Game.a,Game.b,PreRival);
    SeatPoint(1,Rival,Hero,Game.b,Game.a,PreHero);
    Runtime->SkinImpact.Step(Game,Hero,Rival);
    Runtime->Spectators.step(Game,Runtime->InputTest&&!Runtime->Step120?1.f/60:Dt,Runtime->Title,
        !Runtime->Arrival.active()&&!ShowingBoss,&Runtime->Gravel.Floor);
    Runtime->CrowdStones.Update(Runtime->Spectators,Runtime->Gravel);
    Runtime->SpectatorSound();
    Runtime->Gallery.React(Runtime->Clock,Runtime->Spectators,Game);
    Runtime->FrontRow.Update(GetWorld(),Game,Runtime->Spectators,Runtime->Clock,Runtime->Title);
    Runtime->Petals.size=0;
    if(Runtime->Spectators.activeFlowers){
        Runtime->Spectators.petals(Runtime->Petals,Runtime->Clock);
        Runtime->Upload(Geometry,3,Runtime->Petals);
        if(Geometry->GetMaterial(3)!=Geometry->GetMaterial(0))Geometry->SetMaterial(3,Geometry->GetMaterial(0));
    }else if(Geometry->GetProcMeshSection(3)&&Geometry->GetProcMeshSection(3)->ProcVertexBuffer.Num())
        Geometry->ClearMeshSection(3);
#if !UE_BUILD_SHIPPING
    if(Runtime->Tour&&(Runtime->CheckFrame==48||Runtime->CheckFrame==268||Runtime->CheckFrame==300)){
        const auto& S=Runtime->Spectators;
        bool Rising=false;
        for(int Sector=0;Sector<Sand::CrowdWave::Sectors;++Sector)
            Rising=Rising||S.wave.at(Sector,0).level[Sand::CrowdWave::Rise]>0;
        UE_LOG(LogTemp,Display,TEXT("D2_WAVE frame=%d cheer=%d flowers=%d rise=%d"),
            Runtime->CheckFrame,int(S.cheer>0),int(Runtime->Petals.size>0),int(Rising));
    }
#endif
    auto Meters=[](const FVector& Point){
        const FVector W=Point*.01;
        return Sand::V{float(W.X),float(W.Y),float(W.Z)};
    };
    for(auto& Drop:Game.dust)if(Drop.hitOwner){
        const auto* Victim=Drop.hitOwner==1?&Game.a:Game.bySlot(Drop.hitOwner-2);
        if(Drop.life>0&&Victim){
            auto& Actor=Drop.hitOwner==1?Hero:Game.card.teams()?Runtime->Team.Member[Victim->slot]:Rival;
            if(Drop.type==2){
                if(Actor.Shield&&Actor.Shield->IsVisible())
                    Drop.p=Meters(Actor.Shield->GetComponentLocation()+Actor.Shield->GetUpVector()*14);
            }else Drop.p=Meters(Actor.ImpactLocation(Drop.hitZone,*Victim,Drop.rightSide));
        }
        Drop.hitOwner=0;
    }
    const float ArenaFloor=Game.card.bridge()?Sand::DeckZ:0.f;
    auto WoundPoint=[&](const Sand::Fighter& Victim,int Zone,bool Right){
        auto& Actor=&Victim==&Game.a?Hero:Game.card.teams()?Runtime->Team.Member[Victim.slot]:Rival;
        return Meters(Actor.ImpactLocation(Zone,Victim,Right));
    };
    auto MarkPoint=[&](const Sand::Fighter& Victim,const Sand::WoundMark& Mark){
        auto& Actor=&Victim==&Game.a?Hero:Game.card.teams()?Runtime->Team.Member[Victim.slot]:Rival;
        if(Mark.valid()&&Actor.Skin&&Mark.bone>0&&Mark.bone<Actor.Skin->GetNumBones()){
            const FName Bone=Actor.Skin->GetBoneName(Mark.bone);
            if(HasFace(Actor,Mark.zone,Victim))
                return Meters(Actor.CastHead->GetComponentTransform().TransformPositionNoScale(WorldPoint(Mark.point)));
            if(!Actor.Skin->IsBoneHiddenByName(Bone)){
                const auto Frame=Actor.Skin->GetSocketTransform(Bone);
                return Meters(Frame.TransformPositionNoScale(WorldPoint(Mark.point)));
            }
        }
        return WoundPoint(Victim,Mark.zone,Mark.right);
    };
    Runtime->Trace.align(Runtime->Drops,Game,Dt,ArenaFloor,MarkPoint);
#if !UE_BUILD_SHIPPING
    // Track both sides. A counter can arrive after all of the first
    // victim's droplets have landed, while the camera is still rolling.
    const bool InspectSplash=Runtime->FootActionCheck&&Runtime->CheckFrame>=23&&Runtime->StepCase()<5;
    if(InspectSplash){
        const auto FreshCut=[&](int Id,const Sand::Fighter& F){
            if(Id<0||Id>=Sand::ImpactFlow::Actors)return;
            unsigned Seen=Runtime->Flow.roster[Id].seen;
            if(F.touchSerial-Seen>Sand::Fighter::TouchCount)Seen=F.touchSerial-Sand::Fighter::TouchCount;
            while(Seen!=F.touchSerial){
                const auto& H=F.touch(++Seen);
                if(H.serial!=Seen||H.guarded||H.measured.shield||!(H.depth>0)||
                   (H.action!=Sand::Slash&&H.action!=Sand::Thrust&&!H.detached))continue;
                UE_LOG(LogTemp,Display,TEXT("ARENA_STEP_WOUND c=%d f=%d owner=%d serial=%u zone=%d measured=%d depth=%.4f"),
                    Runtime->StepCase(),Runtime->StepFrame(),Id,H.serial,H.zone,int(H.measured.valid()),H.depth);
            }
        };
        FreshCut(0,Game.a);
        FreshCut(Game.b.slot+1,Game.b);
    }
#endif
#if !UE_BUILD_SHIPPING
    // Receiver QA uses a marked ballistic fan. It submits neither damage
    // nor stains. Only an intersection with a visible triangle can print.
    if(Runtime->Dailies.Active()&&(Runtime->Dailies.Drill==77||Runtime->Dailies.Drill==78)&&
       Runtime->Dailies.DuelAt&&Runtime->Dailies.Number==Runtime->Dailies.DuelAt+12){
        auto& Fan=Runtime->Flow;
        const auto Skull=Meters(Hero.Skin->GetSocketLocation(TEXT("head")));
        for(int J=0;J<13;J++)for(int K=-7;K<=7;K++){
            const float Across=K*(J>=10?.015f:.078f);
            Fan.drop(1,Skull+Sand::V{.93f,Across,(J-10)*.068f},{-5.f,0,.74f},0,.0105f,.009f,.013f*J);
        }
    }
#endif
    // ContactDrops owns the clear. Everything mounted to a receiver and
    // every liquid path is appended afterwards in the same upload.
    Runtime->Drops.draw(Runtime->Characters,Game);
    auto& Coat=Runtime->ArcTransfer;
    Coat.Begin(Game);
    const float SplashDt=Runtime->Paused?0.f:Sand::cap(Dt,0,.25f);
    if(!OutOfField&&!Dressing&&!Game.trainingPell&&
       (Runtime->Flow.emitted||Runtime->Jets.spray.emitted||Coat.Active)){
        const bool EyesOnly=Runtime->Director.First&&!FinalView&&!LossView;
        const bool Multi=PrivateCast&&Contest;
        if(Multi){
            for(int I=0;I<FPrivateCast::Count;++I){
                if(!Contest->room.seats[I].present)continue;
                auto& Seat=PrivateCast->Seats[I];
                const bool Self=I==Contest->local;
                if(Seat.Initialized)Coat.Actor(I,Self?Hero:Seat.Actor,Seat.Pose,Self&&EyesOnly);
            }
        }else{
            Coat.Actor(0,Hero,Game.a,EyesOnly);
            if(Game.card.teams()){
                for(int I=0;I<9;++I)if(const auto* F=Game.bySlot(I))Coat.Actor(1+I,Runtime->Team.Member[I],*F,false);
            }else Coat.Actor(Game.b.slot+1,Rival,Game.b,false);
        }
        auto Intercept=[&](Sand::ImpactFlow& Spray,bool Local){
            if(!SplashDt||Spray.bout!=Game.boutId||Game.roundTime+.0001f<Spray.clock)return;
            for(auto& Bead:Spray.arcs)if(Bead.width>.002f){
                int Source=Bead.owner;
                if(Multi&&Local)Source=Source==0?Contest->local:PrivateCast->Other;
                Coat.Strike(Bead,SplashDt,Source);
            }
        };
        Intercept(Runtime->Flow,true);
        Intercept(Runtime->Jets.spray,false);
        Coat.Paint(Runtime->Characters,SplashDt,Game.climate.rain);
    }
#if !UE_BUILD_SHIPPING
    if(Runtime->Dailies.Active()&&Runtime->Dailies.Number%6==0&&
       FParse::Param(FCommandLine::Get(),TEXT("ArenaJetStats"))){
        float Area=0;
        for(const auto& Stain:Game.ground.stains)Area+=Stain.area;
        UE_LOG(LogTemp,Display,TEXT("ARENA_TRANSFER frame=%d active=%d visible=%d crown=%u chest=%u board=%u face=%u arm=%u leg=%u hero=%u,%u,%u faceTris=%d pools=%u area=%.4f slips=%u"),
            Runtime->Dailies.Number,Coat.Active,Coat.Visible,Coat.Hits[0],Coat.Hits[1],Coat.Hits[6],Coat.Hits[7],Coat.Hits[2]+Coat.Hits[3]+Coat.Hits[8],
            Coat.Hits[4]+Coat.Hits[5],Coat.OwnerHits[0][1],Coat.OwnerHits[0][6],Coat.OwnerHits[0][7],
            int(Coat.Layers[0][7].Geometry.tris.size()),Game.ground.count,Area,Game.ground.slips);
    }
#endif
    Runtime->Flow.step(Game,Dt,ArenaFloor,WoundPoint);
    // Film and runoff consume receipts only. Misses, a shield and the
    // wooden pell must leave the attacking edge dry.
    auto InkEdge=[&](int I,FPerformer& Actor,const Sand::Fighter& F,
                     const Sand::Fighter::Touch* Hit,int Piece,bool Stance){
        if(I<0||I>=FPrivateCast::Count)return;
        Runtime->Steel[I].Step(Actor,F,Game.boutId,Runtime->Paused?0.f:Dt,
            Runtime->Flow,I,ArenaFloor,Game.climate.rain,Hit,Piece,Stance);
    };
    if(!OutOfField&&!Game.trainingPell&&!Dressing){
        if(PrivateCast&&Contest){
            for(int I=0;I<FPrivateCast::Count;++I){
                auto& Seat=PrivateCast->Seats[I];
                if(!Contest->room.seats[I].present){Runtime->Steel[I].Reset();continue;}
                InkEdge(I,I==Contest->local?Hero:Seat.Actor,Seat.Pose,
                    Seat.Transfer.serial?&Seat.Transfer:nullptr,0,true);
                Seat.Transfer={};
            }
        }else{
            auto Print=[&](int I,const Sand::Fighter& Before,const Sand::Fighter& Now){
                if(!(Measured&(1u<<I))||Now.slot!=Before.slot||Before.touchSerial==Now.touchSerial)
                    return static_cast<const Sand::Fighter::Touch*>(nullptr);
                return &Now.touch(Now.touchSerial);
            };
            InkEdge(0,Hero,Game.a,Print(0,PreRival,Game.b),Runtime->Blade.piece[0],false);
            InkEdge(Game.b.slot+1,Rival,Game.b,Print(1,PreHero,Game.a),Runtime->Blade.piece[1],false);
            if(Game.card.teams())for(int Slot=0;Slot<9;++Slot){
                if(Slot==Game.b.slot||!Runtime->Steel[Slot+1].Bout)continue;
                if(const auto* F=Game.bySlot(Slot))
                    InkEdge(Slot+1,Runtime->Team.Member[Slot],*F,nullptr,0,false);
            }
        }
    }
    if(PrivateCast&&Contest){
        // Each peer animates its confirmed hits on the matching skinned
        // performer. No new packet, contact, timing or damage is inferred.
        const Sand::Fighter* Players[FPrivateCast::Count]{};
        for(int I=0;I<FPrivateCast::Count;++I){
            if(!Contest->room.seats[I].present)continue;
            const auto& Seat=PrivateCast->Seats[I];
            if(Seat.Initialized&&(I==Contest->local||IsValid(Seat.Actor.Skin)))Players[I]=&Seat.Pose;
        }
        Runtime->Jets.field(Game,Dt,ArenaFloor,Players,[&](int I,const Sand::Fighter& Victim,
                                                           const Sand::WoundJet::Emitter& Port){
            auto& Actor=I==Contest->local?Hero:PrivateCast->Seats[I].Actor;
            return Meters(Actor.ImpactLocation(Port.zone,Victim,Port.right));
        });
    }else Runtime->Jets.step(Game,Dt,ArenaFloor,[&](const Sand::Fighter& Victim,const Sand::WoundJet::Emitter& Port){
        if(!Port.detached){
            Sand::WoundMark Origin{};
            Runtime->Trace.visible(Game,Victim,[&](const Sand::WoundMark& Hit){
                if(Hit.serial==Port.serial&&Hit.zone==Port.zone&&Hit.right==Port.right)Origin=Hit;
            });
            if(Origin.valid())return MarkPoint(Victim,Origin);
        }
        return WoundPoint(Victim,Port.zone,Port.right);
    });
    Runtime->Prints.paint(Runtime->Characters,Game,Dt,Runtime->Flow,Runtime->Jets.spray);
    Runtime->Flow.draw(Runtime->Characters,Sand::BloodPrint::Threshold);
    Runtime->Jets.draw(Runtime->Characters,Sand::BloodPrint::Threshold);
#if !UE_BUILD_SHIPPING
    if((Runtime->ImpactCheck||Runtime->TestTrips||Runtime->FootActionCheck||Runtime->ShieldCheck||
        ((Runtime->Dailies.Active()||Runtime->DirectionTest||PrivateCast)&&Runtime->Jets.opened&&FParse::Param(FCommandLine::Get(),TEXT("ArenaJetStats"))))&&
        (Game.contacts||Runtime->CheckFrame%4==0)){
        const auto& Jet=Runtime->Jets;
        UE_LOG(LogTemp,Display,TEXT("ARENA_JET frame=%d opened=%u pulses=%u links=%d peak_cm=%.2f reach_cm=%.2f emitted=%u landed=%u"),
               Runtime->Dailies.Active()?Runtime->Dailies.Number:Runtime->CheckFrame,Jet.opened,Jet.shots,Jet.connections,100*Jet.peak,100*Jet.reach,Jet.spray.emitted,Jet.spray.landed);
    }
#endif
    const int Streaks=Sand::SplashStrand::draw(Runtime->Characters,Runtime->Flow);
#if !UE_BUILD_SHIPPING
    if(InspectSplash&&Streaks>0){
        const auto& Stream=Runtime->Flow;
        int PlayerTrails=0,FoeTrails=0;
        Sand::SplashStrand::Sample Samples[Sand::SplashStrand::Rings];
        for(unsigned I=0;I<Sand::ImpactFlow::Capacity&&I<Stream.emitted&&PlayerTrails+FoeTrails<Streaks;++I){
            const auto& Drop=Stream.arcs[(Stream.emitted-1u-I)%Sand::ImpactFlow::Capacity];
            if(!Sand::SplashStrand::path(Drop,Samples))continue;
            PlayerTrails+=int(Drop.owner==0);
            FoeTrails+=int(Drop.owner==Game.b.slot+1);
        }
        UE_LOG(LogTemp,Display,TEXT("ARENA_STEP_SPRAY c=%d f=%d count=%d hero=%d foe=%d"),
            Runtime->StepCase(),Runtime->StepFrame(),Streaks,PlayerTrails,FoeTrails);
    }
#else
    (void)Streaks;
#endif
    // Drop geometry clears section 0 once. Both socket ends and all the
    // ballistic droplets must be appended afterwards and uploaded together.
    int Joined=0,Loose=0;
    auto AppendCut=[&](FVector At,FVector Out,FVector Along,int Zone,float Seconds,bool Ankle,bool Detached,
            FPerformer::FSource* Piece=nullptr,float Width=0){
        if(Piece&&Piece->Paint(Zone,Geometry->GetMaterial(0),Runtime->LoosePatch,*Runtime)){
            ++Loose;return;
        }
        if(Sand::WoundSurface::append(Runtime->Characters,Meters(At),Meters(Out).unit(),Meters(Along).unit(),
            Zone,Seconds,Ankle,Sand::WoundSurface::radius(Zone,Ankle),Detached,true,Width)){
            if(Detached)++Loose;else ++Joined;
        }
    };
    int SurfaceMarks=0;
    auto DrawMarks=[&](const FPerformer& Actor,const Sand::Fighter& Victim){
        if(!Actor.Skin||!Actor.Skin->IsVisible())return;
        Runtime->Trace.visible(Game,Victim,[&](const Sand::WoundMark& Raw){
            const auto Mark=Runtime->Cuirass.View(Game,Actor,Victim,Raw);
            if(Mark.bone>=Actor.Skin->GetNumBones())return;
            const auto Bone=Actor.Skin->GetBoneName(Mark.bone);
            const bool UseFace=HasFace(Actor,Mark.zone,Victim);
            if(!UseFace&&Actor.Skin->IsBoneHiddenByName(Bone))return;
            if(Runtime->SkinImpact.Paint(Runtime->Characters,Game,Actor,Victim,Mark)){
                ++SurfaceMarks;
                return;
            }
            const auto PoseAt=UseFace?Actor.CastHead->GetComponentTransform():Actor.Skin->GetSocketTransform(Bone);
            const bool Covered=Mark.zone==Sand::Chest||
                (Mark.zone==Sand::Head&&Actor.Helm&&Actor.Helm->IsVisible())||
                (Mark.zone==Sand::Arm&&Mark.right&&Victim.school!=Sand::School::Retiarius);
            if(FCuirassContact::Append(Runtime->Characters,Mark,
                Meters(PoseAt.TransformPositionNoScale(WorldPoint(Mark.point))),
                Meters(PoseAt.TransformVectorNoScale(WorldPoint(Mark.normal))),
                Meters(PoseAt.TransformVectorNoScale(WorldPoint(Mark.tangent))),Covered))++SurfaceMarks;
        });
    };
    Hero.VisitCuts(Dt,AppendCut);
    DrawMarks(Hero,Game.a);
    if(Game.card.teams()){
        for(auto& Member:Runtime->Team.Member)Member.VisitCuts(Dt,AppendCut);
        for(int I=0;I<Sand::ContactDrops::Owners-1;++I)
            if(const auto* Other=Game.bySlot(I))DrawMarks(Runtime->Team.Member[I],*Other);
    }else{
        Rival.VisitCuts(Dt,AppendCut);
        DrawMarks(Rival,Game.b);
#if !UE_BUILD_SHIPPING
        if((Runtime->DirectionTest||Runtime->SurfaceCheck||Runtime->ImpactCheck||Runtime->PoleCheck||Runtime->FractureCheck||
            FParse::Param(FCommandLine::Get(),TEXT("ArenaSkinCheck")))){
            for(int32 I=0;I<2;++I){
                const auto& S=Runtime->SkinImpact.Info[I];
                if(!S.Serial||(!Game.contacts&&S.Code!=1&&Runtime->CheckFrame%20))continue;
                UE_LOG(LogTemp,Display,TEXT("ARENA_SKIN f=%d side=%d serial=%u bone=%d code=%d vertices=%d faces=%d active=%d painted=%d age=%.4f press=%.4f swell=%.4f min_mm=%.4f max_mm=%.4f"),
                    Runtime->CheckFrame,I,S.Serial,S.Bone,S.Code,S.Vertices,S.Faces,S.Active,S.Painted,S.Age,S.Press,S.Swell,S.MinMM,S.MaxMM);
            }
        }
#endif
    }
#if !UE_BUILD_SHIPPING
    if(Runtime->DirectionTest&&SurfaceMarks>0&&Runtime->CheckFrame%24==0)
        UE_LOG(LogTemp,Display,TEXT("ARENA_SURFACE frame=%d marks=%d"),Runtime->CheckFrame,SurfaceMarks);
    if((Runtime->ImpactCheck||Runtime->Reel)&&Joined&&
       (Runtime->CheckFrame%12==0||Game.contacts))
        UE_LOG(LogTemp,Display,TEXT("ARENA_WOUND frame=%d parent=%d part=%d jets=%u floor=%u"),
            Runtime->CheckFrame,Joined,Loose,Runtime->Flow.emitted,Runtime->Flow.landed);
    if(Runtime->ImpactCheck&&Game.contacts)
        UE_LOG(LogTemp,Display,TEXT("ARENA_FLOW frame=%d hits=%u jets=%u landed=%u verts=%d"),
            Runtime->CheckFrame,Runtime->Flow.events,Runtime->Flow.emitted,Runtime->Flow.landed,Runtime->Characters.size);
#endif
    Runtime->Gravel.Grains(Runtime->Characters);
    if(Game.trainingPell)Runtime->Practice.Post.Chaff(Runtime->Characters);
    if(!Runtime->Title&&!Runtime->Arrival.active()&&Runtime->Weather.HasTracks){
        const auto& Skid=Runtime->Tracks.Skid;
        Skid.append(Runtime->Characters);
#if !UE_BUILD_SHIPPING
        if(Runtime->FootActionCheck&&Runtime->CheckFrame>=23&&Runtime->StepCase()<5&&
           (Skid.active||Runtime->StepFrame()==145)){
            UE_LOG(LogTemp,Display,TEXT("ARENA_SKID c=%d f=%d live=%d sand=%u mud=%u"),
                   Runtime->StepCase(),Runtime->StepFrame(),Skid.active,
                   Skid.emitted[Sand::SandWake::Dust],Skid.emitted[Sand::SandWake::Mud]);
        }
#endif
    }
    if(Runtime->Shade.Begin(Geometry->GetOwner(),Runtime->Graphics.IsLite()&&Game.field&&
        !Runtime->Title&&!Runtime->Arrival.active()&&!FinalView&&!LossView,Game.card.bridge())){
        auto Add=[&](const FPerformer& Man,const Sand::Fighter& F){
            if((Game.a.p-F.p).len()<16.f)Runtime->Shade.Add(Man,F,Runtime->Terrain);
        };
        Add(Hero,Game.a);
        if(!Game.trainingPell)Add(Rival,Game.b);
        if(Runtime->Team.Visible)for(const auto& Lane:Game.lanes){
            Add(Runtime->Team.Member[Lane.ally.slot],Lane.ally);
            Add(Runtime->Team.Member[Lane.rival.slot],Lane.rival);
        }
        if(PrivateCast&&Contest)for(int I=0;I<FPrivateCast::Count;++I){
            if(I==Contest->local||I==PrivateCast->Other||!Contest->room.seats[I].present)continue;
            const auto& Seat=PrivateCast->Seats[I];
            Add(Seat.Actor,Seat.Pose);
        }
        Runtime->Shade.End();
    }
    Runtime->Upload(Geometry,0,Runtime->Characters);
    Sand::Camera Cam(Game);
    ViewCamera->GateOffset=FVector2D::ZeroVector;
    auto* Camera=ViewCamera->GetCameraComponent();
    auto& Post=Camera->PostProcessSettings;
    FVector Eye=WorldPoint(Cam.eye),Aim=WorldPoint(Cam.look);
    float Lens=Game.focused?62.f:69.f;
    Post.DepthOfFieldFstop=7;
    Post.bOverride_DepthOfFieldSensorWidth=Dressing;
    Post.bOverride_DepthOfFieldMinFstop=Dressing;
    Post.DepthOfFieldFocalDistance=395;
    bool ShotChange=false;
    const bool Eyes=Game.field&&Runtime->Director.First&&!Runtime->Title&&!Hero.Head&&!FinalView&&!LossView;
    if(Hero.Hair)Hero.Hair->SetVisibility(!Eyes&&Hero.HairShown(),false);
    if(Hero.Helm)Hero.Helm->SetVisibility(!Eyes&&!Hero.Head,false);
    if(Hero.CastHead&&!Hero.Head)Hero.CastHead->SetVisibility(!Eyes,false);
    const float Harm=Runtime->Title?0.f:Sand::cap(Game.a.flash*3.f+Game.a.trauma.dizzy*.24f+
        (1.f-Game.a.hp/Game.a.maxHp)*.16f+FMath::Min(Game.a.bleed*.02f,.18f));
    Post.AutoExposureBias=.48f+(!Runtime->Title&&Game.entry.enabled?.58f*(1.f-Game.entry.outside):0.f);
    if(Runtime->Arrival.shot==Sand::StoryEntrance::Shot::Oath)Post.AutoExposureBias-=.69f;
    Post.VignetteIntensity=Runtime->Title?.49f:.24f+Harm*.54f;
    Post.bOverride_ColorSaturation=true;
    Post.ColorSaturation=FVector4(1,1,1,1.f-Harm*.46f);
    if(Runtime->Title){
        float Clock=Runtime->Clock;
        FVector Center=WorldPoint(Game.a.p);
        Eye=Center+FVector(201+6*cosf(Clock*.24f),-85+10*sinf(Clock*.23f),148+2*sinf(Clock*.51f));
        Aim=Center+FVector(-4,37,151);
        Lens=36;
        if(!Dressing&&Hall.Screen==FPrivateLobby::Page::Joined){
            // Look across the field while both teams assemble. The title
            // portrait stays below the lower edge of this establishing shot.
            Eye=Center+FVector(-610.f,-178.f,644.f);
            Aim=Center+FVector(3180.f,92.f,434.f);
            Lens=66.f;
        }
        if(Dressing){
            // Keep the plume, shoulders and sword hilt inside the portrait
            // without altering the hero used by the campaign.
            Eye=Center+FVector(516.f,-184.f+2.f*sinf(Clock*.27f),142.f);
            Aim=Center+FVector(12.f,11.f,110.f);
            Lens=32.6f;
            Post.DepthOfFieldSensorWidth=46.f;
            Post.DepthOfFieldMinFstop=1.2f;
#if !UE_BUILD_SHIPPING
            if(Runtime->RoomTest.PortraitPass){
                Eye=Center+FVector(218.f,-76.f,166.f);
                Aim=Center+FVector(0.f,0.f,167.f);
                Lens=27.5f;
                Post.DepthOfFieldSensorWidth=36.f;
            }
#endif
        }
        Post.DepthOfFieldFstop=Dressing?1.88f:2.2f;
        Post.AutoExposureBias-=Dressing?.17f:.31f;
        Post.DepthOfFieldFocalDistance=(Eye-Center-FVector(6,0,161)).Length();
        if(Dressing&&Choice&&Choice->weapon==2){
            // Keep the near spearhead legible as well as the fighter's eyes.
            const float Near=FMath::Max(0.f,FMath::Cos(Hall.PoseAngle));
            Post.DepthOfFieldFstop+=.85f*Near;
            Post.DepthOfFieldFocalDistance-=60.f*Near;
        }
#if !UE_BUILD_SHIPPING
        if(Dressing&&Runtime->RoomTest.PortraitPass){
            Post.DepthOfFieldFocalDistance=(Eye-Center-FVector(6,0,161)).Length();
            Post.DepthOfFieldFstop=1.25f;
        }
#endif
    }else if(Runtime->Arrival.active()){
        Runtime->StoryView(Eye,Aim,Lens,Post);
    }else if(ShowingBoss){
        Eye=WorldPoint(BossView.eye);Aim=WorldPoint(BossView.aim);Lens=BossView.lens;
        Runtime->Director.Fresh=true;
        Post.DepthOfFieldFocalDistance=(Eye-Aim).Length();Post.DepthOfFieldFstop=4;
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
    }else if(FinalView||LossView){
        auto Clear=[&](Sand::V From,Sand::V To){
            FHitResult Wall;
            FCollisionQueryParams Params;
            Params.AddIgnoredActor(Hero.Skin->GetOwner());
            Params.AddIgnoredActor(Rival.Skin->GetOwner());
            const bool Blocked=GetWorld()->SweepSingleByChannel(Wall,WorldPoint(From),WorldPoint(To),
                FQuat::Identity,ECC_Camera,FCollisionShape::MakeSphere(8.f),Params);
            return Blocked?FMath::Max(0.f,Wall.Time-.025f):1.f;
        };
        const auto Other=FFallingWeapon::Point(Rival.Skin->GetSocketLocation(TEXT("spine_01")));
        const auto Shot=LossView?Runtime->Loss.frame(Game,
            FFallingWeapon::Point(Hero.Skin->GetSocketLocation(TEXT("spine_01"))),Other,Dt,Clear):
            Runtime->LastView.frame(Game,Runtime->Closing,Other,Dt,Clear,
                FFallingWeapon::Point(Rival.Skin->GetSocketLocation(TEXT("head"))),
                FFallingWeapon::Point(Rival.Skin->GetSocketTransform(TEXT("head")).GetUnitAxis(EAxis::X)*100.));
        // The isolated reverse angle is a separate camera cut. Matte only
        // foreground props in that view. The grip, collision and drops keep
        // simulating, even when the player skips straight back to combat.
        if(FinalView&&Runtime->LastView.take>=2&&(!Runtime->Dailies.Active()||!Runtime->Dailies.Angle)){
            Runtime->ClearSight(PlayerOwner,Rival.Sword);
            Runtime->ClearSight(PlayerOwner,Rival.Shield);
            if(Runtime->LastView.take==3){
                Runtime->ClearSight(PlayerOwner,Hero.Sword);
                Runtime->ClearSight(PlayerOwner,Hero.Shield);
            }
        }
        if(FinalView&&Runtime->LastView.take==3){
            Post.ColorSaturation=FVector4(1,1,1,.84f);
            Post.VignetteIntensity=.33f;
        }
        if(LossView){
            const float Dusk=Sand::DefeatScene::fade(Game.wait,.12f,2.51f);
            Post.ColorSaturation=FVector4(1,1,1,.91f-.68f*Dusk);
            Post.AutoExposureBias-=.14f+.30f*Dusk;
            Post.VignetteIntensity=.36f+.24f*Dusk;
        }
        Eye=WorldPoint(Shot.eye);Aim=WorldPoint(Shot.aim);Lens=Shot.fov;
        ShotChange=Shot.edit;
        Runtime->Director.Fresh=true;
        Post.DepthOfFieldFstop=(LossView?Runtime->Loss.take:Runtime->LastView.take)==1?5.6f:3.8f;
        Post.DepthOfFieldFocalDistance=(Eye-Aim).Length();
    }else if(!Game.playerView&&Game.phase!=Sand::Fight){
        const bool PlayerDown=Game.a.hp<=0;
        auto& Down=PlayerDown?Hero:Rival;
        FVector Center=WorldPoint(PlayerDown?Game.a.p:Game.b.p);
        FVector Direction=WorldPoint(PlayerDown?Game.a.push:Game.b.push).GetSafeNormal();
        if(Direction.IsNearlyZero())Direction=FVector::ForwardVector;
        float U=Sand::cap(Game.wait/.96f),T=U*U*(3-2*U);
        Eye=Center+(FVector::UpVector^Direction)*(305-40*T)+Direction*(97-154*T)+FVector(0,0,104-41*T);
        Aim=FMath::Lerp(Center+FVector(0,0,94),Down.Skin->GetSocketLocation("spine_01"),double(T));
        Lens=52;Post.DepthOfFieldFstop=3.5;
        Post.DepthOfFieldFocalDistance=(Eye-Aim).Length();
    }else if(Game.field){
        Runtime->Director.Frame(Game,Dt,Hero.Skin->GetSocketLocation("head"),Hero.Saddle,Eye,Aim,Lens);
        int32 ViewWidth=0,ViewHeight=0;
        PlayerOwner->GetViewportSize(ViewWidth,ViewHeight);
        Runtime->Director.Correction(Game,Hero,Rival,GetWorld(),Dt,ViewHeight>0?float(ViewWidth)/ViewHeight:1.77778f,Eye,Aim,Lens);
        auto ImpactSweep=[&](Sand::V From,Sand::V To){
            FHitResult ContactWall;
            FCollisionQueryParams ImpactQuery;
            if(Hero.Skin)ImpactQuery.AddIgnoredActor(Hero.Skin->GetOwner());
            const bool HitWall=GetWorld()->SweepSingleByChannel(ContactWall,WorldPoint(From),WorldPoint(To),
                FQuat::Identity,ECC_Camera,FCollisionShape::MakeSphere(8.f),ImpactQuery);
            return HitWall?FMath::Max(0.f,ContactWall.Time-.02f):1.f;
        };
        const FVector ContactOffset=WorldPoint(Runtime->Cadence.place(Game,
            FFallingWeapon::Point(Eye),FFallingWeapon::Point(Aim),Runtime->Blade.cursor.capture,ImpactSweep));
        Eye+=ContactOffset;Aim+=ContactOffset;
        Lens-=Runtime->Cadence.accent.fov();
        ViewCamera->GateOffset=Runtime->Director.GateOffset;
        Post.DepthOfFieldFocalDistance=800.f;Post.DepthOfFieldFstop=16.f;
#if !UE_BUILD_SHIPPING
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
    }else{
        Lens-=Game.a.charging*6+Game.shake*15;
        Eye.Z-=Game.focused?40:14;
        if(Game.focused){
            Eye=FMath::Lerp(Aim,Eye,.98);
            Post.DepthOfFieldFocalDistance=(Eye-Aim).Length();
        }
    }
#if !UE_BUILD_SHIPPING
    if(Runtime->StandCheck||Runtime->Cards||Runtime->ShieldCheck||Runtime->ImpactCheck||Runtime->Technical||Runtime->Tour)
        ViewCamera->GateOffset=FVector2D::ZeroVector;
    if(Runtime->Cards)Runtime->CardView(Rival,Eye,Aim,Lens,Post);
    if(Runtime->ShieldCheck)Runtime->ShieldView(Eye,Aim,Lens,Post);
    if(Runtime->TestTrips){
        ViewCamera->GateOffset=FVector2D::ZeroVector;
        Runtime->TripView(Eye,Aim,Lens,Post);
        if(Runtime->TripFilm)Runtime->PhysicsShot(TEXT("TripFilm"),Runtime->CheckFrame-1);
    }
    if(Runtime->FractureCheck){
        ViewCamera->GateOffset=FVector2D::ZeroVector;
        Runtime->FractureView(Rival,Eye,Aim,Lens,Post);
    }
    if(Runtime->PoleCheck){
        ViewCamera->GateOffset=FVector2D::ZeroVector;
        Runtime->PoleView(Rival,Eye,Aim,Lens,Post);
        Runtime->FilmContact(Runtime->PoleDone,Runtime->PoleFile,Runtime->PoleCase,Runtime->PoleRun.run.age);
    }
    if(Runtime->SurfaceCheck){
        ViewCamera->GateOffset=FVector2D::ZeroVector;
        Runtime->SurfaceView(Rival,SurfaceMarks,Eye,Aim,Lens,Post);
        Runtime->FilmContact(Runtime->SurfaceDone,Runtime->SurfaceFile,Runtime->SurfaceCase,Runtime->SurfaceRun.age);
    }
    if(Runtime->FootActionCheck){
        ViewCamera->GateOffset=FVector2D::ZeroVector;
        Runtime->StepObserve(Eye,Aim,Lens);
        Post.DepthOfFieldFstop=11;Post.DepthOfFieldFocalDistance=(Eye-Aim).Length();
    }
    if(Runtime->ImpactCheck)Runtime->ImpactView(Eye,Aim,Lens,Post);
    if(Runtime->SectionTest){
        ViewCamera->GateOffset=FVector2D::ZeroVector;
        Runtime->SectionView(Eye,Aim,Lens,Post);
    }
    if(Runtime->StandCheck){
        Runtime->StandView(Eye,Aim,Lens,Post);
        Runtime->StandObserve(Runtime->KingSpeaking(),Runtime->CrowdStones.Rendered);
    }
    if(Runtime->Technical)Runtime->TrialView(Rival,Eye,Aim,Lens,Post);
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
    if(Runtime->Dailies.Active())Runtime->Dailies.Camera(*Runtime,Eye,Aim,Lens,Post);
    if(!AtCourt&&!Runtime->Paused&&!PrivateCast&&!Runtime->Graphics.IsLite()&&!Game.trainingPell){
        auto Visible=[&](const FPerformer& Actor){
            if(!Actor.Skin)return false;
            const FVector FromEye=Actor.Skin->GetSocketLocation(TEXT("head"))-Eye;
            return FromEye.SizeSquared()<385.*385.&&(FromEye|(Aim-Eye))>0.;
        };
        const auto Line=Runtime->Track.voices.caption();
        const bool Saying=FinalView&&Runtime->Closing.farewell>Game.wait;
        const float Level=Saying?Runtime->Track.voices.articulation(Line.duration-Line.remaining):0.f;
        if(!Eyes&&(Runtime->Title||Visible(Hero)))
            Runtime->HeroFace.Drive(Hero,Game.a,Game.b,Game,Dt,0,false,Runtime->Title);
        if(!Runtime->Title&&Visible(Rival))
            Runtime->FoeFace.Drive(Rival,Game.b,Game.a,Game,Dt,Level,Saying);
    }
    Runtime->FX.Frame(Geometry,Game,Eye,Aim,Runtime->Clock,Runtime->Impacts.panels);
    Runtime->Weather.Render(Geometry,Game,Eye,Aim,Runtime->Clock,Dt,AtCourt);
    FRotator Angle=(Aim-Eye).Rotation();
    if(!Runtime->Title&&!Runtime->Arrival.active()&&Game.phase==Sand::Fight&&Runtime->Entrance<=0)Angle.Roll=Runtime->Director.Bank;
    if(Runtime->Dailies.Active()&&Runtime->Dailies.Angle>0)Angle.Roll=0;
#if !UE_BUILD_SHIPPING
    ShotChange|=Runtime->SurfaceCheck&&Runtime->SurfaceRun.capture()==3;
#endif
    PlaceArenaCamera(PlayerOwner,ViewCamera,Eye,Angle,ShotChange);
    int32 W,H;PlayerOwner->GetViewportSize(W,H);
    // The lens already includes the aspect adjustment. Reserve the authored
    // gate for story shots and let player-controlled views use the full window.
    const bool FieldView=Game.field&&!Runtime->Title&&!Runtime->Arrival.active()&&
        Runtime->Entrance<=0&&Game.phase==Sand::Fight;
    Camera->SetConstraintAspectRatio(!FieldView);
    Camera->bOverrideAspectRatioAxisConstraint=FieldView;
    if(FieldView)Camera->SetAspectRatioAxisConstraint(AspectRatio_MaintainXFOV);
    if(H>0)Camera->SetFieldOfView(2.f*FMath::RadiansToDegrees(FMath::Atan(
        FMath::Tan(FMath::DegreesToRadians(Lens*.5f))*FMath::Clamp(float(W)/H,1.25f,2.5f)/1.77778f)));
#if !UE_BUILD_SHIPPING
    if(Runtime->ShopTest)Runtime->ShopObserve();
    if(Runtime->Reel)Runtime->Capture();
    if(Runtime->RingTest)Runtime->RingObserve(Rival,Eye,Aim,Lens,W,H);
    if(Runtime->Chapters)Runtime->ChapterObserve(Rival);
    if(Runtime->TeamTest)Runtime->TeamCheck();
#endif
    Runtime->Mixer.listen(Game,Runtime->Spectators.wave,Dt,
        {float(Eye.X*.01),float(Eye.Y*.01),float(Eye.Z*.01)},
        {float(Aim.X-Eye.X),float(Aim.Y-Eye.Y),float(Aim.Z-Eye.Z)},Runtime->Title||Runtime->Arrival.active());
    Runtime->Stands.listen({float(Eye.X*.01),float(Eye.Y*.01),float(Eye.Z*.01)},
        {float(Aim.X-Eye.X),float(Aim.Y-Eye.Y),float(Aim.Z-Eye.Z)});
    Runtime->Audio(CrowdSound);
    if(Runtime->Meter.Run&&Runtime->Meter.Observe(Game,Runtime->Video,W,H))return;
    if(Runtime->PortableFrame>=0){
        const int Sample=++Runtime->PortableFrame;
        if(Sample==90){
            const bool Ready=Runtime->Title&&Runtime->Mixer.ready&&Pigments&&Runtime->BookFace.IsValid()&&
                Runtime->Track.voices.count()>0&&Runtime->Stands.ready()&&
                Runtime->InstrumentBank.Num()==Sand::BattleScore::BankWords&&
                IFileManager::Get().FileSize(*(FPaths::ProjectContentDir()/TEXT("Movies/BbaebiusPrologue.mp4")))>100000000;
            if(!Ready){FPlatformMisc::RequestExitWithStatus(false,3);return;}
            const auto File=FPaths::ProjectSavedDir()/TEXT("PortableTitle.png");
            FScreenshotRequest::RequestScreenshot(File,false,false);
            const auto Record=FPaths::ProjectSavedDir()/TEXT("PortableCheck.txt");
            FFileHelper::SaveStringToFile(FString::Printf(
                TEXT("Rendered title, manuscript, game audio bank and opening are present. Voices=%d instruments=%d stands=1 preset=%d method=%s pct=%.2f cap=%d sm6=%d"),
                int32(Runtime->Track.voices.count()),int32(Sand::BattleScore::Tracks),Runtime->Graphics.Preset,
                *Runtime->Video.Label,Runtime->Video.Percent,Runtime->Graphics.LimitFPS(),
                int32(GMaxRHIFeatureLevel>=ERHIFeatureLevel::SM6)),*Record);
        }else if(Sample>=99){
            FPlatformMisc::RequestExit(false);
        }
    }
}

#include "Manuscript.inl"

void AArenaHUD::DrawHUD()
{
    Super::DrawHUD();
    if(!Canvas || !Runtime)return;
    if(Runtime->Dailies.Active()&&!Runtime->Dailies.HUD)return;
#if WITH_EDITOR
    if(Runtime->Lab)return;
#endif
    auto& R=*Runtime;
#if !UE_BUILD_SHIPPING
    if(R.TestTrips||R.PoleCheck||R.SurfaceCheck||(R.FractureCheck&&!R.FracturePOV&&!R.FractureFirst)||R.ShieldCheck||(R.ImpactCheck&&!R.NerveCheck)||R.Tour||R.Technical||(R.Cards&&!R.CardHUD()))return;
#endif
    const auto& G=R.Duel;
    float W=Canvas->SizeX,H=Canvas->SizeY,S=FMath::Min(W/1440.f,H/810.f);
#if !UE_BUILD_SHIPPING
    if((R.Probe.Frame==55 || (R.ViewTest&&(R.CheckFrame==45||R.CheckFrame==53||
        R.CheckFrame==69||R.CheckFrame==88||R.CheckFrame==178||R.CheckFrame==198||R.CheckFrame==220)))&&W>0&&H>0){
        auto Ratio=[&](FVector P){
            FVector2D Pixel;
            if(!PlayerOwner->ProjectWorldLocationToScreen(P,Pixel))return FVector2D(-1,-1);
            return FVector2D(Pixel.X/W,Pixel.Y/H);
        };
        const auto PlayerHead=Ratio(WorldPoint(G.a.p)+FVector(0,0,163));
        const auto PlayerFeet=Ratio(WorldPoint(G.a.p));
        const auto EnemyHead=Ratio(WorldPoint(G.b.p)+FVector(0,0,163));
        const auto Feet=Ratio(WorldPoint(G.b.p));
        const auto CameraEye=ViewCamera->GetActorLocation();
        const auto Angles=ViewCamera->GetActorRotation();
        UE_LOG(LogTemp,Display,TEXT("ARENA_COMPOSITION frame=%d width=%.0f height=%.0f first=%d side=%.0f hero=%.4f,%.4f stance=%.4f,%.4f rival=%.4f,%.4f feet=%.4f,%.4f eye=%.1f,%.1f,%.1f yaw=%.2f tilt=%.2f offset=%.3f,%.3f"),
            R.ViewTest?R.CheckFrame:R.Probe.Frame,W,H,int(R.Director.First),R.Director.Shoulder,
            PlayerHead.X,PlayerHead.Y,PlayerFeet.X,PlayerFeet.Y,EnemyHead.X,EnemyHead.Y,Feet.X,Feet.Y,
            CameraEye.X,CameraEye.Y,CameraEye.Z,Angles.Yaw,Angles.Pitch,ViewCamera->GateOffset.X,ViewCamera->GateOffset.Y);
    }
#endif
    if(S<=0)return;
    float X0=(W-1440*S)*.5f, Y0=(H-810*S)*.5f;
    using C=FLinearColor;
    const C Paper(1,.92f,.75f),Gold(.88f,.64f,.32f),Ink(.011f,.009f,.013f,.94f),
        Ash(.68f,.65f,.61f),Red(.59f,.072f,.048f),Wine(.14f,.016f,.012f,.87f),Blue(.19f,.48f,.49f);
    auto Text=[&](const FString& T,float X,float Y,float Size,C Color,bool Center=true,bool Shadow=true,float Limit=0.f){
        FSlateFontInfo Font=R.BookFace?FSlateFontInfo(R.BookFace,Size*S):UEngine::GetLargeFont()->GetLegacySlateFontInfo();
        Font.Size=FMath::Max(8.f,Size*S);
        if(!R.BookFace&&Size>=18)Font.TypefaceFontName=FName(TEXT("Bold"));
        if(Limit>0&&FSlateApplication::IsInitialized()){
            const auto Metrics=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
            const float Width=Metrics->Measure(T,Font).X;
            if(Width>Limit*S)Font.Size=FMath::Max(8.f,Font.Size*Limit*S/Width);
        }
        FCanvasTextItem Item(FVector2D(X0+X*S,Y0+Y*S),FText::FromString(T),Font,Color);
        Item.Font=R.BookFace?BookCanvasFont.Get():UEngine::GetLargeFont();
        Item.bCentreX=Center;
        Item.bCentreY=true;
        if(Shadow)Item.EnableShadow(C(0,0,0,.75f),FVector2D(1,1));
        Canvas->DrawItem(Item);
    };
    auto Box=[&](float X,float Y,float DX,float DY,C Color){
        DrawRect(Color,X0+X*S,Y0+Y*S,DX*S,DY*S);
    };
    auto Line=[&](float A,float B,float U,float V,C Color,float Size=1.5f){
        DrawLine(X0+A*S,Y0+B*S,X0+U*S,Y0+V*S,Color,Size*S);
    };
    ON_SCOPE_EXIT{
        if(R.Journal.Until>FPlatformTime::Seconds()&&!R.Lounge.Active()){
            Box(970,99,428,51,C(.03f,.021f,.016f,.86f));
            Text(R.Journal.Toast,1184,125,17,Paper,true,true,410);
        }
    };
#include "ArenaCanvasTools.inl"
#include "PrivateCanvas.inl"
#include "TrainingCanvas.inl"
    const TCHAR* Names[]={BBA_TEXT("마르쿠스 아틸리우스","Marcus Atilius"),BBA_TEXT("켈라두스","Celadus"),BBA_TEXT("우르비쿠스","Urbicus"),BBA_TEXT("힐라루스","Hilarus"),BBA_TEXT("플람마","Flamma")};
    using StoryStage=Sand::Prologue::Stage;
    if(R.Story.stage==StoryStage::Playing||R.Story.stage==StoryStage::FadeOut){
        DrawRect(C::Black,0,0,W,H);
        if(StoryTexture&&R.Story.position>0.){
            DrawTexture(StoryTexture,X0,Y0,1440*S,810*S,0,0,1,1,C::White,BLEND_Opaque);
        }
        if(StoryTexture&&Sand::Language::english){
            const auto Now=R.Story.position;
            if(Sand::Language::matte(Now))
                DrawRect(C::Black,X0,Y0+S*725,1440*S,86*S);
            if(const auto* Vow=Sand::Language::opening(Now))
                Text(FString(Vow),720,758,22,Paper,true,true,1296);
        }
        if(R.Story.position>.5&&R.Story.position<4.5)
            Text(BBA_TEXT("SPACE   건너뛰기","SPACE   Skip"),1322,774,13,Paper);
        DrawRect(C(0,0,0,R.Story.darkness()),0,0,W,H);
        return;
    }
    if(R.Story.stage==StoryStage::EnterArena){
        DrawRect(C::Black,0,0,W,H*.087f);
        DrawRect(C::Black,0,H*.913f,W,H*.087f);
        DrawRect(C(0,0,0,R.Story.darkness()),0,0,W,H);
        return;
    }
    const auto Spoken=R.Track.voices.caption();
    // The recording IDs are stable, including banks made before the rename.
    auto DisplayLine=[&](std::string_view Raw){
        FString Line=R.CueText(Raw);
        Line.ReplaceInline(TEXT("배민우"),TEXT("배비우스"));
        Line.ReplaceInline(TEXT("민우야"),TEXT("배비우스야"));
        if(Line==TEXT("민우"))Line=TEXT("배비우스");
        return FString(Sand::Language::authored(*Line));
    };
    const FString SpokenLine=DisplayLine(Spoken.text);
    const FString Speaker=DisplayLine(Spoken.speaker);
    auto Say=[&](const FString& Name,const FString& LineText,float Y){
        const int Length=LineText.Len();
        if(!Length)return;
        const bool Split=Length>(Sand::Language::english?66:38);
        int Cut=Split?FMath::Min(44,Length/2):Length;
        if(Split){
            const int Middle=Cut;
            while(Cut>Middle-7&&LineText[Cut]!=TCHAR(' '))--Cut;
            if(Cut<=Middle-7)Cut=Middle;
        }
        const float Start=Y-(Split?30.f:0.f);
        if(!Name.IsEmpty())Text(Name,720,Start-34,16,Gold);
        Text(LineText.Left(Cut),720,Start,21,Paper);
        if(Split)Text(LineText.Mid(Cut).TrimStart(),720,Y,21,Paper);
    };
    if(R.Arrival.active()&&R.Paused){
        Illumination::DrawMenu(*this,Canvas,Pigments,BookCanvasFont,R);
        return;
    }
    if(R.Arrival.active()){
        using Shot=Sand::StoryEntrance::Shot;
        const auto ShotId=R.Arrival.shot;
        const float Time=R.Arrival.age();
        DrawRect(C::Black,0,0,W,H*.087f);
        DrawRect(C::Black,0,H*.913f,W,H*.087f);
        if(R.Arrival.court()||ShotId==Shot::Prepare){
            for(int i=0;i<40;i++){
                const float U=(i+1)/40.f;
                Box(-480,596+3.6f*i,2400,3.7f,C(.002f,.001f,.003f,.79f*U*U));
            }
        }
        if(ShotId==Shot::King||ShotId==Shot::Oath){
            const bool King=ShotId==Shot::King;
            const FString Fallback=King?BBA_TEXT("내 검투사가 되겠느냐?  정상에 오르면 자유를 주마.","Will you be my gladiator? Reach the top and I will set you free."):
                BBA_TEXT("계약하겠습니다.  꼭 지켜야 할 약속이 있습니다.","I accept. I have a promise to keep.");
            Say(Speaker.IsEmpty()?FString(King?BBA_TEXT("왕","King"):BBA_TEXT("배비우스","Bbaebius")):Speaker,
                SpokenLine.IsEmpty()?Fallback:SpokenLine,699);
        }else if(!SpokenLine.IsEmpty())Say(Speaker,SpokenLine,ShotId==Shot::Prepare?618:695);
        if(ShotId==Shot::Seal&&R.Arrival.stamps)Text(BBA_TEXT("왕의 인장이 계약서에 찍혔다.","The king sets his seal on the contract."),720,691,17,Paper);
        if(ShotId==Shot::Prepare)Text(BBA_TEXT("콜로세움    ·    서문","Colosseum    ·    West Gate"),720,687,18,Paper);
        if(ShotId==Shot::Rival||ShotId==Shot::Minwoo){
            const bool Other=ShotId==Shot::Rival;
            const float X=Other?1160:280;
            for(int i=0;i<54;i++){
                const float U=1.f-i/54.f;
                Box(Other?1428-12*i:12*i,71,12.1f,668,C(.004f,.002f,.006f,.89f*U*U));
            }
            const auto RivalTitle=Sand::BossEntrance::titleFor(G.b.school);
            Text(Other?RivalTitle.inscription:TEXT("N O V I C I V S"),X,457,16,Gold);
            Line(X-92,479,X+92,479,Gold);
            Text(Other?Names[G.style()]:BBA_TEXT("배비우스","Bbaebius"),X,515,31,Paper);
            Text(Other?Sand::Language::authored(RivalTitle.name):BBA_TEXT("훈련생","Trainee"),X,557,17,Paper);
        }
        if(Time<3.5f||ShotId==Shot::Prepare)
            Text(BBA_TEXT("SPACE   결투로 건너뛰기","SPACE   Skip to the duel"),1262,771,13,Paper);
        DrawRect(C(0,0,0,R.Arrival.blackout()),0,0,W,H);
        return;
    }
    if(!R.Paused&&R.Curtain.active()){
        if(R.Curtain.won){
            // The story closes in the same scope format as the opening.
            // Put speech in the matte so a bright robe or bowl cannot wash it out.
            const float Band=FMath::Max(0.f,(H-W/2.32f)*.5f);
            if(Band>0){
                DrawRect(C::Black,0,0,W,Band+1);
                DrawRect(C::Black,0,H-Band-1,W,Band+1);
            }
            const auto* Words=R.Curtain.subtitle();
            const FString LineText=Words?FString(Sand::Language::authored(Words)):SpokenLine;
            if(!LineText.IsEmpty()){
                if(Band<S*46.f)
                    DrawRect(C(0,0,0,.68f),0,Y0+S*731.f,W,S*60.f);
                Text(LineText,720,760,24,Paper);
            }
        }else{
            if(!SpokenLine.IsEmpty()&&!R.Curtain.subtitle())Say(Speaker,SpokenLine,682);
            if(const auto* Words=R.Curtain.subtitle())Text(FString(Sand::Language::authored(Words)),720,684,22,Paper);
        }
        if(!R.Curtain.won||R.Curtain.time<2.85)
            Text(BBA_TEXT("SPACE   건너뛰기","SPACE   Skip"),1270,756,14,Paper);
        DrawRect(C(0,0,0,R.Curtain.fade()),0,0,W,H);
        return;
    }
    if(!R.Paused&&R.Pages.active()){
        const float Band=FMath::Max(.075f*H,(H-W/2.32f)*.5f);
        DrawRect(C::Black,0,0,W,Band+1);
        DrawRect(C::Black,0,H-Band-1,W,Band+1);
        const float Told=R.Pages.narration();
        if(Told>0)Text(FString(Sand::Language::english?R.Pages.page().en:R.Pages.page().ko),720,690,21,C(.96f,.90f,.78f,Told));
        else if(!SpokenLine.IsEmpty())Say(FString(),SpokenLine,690);
        DrawRect(C(0,0,0,R.Pages.black()),0,0,W,H);
        Text(BBA_TEXT("SPACE   건너뛰기","SPACE   Skip"),1270,770,14,Paper);
        return;
    }
    if(!R.Paused&&R.Boss.active()){
        for(int I=0;I<54;++I){
            const float V=(I+.5f)/54.f;
            const float T=FMath::RoundToFloat(Y0+S*(522.f+I*6.f));
            DrawRect(C(.009f,.004f,.002f,.8f*V*V),0,T,W,FMath::RoundToFloat(Y0+S*(528.f+I*6.f))-T);
        }
        if(R.Boss.time>=R.Boss.plan().announce){
            const float T=Sand::cap(float(R.Boss.time-R.Boss.plan().announce)*3.6f);
            Text(FString(Sand::Language::authored(R.Boss.title())),720,656,29,C(.99f,.831f,.50f,T));
            for(int D:{-1,1})Line(720+D*6,689,720+D*T*113,689,C(.74f,.438f,.174f,T),1.2f);
        }
        if(!SpokenLine.IsEmpty())Say(FString(),SpokenLine,735);
        Text(BBA_TEXT("SPACE   건너뛰기","SPACE   Skip"),1270,756,14,Paper);
        return;
    }
    // The wait threshold may be crossed on the last substep. Hold black for
    // that frame rather than flashing the champion menu under the edit.
    if(!R.Paused&&!R.Title&&R.Loss.playing(G)){
        const float Border=.074f*H*Sand::DefeatScene::fade(G.wait,0,.24f);
        DrawRect(C(0,0,0,1),0,0,W,Border);
        DrawRect(C(0,0,0,1),0,H-Border,W,Border);
        if(!SpokenLine.IsEmpty())Say(Speaker,SpokenLine,694);
        const float FadeOut=R.Loss.black(G);
        if(FadeOut>0)DrawRect(C(0,0,0,FadeOut),0,0,W,H);
        return;
    }
    if(!R.Paused&&R.Loss.owns(G)&&G.wait<=.85f){
        // A skip at the start of the shot can finish before the results
        // accept input. Never flash the combat HUD during that interval.
        DrawRect(C::Black,0,0,W,H);
        return;
    }
    if(!R.Paused&&R.ShowEpilogue&&(R.Closing.owns(G)||R.Loss.owns(G))&&!R.Closing.playing(G)){
        DrawRect(C(0,0,0,1),0,0,W,H);
        return;
    }
    if(R.Title||R.Paused||R.Help||R.Confirm||
       (G.wait>.85f&&!R.Closing.playing(G)&&(G.phase==Sand::Champion||G.phase==Sand::Defeat))){
        Illumination::DrawMenu(*this,Canvas,Pigments,BookCanvasFont,R);
        return;
    }
#include "TrialCanvas.inl"
#include "ArmoryCaption.inl"
    if(R.ReturnFade>0){
        DrawRect(C(0,0,0,Sand::Shop::Visit::ease(R.ReturnFade/.36f)),0,0,W,H);
        return;
    }
    if((G.phase==Sand::Reward||R.Closing.playing(G))&&G.wait>R.VictorySpan()-.28f){
        DrawRect(C(0,0,0,Sand::Shop::Visit::ease((G.wait-R.VictorySpan()+.28f)/.28f)),0,0,W,H);
        return;
    }
    if(R.KingSpeaking()||(!SpokenLine.IsEmpty()&&Spoken.event!="gate.call")){
        const bool Royal=R.KingSpeaking();
        const FString Words=SpokenLine.IsEmpty()?DisplayLine(R.Track.prompt):SpokenLine;
        const FString Who=Royal&&Speaker.IsEmpty()?FString(BBA_TEXT("왕","King")):Speaker;
        const float Base=R.ShowDebug?644.f:671.f;
        const float Top=Base-76.f-(Words.Len()>38?30:0);
        for(int I=0;I<63;++I){
            const float V=(I+.5f)/63.f;
            const float T=roundf(Y0+(Top+I*2)*S);
            const float B=roundf(Y0+(Top+I*2+2)*S);
            if(B>T)DrawRect(C(.006f,.004f,.003f,.61f*FMath::Sin(V*PI)),0,T,W,B-T);
        }
        Say(Who,Words,Base);
    }
    if(G.phase==Sand::Reward||R.Closing.playing(G))return;
    const TCHAR* Ranks[]={TEXT("NOVICIUS"),TEXT("TIRO"),TEXT("GLADIATOR"),TEXT("VETERANUS"),TEXT("PRIMUS PALUS")};
    const TCHAR* Titles[]={BBA_TEXT("훈련생","Trainee"),BBA_TEXT("신인 검투사","Novice"),BBA_TEXT("일반 검투사","Gladiator"),BBA_TEXT("유명 검투사","Veteran"),BBA_TEXT("최고 검투사","Champion")};
    const TCHAR* Classes[]={BBA_TEXT("검투사","Gladiator"),BBA_TEXT("무르밀로","Murmillo"),BBA_TEXT("트라엑스","Thraex"),BBA_TEXT("호플로마쿠스","Hoplomachus"),BBA_TEXT("레티아리우스","Retiarius"),BBA_TEXT("세쿠토르","Secutor"),BBA_TEXT("투석병","Slinger")};
    const bool Story=G.series==Sand::Series::Story;
    const bool Infinite=G.series==Sand::Series::Infinite;
    const auto& Card=G.card;
    const FString RivalTitle=Card.ranked()?
        BBA_FORMAT("%s   ·   %d단계","%s   ·   Rank %d",Classes[int(G.b.school)],G.b.rank):FString(Names[G.style()]);
    if(R.ShowDebug){
        Text(FString::Printf(TEXT("%.0f FPS     %s     %s  %.0f%%     %s     %.1f m/s"),R.Graphics.LiveFPS,FArenaGraphics::Name(R.Graphics.Preset),*R.Video.Label,R.Video.Percent,
            G.climate.forced<0?BBA_TEXT("자동","Auto"):G.climate.sky==2?BBA_TEXT("눈","Snow"):G.climate.sky==1?BBA_TEXT("소나기","Showers"):BBA_TEXT("맑음","Clear"),G.a.speed),720,792,12,Paper);
    }
    const TCHAR* Zones[]={BBA_TEXT("가슴","Chest"),BBA_TEXT("방패 팔","Shield arm"),BBA_TEXT("다리","Leg"),BBA_TEXT("머리","Head")};
    if(!G.playerView&&!R.Title && (R.Entrance>0 || (G.phase!=Sand::Fight && G.wait<.85f)) && !R.Paused){
        float Amount=Sand::cap((R.Entrance>0?R.Entrance:.85f-G.wait)*4);
        DrawRect(C::Black,0,0,W,H*.087f*Amount);
        DrawRect(C::Black,0,H*(1-.087f*Amount),W,H*.087f*Amount);
        if(R.Entrance>0){
            if(Story){
                const TCHAR* Event=Card.teams()?BBA_TEXT("기마 단체전   5 대 5","Mounted battle   5 v 5"):Card.bridge()?BBA_TEXT("교량 결투","Bridge duel"):*RivalTitle;
                Text(FString::Printf(TEXT("%d-%d    %s    ·    %s    /    %s"),Card.stage,Card.bout,
                    Ranks[G.style()],Titles[G.style()],Event),720,754,17,Paper);
            }else Text(FString::Printf(TEXT("%s    %02d     /     %s"),Infinite?BBA_TEXT("무한 도전","Endless"):BBA_TEXT("결 투","Duel"),G.level,*RivalTitle),720,754,17,Paper);
            Text(BBA_TEXT("SPACE    건너뛰기","SPACE    Skip"),1290,756,12,Ash);
        }
        return;
    }
    {
        // Share the same brief cue between combat and the expanded HUD.
        const TCHAR* MountCue=G.mount.fled&&G.mount.escapeAge<2.2f?BBA_TEXT("군마 이탈   ","Horse fled   "):
            G.a.mounted&&G.mount.snare>0?BBA_TEXT("군마가 그물에 묶임   ","Horse netted   "):
            G.a.mounted&&G.mount.hits==2?BBA_TEXT("군마 이탈 임박   ","Horse about to bolt   "):
            G.a.mounted&&G.mount.startled>0?BBA_TEXT("군마 동요   ","Horse restless   "):nullptr;
        if(G.playerView&&G.phase==Sand::Fight&&!R.Paused&&!PlayerOwner->IsInputKeyDown(EKeys::Tab)){
            const auto& A=G.a;
            if(A.flash>0)DrawRect(C(.50f,.025f,.015f,A.flash*.40f),0,0,W,H);
            if(G.entry.holding()&&!G.entry.moving){
                Box(519,633,402,71,C(.013f,.009f,.006f,.77f));
                Box(594,633,252,1.3f,Gold);
                Text(BBA_TEXT("서 쪽   문","West Gate"),720,652,12,Gold);
                Text(BBA_TEXT("배비우스, 네 차례다. 문 앞으로.","Bbaebius, you're up. To the gate."),720,679,17,Paper);
            }
            if(!G.entry.holding()){
                R.Vitals.read(G);
#include "CircuitCanvas.inl"
                using Paint=Sand::DuelVitals::Paint;
                const bool ChampionBout=G.longStory()&&Sand::storyBoss(G.level);
                auto& Plate=R.Vitals.plate;
                bool Projected=false;
                if(G.distance()>7){
                    FVector2D Mark,Feet;
                    const FVector RivalBase=WorldPoint(G.b.p);
                    if(PlayerOwner->ProjectWorldLocationToScreen(RivalBase+FVector(0,0,G.b.mounted?301:211),Mark)){
                        const float X=float((Mark.X-X0)/S),Y=float((Mark.Y-Y0)/S);
                        for(int D:{-1,1})Line(X+6*D,Y-6,X,Y,Gold,1.8f);
                        if(Y<246.f&&PlayerOwner->ProjectWorldLocationToScreen(RivalBase,Feet)){
                            Plate.avoid(ChampionBout,X,Y,float((Feet.X-X0)/S),float((Feet.Y-Y0)/S));
                            Projected=true;
                        }
                    }
                }
                if(!Projected)Plate={};
                auto Pigment=[](Paint P){return C(P.r,P.g,P.b,P.a);};
                R.Vitals.draw(ChampionBout,
                    [&](float X,float Y,float DX,float DY,Paint P){Box(X,Y,DX,DY,Pigment(P));},
                    [&](float X,float Y,float U,float V,Paint P,float Bold){Line(X,Y,U,V,Pigment(P),Bold);});
                const auto& Rival=R.Vitals.rival;
                const auto& Own=R.Vitals.player;
                const TCHAR* Name=Card.ranked()?Classes[int(G.b.school)]:Names[G.style()];
                if(ChampionBout)for(const auto& RivalPlan:Sand::BossEntrance::roster){
                    if(RivalPlan.level==G.level){Name=Sand::Language::authored(RivalPlan.name);break;}
                }
                Text(FString(Name),Plate.center(),37,ChampionBout?21:18,Paper);
                const TCHAR* Condition=G.opposing.fled&&G.opposing.escapeAge<2.f?BBA_TEXT("적 기수 낙마","Rider unhorsed"):
                    Rival.broken&&!Rival.lost?BBA_TEXT("방패 파손","Shield broken"):
                    G.b.gear.weaponBroken?BBA_TEXT("무기 파손","Weapon broken"):G.b.broken?BBA_TEXT("방어 무너짐","Guard broken"):
                    Rival.shield&&Rival.integrity<.32f?BBA_TEXT("방패 균열","Shield cracked"):nullptr;
                if(Condition)Text(Condition,Plate.center(),96,14,Gold);
                FString Signs;
                if(MountCue)Signs+=MountCue;
                if(A.bleed)Signs+=BBA_TEXT("출혈   ","Bleeding   ");
                if(A.prone())Signs+=BBA_TEXT("포복   ","Crawling   ");
                else if(A.legLost||A.slow)Signs+=BBA_TEXT("다리 부상   ","Leg wound   ");
                if(!A.armed())Signs+=BBA_TEXT("무기 상실   ","Disarmed   ");
                else if(A.passing)Signs+=BBA_TEXT("고쳐 잡는 중   ","Changing grip   ");
                else if(A.leftGrip)Signs+=BBA_TEXT("왼손   ","Left hand   ");
                if(A.severed)Signs+=BBA_TEXT("왼팔 상실   ","Left arm lost   ");
                if(A.rightArmLost)Signs+=BBA_TEXT("오른팔 상실   ","Right arm lost   ");
                else if(Own.broken)Signs+=BBA_TEXT("방패 파손   ","Shield broken   ");
                else if(Own.shield&&Own.integrity<.32f)Signs+=BBA_TEXT("방패 균열   ","Shield cracked   ");
                else if(A.trauma.grip>.4f)Signs+=BBA_TEXT("악력 저하   ","Weak grip   ");
                if(A.gear.weaponBroken)Signs+=BBA_TEXT("무기 파손   ","Weapon broken   ");
                if(A.lung)Signs+=BBA_TEXT("호흡 곤란   ","Short of breath   ");
                else if(A.breath<28)Signs+=BBA_TEXT("숨 고르기   ","Catching breath   ");
                if(A.broken)Signs+=BBA_TEXT("방어 무너짐","Guard broken");
                if(!Signs.IsEmpty())Text(Signs,51,693,14,Paper,false);
            }
            if(A.charging>0)Box(650,702,140*A.charging,3,Gold);
            if(G.traceMelee&&!G.entry.holding()&&A.hp>0&&
               (R.Blade.cursor.show||((A.held||A.swing)&&A.cut!=Sand::BladeLine::Free))){
                const auto Selected=R.Blade.display(A);
                if(Selected!=Sand::BladeLine::Free||A.held||R.Blade.cursor.capture)
                    TravelMark(Selected,720,405,31,A.held||A.swing?Gold:Paper);
            }
            if(G.perfect>.25f)Text(BBA_TEXT("받아치기","Riposte"),720,612,14,Gold);
            return;
        }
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
            Fill(F.canBlock()?F.guard*.01f:0,87,7,Gold);
            Fill(F.breath*.01f,100,5,Blue);
            FString Status;
            if(!RightSide&&MountCue)Status+=MountCue;
            if(F.crawling())Status+=BBA_TEXT("포복  ","Crawling  ");
            else if(F.trauma.falling())Status+=BBA_TEXT("넘어짐  ","Down  ");
            else if(F.trauma.grip>.53f&&!F.severed)Status+=BBA_TEXT("악력 저하  ","Weak grip  ");
            else if(F.trauma.dizzy>.53f)Status+=BBA_TEXT("휘청임  ","Staggered  ");
            else if(F.trauma.limp>.53f&&!F.prone())Status+=BBA_TEXT("절뚝임  ","Limping  ");
            if(F.bleed)Status+=BBA_TEXT("출혈  ","Bleeding  ");
            if(F.lung)Status+=BBA_TEXT("호흡 곤란  ","Short of breath  ");
            if(F.severed)Status+=BBA_TEXT("왼팔 상실  ","Left arm lost  ");
            if(F.rightArmLost)Status+=BBA_TEXT("오른팔 상실  ","Right arm lost  ");
            if(F.root>0&&!RightSide)Status+=BBA_TEXT("그물에 묶임  ","Netted  ");
            if(F.ankle)Status+=BBA_TEXT("발목 손상  ","Ankle wound  ");
            if(F.legLost)Status+=BBA_TEXT("균형 상실  ","Off balance  ");
            if(F.broken)Status+=BBA_TEXT("가드 붕괴  ","Guard broken  ");
            if(F.block)Status+=BBA_TEXT("방어  ","Guarding  ");
            if(F.stun)Status+=BBA_TEXT("기절  ","Stunned  ");
            if(F.warmth<99)Status+=BBA_FORMAT("체온 %.0f%%","Warmth %.0f%%",F.warmth);
            if(!Status.IsEmpty()){
                Box(X,111,444,29,C(0,0,0,.56f));
                Text(Status,X+222,125,12,Paper);
            }
        };
        Bars(G.a,65,BBA_TEXT("배비우스","Bbaebius"),false);
        Bars(G.b,931,RivalTitle,true);
        Text(Story?Ranks[G.style()]:G.endless?TEXT("ENDLESS"):G.veteran?TEXT("VETERAN"):TEXT("D U E L"),720,38,14,Gold);
        Text(Story?FString::Printf(TEXT("%d-%d"),Card.stage,Card.bout):FString::Printf(TEXT("%02d"),G.level),720,79,29,Paper);
        if(Card.teams()){
            Text(BBA_FORMAT("아군 %d    /    적군 %d","Allies %d    /    Foes %d",G.standing(true),G.standing(false)),720,134,14,Paper);
            Text(BBA_TEXT("G   상대 변경","G   Switch target"),1260,707,15,Gold);
        }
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
            if(G.horseUnlocked())Text(G.a.mounted?BBA_TEXT("H   하마     Ctrl   천천히","H   Dismount     Ctrl   Slow"):BBA_TEXT("H   군마 호출","H   Call horse"),180,644,15,Gold);
            if(G.climate.thunder>0&&G.climate.struck)Text(G.climate.struck==3?BBA_TEXT("양측 낙뢰 피격","Both struck by lightning"):G.climate.struck==1?BBA_TEXT("낙뢰 피격","Struck by lightning"):BBA_TEXT("상대 낙뢰 피격","Lightning hit your opponent"),720,214,18,Paper);
            if(G.perfect>0)Text(BBA_TEXT("받아치기 성공","Riposte landed"),720,175,20,Gold);
            else if(G.countered>0)Text(BBA_TEXT("공격을 읽혔다   ·   방향을 바꿔라","Your attack was read. Change direction."),720,175,18,Paper);
            else if(G.missile.flying()){
                Text(G.missile.type==Sand::Throw::Stone?BBA_TEXT("돌팔매   ·   회피","Sling   ·   Dodge"):BBA_TEXT("그물   ·   회피","Net   ·   Dodge"),720,178,17,Paper);
            }else if(G.b.swing>.38f){
                const TCHAR* Moves[]={BBA_TEXT("베기","Slash"),BBA_TEXT("찌르기","Thrust"),BBA_TEXT("휘두르기","Swing"),BBA_TEXT("강타","Smash"),BBA_TEXT("밀기","Bash"),BBA_TEXT("넘어뜨리기","Trip"),BBA_TEXT("그물","Net")};
                Box(584,158,272,43,Wine);
                Text(FString::Printf(TEXT("%s   /   %s"),G.b.throwing==Sand::Throw::Stone?BBA_TEXT("돌팔매","Sling"):Moves[G.b.move],Zones[G.b.target]),720,178,16,Paper);
                Box(584,199,272*(1-(G.b.swing-.38f)/G.b.wind),4,Gold);
            }else if(R.Intro>0){
                Text(G.finale()?BBA_TEXT("최종 결투","Final duel"):Card.teams()?BBA_TEXT("기마 단체전","Mounted battle"):Card.bridge()?BBA_TEXT("교량 결투","Bridge duel"):BBA_TEXT("결투 시작","Fight"),720,181,22,Paper);
            }
            if(G.veteran && G.exposed==G.a.target && G.readCooldown<=0 && !G.b.severed && !G.opening){
                Box(42,666,294,39,Wine);
                Text(BBA_TEXT("상대가 이 부위를 경계 중","Your foe guards this spot"),189,685,14,Paper);
            }
            Sand::V Bearing=(G.b.p-G.a.p).unit();
            if(!G.focused && Sand::dot(G.forward(),Bearing)<.52f){
                float Side=Sand::dot(G.forward().right(),Bearing)>=0?1.f:-1.f;
                float X=720+Side*652;
                Line(X,395,X-Side*16,379,Gold,5);
                Line(X,395,X-Side*16,411,Gold,5);
                Box(X-49,427,98,31,Ink);
                Text(BBA_TEXT("휠 클릭","Middle click"),X,442,13,Paper);
            }
            if(G.a.flash>0)DrawRect(C(.7f,.012f,0,G.a.flash*.59f),0,0,W,H);
            Box(42,708,294,65,Ink);
            Box(42,708,4,65,Gold);
            Text(R.Director.First?BBA_TEXT("마우스   공격 방향","Mouse   Aim strike"):BBA_TEXT("휠 홀드   공격 방향","Hold MMB   Aim strike"),64,729,15,Paper,false);
            Text(R.Director.First?BBA_TEXT("V   1인칭     휠   거리","V   First person     Wheel   Zoom"):BBA_TEXT("V   시점     휠   거리","V   View     Wheel   Zoom"),64,754,13,Ash,false);
            Text(FString::Printf(TEXT("%.1f m"),(G.a.p-G.b.p).len()),272,741,15,Gold);
            Box(521,735,398,40,Ink);
            if(G.a.charging>0){
                Box(521,735,398*G.a.charging,40,Wine);
                Text(BBA_FORMAT("힘 모으기    %.0f%%","Charge    %.0f%%",G.a.charging*100),720,754,15,Paper);
            }else if(G.a.intactPole()){
                const bool Close=G.a.boundBy(G.b.p-G.a.p);
                Text(Close?BBA_TEXT("좌클릭  자루치기     우클릭  휘두르기     F  방어","LMB  Haft strike     RMB  Sweep     F  Guard"):
                     BBA_TEXT("좌클릭  찌르기     우클릭  휘두르기     F  방어","LMB  Thrust     RMB  Sweep     F  Guard"),720,754,15,Paper);
            }else Text(G.a.weapon?BBA_TEXT("좌클릭  휘두르기     우클릭  강타     F  방어","LMB  Swing     RMB  Smash     F  Guard"):BBA_TEXT("좌클릭  베기     우클릭  찌르기     F  방어","LMB  Slash     RMB  Thrust     F  Guard"),720,754,15,Paper);
            Box(1120,735,280,40,Ink);Text(BBA_TEXT("F1  조작법      P  일시정지","F1  Controls      P  Pause"),1260,754,13,Ash);
        }
    }
}
