#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "ArenaMode.generated.h"

UCLASS()
class BBAEBIUS_API AArenaMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AArenaMode();
};

struct FArenaRuntime;
UCLASS()
class BBAEBIUS_API AArenaHUD : public AHUD
{
    GENERATED_BODY()
public:
    AArenaHUD();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void DrawHUD() override;
private:
    void OpenPrologue();
    void ClosePrologue();
    bool TickPrologue(float DeltaSeconds);
    void TitleCursor(bool Visible);
    UFUNCTION() void PrologueEnded();
    UPROPERTY(Transient) TObjectPtr<class UMediaPlayer> StoryPlayer;
    UPROPERTY(Transient) TObjectPtr<class UMediaTexture> StoryTexture;
    UPROPERTY(Transient) TObjectPtr<class UMediaSoundComponent> StoryAudio;
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> Pigments;
    UPROPERTY(Transient) TObjectPtr<class UFont> BookCanvasFont;
    FArenaRuntime* Runtime = nullptr;
    UPROPERTY() TObjectPtr<class ACameraActor> ViewCamera;
    UPROPERTY() TObjectPtr<class UProceduralMeshComponent> Geometry;
    UPROPERTY() TObjectPtr<class USoundWaveProcedural> CrowdSound;
};
