#if WITH_EDITOR
#include "Misc/PackageName.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

// Explicit development run for machines without the private cast. Reference the local
// template installation in place. No sample content is copied, cooked, or committed.
struct FMotionLab {
    FPerformer Actor,Empty;
    FGroundContact Sensor;
    Sand::Game Game;
    Sand::Footing::Terrain Terrain;
    FString TemplatePath;
    AActor* Stage=nullptr;
    ACameraActor* Camera=nullptr;
    UMaterialInterface* Surface=nullptr;
    UStaticMesh* Box=nullptr;
    UStaticMesh* Stone=nullptr;
    FVector Rock=FVector::ZeroVector;
    int Frame=0,Evaluated=0;
    float Depth=0,Left=0,Sway=0,Recovery=0;
    bool Ready=false;
    ~FMotionLab(){
        if(!TemplatePath.IsEmpty())FPackageName::UnRegisterMountPoint(TEXT("/Game/Characters/"),TemplatePath);
    }
    void Shape(UStaticMesh* Model,FVector Center,FVector Size,FLinearColor Color,bool Solid=false){
        auto* Item=NewObject<UStaticMeshComponent>(Stage);
        Item->SetMobility(EComponentMobility::Static);
        Item->SetStaticMesh(Model);
        Item->SetWorldLocation(Center);
        Item->SetWorldScale3D(Size*.01);
        auto* Material=UMaterialInstanceDynamic::Create(Surface,Item);
        Material->SetVectorParameterValue(TEXT("Color"),Color);
        Item->SetMaterial(0,Material);
        if(Solid)Item->SetCollisionProfileName(TEXT("BlockAll"));
        else Item->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Item->RegisterComponent();
    }
    bool Start(UWorld* World,ACameraActor* View){
        Camera=View;
        const FString Base=FPaths::ConvertRelativePathToFull(FPaths::RootDir()/
            TEXT("Templates/TemplateResources/High/Characters/Content/"));
        if(!FPackageName::DoesPackageExist(TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple"))){
            if(!FPaths::DirectoryExists(Base))return false;
            TemplatePath=Base;
            FPackageName::RegisterMountPoint(TEXT("/Game/Characters/"),TemplatePath);
        }
        auto* Model=LoadObject<USkeletalMesh>(nullptr,
            TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"));
        Box=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
        Stone=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
        Surface=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
        if(!Model||!Box||!Stone||!Surface)return false;
        Stage=World->SpawnActor<AActor>();
        Shape(Box,{0,0,-8},{5800,4200,16},{.27f,.18f,.103f});
        Shape(Box,{130,39,114},{38,34,228},{.19f,.135f,.085f},true);
        Shape(Box,{130,39,8},{46,41,16},{.31f,.23f,.16f});
        Shape(Box,{130,39,227},{47,43,12},{.33f,.26f,.19f});
        for(int I=-9;I<=9;++I){
            double X=I*168;
            Shape(Box,{X,550,156},{50,50,312},{.42f,.326f,.21f});
            Shape(Box,{X,550,22},{68,68,44},{.32f,.26f,.16f});
            Shape(Box,{X,550,310},{75,75,32},{.32f,.26f,.16f});
            Shape(Box,{X,585,332},{168,150,40},{.3f,.205f,.13f});
            Shape(Box,{X,555,48},{168,38,96},{.32f,.22f,.17f});
            Shape(Box,{X,935,155},{168,60,330},{.14f,.092f,.069f});
        }
        NewObject<USkyAtmosphereComponent>(Stage)->RegisterComponent();
        auto* Key=NewObject<UDirectionalLightComponent>(Stage);
        Key->SetMobility(EComponentMobility::Movable);
        Key->SetWorldRotation(FRotator(-28,128,0));Key->SetAtmosphereSunLight(true);
        Key->SetLightColor(FLinearColor(1,.75f,.51f));Key->SetIntensity(12);
        Key->SetLightSourceAngle(2);Key->RegisterComponent();
        auto* Fill=NewObject<UDirectionalLightComponent>(Stage);
        Fill->SetMobility(EComponentMobility::Movable);
        Fill->SetWorldRotation(FRotator(-30,-31,0));Fill->SetCastShadows(false);
        Fill->SetLightColor(FLinearColor(.68f,.81f,1));Fill->SetIntensity(3.6f);Fill->RegisterComponent();
        auto* Owner=World->SpawnActor<AActor>();
        auto* Skin=NewObject<USkeletalMeshComponent>(Owner);
        Actor.Skin=Skin;Owner->SetRootComponent(Skin);Skin->SetSkeletalMeshAsset(Model);
        Skin->SetAnimInstanceClass(UCastMotion::StaticClass());Skin->SetForcedLOD(1);
        Skin->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
        Skin->SetCollisionEnabled(ECollisionEnabled::NoCollision);Skin->RegisterComponent();
        Actor.Pose=Cast<UCastMotion>(Skin->GetAnimInstance());
        if(!Actor.Pose)return false;
        for(FString Clip:{TEXT("MM_Idle"),TEXT("Walk/MF_Unarmed_Walk_Fwd"),TEXT("Jog/MF_Unarmed_Jog_Fwd")}){
            const FString Path=TEXT("/Game/Characters/Mannequins/Anims/Unarmed/")+Clip+TEXT(".")+FPaths::GetCleanFilename(Clip);
            auto* Seq=LoadObject<UAnimSequence>(nullptr,*Path);
            if(!Seq)return false;
            Actor.Pose->Takes.Add(Seq);
        }
        Game.a.p={-3.2f,0,0};Game.a.face=Game.a.stride={1,0,0};
        Game.b.p={8,0,0};Game.field=true;
        UE_LOG(LogTemp,Display,TEXT("MOTION_LAB start bones=%d"),Skin->GetNumBones());
        Ready=true;
        return true;
    }
    void Step(){
        if(!Ready)return;
        ++Frame;
        constexpr float Dt=1.f/60;
        auto& F=Game.a;
        auto* Pose=Actor.Pose;
        const auto& Result=Pose->GroundResult;
        if(Result.Evaluated)++Evaluated;
        if(Frame==29){
            Rock=Result.Forefoot[1];Rock.Z=0;
            Terrain.add({float(Rock.X),float(Rock.Y),1,0,6.6f,5,2.12f});
            Shape(Stone,Rock-FVector(0,0,.9),{13.2,10,6.04},{.125f,.089f,.062f});
        }
        if(Frame>30&&Frame<90){
            Depth=FMath::Max(Depth,Result.Dent[1]);Left=FMath::Max(Left,Result.Dent[0]);
        }
        if(Frame>195)Sway=FMath::Min(Sway,Result.Side);
        if(Frame>292)Recovery=FMath::Max(Recovery,FMath::Abs(Result.Side));
        int Act=Frame<90?0:Frame<190?1:2;
        F.speed=Act==0?0.f:Act==1?1.23f:4.0f;
        F.p.x+=F.speed*Dt;
        F.p.y=-.46f*Sand::Footing::smooth((Frame-228)*.045f);
        Game.roundTime+=Dt;
        Actor.Skin->SetWorldLocationAndRotation(WorldPoint(F.p),FRotator(0,-90,0));
        if(Act!=Pose->Current){
            Pose->Previous=Pose->Current;Pose->Current=Act;
            Pose->From=Pose->At;Pose->At=Pose->Mix=0;
        }
        Pose->Mix=FMath::Min(1.f,Pose->Mix+Dt*7);
        Pose->At=FMath::Fmod(Pose->At+Dt*(Act==2?1.16f:1.f),Pose->Takes[Act]->GetPlayLength());
        Sensor.Update(Actor,F,Empty,Game.b,Terrain,Game,Dt,false);
        const FVector Focus=WorldPoint(F.p);
        const bool Macro=Frame<90;
        const FVector Aim=Macro?Rock+FVector(-4,0,5):Focus+FVector(0,0,98);
        FVector Eye=Macro?Rock+FVector(49,49,14):Focus+FVector(135,-303,119);
        Camera->SetActorLocationAndRotation(Eye,(Aim-Eye).Rotation());
        Camera->GetCameraComponent()->SetFieldOfView(Macro?42:60);
        if(Frame==26||Frame==72||Frame==154||Frame==222||Frame==231||Frame==241||Frame==299){
            UE_LOG(LogTemp,Display,TEXT("MOTION_LAB frame=%d depth=%.3f/%.3f support=%.2f/%.2f lateral=%.3f soleZ=%.2f"),
                Frame,Result.Dent[0],Result.Dent[1],Result.Load[0],Result.Load[1],Result.Side,Result.Forefoot[1].Z);
            if(!FParse::Param(FCommandLine::Get(),TEXT("nullrhi")))
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Motion%d.png"),Frame),false,false);
        }
        if(Frame==306){
            bool Pass=Evaluated>282&&Depth>.05f&&Left<.01f&&Sway<-.02f&&Recovery<.01f;
            UE_LOG(LogTemp,Display,TEXT("MOTION_LAB end pass=%d frames=%d dent=%.3f opposite=%.3f side=%.3f recovered=%.3f"),
                int(Pass),Evaluated,Depth,Left,Sway,Recovery);
            FPlatformMisc::RequestExitWithStatus(false,Pass?0:1);
        }
    }
};
#endif
