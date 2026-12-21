// War Horse by vinish.dev. Six authored actions share one skeleton.
// The rider follows the evaluated spine without parenting his physics to it.
struct FWarHorse{
    USkeletalMeshComponent* Horse=nullptr;
    UCastMotion* Move=nullptr;
    FName Back;
    float Facing=0,Phase=0,Bob=0;
    FVector Rest=FVector::ZeroVector;
    template<class T> T* Asset(const TCHAR* Suffix){
        FString N=FString("Warhorse")+Suffix;
        FString Base=TEXT("/Game/BBAEBIUS/Generated/Warhorse/Warhorse/SkeletalMeshes/");
        T* Result=LoadObject<T>(nullptr,*(Base+N+TEXT(".")+N));
        check(Result);
        return Result;
    }
    void Spawn(UWorld* W){
        AActor* Owner=W->SpawnActor<AActor>();
        Horse=NewObject<USkeletalMeshComponent>(Owner);
        Owner->SetRootComponent(Horse);
        auto* Model=Asset<USkeletalMesh>(TEXT(""));
        Horse->SetSkeletalMeshAsset(Model);
        Horse->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Horse->SetAnimInstanceClass(UCastMotion::StaticClass());
        Horse->SetBoundsScale(1.5f);
        Horse->RegisterComponent();
        Move=CastChecked<UCastMotion>(Horse->GetAnimInstance());
        for(const TCHAR* Action:{TEXT("Idle"),TEXT("Walk"),TEXT("Trot"),TEXT("Gallop"),TEXT("Graze"),TEXT("Rear")})
            Move->Takes.Add(Asset<UAnimSequence>(Action));
        Back="Spine";
        auto Ref=[&](FName Bone){
            int Index=Horse->GetBoneIndex(Bone);
            return Index<0?FVector::ZeroVector:Model->GetComposedRefPoseMatrix(Index).GetOrigin();
        };
        Rest=Ref(Back);
        Facing=(Ref("Chest")-Ref("Hips")).Rotation().Yaw;
        UE_LOG(LogTemp,Display,TEXT("WARHORSE back=%s heading=%.1f size=%s"),*Rest.ToString(),Facing,*Model->GetBounds().BoxExtent.ToString());
    }
    float Update(UWorld* W,const Sand::Game& G,float Dt){
        if(!G.horseUnlocked()){
            if(Horse)Horse->SetVisibility(false);
            return 0;
        }
        if(!Horse)Spawn(W);
        const auto& Rider=G.a;
        bool Ridden=Rider.mounted;
        Horse->SetVisibility(Ridden||G.parkedHorse);
        float Speed=Ridden?Rider.speed:0;
        auto Heading=Ridden?Rider.face:Sand::dir(G.horseYaw);
        FRotator Angle=WorldPoint(Heading).Rotation();Angle.Yaw-=Facing;
        Horse->SetWorldLocationAndRotation(WorldPoint(Ridden?Rider.p:G.parked),Angle);
        int Next=!Ridden?4:Speed>8?3:Speed>4?2:Speed>.12f?1:0;
        if(Ridden&&Rider.recoil>.1f&&Speed<.1f)Next=5;
        if(Move->Current!=Next){
            Move->From=Move->At;Move->Previous=Move->Current;
            Move->Current=Next;Move->Mix=0;
        }
        Move->Mix=Sand::cap(Move->Mix+Dt*6);
        float Duration=Move->Takes[Next]->GetPlayLength();
        float Rate=Next==3?1.16f:Next==2?1.04f:1;
        Phase=FMath::Fmod(Phase+Dt*Rate/Duration,1.f);
        Move->At=Duration*Phase;
        float Offset=Horse->GetSocketLocation(Back).Z-Rest.Z;
        Bob=FMath::FInterpTo(Bob,FMath::Clamp(Offset,-12.f,12.f),Dt,19);
        return Ridden?72.f+Bob:0;
    }
};
