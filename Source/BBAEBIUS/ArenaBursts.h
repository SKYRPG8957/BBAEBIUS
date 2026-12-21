#pragma once

#include "Duel.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "Components/PointLightComponent.h"

// A small fixed pool keeps emissions independent of frame rate, bounds memory
// during long runs and leaves suspended particles in place when pausing.
struct FArenaBursts
{
    static constexpr int SandCount=8,FlashCount=4;
    TWeakObjectPtr<UNiagaraComponent> Slots[SandCount+FlashCount];
    unsigned SandIndex=0,FlashIndex=0;
    int Flashes=0,Plumes=0;
    TWeakObjectPtr<UPointLightComponent> Glint;
    float Fired=-1;

    void Setup(AActor* Owner)
    {
        auto* SandSystem=LoadObject<UNiagaraSystem>(nullptr,
            TEXT("/Game/BBAEBIUS/Generated/Particles/NS_SandKick.NS_SandKick"));
        auto* FlashSystem=LoadObject<UNiagaraSystem>(nullptr,
            TEXT("/Game/BBAEBIUS/Generated/Particles/NS_BladeSpark.NS_BladeSpark"));
        if(!SandSystem||!FlashSystem)return;
        auto* Lamp=NewObject<UPointLightComponent>(Owner);
        Lamp->SetMobility(EComponentMobility::Movable);
        Lamp->SetCastShadows(false);
        Lamp->SetAttenuationRadius(84);
        Lamp->SetLightColor(FLinearColor(1,.48f,.14f));
        Lamp->SetIntensity(0);
        Lamp->RegisterComponent();
        Glint=Lamp;
        for(int i=0;i<SandCount+FlashCount;++i){
            auto* FX=NewObject<UNiagaraComponent>(Owner);
            FX->SetAutoActivate(false);
            FX->SetCastShadow(false);
            FX->SetAsset(i<SandCount?SandSystem:FlashSystem);
            FX->RegisterComponent();
            Slots[i]=FX;
        }
    }
    void Pause(bool Paused)
    {
        for(auto Slot:Slots)if(auto* FX=Slot.Get())if(FX->IsActive())FX->SetPaused(Paused);
    }
    void Clear()
    {
        Fired=-1;
        if(auto* Lamp=Glint.Get())Lamp->SetIntensity(0);
        for(auto Slot:Slots)if(auto* FX=Slot.Get())FX->DeactivateImmediate();
    }
    void Play(Sand::V Where,Sand::V Direction,bool Spark)
    {
        int Slot=Spark?SandCount+(FlashIndex++%FlashCount):SandIndex++%SandCount;
        if(auto* FX=Slots[Slot].Get()){
            FX->DeactivateImmediate();
            FVector Axis(Direction.x,Direction.y,Direction.z);
            // Move the flash just outside the shield or helmet geometry.
            FVector Origin=FVector(Where.x,Where.y,Where.z)*100.+Axis*(Spark?14.:0.);
            if(Spark)if(auto* Lamp=Glint.Get())Lamp->SetWorldLocation(Origin);
            FX->SetWorldLocationAndRotation(Origin,
                FQuat::FindBetweenNormals(FVector::UpVector,Axis.GetSafeNormal()));
            FX->Activate(true);
            if(Spark)++Flashes;
            else ++Plumes;
        }
    }
    void Consume(Sand::Game& Game)
    {
        for(int i=0;i<Game.pulseCount;i++){
            const auto& Event=Game.pulses[i];
            Play(Event.at,Event.axis,Event.spark);
            if(Event.spark)Fired=Game.time;
        }
        if(Fired>=0){
            float Age=Game.time-Fired;
            float Life=Age<0?0.f:Sand::cap(1.f-Age/.119f);
            if(auto* Lamp=Glint.Get())Lamp->SetIntensity(43.f*Life*Life);
            if(!Life)Fired=-1;
        }
        Game.pulseCount=0;
    }
};
