#include "ArenaMode.h"
#include "Scene.h"
#include "MinwooPerformance.h"
#include "Panoply.h"
#include "ArenaBursts.h"
#include "ArenaAudio.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/BoxComponent.h"
#include "Components/AudioComponent.h"
#include "GameFramework/PlayerInput.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "UnrealClient.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "InputKeyEventArgs.h"
#include "Misc/Paths.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Engine/Canvas.h"
#include "CanvasItem.h"
#include "Styling/CoreStyle.h"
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
    Read(EKeys::W,Sand::Forward);Read(EKeys::A,Left);Read(EKeys::S,Back);Read(EKeys::D,Right);
    Read(EKeys::LeftMouseButton,Light);Read(EKeys::RightMouseButton,Heavy);
    Read(EKeys::F,Focus);Read(EKeys::Left,TurnLeft);Read(EKeys::Right,TurnRight);
    Read(EKeys::J,Light);Read(EKeys::K,Heavy);Read(EKeys::Q,Aim);
    Read(EKeys::LeftControl,Sprint);Read(EKeys::LeftShift,Dodge);Read(EKeys::SpaceBar,Guard);Read(EKeys::E,Shove);
    Read(EKeys::One,One);Read(EKeys::Two,Two);Read(EKeys::Three,Three);Read(EKeys::R,Restart);
    return Result;
}
}

