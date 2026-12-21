#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Engine/StaticMesh.h"

// Arcades are built in local radial coordinates. Texel density stays constant across spans.
struct FMasonry {
    TArray<FVector> V,N;
    TArray<FProcMeshTangent> Tangents;
    TArray<int32> Index;
    TArray<FVector2D> UV;
    TArray<FColor> Colors;
    void Face(FVector A,FVector B,FVector C,FVector D,float Tile=245){
        int Base=V.Num();
        FVector X=(B-A).GetSafeNormal(),Normal=(X^(D-A)).GetSafeNormal(),Y=Normal^X;
        for(FVector P:{A,B,C,D}){
            V.Add(P);N.Add(Normal);Tangents.Emplace(X,false);
            UV.Emplace((X|P)/Tile,(Y|P)/Tile);
        }
        for(int J:{0,2,1,0,3,2})Index.Add(Base+J);
    }
    void Block(FVector P,FVector X,FVector Y,FVector Z){
        for(int I=0;I<3;I++){
            for(int D:{-1,1}){
                FVector Q=P+Z*D,R=Y*D;
                Face(Q-X-R,Q+X-R,Q+X+R,Q-X+R);
            }
            FVector Temp=X; X=Y; Y=Z; Z=Temp;
        }
    }
    void Build(AActor* Stage,const TCHAR* Path){
        if(!V.Num())return;
        auto* Mesh=NewObject<UProceduralMeshComponent>(Stage);
        Mesh->SetMobility(EComponentMobility::Static);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        FString Key(Path);
        auto* Material=Key.StartsWith(TEXT("M_"))?
            LoadObject<UMaterialInterface>(nullptr,*(FString(TEXT("/Game/BBAEBIUS/Generated/"))+Key+TEXT(".")+Key)):
            Island<UMaterialInterface>(Path);
        checkf(Material,TEXT("Missing forum surface %s"),Path);
        Mesh->SetMaterial(0,Material);
        Mesh->CreateMeshSection(0,V,Index,N,UV,Colors,Tangents,false);
        Mesh->RegisterComponent();
    }
};

#include "Portico.inl"

