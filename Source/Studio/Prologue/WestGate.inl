#include "Components/PointLightComponent.h"

// Standalone art pass for the west vomitorium. The portcullis uses local
// coordinates so only its transform changes when the counterweights turn.
struct FWestGate {
    UProceduralMeshComponent* Grille=nullptr;
    UPointLightComponent* Lamps[4]={};
    AActor* Frame=nullptr;
    void Build(UWorld* World){
        Frame=World->SpawnActor<AActor>();
        auto* Root=NewObject<USceneComponent>(Frame);
        Frame->SetRootComponent(Root);
        Root->SetMobility(EComponentMobility::Static);
        Root->RegisterComponent();
        const FVector X=FVector::ForwardVector,Y=FVector::RightVector,Z=FVector::UpVector;
        FMasonry Lime,Brick,Tile,Bronze,Wood,Gate,Iron;
        auto Box=[&](FMasonry& M,double A,double B,double C,double L,double W,double H){
            M.Block(FVector(A,B,C),X*(L*.5),Y*(W*.5),Z*(H*.5));
        };
        auto Span=[&](FMasonry& M,double From,double To,double Width,double Depth,double Rise,int Parts){
            for(int I=0;I<Parts;++I){
                const double D=UE_DOUBLE_PI/Parts;
                const double A=D*(I+.5);
                const FVector Radial=Y*FMath::Cos(A)+Z*FMath::Sin(A);
                const FVector Tangent=Z*FMath::Cos(A)-Y*FMath::Sin(A);
                FVector Mid=X*((From+To)*.5)+Z*Rise+Radial*(Width+Depth*.5);
                M.Block(Mid,X*((To-From)*.5),Tangent*((Width+Depth*.55)*FMath::Tan(D*.5)),Radial*(Depth*.5));
            }
        };
        // The first gate faces the morning light. Behind it the top of
        // the grille slides into a boxed stone housing.
        FRandomStream Stone(23571);
        Box(Brick,-11924,0,310,74,762,640);
        for(int Sign:{-1,1}){
            for(int Course=0;Course<9;++Course){
                double Start=-11910;
                for(int I=0;Start< -10580&&I<20;++I){
                    const double End=FMath::Min(-10580.,Start+(I==0&&Course%2?63.:Stone.FRandRange(98.f,153.f)));
                    Box(Brick,(Start+End)*.5,Sign*(376+Stone.FRandRange(-2.f,2.f)),Course*39+19,
                        End-Start-.55,74,38.6);
                    Start=End;
                }
            }
            for(int I=0;I<5;++I){
                const double A=-11850+I*307.;
                Box(Lime,A,Sign*330,147,64,40,300);
                Box(Tile,A,Sign*329,267,79,62,23);
                Box(Tile,A,Sign*329,21,82,57,42);
                Box(Bronze,A,Sign*299,261,80,4,6);
            }
            Box(Lime,-11245,Sign*346,10,1335,60,20);
            Box(Tile,-11245,Sign*350,282,1335,63,23);
            for(int L=0;L<2;L++){
                const int K=L*2+(Sign>0);
                const double A=-11600+L*615;
                Box(Bronze,A,Sign*315,178,12,49,9);
                Box(Bronze,A,Sign*301,188,26,24,17);
                Box(Iron,A,Sign*301,198,33,31,4);
                auto* Flame=NewObject<UPointLightComponent>(Frame);
                Flame->SetMobility(EComponentMobility::Movable);
                Flame->SetWorldLocation(FVector(A,Sign*283,220));
                Flame->SetLightColor(FLinearColor(1.f,.33f,.082f));
                Flame->SetAttenuationRadius(530.f);
                Flame->SetSourceRadius(22.f);
                Flame->SetCastShadows(false);
                Flame->RegisterComponent();
                Lamps[K]=Flame;
            }
            // Uneven wear on the edge paving leaves a clear sand lane.
            for(int I=0;I<14;++I){
                const double A=-11840+I*87;
                Box(Lime,A,Sign*248,Stone.FRandRange(-3.f,-.8f),85.,116,8.);
                Box(Tile,A,Sign*178,Stone.FRandRange(-4.f,-2.9f),86.,19,9.);
            }
            // Oak weapon racks with worn bronze collars.
            for(int J:{-1,1}){
                Box(Iron,-11500+J*89,Sign*310,68,14,16,133);
                Box(Bronze,-11500+J*89,Sign*310,121,19,19,18);
            }
            for(int I=0;I<4;++I){
                FVector A(-11562+I*39,Sign*313,115);
                FVector Axis=(Z+Y*(.079*Sign)+X*(.12-I*.04)).GetSafeNormal();
                Wood.Block(A,X*2.,Y*2.,Axis*118);
                Iron.Block(A+Axis*124,X*3.,Y*1.3,Axis*11);
            }
            Box(Wood,-11501,Sign*309,114,207,9,14);
            // Copper sconces and the small forged braces under each lamp.
            for(int L=0;L<2;++L){
                double A=-11600+L*615;
                Box(Iron,A,Sign*332,166,18,14,58);
                Iron.Block({A,Sign*317.,164},X*4.,Y*4.,Z*17.-Y*(Sign*16.));
                for(int K=0;K<16;++K){
                    double B=K*UE_DOUBLE_PI/8.;
                    FVector Normal=X*FMath::Cos(B)+Y*FMath::Sin(B);
                    FVector Circular=Z^Normal;
                    Bronze.Block(FVector(A,Sign*301.,199.)+Normal*17.,Normal*1.5,Circular*3.6,Z*4.);
                    if(!(K%2))Iron.Block(FVector(A,Sign*301.,206.)+Normal*17.,Normal*1.1,Circular*1.1,Z*7.);
                }
            }
            Box(Iron,-10800,Sign*302,242,55,30,484);
        }
        // Vault, ribs and contrasting keystone blocks.
        Span(Brick,-11900,-10580,338,40,285,30);
        for(int I=0;I<5;++I)Span(Lime,-11876+307*I,-11824+307*I,309,38,285,25);
        Span(Tile,-10602,-10572,300,61,275,29);
        Box(Tile,-10570,0,605,69,73,89);
        Box(Bronze,-10531,0,606,11,55,52);
        for(int Side:{-1,1}){
            Box(Lime,-10800,Side*312,292,89,64,584);
        }
        Box(Lime,-10800,0,588,104,720,178);
        Box(Iron,-10800,0,491,69,669,28);
        // Recessed lintel and guides conceal the raised grille from the arena.
        for(int Sign:{-1,1}){
            Box(Brick,-10800+Sign*48,0,752,34,646,354);
            Box(Tile,-10800+Sign*48,0,937,51,694,28);
            Box(Iron,-10800+Sign*76,0,704,19,656,26);
        }
        for(int Sign:{-1,1})Box(Lime,-10800,Sign*328,743,140,48,377);
        Box(Tile,-10800,0,956,168,712,19);
        // Riveted cross straps. The vertical rails travel as one.
        for(int N=-9;N<=9;++N){
            Box(Gate,0,N*31,236,8,6.5,468);
            for(double H:{27.,221.,410.})Box(Gate,-10,N*31,H,7,10,10);
        }
        for(double H:{27.,221.,410.})Box(Gate,-4,0,H,13,591,15);
        Lime.Build(Frame,TEXT("Surfaces/M_Stone"));
        Brick.Build(Frame,TEXT("Surfaces/M_Brick"));
        Tile.Build(Frame,TEXT("Surfaces/M_Stone"));
        Bronze.Build(Frame,TEXT("Surfaces/M_Bronze"));
        Iron.Build(Frame,TEXT("Surfaces/M_Iron"));
        Wood.Build(Frame,TEXT("Surfaces/M_OldOak"));
        Grille=NewObject<UProceduralMeshComponent>(Frame);
        Grille->SetMobility(EComponentMobility::Movable);
        Grille->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Grille->SetMaterial(0,Island<UMaterialInterface>(TEXT("Surfaces/M_Iron")));
        Grille->CreateMeshSection(0,Gate.V,Gate.Index,Gate.N,Gate.UV,TArray<FColor>(),Gate.Tangents,false);
        Grille->SetWorldLocation({-10800,0,0});
        Grille->RegisterComponent();
    }
    void Pose(bool Enabled,float Lift,float Time){
        if(!Frame)return;
        Frame->SetActorHiddenInGame(!Enabled);
        Grille->SetWorldLocation({-10800,0,Lift*100.});
        for(int I=0;I<4;++I){
            const float Wave=.75f+.08f*FMath::Sin(Time*11.f+I)+.04f*FMath::Sin(Time*17.3f-I);
            Lamps[I]->SetIntensity(Enabled?2700.f*Wave:0.f);
        }
    }
};