struct FArenaRuntime
{
    Sand::Game Duel;
    Sand::ShoulderRig Shoulder;
    FMinwooPerformance Cast[2];
    bool Fitted=false;
    int Surfaces=0;
    bool SawGrip=false,SawStride=false,SawBlade=false;
    int SparkFrame=0;
    bool Title=true,Paused=false,Muted=false,QuietCamera=false;
    int Best=0,Volume=7,MouseSpeed=5;
    float Clock=0,Fade=0,HitStop=0,TargetFlash=0,HitFlash=0;
    float LastDamage=0,Entrance=0,DeflectBeat=0;
    bool CinematicTest=false,ShowControls=false,Film=false;
    TArray<uint8> FilmSound;
    void Introduce(){
        Entrance=QuietCamera||InputTest||(Testing&&!CinematicTest)?0.f:2.28f;
        DeflectBeat=0;Shoulder.fresh=true;
    }
    Sand::V HitAt;
    bool Testing=false,InputTest=false,LostTest=false;
    float TestYaw=0;
    bool SawCrown=false,SawEndless=false,SawDrop=false,SawRest=false,SawThreat=false;
    double Started=0;
    int Frame=0;
    void Save() const
    {
        const TCHAR* Section=TEXT("Arena");
        GConfig->SetInt(Section,TEXT("Victories"),Best,GGameUserSettingsIni);
        GConfig->SetInt(Section,TEXT("Volume"),Volume,GGameUserSettingsIni);
        GConfig->SetInt(Section,TEXT("Sensitivity"),MouseSpeed,GGameUserSettingsIni);
        GConfig->SetBool(Section,TEXT("Steady"),QuietCamera,GGameUserSettingsIni);
        GConfig->SetBool(Section,TEXT("Mute"),Muted,GGameUserSettingsIni);
        GConfig->Flush(false,GGameUserSettingsIni);
    }
    void Load()
    {
        const TCHAR* Section=TEXT("Arena");
        GConfig->GetInt(Section,TEXT("Victories"),Best,GGameUserSettingsIni);
        GConfig->GetInt(Section,TEXT("Volume"),Volume,GGameUserSettingsIni);
        GConfig->GetInt(Section,TEXT("Sensitivity"),MouseSpeed,GGameUserSettingsIni);
        GConfig->GetBool(Section,TEXT("Steady"),QuietCamera,GGameUserSettingsIni);
        GConfig->GetBool(Section,TEXT("Mute"),Muted,GGameUserSettingsIni);
        MouseSpeed=FMath::Clamp(MouseSpeed,1,10);
        Volume=FMath::Clamp(Volume,0,10);
    }
    Sand::Mesh Characters,Effects;
    Sand::Panoply Kit;
    FArenaBursts FX;
    TArray<FVector> Points,Normals;
    TArray<FColor> Colors;
    TArray<int32> Indices;
    Sand::ArenaAudio Mix;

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
            L.A=C==0xd6aa71?.15f:(C==Sand::Gold||C==Sand::Brass||C==Sand::Silver||
                C==Sand::Iron||C==0x78503a||C==0x394958||C==0x88949e)?.87f:Section==0? .25f:.36f;
            Colors[i]=L.ToFColor(false);
            // Unreal uses clockwise triangle winding.
            Indices[i]=i%3==0?i:(i%3==1?i+1:i-1);
        }
        TArray<FVector2D> UVs;
        TArray<FProcMeshTangent> Tangents;
        if(Section>=2){
            UVs.SetNumUninitialized(Mesh.size);
            Tangents.SetNumUninitialized(Mesh.size);
            for(int i=0;i<Mesh.size;i+=3){
                const FVector E1=Points[i+1]-Points[i],E2=Points[i+2]-Points[i];
                FVector U=E1.GetSafeNormal();
                FVector V=FVector::CrossProduct(Normals[i],U).GetSafeNormal();
                const auto *A=Mesh.data+i;
                bool Mirror=false;
                if(A->u>=0){
                    const float Du=A[1].u-A->u,Dv=A[1].v-A->v;
                    const float Tu=A[2].u-A->u,Tv=A[2].v-A->v;
                    const float Det=Du*Tv-Tu*Dv;
                    if(FMath::Abs(Det)>1.e-8f){
                        Mirror=Det<0;
                        U=((E1*Tv-E2*Dv)*(Mirror?-1.:1.)).GetSafeNormal();
                    }
                }
                for(int k=0;k<3;++k){
                    auto D=Points[i+k]-Points[i];
                    UVs[i+k]=FVector2D(D|U,D|V)/(Section==2?161.:Section==4?18.:61.)+FVector2D(.15,.4);
                    const auto& Point=Mesh.data[i+k];
                    if(Point.u>=0)UVs[i+k]=FVector2D(Point.u,Point.v);
                    Tangents[i+k]=FProcMeshTangent(U,Mirror);
                }
            }
        }
        const auto* Old=Geo->GetProcMeshSection(Section);
        if(Old && Old->ProcVertexBuffer.Num()==Mesh.size)
            Geo->UpdateMeshSection(Section,Points,Normals,UVs,Colors,Tangents);
        else
            Geo->CreateMeshSection(Section,Points,Indices,Normals,UVs,Colors,Tangents,false);
    }

    // Group triangles by real surface. Face projection keeps mortar horizontal
    // on radial walls and unbroken across the floor.
    void Architecture(UProceduralMeshComponent* Geo,const Sand::Mesh& Mesh,UMaterialInterface* Fallback)
    {
        using namespace Sand;
        const TCHAR* Kinds[]={TEXT("Sand"),TEXT("Wall"),TEXT("Marble"),TEXT("MetalHoned"),TEXT("HideSmith"),TEXT("CanvasSmith")};
        const float Repeat[]={280,380,212,96,132,90};
        TArray<int32> Groups[6];
        for(int i=0;i<Mesh.size;i+=3){
            auto& A=Mesh.data[i];
            const Tint C=A.color;
            const bool Stonework=C==Linen||C==Stone||((C>>16)>100 && ((C>>8)&255)*100/(C>>16)>68);
            int J=C==0xd6aa71?0:C==Gold||C==Silver||C==Brass||C==Iron?3:
                C==Wine||(A.p.z>12.7f&&C==Linen)?5:C==Leather?4:
                Stonework?(A.p.z<2.1f&&A.p.z>.2f?1:2):5;
            Groups[J].Add(i);
        }
        TArray<FVector2D> UV;
        TArray<FProcMeshTangent> Tan;
        for(int J=0;J<6;++J){
            const int Num=Groups[J].Num()*3;
            if(!Num)continue;
            Points.SetNumUninitialized(Num);Normals.SetNumUninitialized(Num);
            Colors.SetNumUninitialized(Num);Indices.SetNumUninitialized(Num);
            UV.SetNumUninitialized(Num);Tan.SetNumUninitialized(Num);
            int Index=0;
            for(int Start:Groups[J]){
                const FVector P=WorldPoint(Mesh.data[Start].p),Q=WorldPoint(Mesh.data[Start+1].p),R=WorldPoint(Mesh.data[Start+2].p);
                const FVector N=FVector::CrossProduct(Q-P,R-P).GetSafeNormal();
                FVector U=(FMath::Abs(N.Z)>.82?FVector::VectorPlaneProject(FVector::ForwardVector,N):
                    FVector::CrossProduct(FVector::UpVector,N)).GetSafeNormal();
                FVector V=FVector::CrossProduct(U,N);
                for(int k=0;k<3;++k,++Index){
                    auto& A=Mesh.data[Start+k];
                    const auto C=A.color;
                    Points[Index]=WorldPoint(A.p);
                    Normals[Index]=FVector(A.n.x,A.n.y,A.n.z);
                    UV[Index]=FVector2D(FVector::DotProduct(Points[Index],U),FVector::DotProduct(Points[Index],V))/Repeat[J];
                    Tan[Index]=FProcMeshTangent(U,true);
                    FLinearColor L=FLinearColor::FromSRGBColor(FColor(C>>16,(C>>8)&255,C&255));
                    if(J==0)L=FLinearColor(1,.93f,.83f);
                    if(J==1||J==2)L=FMath::Lerp(L,FLinearColor(.78f,.72f,.64f),.47f);
                    Colors[Index]=L.ToFColor(false);
                    Indices[Index]=Index+(k==1?1:k==2?-1:0);
                }
            }
            FString Path=FString::Printf(TEXT("/Game/BBAEBIUS/Generated/Stone/M_Pit_%s.M_Pit_%s"),Kinds[J],Kinds[J]);
            auto* Mat=LoadObject<UMaterialInterface>(nullptr,*Path);
            if(Mat)++Surfaces;
            Geo->CreateMeshSection(J,Points,Indices,Normals,UV,Colors,Tan,false);
            Geo->SetMaterial(J,Mat?Mat:Fallback);
        }
    }

    struct Debris {
        TWeakObjectPtr<UProceduralMeshComponent> Body;
        FVector Velocity,Spin;
        TWeakObjectPtr<UPoseableMeshComponent> Skin;
    };
    TArray<Debris> Pieces;
    int RoundLevel=0;
    int Lost[2]={};

    void ClearPieces()
    {
        for(auto& Piece:Pieces){
            if(Piece.Skin.IsValid())Piece.Skin->DestroyComponent();
            if(Piece.Body.IsValid())Piece.Body->DestroyComponent();
        }
        Lost[0]=Lost[1]=0;
        Pieces.Reset();
    }

    void PausePieces(bool Pause)
    {
        for(auto& Piece:Pieces)if(auto* Body=Piece.Body.Get()){
            if(Pause){
                Piece.Velocity=Body->GetPhysicsLinearVelocity();
                Piece.Spin=Body->GetPhysicsAngularVelocityInDegrees();
                Body->SetSimulatePhysics(false);
            }else{
                Body->SetSimulatePhysics(true);
                Body->SetPhysicsLinearVelocity(Piece.Velocity);
                Body->SetPhysicsAngularVelocityInDegrees(Piece.Spin);
            }
        }
    }

    void Detach(UProceduralMeshComponent* Stage,int Index,int Part,Sand::V Push)
    {
        // Copy only triangles that were present just before the hit.
        Sand::Span Span=Characters.spans[Index][Part];
        Sand::Mesh Proxy;
        bool Mask=Fitted&&Index==1&&Part==Sand::Head&&Kit.Visor[0].end>0;
        const bool Anatomical=Fitted&&Part!=Sand::Equipment&&!Mask;
        if(Anatomical){
            auto& Performer=Cast[Index];
            int Joint=Part==Sand::Head?4:Part==Sand::Arm?13:Part==Sand::SwordArm?6:Part==Sand::Leg?16:9;
            Sand::V A=Performer.Joint(Joint);
            if(Part==Sand::Head){
                auto End=Performer.Joint(24);
                Proxy.rod(A,End,.11f,.12f,Sand::Leather,8);
            }else{
                Sand::V B=Performer.Joint(Joint+1),C=Performer.Joint(Joint+2);
                float Radius=Joint==9||Joint==16?.098f:.072f;
                Proxy.rod(A,B,Radius*1.23f,Radius,Sand::Leather,7);
                Proxy.rod(B,C+(C-B)*.15f,Radius,Radius*.73f,Sand::Leather,7);
            }
            Span={0,Proxy.size};
        }
        if(Fitted&&(Part==Sand::Equipment||Mask)){
            for(int j=0;j<2;j++){
                const auto& Segment=Mask?Kit.Visor[j]:Kit.Weapons[Index][j];
                const auto& Surface=j?(Mask?Kit.cloth:Kit.leather):Kit.plate;
                for(int i=Segment.begin;i<Segment.end;i++){
                    const auto& V=Surface.data[i];
                    Proxy.put(V.p,V.n,V.color);
                }
            }
            Span={0,Proxy.size};
        }
        const auto& Source=Fitted?Proxy:Characters;
        if(Span.end<=Span.begin || Span.end>Source.size)return;
        Sand::Mesh Chunk;
        Sand::V Centre;
        for(int i=Span.begin;i<Span.end;i++)Centre=Centre+Source.data[i].p;
        Centre=Centre*(1.f/(Span.end-Span.begin));
        for(int i=Span.begin;i<Span.end;i++){
            const auto& V=Source.data[i];
            Chunk.put(V.p-Centre,V.n,V.color);
        }
        auto* Body=NewObject<UProceduralMeshComponent>(Stage->GetOwner());
        Body->bUseComplexAsSimpleCollision=false;
        Body->SetMobility(EComponentMobility::Movable);
        Body->SetWorldLocation(WorldPoint(Centre));
        Body->SetCollisionObjectType(ECC_PhysicsBody);
        Body->SetCollisionResponseToAllChannels(ECR_Ignore);
        Body->SetCollisionResponseToChannel(ECC_WorldStatic,ECR_Block);
        Body->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        Body->RegisterComponent();
        Upload(Body,0,Chunk);
        Body->SetMaterial(0,Stage->GetMaterial(1));
        Body->AddCollisionConvexMesh(Points);
        Body->SetAngularDamping(1.6f);
        Body->SetLinearDamping(.36f);
        Body->SetSimulatePhysics(true);
        Body->SetPhysicsLinearVelocity(WorldPoint(Push));
        Body->SetPhysicsAngularVelocityInDegrees(FVector(148,Index?-275:275,183));
        UPoseableMeshComponent* Skin=nullptr;
        if(Anatomical){
            Body->SetVisibility(false);
            Skin=Cast[Index].Fragment(Body,Part);
        }
        Pieces.Add({Body,FVector::ZeroVector,FVector::ZeroVector,Skin});
    }

    void SyncPieces(UProceduralMeshComponent* Stage)
    {
        if(RoundLevel!=Duel.level || Title){
            if(RoundLevel!=Duel.level||!Pieces.IsEmpty())FX.Clear();
            ClearPieces();
            RoundLevel=Duel.level;
            return;
        }
        for(int Side=0;Side<2;Side++){
            const auto& F=Side?Duel.b:Duel.a;
            const auto& Attacker=Side?Duel.a:Duel.b;
            for(int Part=Sand::Arm;Part<Sand::ZoneCount;Part++){
                if(F.hasZone(Part)){Lost[Side]&=~(1<<Part);continue;}
                if(Lost[Side]&(1<<Part))continue;
                Lost[Side]|=1<<Part;
                auto Push=Attacker.face*(.68f+Attacker.force)+Sand::Up*.53f+F.velocity*.35f;
                Detach(Stage,Side,Part,Push);
                if(Part==Sand::SwordArm)Detach(Stage,Side,Sand::Equipment,Push+F.face.right()*1.1f);
            }
        }
    }

    // Generate a small PCM stream. No commercial sound banks are required.
    void Audio(USoundWaveProcedural* Wave)
    {
        Mix.trigger(Duel);
        if(Film){
            if(Frame>=60){
                int16 PCM[Sand::ArenaAudio::Rate/60];
                for(auto& Sample:PCM)Sample=Mix.sample(Duel,Volume,Muted,Title,Paused);
                FilmSound.Append(reinterpret_cast<const uint8*>(PCM),sizeof(PCM));
            }
            return;
        }
        while(Wave->GetAvailableAudioByteCount()<3072){
            int16 Samples[512];
            for(auto& Sample:Samples)Sample=Mix.sample(Duel,Volume,Muted,Title,Paused);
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
    Runtime->CinematicTest=FParse::Param(FCommandLine::Get(),TEXT("ArenaReel"));
    Runtime->Testing=FParse::Param(FCommandLine::Get(),TEXT("ArenaTest"));
    Runtime->Film=Runtime->Testing&&Runtime->CinematicTest&&FParse::Param(FCommandLine::Get(),TEXT("ArenaFilm"));
    if(Runtime->Testing){
        // The physics world and the scripted inputs must share a clock.
        FApp::SetFixedDeltaTime(1.0/60.0);
        FApp::SetUseFixedTimeStep(true);
    }
    Runtime->InputTest=FParse::Param(FCommandLine::Get(),TEXT("ArenaInputTest"));
    Runtime->Started=FPlatformTime::Seconds();
    if(!Runtime->Testing && !Runtime->InputTest)Runtime->Load();
    ViewCamera=nullptr;
    UWorld* World=GetWorld();
    ViewCamera=World->SpawnActor<ACameraActor>();
    PlayerOwner->bAutoManageActiveCameraTarget=false;
    PlayerOwner->SetViewTarget(ViewCamera);
    ViewCamera->GetCameraComponent()->bConstrainAspectRatio=false;
    PlayerOwner->SetInputMode(FInputModeGameOnly());
    AActor* Stage=World->SpawnActor<AActor>();
    // Keep the immutable stands out of the moving mesh's render proxy.
    auto* Stands=NewObject<UProceduralMeshComponent>(Stage);
    Stage->SetRootComponent(Stands);
    Stands->SetMobility(EComponentMobility::Static);
    Stands->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Stands->RegisterComponent();
    Geometry=NewObject<UProceduralMeshComponent>(Stage);
    Geometry->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Geometry->RegisterComponent();
    auto* Ground=NewObject<UBoxComponent>(Stage);
    Ground->InitBoxExtent(FVector(1700,1700,25));
    Ground->SetWorldLocation(FVector(0,0,-25));
    Ground->SetMobility(EComponentMobility::Static);
    Ground->SetCollisionObjectType(ECC_WorldStatic);
    Ground->SetCollisionEnabled(ECollisionEnabled::PhysicsOnly);
    Ground->SetCollisionResponseToAllChannels(ECR_Block);
    Ground->RegisterComponent();
    Runtime->FX.Setup(Stage);
    Runtime->Fitted=Runtime->Cast[0].Create(Stage,false)&&Runtime->Cast[1].Create(Stage,true);
    if(!Runtime->Fitted){
        for(auto& Actor:Runtime->Cast)if(Actor.Body)Actor.Body->SetVisibility(false,true);
        UE_LOG(LogTemp,Warning,TEXT("Cast missing. Run Scripts/bring_minwoo.py with the Headland project."));
    }
    Sand::Mesh Arena;
    Sand::stadium(Arena);

    UMaterialInterface* Surface=LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Game/BBAEBIUS/Generated/M_ArenaVertex.M_ArenaVertex"));
    if(!Surface){
        UE_LOG(LogTemp,Warning,TEXT("Missing M_ArenaVertex. Run Content/Python/init_unreal.py in the editor."));
        Surface=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/EngineDebugMaterials/VertexColor.VertexColor"));
    }
    Runtime->Architecture(Stands,Arena,Surface);
    if(Surface)Geometry->SetMaterial(1,Surface);
    int MaterialSection=2;
    for(const TCHAR* Label:{TEXT("MetalHoned"),TEXT("HideSmith"),TEXT("CanvasSmith")}){
        FString Path=FString::Printf(TEXT("/Game/BBAEBIUS/Generated/Stone/M_Pit_%s.M_Pit_%s"),Label,Label);
        auto* PBR=LoadObject<UMaterialInterface>(nullptr,*Path);
        if(PBR)++Runtime->Surfaces;
        Geometry->SetMaterial(MaterialSection++,PBR?PBR:Surface);
    }
    auto AddSun=[&](FRotator Rotation,float Intensity,bool Main){
        auto* Sun=NewObject<UDirectionalLightComponent>(Stage);
        Sun->SetMobility(EComponentMobility::Movable);
        Sun->SetWorldRotation(Rotation);
        Sun->SetIntensity(Intensity);
        Sun->SetLightColor(Main?FLinearColor(1,.87f,.7f):FLinearColor(.71f,.82f,1));
        Sun->SetCastShadows(Main);
        if(Main){
            Sun->SetDynamicShadowDistanceMovableLight(5200);
            Sun->SetDynamicShadowCascades(4);
            Sun->SetLightSourceAngle(2.2f);
        }
        Sun->SetAtmosphereSunLight(Main);
        Sun->RegisterComponent();
    };
    AddSun(FRotator(-47,-126,0),4.7f,true);
    AddSun(FRotator(-26,40,0),1.62f,false);
    NewObject<USkyAtmosphereComponent>(Stage)->RegisterComponent();
    auto* Sky=NewObject<USkyLightComponent>(Stage);
    Sky->SetMobility(EComponentMobility::Movable);
    Sky->SetIntensity(1.05f);
    Sky->RegisterComponent();
    auto* Haze=NewObject<UExponentialHeightFogComponent>(Stage);
    Haze->RegisterComponent();
    Haze->SetFogDensity(.18f);
    Haze->SetStartDistance(720.f);
    Haze->SetFogInscatteringColor(FLinearColor(.27f,.22f,.18f));
    CrowdSound=NewObject<USoundWaveProcedural>(this);
    CrowdSound->SetSampleRate(Sand::ArenaAudio::Rate);
    CrowdSound->NumChannels=1;
    CrowdSound->Duration=INDEFINITELY_LOOPING_DURATION;
    Runtime->Audio(CrowdSound);
    ArenaSound=UGameplayStatics::SpawnSound2D(this,CrowdSound);
}

void AArenaHUD::EndPlay(const EEndPlayReason::Type Reason)
{
    if(IsValid(ArenaSound))ArenaSound->Stop();
    if(Runtime)Runtime->ClearPieces();
    delete Runtime;
    Runtime=nullptr;
    Super::EndPlay(Reason);
}

void AArenaHUD::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if(!Runtime || !PlayerOwner)return;
    auto& R=*Runtime;
    auto& Game=R.Duel;
    R.Clock+=FMath::Min(.05f,DeltaSeconds);
    R.Fade=FMath::Max(0.f,R.Fade-DeltaSeconds*3);
    auto Press=[&](FKey Key){return !R.Testing && PlayerOwner->WasInputKeyJustPressed(Key);};
    bool Accept=Press(EKeys::Enter);
    bool Menu=Press(EKeys::Escape)||Press(EKeys::P);
    int Keys=ReadButtons(PlayerOwner);
    if(R.InputTest && !R.Testing){
        // Feed UE's own PlayerController. No system keystrokes or focus stealing.
        int N=++R.Frame;
        auto Hold=[&](FKey Key,int Start,int Stop){
            if(N==Start || N==Stop){
                FInputKeyEventArgs Msg;
                Msg.Key=Key;
                Msg.Event=N==Start?IE_Pressed:IE_Released;
                Msg.AmountDepressed=N==Start?1.f:0.f;
                PlayerOwner->InputKey(Msg);
            }
        };
        Hold(EKeys::Enter,20,23);
        if(N==26){
            FInputKeyEventArgs Axis;
            Axis.Key=EKeys::MouseX;
            Axis.Event=IE_Axis;
            Axis.AmountDepressed=40;
            Axis.NumSamples=1;
            PlayerOwner->InputKey(Axis);
        }
        if(N==30)R.TestYaw=Game.yaw;
        Hold(EKeys::W,31,42);
        Hold(EKeys::F,40,43);
        Hold(EKeys::Q,50,53);
        Hold(EKeys::LeftMouseButton,60,78);
        Hold(EKeys::Escape,100,103);
        if(N==115){
            bool Passed=FMath::Abs(R.TestYaw)>.01f && !R.Title && R.Paused && Game.focused && Game.a.target==Sand::Arm
                && Game.a.p.x>-1.65f && (Game.hits>0 || Game.a.cool>0 || Game.b.guard<100);
            FFileHelper::SaveStringToFile(FString::Printf(TEXT("input=%s title=%d pause=%d focus=%d zone=%d x=%.2f hits=%d yaw=%.3f"),
                Passed?TEXT("PASS"):TEXT("FAIL"),R.Title,R.Paused,Game.focused,Game.a.target,Game.a.p.x,Game.hits,R.TestYaw),
                *(FPaths::ProjectSavedDir()/TEXT("Controller.txt")));
            FPlatformMisc::RequestExit(false);
        }
        DeltaSeconds=1.f/60;
    }
    if(R.Testing){
        int N=++R.Frame;
        DeltaSeconds=1.f/60;
        Accept=N==165;
        Menu=!R.Film&&(N==201 || N==238);
        Keys=0;
        auto Capture=[&](const TCHAR* Name){
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString(Name),false,false);
        };
        if(R.FX.Flashes&&!R.SparkFrame)R.SparkFrame=N;
        if(R.SparkFrame&&N==R.SparkFrame+3)Capture(TEXT("Sparks.png"));
        if(N==150)Capture(TEXT("Title.png"));
        if(R.CinematicTest&&N==193)Capture(TEXT("Procession.png"));
        if(R.CinematicTest&&N==275)Capture(TEXT("Rival.png"));
        if(R.CinematicTest&&Game.phase!=Sand::Fight&&Game.wait>=.32f&&Game.wait<.32f+DeltaSeconds&&Game.level==1)
            Capture(TEXT("Finish.png"));
        if(N==193&&!R.CinematicTest)Capture(TEXT("Duel.png"));
        if(N==222)Capture(TEXT("Pause.png"));
        if(N==284&&!R.CinematicTest)Capture(TEXT("Attack.png"));
        if(N==340)Capture(TEXT("Combat.png"));
        if(N==348&&!R.CinematicTest&&FParse::Param(FCommandLine::Get(),TEXT("QuickCast")))FPlatformMisc::RequestExit(false);

        if(!R.SawThreat && Game.b.untilHit()>.16f && Game.b.windProgress()>.45f){
            R.SawThreat=true;
            Capture(TEXT("Threat.png"));
        }
        if(!R.Pieces.IsEmpty()){
            for(auto& Piece:R.Pieces)if(auto* Body=Piece.Body.Get()){
                R.SawDrop|=Body->IsSimulatingPhysics();
                double Height=Body->GetComponentLocation().Z;
                if(Height<35 && Height>0 && Body->IsSimulatingPhysics() && FMath::Abs(Body->GetPhysicsLinearVelocity().Z)<85){
                    if(!R.SawRest)Capture(TEXT("Landing.png"));
                    R.SawRest=true;
                }
            }
        }
        if(!R.Title && !R.Paused && R.Entrance<=0 && Game.phase==Sand::Fight && !R.SawCrown){
            if(!Game.focused)Keys|=Sand::Focus;
            if(Game.a.target!=Sand::Head && !(Game.prev&Sand::Aim))Keys|=Sand::Aim;
            Keys|=Sand::Forward;
            if(Game.a.held || (Game.a.freeToAct() && !Game.a.cool && !(Game.prev&Sand::Light)))Keys|=Sand::Light;
        }
        if(R.CinematicTest&&Game.phase!=Sand::Fight&&Game.wait>=1.35f&&FParse::Param(FCommandLine::Get(),TEXT("QuickCast")))
            FPlatformMisc::RequestExit(false);
        if(Game.phase!=Sand::Fight && Game.wait>=1.2f){
            if(Game.wait<1.2f+DeltaSeconds)Capture(Game.phase==Sand::Champion?TEXT("Crown.png"):
                Game.phase==Sand::Defeat?TEXT("Defeat.png"):TEXT("Reward.png"));
            if(Game.wait>1.8f){
                if(Game.phase==Sand::Champion)R.SawCrown=true;
                if(Game.phase==Sand::Defeat){R.LostTest=true;Keys=Sand::Restart;}
                else Keys=Sand::One;
            }
        }
        if(R.Film&&N>=60&&(N%2)==0)
            Capture(*FString::Printf(TEXT("Frame%05d.png"),(N-60)/2));
        R.SawEndless|=Game.level>Sand::CrownStage;
        if((R.LostTest && Game.level==1) || N>7800){
            bool CastOK=R.Fitted&&R.Cast[0].Hair&&R.SawGrip&&R.SawStride&&R.SawBlade&&R.Surfaces==9&&
                R.Cast[0].Silhouette.Active()&&R.FX.Plumes>0&&R.FX.Flashes>0;
            bool Passed=CastOK&&R.SawCrown && R.SawEndless && R.SawDrop && R.SawRest && R.LostTest
                && Game.level==1 && !Game.upgrades[0] && R.Pieces.IsEmpty();
            FFileHelper::SaveStringToFile(FString::Printf(
                TEXT("run=%s crown=%d endless=%d physics=%d landing=%d defeat=%d restart=%d best=%d frames=%d seconds=%.2f minwoo=%d grip=%d walk=%d swing=%d materials=%d guides=%d dust=%d sparks=%d"),
                Passed?TEXT("PASS"):TEXT("FAIL"),R.SawCrown,R.SawEndless,R.SawDrop,R.SawRest,
                R.LostTest,Game.level==1,R.Best,N,FPlatformTime::Seconds()-R.Started,
                CastOK,R.SawGrip,R.SawStride,R.SawBlade,R.Surfaces,R.Cast[0].Silhouette.Active(),R.FX.Plumes,R.FX.Flashes),
                *(FPaths::ProjectSavedDir()/TEXT("Result.txt")));
            FPlatformMisc::RequestExit(false);
        }
    }
    const bool WasPaused=R.Paused;
    if(Menu && !R.Title){
        R.Paused=!R.Paused;
        R.Mix.cue(.34f);
    }
    if(Press(EKeys::M)){R.Muted=!R.Muted; if(!R.Testing && !R.InputTest)R.Save();}
    if(R.Title&&Press(EKeys::H))R.ShowControls=!R.ShowControls;
    if(R.Title || R.Paused){
        int DV=int(Press(EKeys::Right))-int(Press(EKeys::Left));
        int DS=int(Press(EKeys::Up))-int(Press(EKeys::Down));
        if(DV || DS || Press(EKeys::C)){
            R.Volume=FMath::Clamp(R.Volume+DV,0,10);
            R.MouseSpeed=FMath::Clamp(R.MouseSpeed+DS,1,10);
            if(DV)R.Muted=false;
            if(Press(EKeys::C))R.QuietCamera=!R.QuietCamera;
            R.Mix.cue(.45f);
            if(!R.Testing && !R.InputTest)R.Save();
        }
        if(Press(EKeys::X))UKismetSystemLibrary::QuitGame(this,PlayerOwner,EQuitPreference::Quit,false);
        if(R.Paused && Press(EKeys::T)){
            Game.resetRun();R.Entrance=0;R.Title=true;R.Paused=false;R.HitStop=R.TargetFlash=R.HitFlash=0;
        }else if(Accept){
            if(R.Title)R.Introduce();
            R.Title=R.Paused=false;R.Fade=1;R.Mix.cue();
        }
    }
    Game.sounds=0;
    float MouseX=0,MouseY=0;
    if(PlayerOwner->PlayerInput){
        MouseX=PlayerOwner->PlayerInput->GetRawKeyValue(EKeys::MouseX);
        MouseY=PlayerOwner->PlayerInput->GetRawKeyValue(EKeys::MouseY);
    }
    if(!R.Title && !R.Paused){
        if(!R.Testing && !R.InputTest && R.Entrance>0 && (Keys||FMath::Abs(MouseX)+FMath::Abs(MouseY)>2))
            R.Entrance=0;
        const float Sensitivity=.0006f*R.MouseSpeed;
        if(!R.Testing)Game.rotateView(MouseX*Sensitivity,-MouseY*Sensitivity);
        int OldLevel=Game.level;
        int OldTarget=Game.a.target,OldHits=Game.hits;
        float OldHP=Game.b.hp;
        R.TargetFlash=FMath::Max(0.f,R.TargetFlash-DeltaSeconds);
        R.HitFlash=FMath::Max(0.f,R.HitFlash-DeltaSeconds);
        float Freeze=FMath::Min(R.HitStop,DeltaSeconds);
        R.HitStop-=Freeze;
        R.DeflectBeat=FMath::Max(0.f,R.DeflectBeat-DeltaSeconds);
        const int PhaseBefore=Game.phase;
        if(R.Entrance>0){
            R.Entrance=FMath::Max(0.f,R.Entrance-DeltaSeconds);
            Game.time+=DeltaSeconds;
        }else{
            float Rate=Game.phase!=Sand::Fight&&Game.wait<.42f&&!R.QuietCamera&&!R.Testing?
                .33f+.67f*FMinwooPerformance::Ease(Game.wait/.42f):1.f;
            Game.tick((DeltaSeconds-Freeze*.82f)*Rate,Keys);
        }
        if((Game.sounds&Sand::Deflect)&&!R.QuietCamera)R.DeflectBeat=.39f;
        if(PhaseBefore!=Sand::Fight&&Game.phase==Sand::Fight)R.Introduce();
        if(!R.Testing && (Game.sounds&(Sand::Hit|Sand::Deflect)))R.HitStop=.047f;
        if(Game.phase!=Sand::Fight)R.HitStop=0;
        if(Game.a.target!=OldTarget)R.TargetFlash=.82f;
        if(Game.hits>OldHits){
            R.HitFlash=.55f;R.LastDamage=OldHP-Game.b.hp;
            R.HitAt=Sand::zoneCentre(Game.b,Game.a.attackZone,Game.time);
        }
        if(Game.level!=OldLevel){R.Fade=1;R.HitStop=R.TargetFlash=R.HitFlash=0;}
        if(Game.victories()>R.Best){
            R.Best=Game.victories();
            if(!R.Testing && !R.InputTest)R.Save();
        }
        if(R.QuietCamera)Game.shake=0;
    }else if(R.Title)Game.time+=DeltaSeconds;
    if(WasPaused!=R.Paused){R.PausePieces(R.Paused);R.FX.Pause(R.Paused);}
    if(!R.Paused){
        R.SyncPieces(Geometry);
        R.FX.Consume(Game);
        R.Kit.reset();
        if(R.Fitted){
            for(int Side=0;Side<2;Side++){
                auto& Performer=R.Cast[Side];
                Performer.Perform(Side?Game.b:Game.a,Game.time,R.Title);
                if(R.Testing&&Side==0){
                    R.SawGrip|=Performer.Body->ActiveMorphTargets.Num()>=4;
                    R.SawStride|=Game.a.speed>.5f&&Performer.Stride>.01f;
                    R.SawBlade|=Game.a.swing>0&&Performer.Playing;
                }
                if(Side&&R.Title)continue;
                auto& F=Side?Game.b:Game.a;
                Sand::KitPose J;
                for(int Index=0;Index<19;++Index)J.joint[Index]=Performer.Joint(Index);
                J.fitted=true;
                for(int Foot=0;Foot<2;Foot++){
                    FQuat Rotation=Performer.Body->GetComponentQuat()*Performer.CS[Foot?18:11].GetRotation()*Performer.SoleRef[Foot];
                    J.toe[Foot]=Performer.Metres(Rotation.GetForwardVector()*100.);
                    J.instep[Foot]=Performer.Metres(Rotation.GetUpVector()*100.);
                }
                J.handle[0]=Performer.Palm(false);
                J.handle[1]=Performer.Palm(true);
                Sand::V Scalp;
                for(int Index=19;Index<=28;++Index)Scalp=Scalp+Performer.Joint(Index)*.1f;
                J.crown=(Scalp-J.joint[4]).unit();
                J.nose=(Performer.Joint(29)-Performer.Joint(36)).unit();
                auto& Mount=F.sockets;
                Mount.valid=true;
                Performer.Contact.Publish(F,Performer.CS,Performer.Body->GetComponentTransform());
                Mount.anchor[Sand::Head]=J.joint[4]-F.p;
                Mount.anchor[Sand::Arm]=J.joint[13]-F.p;
                Mount.anchor[Sand::SwordArm]=J.joint[6]-F.p;
                Mount.anchor[Sand::Leg]=J.joint[16]-F.p;
                Mount.anchor[Sand::RearLeg]=J.joint[9]-F.p;
                Mount.ankle[0]=J.joint[11]-F.p;
                Mount.ankle[1]=J.joint[18]-F.p;
                auto Basis=F.stance(Game.time);
                Mount.shield.normal=(Basis.x-Basis.y*(F.block?.14f:.91f)).unit();
                Mount.shield.centre=J.palm(false)-F.p+Mount.shield.normal*.117f;
                Mount.shield.top=Basis.z;
                R.Kit.body(J,F,!Side,Game.time);
                R.Kit.arms(J,F,!Side,Game.time);
            }
        }
        if(R.Fitted){
            Sand::atmosphere(R.Effects,Game);
            R.Upload(Geometry,1,R.Effects);
            R.Upload(Geometry,2,R.Kit.plate);
            R.Upload(Geometry,3,R.Kit.leather);
            R.Upload(Geometry,4,R.Kit.cloth);
        }else{
            Sand::moving(R.Characters,Game);
            R.Upload(Geometry,1,R.Characters);
        }
    }
    Sand::Camera Cam(Game);
    if(!R.Title)R.Shoulder.frame(Cam,Game,R.Paused?0:DeltaSeconds,R.QuietCamera);
    if(R.Title){
        const float Drift=.16f*sinf(R.Clock*.29f);
        Cam.eye=Game.a.p+Sand::V{1.23f+Drift,.43f,1.58f};
        Cam.look=Game.a.p+Sand::V{.1f,-.37f,1.49f};
    }
    float Lens=R.Title?2.54f:R.QuietCamera?2.12f:R.Shoulder.lens;
    if(!R.Title&&!R.QuietCamera){
        Sand::V Line=(Game.b.p-Game.a.p).unit(),Flank=Line.right();
        if(R.Entrance>0){
            // Match cut from the foot of the stands to the opponent, then
            // swing back to the player's right shoulder before control begins.
            float T=2.28f-R.Entrance;
            if(T<1.03f){
                float Q=FMinwooPerformance::Ease(T/1.03f);
                Cam.eye=Game.a.p-Line*(2.3f-Q*.83f)+Flank*(3.6f-Q*1.46f)+Sand::Up*(.37f+.52f*Q);
                Cam.look=Sand::mix(Game.a.p,Game.b.p,.38f)+Sand::Up*1.17f;
                Lens=2.01f+Q*.06f;
            }else{
                float Q=FMinwooPerformance::Ease((T-1.7f)/.58f);
                Sand::V RivalEye=Game.b.p-Line*(1.61f+.26f*(T-1))+Flank*.69f+Sand::Up*1.37f;
                Cam.eye=Sand::mix(RivalEye,Cam.eye,Q);
                Cam.look=Sand::mix(Game.b.p+Sand::Up*1.47f,Cam.look,Q);
                Lens=FMath::Lerp(2.8f,Lens,Q);
            }
        }else if(Game.phase!=Sand::Fight){
            float Q=FMinwooPerformance::Ease(Game.wait/.27f);
            float Orbit=FMinwooPerformance::Ease(Game.wait/1.7f);
            Sand::V Center=Sand::mix(Game.a.p,Game.b.p,.5f);
            Sand::V Close=Center+Flank*(2.85f+.45f*Orbit)+Line*(Orbit*2-1.5f)+Sand::Up*(.83f+.39f*Orbit);
            Cam.eye=Sand::mix(Cam.eye,Close,Q);
            Cam.look=Sand::mix(Cam.look,Center+Sand::Up*(1.19f-Orbit*.45f),Q);
            Lens+=.25f*Q;
        }else if(R.DeflectBeat>0)Lens+=.19f*FMath::Sin(PI*R.DeflectBeat/.39f);
    }
    FRotator Sight=WorldPoint(Cam.look-Cam.eye).Rotation();
    if(!R.QuietCamera&&!R.Title&&!R.Entrance&&Game.phase==Sand::Fight)Sight.Roll=R.Shoulder.bank;
    ViewCamera->SetActorLocationAndRotation(WorldPoint(Cam.eye),Sight);
    int32 W,H;
    PlayerOwner->GetViewportSize(W,H);
    auto& Grade=ViewCamera->GetCameraComponent()->PostProcessSettings;
    Grade.bOverride_DepthOfFieldFocalDistance=true;
    Grade.DepthOfFieldFocalDistance=(Cam.eye-Game.a.p-Sand::Up*1.57f).len()*100.f;
    Grade.bOverride_DepthOfFieldFstop=true;
    if(R.Entrance>0&&R.Entrance<1.25f)Grade.DepthOfFieldFocalDistance=(Cam.eye-Game.b.p-Sand::Up*1.58f).len()*100;
    Grade.DepthOfFieldFstop=R.Title?1.65f:R.Entrance>0?1.85f:3.2f;
    Grade.bOverride_DepthOfFieldSensorWidth=true;
    Grade.DepthOfFieldSensorWidth=R.Title?48.f:36.f;
    Grade.bOverride_VignetteIntensity=true;
    Grade.VignetteIntensity=R.Title?.56f:.35f;
    Grade.bOverride_ColorContrast=true;
    Grade.ColorContrast=FVector4(1.045,1.04,1.04,1.0);
    Grade.bOverride_ColorSaturation=true;
    Grade.ColorSaturation=FVector4(.96,.92,.87,1.0);
    Grade.bOverride_BloomIntensity=true;
    Grade.BloomIntensity=.22f;
    if(H>0)ViewCamera->GetCameraComponent()->SetFieldOfView(2.f*FMath::RadiansToDegrees(FMath::Atan(float(W)/H/Lens)));
    Runtime->Audio(CrowdSound);
    if(R.Film&&Game.phase!=Sand::Fight&&Game.wait>=1.3f)
        FFileHelper::SaveArrayToFile(R.FilmSound,*(FPaths::ProjectSavedDir()/TEXT("Reel.pcm")));
}

