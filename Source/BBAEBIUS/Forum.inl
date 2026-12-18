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
        auto* Mesh=NewObject<UProceduralMeshComponent>(Stage);
        Mesh->SetMobility(EComponentMobility::Static);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetMaterial(0,Island<UMaterialInterface>(Path));
        Mesh->CreateMeshSection(0,V,Index,N,UV,TArray<FColor>(),Tangents,false);
        Mesh->RegisterComponent();
    }
};

static void BuildForum(AActor* Stage,Sand::Footing::Terrain& Terrain){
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
        if(Name==TEXT("Fieldstone1")||Name==TEXT("Fieldstone2")){
            Terrain.add({float(Foot.X),float(Foot.Y),cosf(Angle),sinf(Angle),
                float(Size.X*Scale*.5),float(Size.Y*Scale*.5),float(Foot.Z)+Height});
        }
    };
    FMasonry Steps,Stone,Track;
    Track.Face({-16200,-16200,0},{16200,-16200,0},{16200,16200,0},{-16200,16200,0},385);
    Track.Build(Stage,TEXT("Surfaces/M_Silt"));
    constexpr double Turn=2*UE_DOUBLE_PI;
    constexpr int Spans=132;
    for(int I=0;I<Spans;I++){
        double A=Turn*I/Spans;
        FVector X=Radial(A),Y=Z^X;
        auto Box=[&](FMasonry& M,double Radius,double Offset,double Bottom,double Depth,double Width,double Height){
            M.Block(X*(Radius+11400)+Y*Offset+Z*(Bottom+Height*.5),X*(Depth*.5),Y*(Width*.5),Z*(Height*.5));
        };
        // Weathered concentric seats, an interrupted procession route and a ring of boundary stones.
        for(int J=-2;J<=2;J++){
            FVector Axis=Radial(A+J*Turn/(Spans*5)),Side=Z^Axis;
            Stone.Block(Axis*12015-Z*3,Axis*14,Side*57,Z*(4+R()*2));
            for(int K=0;K<12;K++){
                if(I%5==0 && abs(J)<=1)continue;
                float Radius=12300+K*74;
                Steps.Block(Axis*Radius+Z*(K*23-2),Axis*37,Side*(.0048*Radius),Z*(15+K*23));
                Stone.Block(Axis*(Radius-4)+Z*(K*46+15),Axis*40,Side*(.0048*Radius),Z*5);
            }
        }
        bool Broken=I%23==3||I%23==4||I%23==12||I%23==17;
        for(int Level=0;Level<2;Level++){
            if(Level==1 && (Broken||I==2||I==5||I==11||I==16||I==18))continue;
            float Base=Level*586+445;
            float Tower=Broken?180+R()*180:396;
            Box(Steps,1940,0,Base-12,212,171,Tower);
            for(int Sign:{-1,1}){
                float Lateral=Sign*57;
                Box(Stone,1814,Lateral,Base,90,77,48);
                for(int J=0;J<8 && J*41+48<Tower;J++){
                    FVector P=X*13214+Y*Lateral+Z*(Base+48+J*41);
                    for(int K=0;K<24;K++){
                        auto P0=Radial(K*Turn/24)*(31.-J*.54);
                        auto P1=Radial((K+1)*Turn/24)*(31.-J*.54);
                        Stone.Face(P+P0,P+P1,P+P1+Z*40.6,P+P0+Z*40.6);
                    }
                }
            }
            Box(Stone,1900,0,Base+Tower-12,296,194,25);
            if(Broken)break;
            Box(Stone,1910,0,Base+Tower+13,313,212,12);
            int Next=(I+1)%Spans;
            if(Next%23==3||Next%23==4||Next%23==12||Next%23==17 ||
               (Level==1 && (Next==2||Next==5||Next==11||Next==16||Next==18))){
                Box(Stone,1910,0,Base+421,303,201,32);
                break;
            }
            // Radial voussoirs in the span between this pier and the next.
            FVector D=Radial(A+Turn/(2*Spans)),Across=Z^D;
            FVector Center=D*13316+Z*(Base+360);
            for(int K=0;K<19;K++){
                float T=(K+.5f)*UE_PI/19;
                FVector Out=Across*cosf(T)+Z*sinf(T),Tangent=D^Out;
                float Thickness=K==9?44:30;
                Stone.Block(Center+Out*241,D*(K==9?136:117),Out*Thickness,Tangent*20.8);
            }
            if(Level==0 || I%3){
                Box(Steps,1930,0,Base+417,209,242,171);
                Box(Steps,1930,0,Base+514,209,609,74);
                Box(Stone,1910,0,Base+573,251,617,18);
            }
        }
    }
    Steps.Build(Stage,TEXT("Surfaces/M_Brick")); Stone.Build(Stage,TEXT("Surfaces/M_Stone"));
    for(int I=0;I<88;I++){
        float A=R()*Turn;
        float H=3800+R()*8600;
        Plant(I%3?TEXT("BluffB"):TEXT("BasaltA"),Radial(A)*(16500+R()*24000)-Z*(H*.31),7100+R()*10000,H,A+R()*2);
    }
    for(int I=0;I<400;I++){
        float A=R()*Turn;
        Plant(I%2?TEXT("Pine1"):TEXT("Pine2"),Radial(A)*(13800+R()*5100)-Z*75,380+R()*560,1400+R()*2050,A);
    }
    for(int I=0;I<460;I++){
        float A=R()*Turn,Size=25+R()*180;
        FVector P=Radial(A)*(12100+R()*420);
        if(I%4==0)Plant(TEXT("Granite"),P-Z*30,Size*1.7,Size,A);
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
