// The trainer enters the lit end of the actual armoury for a short exchange.
// Keep the normal counter, camera and merchant presentation for the visit.
struct FTrialScene {
    TUniquePtr<FPerformer> Trainer;
    float Elapsed=0;
    void Close(){
        if(Trainer&&IsValid(Trainer->Skin)&&IsValid(Trainer->Skin->GetOwner())){
            Trainer->ResetGearView();
            Trainer->Skin->GetOwner()->Destroy();
        }
        Trainer.Reset();Elapsed=0;
    }
    void Show(UWorld* World,AArenaView* View,float Aspect,float Time,float Dt){
        const FVector Room=FArmoryScene::Origin();
        Sand::Fighter Guide;
        const FVector Feet=Room+FVector(-159,-40,0);
        Guide.p=FFallingWeapon::Point(Feet);
        Guide.face={-.875f,.4841229f,0};
        const bool Entering=!Trainer;
        if(Entering)Trainer=MakeUnique<FPerformer>();
        Trainer->Update(World,Guide,4,Time,Dt,true,Sand::ArenaKit::pack(4,0));
        if(Entering){
            Trainer->Sword->SetVisibility(false,true);
            Trainer->Shield->SetVisibility(false,true);
            auto Lamp=[&](FVector At,FLinearColor Color,float Intensity,float Radius){
                auto* L=NewObject<UPointLightComponent>(Trainer->Skin->GetOwner());
                L->SetMobility(EComponentMobility::Movable);
                L->SetIntensityUnits(ELightUnits::Lumens);
                L->SetLightColor(Color);
                L->SetCastShadows(false);L->SetAttenuationRadius(Radius);
                L->SetSourceRadius(26.f);L->SetIntensity(Intensity);
                L->SetWorldLocation(Feet+At);L->RegisterComponent();
            };
            Lamp(FVector(-83,65,181),FLinearColor(1.f,.778f,.566f),153,161);
            Lamp(FVector(41,-67,212),FLinearColor(1.f,.427f,.18f),254,148);
        }
        Elapsed+=Dt;
        const float Rise=1.f-FMath::Exp(-2.55f*Elapsed);
        const FVector Eye=Feet+FVector(-194.f+9.f*Rise,69.f-4.f*Rise,163.f+.4f*sinf(Time*.69f));
        const FVector Focus=Feet+FVector(-3,45,146);
        auto* Camera=View->GetCameraComponent();
        auto& Post=Camera->PostProcessSettings;
        Post.AutoExposureBias=-.29f;
        Post.ColorSaturation=FVector4(1.f,1.f,1.f,.86f);
        Post.VignetteIntensity=.48f;
        Post.bOverride_DepthOfFieldSensorWidth=false;
        Post.bOverride_DepthOfFieldMinFstop=false;
        Post.DepthOfFieldFstop=2.35f;
        Post.DepthOfFieldFocalDistance=(Feet+FVector(-12,3,168)-Eye).Size();
        const float Expand=FMath::Clamp(Aspect/1.77778f,1.f,1.8f);
        Camera->SetFieldOfView(2.f*FMath::RadiansToDegrees(FMath::Atan(FMath::Tan(FMath::DegreesToRadians(19.9f))*Expand)));
        View->SetActorLocationAndRotation(Eye,(Focus-Eye).Rotation());
    }
};