void AArenaHUD::DrawHUD()
{
    Super::DrawHUD();
    if(!Canvas || !Runtime)return;
    auto& R=*Runtime;
    const auto& G=R.Duel;
    float W=Canvas->SizeX,H=Canvas->SizeY,S=FMath::Min(W/1600.f,H/900.f);
    if(S<=0)return;
    float X0=(W-1600*S)*.5f,Y0=(H-900*S)*.5f;
    const FLinearColor Ink(.009f,.013f,.021f,.89f),Gold(.99f,.69f,.3f),Red(.76f,.058f,.034f),
        Pale(1,.93f,.78f),Ash(.69f,.72f,.72f),Blue(.18f,.61f,.73f),Line(.72f,.46f,.22f,.68f);
    auto Box=[&](float X,float Y,float Width,float Height,FLinearColor C){
        DrawRect(C,X0+X*S,Y0+Y*S,Width*S,Height*S);
    };
    auto Type=[&](const FString& T,float X,float Y,float Size,FLinearColor C,bool Bold=false){
        if(T.IsEmpty())return;
        auto Font=FCoreStyle::GetDefaultFontStyle(Bold?"Bold":"Regular",FMath::Max(8,FMath::RoundToInt(Size*S*.75f)));
        FCanvasTextItem Item(FVector2D(X0+X*S,Y0+Y*S),FText::FromString(T),Font,C);
        // UE 5.9 validates UFont even when using a Slate composite typeface.
        Item.Font=GEngine->GetMediumFont();
        Item.bCentreX=Item.bCentreY=true;
        Item.EnableShadow(FLinearColor(0,0,0,.7f),FVector2D(1,1));
        Canvas->DrawItem(Item);
    };
    auto Jewel=[&](float X,float Y,float Size,FLinearColor C){
        for(int i=-1;i<=1;i+=2){
            DrawLine(X0+(X-Size)*S,Y0+Y*S,X0+X*S,Y0+(Y+i*Size)*S,C,2*S);
            DrawLine(X0+(X+Size)*S,Y0+Y*S,X0+X*S,Y0+(Y+i*Size)*S,C,2*S);
        }
    };
    auto Rule=[&](float X,float Y,float Radius){
        Box(X-Radius,Y,Radius-14,1.6f,Line);Jewel(X,Y,7,Gold);Box(X+14,Y,Radius-14,1.6f,Line);
    };
    auto Opponent=[](int Stage){
        if(Stage%Sand::CrownStage==0)return TEXT("불멸의 발레리우스");
        if(Stage%6==5)return TEXT("파쇄자 루키우스");
        if(Stage%6==4)return TEXT("근위대장 마르쿠스");
        switch(Sand::enemyWeapon(Stage)){
            case Sand::Weapon::Spear:return TEXT("장창의 카시아");
            case Sand::Weapon::Mace:return TEXT("철퇴의 루키우스");
            default:return TEXT("검투사 티투스");
        }
    };
    if(R.Title || R.Paused){
        float X=R.Title?1150.f:800.f;
        if(R.Title){
            for(int i=0;i<120;i++){
                float u=i/120.f;
                DrawRect(FLinearColor(.009f,.013f,.022f,.965f*Sand::cap((u-.22f)*2)),FMath::FloorToFloat(W*i/120.f),0,FMath::FloorToFloat(W*(i+1)/120.f)-FMath::FloorToFloat(W*i/120.f),H);
            }
        }else{
            DrawRect(FLinearColor(.005f,.007f,.011f,.68f),0,0,W,H);
            Box(412,61,776,778,Ink);
            Box(414,61,772,2,Line);Box(414,838,772,2,Line);
        }
        if(R.Title&&!R.ShowControls){
            // A pair of bronze laurel sprigs frames the six-bout emblem.
            for(int Sign:{-1,1}){
                auto Arc=[&](float T){
                    return FVector2D(X+Sign*(61.f*T-21.f*T*T),213.f-49.f*T*T);
                };
                auto Hairline=[&](FVector2D A,FVector2D B,float Width,FLinearColor C){
                    DrawLine(X0+A.X*S,Y0+A.Y*S,X0+B.X*S,Y0+B.Y*S,C,Width*S);
                };
                for(int I=0;I<9;++I){
                    float T=I/9.f;
                    auto A=Arc(T);
                    Hairline(A,Arc(T+1/9.f),1.3f,Gold);
                    for(int L:{-1,1}){
                        FVector2D D=FVector2D(Sign*(.45f+L*T),-.5f-T+L*(1-T)*.55f).GetSafeNormal();
                        auto Mid=A+D*7.;
                        Hairline(A,Mid,2.7f,Line);
                        Hairline(Mid,Mid+D*5.,1.5f,Gold);
                    }
                }
            }
            Type(TEXT("VI"),X,182,31,Gold,true);
            Type(TEXT("BBAEBIUS"),X,302,105,Pale,true);
            Rule(X,376,235);
            Type(TEXT("배 민 우 의     콜 로 세 움"),X,421,28,Gold);
            Type(TEXT("여섯 번의 결투를 이겨 월계관을 차지하라"),X,486,21,Ash);
            float Gleam=.5f+.5f*FMath::Sin(R.Clock*2.5f);
            Box(X-190,568,380,68,FLinearColor(.24f+.07f*Gleam,.026f,.019f,.8f));
            for(int I:{0,1})Box(X-190,568+I*68,380,1.3f,Line);
            Jewel(X-190,602,6,Gold);Jewel(X+190,602,6,Gold);
            Type(TEXT("Enter     경기장 입장"),X,601,27,Pale,true);
            Type(FString::Printf(TEXT("최고 기록    %d승"),R.Best),X,688,21,Gold);
            Type(TEXT("H   조작과 설정            X   게임 종료"),X,799,20,Ash);
            return;
        }
        Type(R.Title?TEXT("A R E N A     •     V I"):TEXT("P A U S E"),X,134,23,Gold,true);
        Rule(X,178,268);
        Type(R.Title?TEXT("BBAEBIUS"):TEXT("일시 정지"),X,250,R.Title?96:63,Pale,true);
        Type(R.Title?TEXT("배민우의 콜로세움"):FString::Printf(TEXT("제 %d 결투    /    %s"),G.level,Opponent(G.level)),X,326,30,Gold);
        Type(R.Title?TEXT("여섯 번의 결투에서 살아남아 월계관을 차지하라."):
            TEXT("공격 예고의 금색 구간에서 Space를 눌러 쳐내세요."),X,393,23,Pale);
        Type(TEXT("WASD  이동      마우스  시점      F  적 주시      Q  부위 변경"),X,462,21,Ash);
        Type(TEXT("좌클릭  베기      우클릭  찌르기      길게 눌러 힘 모으기"),X,497,21,Ash);
        Type(TEXT("Ctrl  질주     Space  방어     Shift  회피     E  밀기"),X,532,21,Ash);
        Box(X-202,586,404,66,FLinearColor(.46f,.064f,.027f,.95f));
        Box(X-202,586,404,2,Gold);Box(X-202,650,404,2,Gold);
        Type(R.Title?TEXT("Enter     경기장 입장"):TEXT("Enter     계속하기"),X,618,29,Pale,true);
        Type(FString::Printf(TEXT("최고 기록    %d승"),R.Best),X,690,21,Gold);
        Type(FString::Printf(TEXT("← →  음량 %d      ↑ ↓  감도 %d      M  %s      C  흔들림 %s"),R.Volume,R.MouseSpeed,
            R.Muted?TEXT("음소거 해제"):TEXT("음소거"),R.QuietCamera?TEXT("끔"):TEXT("켬")),X,758,19,Ash);
        Type(R.Title?TEXT("H   타이틀로 돌아가기"):TEXT("T   도전 포기     /     X   게임 종료"),X,803,20,Pale);
        return;
    }
    if(R.Entrance>0||(G.phase!=Sand::Fight&&G.wait<=.85f&&!R.QuietCamera)){
        float Bars=R.Entrance>0?Sand::cap(R.Entrance*3):Sand::cap(G.wait*6);
        DrawRect(FLinearColor::Black,0,0,W,H*.081f*Bars);
        DrawRect(FLinearColor::Black,0,H-H*.081f*Bars,W,H*.081f*Bars);
        if(R.Entrance>.25f){
            Type(FString::Printf(TEXT("제 %d 결투"),G.level),800,719,21,Gold);
            Rule(800,746,131);
            Type(Opponent(G.level),800,782,34,Pale,true);
        }
        return;
    }
    if(R.Fade>0)DrawRect(FLinearColor(.02f,.01f,.004f,R.Fade*.58f),0,0,W,H);
    if(G.a.flash>.01f)DrawRect(FLinearColor(.55f,0,0,G.a.flash*.6f),0,0,W,H);
    for(int i=0;i<24;i++){
        float T=i/24.f;
        DrawRect(FLinearColor(.005f,.006f,.012f,.88f*(1-T)),0,FMath::FloorToFloat(H*i*.207f/24),W,FMath::FloorToFloat(H*(i+1)*.207f/24)-FMath::FloorToFloat(H*i*.207f/24));
    }
    auto Bars=[&](const Sand::Fighter& F,float X,const FString& Name){
        Box(X-246,55,492,24,Ink);
        Type(Name,X,32,22,Pale,true);
        Box(X-243,58,486,10,FLinearColor(.21f,.044f,.019f));
        Box(X-243,58,486*F.hp/F.maxHp,10,FLinearColor(.55f,.049f,.026f));
        Box(X-243,58,486*F.hp/F.maxHp,1,FLinearColor(1,.46f,.25f));
        if(!F.severed)Box(X-243,70,4.86f*F.guard,2.5f,Gold);
        Box(X-243,75,4.86f*F.breath,2.5f,Blue);
        FString Status;
        if(F.helm)Status+=FString::Printf(TEXT("투구  %d    "),F.helm);
        if(F.bleed)Status+=TEXT("출혈  ");
        if(F.lung)Status+=TEXT("호흡 곤란  ");
        if(F.severed)Status+=TEXT("방패 상실  ");
        if(F.disarmed)Status+=TEXT("무기 상실  ");
        if(F.broken)Status+=TEXT("가드 붕괴  ");
        if(F.impaired())Status+=TEXT("균형 상실  ");
        if(F.warmth<99.5f)Status+=FString::Printf(TEXT("체온 %.0f%%  "),F.warmth);
        if(F.block)Status+=TEXT("방어  ");
        if(!Status.IsEmpty()){
            Type(Status,X,101,18,Gold);
        }
    };
    Bars(G.a,347,TEXT("배민우"));Bars(G.b,1253,Opponent(G.level));
    Type(G.level<=6?FString::Printf(TEXT("결투    %02d   /   06"),G.level):FString::Printf(TEXT("무한전    %02d"),G.level),800,40,28,Gold,true);
    Rule(800,70,116);
    Type(FString::Printf(TEXT("%02d  :  %02d"),int(G.seconds)/60,int(G.seconds)%60),800,96,19,Pale);
    if(G.phase==Sand::Fight){
        const TCHAR* Zones[]={TEXT("가슴"),TEXT("방패 팔"),TEXT("왼다리"),TEXT("머리"),TEXT("무기 팔"),TEXT("오른다리")};
        if(G.focused || G.a.held || R.TargetFlash>0){
            auto P=Project(WorldPoint(Sand::zoneCentre(G.b,G.a.swing?G.a.attackZone:G.a.target,G.time)));
            if(P.Z>0 && P.Y>Y0+140*S && P.Y<Y0+747*S){
                float Radius=8+R.TargetFlash*6;
                auto C=G.a.charging>.7f?Gold:Pale;
                Jewel((P.X-X0)/S,(P.Y-Y0)/S,Radius+1.6f,Ink);
                Jewel((P.X-X0)/S,(P.Y-Y0)/S,Radius,C);
            }
        }
        if(R.HitFlash>0){
            auto P=Project(WorldPoint(R.HitAt+Sand::Up*(.6f-R.HitFlash)));
            if(P.Z>0 && P.Y>Y0+155*S){
                auto C=Gold;C.A=Sand::cap(R.HitFlash*6);
                Type(FString::Printf(TEXT("-%.0f"),R.LastDamage),(P.X-X0)/S+50,(P.Y-Y0)/S,26,C,true);
            }
        }
        Box(560,830,480,38,FLinearColor(.012f,.007f,.005f,.46f));
        Type(FString::Printf(TEXT("F   %s     ·     Q   %s     ·     %.1f m"),
            G.focused?TEXT("적 주시 중"):TEXT("자유 시점"),Zones[G.a.target],(G.a.p-G.b.p).len()),800,848,19,Pale);

        if(G.a.held){
            Box(670,764,260,12,Ink);
            Box(673,767,254*G.a.charging,6,Gold);
        }
        if(G.enraged)Type(TEXT("격노"),800,124,21,Gold,true);
        if(!G.focused && Sand::dot(G.forward(),(G.b.p-G.a.p).unit())<.56f){
            const bool Right=Sand::dot(G.forward().right(),G.b.p-G.a.p)>0;
            Box(Right?1380:40,388,180,48,Ink);
            Type(Right?TEXT("F   적 주시  >"):TEXT("<  F   적 주시"),Right?1470:130,412,21,Gold);
        }
        auto Label=[&](const FString& T,float X,float Y,float Scale){
            Type(T,(X*W-X0)/S,(Y*H-Y0)/S+14,19*Scale,Pale,true);
        };
        const auto& Enemy=G.b;
        if(Enemy.recoil || G.a.recoil){
            const bool Counter=Enemy.recoil>0;
            DrawRect(Ink,W*.365f,H*.17f,W*.27f,H*.064f);
            Label(Counter?TEXT("쳐내기 성공  ·  반격 기회"):TEXT("공격이 튕겨 나감"),.5f,.178f,1.1f);
            DrawRect(Counter?Gold:Red,W*.39f,H*.216f,W*.22f*(Counter?Enemy.recoil:G.a.recoil)/Sand::RecoilTime,H*.006f);
        }else if(Enemy.untilHit()>0){
            const TCHAR* Attacks[]={TEXT("베기"),TEXT("찌르기"),TEXT("휘두르기"),TEXT("내려찍기"),
                TEXT("방패 밀기"),TEXT("발 걸기"),TEXT("그물")};
            const Sand::V HitLine=Enemy.projectedLine(G.a.p);
            const bool Danger=Enemy.covers(HitLine);
            const bool Frontal=Sand::Fighter::frontalHit(G.forward(),HitLine);
            const bool Enough=G.a.guard>Sand::Fighter::guardCost(Enemy.move,Enemy.power,Enemy.force);
            const bool Ready=G.a.freeToAct() && !G.a.severed && !G.a.held && !G.a.block && !G.a.rearm;
            const TCHAR* Hint=!Danger?TEXT("범위 밖"):G.a.severed?TEXT("방패 없음"):
                !Frontal?TEXT("뒤를 조심하세요"):!Enough?TEXT("가드 부족"):G.a.parry?TEXT("쳐내기 중"):
                G.a.block?TEXT("방어 중"):Ready && Enemy.untilHit()<=Sand::ParryWindow?TEXT("Space 쳐내기"):TEXT("위험");
            DrawRect(Ink,W*.33f,H*.17f,W*.34f,H*.066f);
            const TCHAR* Action=Enemy.spearThrust()?TEXT("장창 찌르기"):Attacks[Enemy.move];
            Label(FString::Printf(TEXT("%s  ·  %s     %s"),Action,Zones[Enemy.attackZone],Hint),.5f,.177f,1.1f);
            const float X=W*.36f,Y=H*.216f,Length=W*.28f;
            DrawRect(FLinearColor(.18f,.14f,.11f),X,Y,Length,H*.008f);
            DrawRect(Danger?Red:FLinearColor(.29f,.53f,.58f),X,Y,Length*Enemy.windProgress(),H*.008f);
            if(Danger && Frontal && Enough && (Ready || G.a.parry)){
                const float Band=Length*Sand::ParryWindow/Enemy.wind;
                DrawRect(Gold,X+Length-Band,Y,Band,H*.008f);
            }
            DrawRect(FLinearColor::White,X+Length*Enemy.windProgress()-S,Y-H*.004f,2*S,H*.016f);
        }
    }else if(G.wait>.85f){
        bool Won=G.phase!=Sand::Defeat,Crown=G.phase==Sand::Champion;
        DrawRect(FLinearColor(.003f,.004f,.008f,.60f),0,0,W,H);
        Box(206,209,1188,492,Ink);
        Rule(800,242,512);
        Type(Crown?TEXT("콜로세움의 챔피언"):Won?TEXT("결투 승리"):TEXT("도전 종료"),800,308,53,Crown?Gold:Pale,true);
        Type(FString::Printf(TEXT("%d승       유효타  %d       쳐내기  %d       최고 기록  %d승"),
            G.victories(),G.hits,G.parries,R.Best),800,375,24,Gold);
        if(Won){
            Type(Crown?TEXT("월계관을 획득했습니다. 장비를 고르면 무한전으로 이어집니다."):
                FString::Printf(TEXT("다음 상대    %s     /     장비 하나를 선택하세요"),Opponent(G.level+1)),800,432,24,Pale);
            const TCHAR* Names[]={TEXT("검 연마"),TEXT("흉갑 보강"),TEXT("투구 강화")};
            const TCHAR* Effects[]={TEXT("기본 공격력의 19% 추가"),G.upgrades[1]>=6?TEXT("최대 체력 +12"):
                G.upgrades[1]==5?TEXT("피해 감소율 +8%"):TEXT("피해 감소율 +10%"),TEXT("최대 체력 +22 · 머리 보호")};
            for(int i=0;i<3;i++){
                int X=800+(i-1)*359;
                Box(X-165,483,330,122,FLinearColor(.11f,.055f,.027f,.93f));
                Box(X-165,483,330,2,Gold);
                Type(FString::Printf(TEXT("%d     %s   +%d"),i+1,Names[i],G.upgrades[i]),X,523,26,Pale,true);
                Type(Effects[i],X,568,21,Gold);
            }
            Type(Crown?TEXT("R   첫 결투부터 다시 도전"):TEXT("다음 결투에서 모든 부상이 회복됩니다"),800,657,21,Ash);
        }else{
            Type(TEXT("공격 직전에 Space로 쳐낸 뒤, 방패를 내리고 짧게 찔러 보세요."),800,464,24,Ash);
            Type(TEXT("R     다시 도전"),800,563,34,Pale,true);
            Type(TEXT("Esc     메뉴"),800,651,21,Gold);
        }
    }
}
