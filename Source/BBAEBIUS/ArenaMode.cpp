#include "ArenaMode.h"
#include "Scene.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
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
    Read(EKeys::W,Forward);Read(EKeys::A,Left);Read(EKeys::S,Back);Read(EKeys::D,Right);
    Read(EKeys::LeftMouseButton,Light);Read(EKeys::RightMouseButton,Heavy);
    Read(EKeys::F,Focus);Read(EKeys::Left,TurnLeft);Read(EKeys::Right,TurnRight);
    Read(EKeys::J,Light);Read(EKeys::K,Heavy);Read(EKeys::Q,Aim);
    Read(EKeys::LeftShift,Dodge);Read(EKeys::SpaceBar,Guard);Read(EKeys::E,Shove);
    Read(EKeys::One,One);Read(EKeys::Two,Two);Read(EKeys::Three,Three);Read(EKeys::R,Restart);
    return Result;
}
}

struct FArenaRuntime
{
    Sand::Game Duel;
    Sand::Mesh Characters;
    TArray<FVector> Points,Normals;
    TArray<FColor> Colors;
    TArray<int32> Indices;
    Sand::Dice Noise;
    float Low=0,Mid=0,Metal=0,Thud=0,Breath=0,Sweep=0,Ring=0,RingPhase=0;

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
        if(Duel.sounds&Sand::Clash)Metal=1;
        if(Duel.sounds&Sand::Deflect){Ring=1;RingPhase=0;}
        if(Duel.sounds&Sand::Hit)Thud=1;
        if(Duel.sounds&Sand::ShieldLand){
            Metal=FMath::Max(Metal,.55f);
            Thud=FMath::Max(Thud,.7f);
        }
        if(Duel.sounds&Sand::Gasp)Breath=1;
        if(Duel.sounds&Sand::Whoosh)Sweep=1;
        while(Wave->GetAvailableAudioByteCount()<4096){
            int16 Samples[512];
            for(int i=0;i<512;i++){
                float White=Noise.roll()*2-1;
                Mid+=.39f*(White-Mid);Low+=.061f*(White-Low);
                float Crowd=(Mid-Low)*(.067f+.14f*Duel.cheer);
                float Mix=Crowd+Low*Thud*2+White*Metal*.39f+Mid*Breath*.32f+White*Sweep*.12f;
                if(Ring>.001f){
                    Mix+=Ring*(.17f*sinf(RingPhase)+.08f*sinf(RingPhase*2.71f));
                    RingPhase+=Sand::Tau*1180.f/24000.f;
                    Ring*=.99955f;
                }
                Samples[i]=int16(FMath::Clamp(Mix,-1.f,1.f)*32000);
                Metal*=.9993f;Thud*=.9988f;Breath*=.9996f;Sweep*=.998f;
            }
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
    UWorld* World=GetWorld();
    ViewCamera=World->SpawnActor<ACameraActor>();
    PlayerOwner->bAutoManageActiveCameraTarget=false;
    PlayerOwner->SetViewTarget(ViewCamera);
    PlayerOwner->SetInputMode(FInputModeGameOnly());
    AActor* Stage=World->SpawnActor<AActor>();
    Geometry=NewObject<UProceduralMeshComponent>(Stage);
    Stage->SetRootComponent(Geometry);
    Geometry->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Geometry->RegisterComponent();
    Sand::Mesh Arena;
    Sand::stadium(Arena);
    Runtime->Upload(Geometry,0,Arena);
    UMaterialInterface* Surface=LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Game/BBAEBIUS/Generated/M_ArenaVertex.M_ArenaVertex"));
    if(!Surface){
        UE_LOG(LogTemp,Warning,TEXT("Missing M_ArenaVertex. Run Content/Python/init_unreal.py in the editor."));
        Surface=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/EngineDebugMaterials/VertexColor.VertexColor"));
    }
    if(Surface){Geometry->SetMaterial(0,Surface);Geometry->SetMaterial(1,Surface);}
    auto AddSun=[&](FRotator Rotation,float Intensity,bool Main){
        auto* Sun=NewObject<UDirectionalLightComponent>(Stage);
        Sun->SetMobility(EComponentMobility::Movable);
        Sun->SetWorldRotation(Rotation);
        Sun->SetIntensity(Intensity);
        Sun->SetLightColor(Main?FLinearColor(1,.87f,.7f):FLinearColor(.71f,.82f,1));
        Sun->SetCastShadows(Main);
        Sun->SetAtmosphereSunLight(Main);
        Sun->RegisterComponent();
    };
    AddSun(FRotator(-53,37,0),7.f,true);
    AddSun(FRotator(-32,217,0),3.f,false);
    NewObject<USkyAtmosphereComponent>(Stage)->RegisterComponent();
    CrowdSound=NewObject<USoundWaveProcedural>(this);
    CrowdSound->SetSampleRate(24000);
    CrowdSound->NumChannels=1;
    CrowdSound->Duration=INDEFINITELY_LOOPING_DURATION;
    Runtime->Audio(CrowdSound);
    UGameplayStatics::PlaySound2D(this,CrowdSound);
}

void AArenaHUD::EndPlay(const EEndPlayReason::Type Reason)
{
    delete Runtime;
    Runtime=nullptr;
    Super::EndPlay(Reason);
}

void AArenaHUD::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if(!Runtime || !PlayerOwner)return;
    auto& Game=Runtime->Duel;
    float MouseX=0,MouseY=0;
    PlayerOwner->GetInputMouseDelta(MouseX,MouseY);
    Game.rotateView(MouseX*.003f,-MouseY*.003f);
    Game.tick(DeltaSeconds,ReadButtons(PlayerOwner));
    Sand::moving(Runtime->Characters,Game);
    Runtime->Upload(Geometry,1,Runtime->Characters);
    Sand::Camera Cam(Game);
    ViewCamera->SetActorLocationAndRotation(WorldPoint(Cam.eye),WorldPoint(Cam.look-Cam.eye).Rotation());
    int32 W,H;
    PlayerOwner->GetViewportSize(W,H);
    if(H>0)ViewCamera->GetCameraComponent()->SetFieldOfView(2.f*FMath::RadiansToDegrees(FMath::Atan(float(W)/H/2.05f)));
    Runtime->Audio(CrowdSound);
}