static void BuildForum(AActor* Stage){
    auto* Ground=NewObject<UBoxComponent>(Stage);
    Stage->SetRootComponent(Ground);
    Ground->SetMobility(EComponentMobility::Static);
    Ground->InitBoxExtent({16200,16200,40});
    Ground->SetCollisionProfileName(TEXT("BlockAll"));
    Ground->SetWorldLocation({0,0,-40});
    Ground->RegisterComponent();
    FRandomStream Random(6059);
    auto R=[&](){return Random.FRand();};
    const FVector Z=FVector::UpVector;
    auto Radial=[](double A){return FVector(cos(A),sin(A),0);};
    TMap<FString,UInstancedStaticMeshComponent*> Sets;
    auto Plant=[&](FString Name,FVector Foot,float Width,float Height,float Angle){
        auto*& Batch=Sets.FindOrAdd(Name);
        if(!Batch){
            Batch=NewObject<UInstancedStaticMeshComponent>(Stage);
            Batch->SetMobility(EComponentMobility::Static);
            Batch->SetStaticMesh(Island<UStaticMesh>(TEXT("Sculptures/SM_")+Name));
            Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        }
        FBox B=Batch->GetStaticMesh()->GetBoundingBox();
        FVector Size=B.GetSize();
        double Scale=Width/FMath::Max(Size.X,Size.Y);
        FVector S(Scale,Scale,Height/Size.Z);
        FVector Anchor=B.GetCenter();Anchor.Z=B.Min.Z;
        FQuat Q(Z,Angle);
        Batch->AddInstance(FTransform(Q,Foot-Q.RotateVector(Anchor*S),S));
    };
    FMasonry Stone,Track;
    Track.Face({-16200,-16200,0},{16200,-16200,0},{16200,16200,0},{-16200,16200,0},385);
    Track.Build(Stage,TEXT("Surfaces/M_Silt"));
    constexpr double Turn=2*UE_DOUBLE_PI;
    constexpr int Spans=132;
    for(int I=0;I<Spans;I++){
        double A=Turn*I/Spans;
        // Weathered concentric seats, an interrupted procession route and a ring of boundary stones.
        for(int J=-2;J<=2;J++){
            FVector Axis=Radial(A+J*Turn/(Spans*5)),Side=Z^Axis;
            Stone.Block(Axis*12015-Z*3,Axis*14,Side*57,Z*(4+R()*2));
        }
    }
    Stone.Build(Stage,TEXT("M_ForumMarble"));
    BuildPortico(Stage);
    for(int I=0;I<460;I++){
        float A=R()*Turn,Size=25+R()*180;
        FVector P=Radial(A)*(12073+R()*75);
        if(I%7==0)Plant(TEXT("Granite"),P-Z*17,Size*.6,Size*.39,A);
        for(int J=0;J<8;J++){
            FVector Q=P+Radial(Turn*R())*(R()*145)-Z*5;
            float L=20+R()*64;
            Plant(J%4?(J%2?TEXT("Dune2"):TEXT("Sedge1")):TEXT("Fern1"),Q,L*1.35,L*.83,Turn*R());
        }
    }
    for(int I=0;I<3200;I++){
        float A=R()*Turn,L=2+R()*R()*13;
        FVector P=Radial(A)*(300+sqrtf(R())*11700);
        Plant(I%2?TEXT("Fieldstone1"):TEXT("Fieldstone2"),P-Z*(L*.2),L,L*.36,R()*Turn);
    }
    // Torn earth and grass clumps are kept below the blade. The central lanes
    // remain open from one end of the course to the other.
    for(int I=0;I<940;I++){
        FVector A=Radial(Turn*R());
        FVector P=A*(450+sqrtf(R())*11300);
        float Width=R()*180+55;
        for(int J=0;J<7;J++){
            FVector Q=P+Radial(Turn*R())*(R()*Width)-Z*5;
            float H=12+R()*R()*29;
            Plant(J%2?TEXT("Dune1"):TEXT("Rush1"),Q,H*2.8,H,Turn*R());
        }
        if(I%4==1)Plant(TEXT("Fieldstone3"),P-Z*5,58,14,R()*Turn);
    }
    for(auto& Pair:Sets)Pair.Value->RegisterComponent();
    NewObject<USkyAtmosphereComponent>(Stage)->RegisterComponent();
    auto* Sun=NewObject<UDirectionalLightComponent>(Stage);
    Sun->SetMobility(EComponentMobility::Movable);
    Sun->SetWorldRotation(FRotator(-23,133,0));
    Sun->SetLightColor(FLinearColor(1,.76f,.51f));
    Sun->SetIntensity(11.5f);
    Sun->SetAtmosphereSunLight(true);
    Sun->SetLightSourceAngle(2.5f);
    Sun->SetVolumetricScatteringIntensity(1.5f);
    Sun->RegisterComponent();
    auto* Sky=NewObject<USkyLightComponent>(Stage);
    Sky->SetMobility(EComponentMobility::Movable);
    Sky->SetRealTimeCapture(true);
    Sky->SetIntensity(2.7f);
    Sky->RegisterComponent();
    auto* Bounce=NewObject<UDirectionalLightComponent>(Stage);
    Bounce->SetMobility(EComponentMobility::Movable);
    Bounce->SetWorldRotation(FRotator(-22,-26,0));
    Bounce->SetLightColor(FLinearColor(.58f,.76f,1));
    Bounce->SetCastShadows(false);
    Bounce->SetIntensity(2.75f);
    Bounce->SetVolumetricScatteringIntensity(.07f);
    Bounce->RegisterComponent();
    auto* Mist=NewObject<UExponentialHeightFogComponent>(Stage);
    Mist->SetFogDensity(.025f);
    Mist->SetFogHeightFalloff(.25f);
    Mist->SetStartDistance(240);
    Mist->SetVolumetricFog(true);
    Mist->SetVolumetricFogDistance(19000);
    Mist->SetFogInscatteringColor(FLinearColor(.18f,.245f,.315f));
    Mist->RegisterComponent();
}