void AArenaHUD::DrawHUD()
{
    Super::DrawHUD();
    if(!Canvas || !Runtime)return;
    const auto& G=Runtime->Duel;
    float W=Canvas->SizeX,H=Canvas->SizeY,S=FMath::Clamp(W/1050.f,.85f,2.f);
    FLinearColor Ink(.025f,.015f,.01f,.78f),Gold(1,.7f,.25f),Red(.85f,.11f,.058f);
    auto Label=[&](const FString& T,float X,float Y,float Scale=1.f){
        float Width,Height;
        GetTextSize(T,Width,Height,nullptr,Scale*S);
        DrawText(T,FLinearColor::White,W*X-Width*.5f,H*Y,nullptr,Scale*S);
    };
    DrawRect(Ink,0,0,W,H*.155f);
    Label(FString::Printf(TEXT("STAGE  %02d"),G.level),.5f,.049f,1.35f);
    auto Bars=[&](const Sand::Fighter& F,float X,const FString& Name){
        Label(Name,X,.012f,1.14f);
        DrawRect(Red,W*(X-.158f),H*.052f,W*.316f*F.hp/F.maxHp,H*.015f);
        if(!F.severed)DrawRect(Gold,W*(X-.158f),H*.072f,W*.00316f*F.guard,H*.008f);
        DrawRect(FLinearColor(.21f,.69f,.89f),W*(X-.158f),H*.086f,W*.00316f*F.breath,H*.006f);
        FString Status;
        if(F.bleed)Status+=TEXT("출혈  ");
        if(F.lung)Status+=TEXT("호흡 곤란  ");
        if(F.severed)Status+=TEXT("팔 절단  ");
        if(F.broken)Status+=TEXT("균형 붕괴  ");
        if(F.legLost)Status+=TEXT("다리 절단  ");
        if(F.headLost)Status+=TEXT("머리 절단  ");
        if(F.warmth<99.9f)Status+=FString::Printf(TEXT("체온 %.0f%%  "),F.warmth);
        if(F.slow)Status+=TEXT("둔화  ");
        if(F.block)Status+=TEXT("방어  ");
        Label(Status,X,.103f);
    };
    Bars(G.a,.219f,TEXT("배민우"));
    auto Opponent=[](Sand::Weapon Weapon){
        if(Weapon==Sand::Weapon::Spear)return TEXT("장창의 카시아");
        return Weapon==Sand::Weapon::Mace?TEXT("철퇴의 루키우스"):TEXT("검투사");
    };
    Bars(G.b,.781f,Opponent(G.b.weapon));
    if(G.phase==Sand::Fight){
        const TCHAR* Zones[]={TEXT("가슴"),TEXT("방패 팔"),TEXT("다리"),TEXT("머리")};
        DrawRect(Ink,0,H*.89f,W,H*.11f);
        Label(FString::Printf(TEXT("F  %s     |     Q  %s     |     힘  %.0f%%"),G.focused?TEXT("적 주시 중"):TEXT("자유 시점"),Zones[G.a.target],G.a.charging*100),.5f,.896f);
        Label(TEXT("WASD 이동     마우스 시점     좌/우 클릭 베기/찌르기     Space 방어     Shift 회피     E 밀기"),.5f,.94f);
        const auto& Enemy=G.b;
        if(Enemy.recoil || G.a.recoil){
            const bool Counter=Enemy.recoil>0;
            DrawRect(Ink,W*.365f,H*.17f,W*.27f,H*.064f);
            Label(Counter?TEXT("쳐내기 성공  ·  반격 기회"):TEXT("공격이 튕겨 나감"),.5f,.178f,1.1f);
            DrawRect(Counter?Gold:Red,W*.39f,H*.216f,W*.22f*(Counter?Enemy.recoil:G.a.recoil)/Sand::RecoilTime,H*.006f);
        }else if(Enemy.untilHit()>0){
            const TCHAR* Attacks[]={TEXT("베기"),TEXT("찌르기"),TEXT("휘두르기"),TEXT("내려찍기"),
                TEXT("방패 밀기"),TEXT("발 걸기"),TEXT("그물")};
            const Sand::V Line=Enemy.projectedLine(G.a.p);
            const bool Danger=Enemy.covers(Line);
            const bool Frontal=Sand::Fighter::frontalHit(G.forward(),Line);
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
        DrawRect(Ink,W*.13f,H*.37f,W*.74f,H*.26f);
        bool Won=G.phase==Sand::Reward;
        Label(Won?TEXT("승리  ·  다음 장비 선택"):TEXT("패배"),.5f,.415f,1.67f);
        if(Won)Label(FString::Printf(TEXT("다음 상대   %s"),Opponent(Sand::enemyWeapon(G.level+1))),.5f,.488f);
        const TCHAR* Choices=G.upgrades[1]>=6?TEXT("1   검 연마 +19%       2   흉갑 보강 체력 +12       3   투구 체력 +22"):
            TEXT("1   검 연마 +19%       2   흉갑 +10% (최대 58%)       3   투구 체력 +22");
        Label(Won?Choices:TEXT("R   다시 도전"),.5f,.54f);
    }
}
