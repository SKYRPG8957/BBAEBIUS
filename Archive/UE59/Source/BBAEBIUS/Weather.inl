#include "Materials/MaterialInstanceDynamic.h"
#include "HAL/IConsoleManager.h"
static UMaterialInstanceDynamic* WetSurface(UPrimitiveComponent* Part,int32 Index,const TCHAR* Key){
    FString N=FCString::Strcmp(Key,TEXT("Course"))==0?FString(TEXT("M_ArenaSand")):FString(TEXT("M_Wet"))+Key;
    UMaterialInterface* Mat=LoadObject<UMaterialInterface>(nullptr,*(TEXT("/Game/BBAEBIUS/Generated/")+N+"."+N));
    return Mat?Part->CreateDynamicMaterialInstance(Index,Mat):nullptr;
}
#include "ManeRain.h"
struct FHorseCoat{
    Sand::ManeRain Rain;
    struct FCrest {float Height,Weight[8];};
    TArray<FCrest> Guides;
    int LastRound=-1;
    float PreviousClock=0;
    struct FRoot{float X,Y,Z,NX,NY,NZ;uint8 A,B,Alpha,Kind;};
    TArray<FRoot> Roots;
    TArray<FTransform> Bind,Delta;
    TArray<FName> Names;
    TArray<FVector> P,N;
    TArray<FColor> C;
    TArray<int32> Tri;
    UProceduralMeshComponent* Fibres=nullptr;
    UMaterialInstanceDynamic *Fur=nullptr,*Tail=nullptr;
    TArray<UMaterialInstanceDynamic*> Tack;
    FVector Front,Right;
    float Next=0;
    void Start(USkeletalMeshComponent* Horse,float Heading){
        TArray<uint8> Bytes;
        static_assert(sizeof(FRoot)==28);
        if(FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Field/Coat.bin")))){
            Roots.SetNum(Bytes.Num()/28);
            FMemory::Memcpy(Roots.GetData(),Bytes.GetData(),Roots.Num()*28);
        }
        static_assert(sizeof(FCrest)==36);
        Bytes.Reset();
        if(FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Field/Mane.bin")))&&Bytes.Num()==66*36){
            Guides.SetNum(66);
            FMemory::Memcpy(Guides.GetData(),Bytes.GetData(),Bytes.Num());
        }
        UE_LOG(LogTemp,Display,TEXT("CREST stations=%d"),Guides.Num());
        for(const TCHAR* Key:{TEXT("Root"),TEXT("Hips"),TEXT("Spine"),TEXT("Chest"),TEXT("Neck1"),TEXT("Neck2"),TEXT("Neck3"),TEXT("Head"),TEXT("Jaw"),TEXT("Tail1"),TEXT("Tail2"),TEXT("Tail3"),TEXT("Tail4"),TEXT("Tail5"),TEXT("Ear_L"),TEXT("Ear_R"),TEXT("Front_Upper_L"),TEXT("Front_Lower_L"),TEXT("Front_Cannon_L"),TEXT("Front_Hoof_L"),TEXT("Hind_Upper_L"),TEXT("Hind_Lower_L"),TEXT("Hind_Cannon_L"),TEXT("Hind_Hoof_L"),TEXT("Front_Upper_R"),TEXT("Front_Lower_R"),TEXT("Front_Cannon_R"),TEXT("Front_Hoof_R"),TEXT("Hind_Upper_R"),TEXT("Hind_Lower_R"),TEXT("Hind_Cannon_R"),TEXT("Hind_Hoof_R")}){
            Names.Add(Key);
            int32 Id=Horse->GetBoneIndex(Key);
            Bind.Add(Id<0?FTransform::Identity:FTransform(Horse->GetSkeletalMeshAsset()->GetComposedRefPoseMatrix(Id)).Inverse());
        }
        Front=FRotator(0,Heading,0).Vector();Right=FVector::UpVector^Front;
        Delta.SetNum(Bind.Num());
        for(int I=0;I<Horse->GetNumMaterials();I++){
            auto* Original=Horse->GetMaterial(I);
            if(!Original)continue;
            const FString Slot=Original->GetName();
            if(Slot.Contains("Coat"))Fur=WetSurface(Horse,I,TEXT("Bay"));
            else if(Slot.Contains("Hair"))Tail=WetSurface(Horse,I,TEXT("Mane"));
            else if(Slot.Contains("Caparison")||Slot.Contains("Cloth"))Tack.Add(WetSurface(Horse,I,TEXT("Saddlecloth")));
            else if(Slot.Contains("Steel"))Tack.Add(WetSurface(Horse,I,TEXT("Stirrup")));
            else if(Slot.Contains("Armor"))Tack.Add(WetSurface(Horse,I,TEXT("Barding")));
            else if(Slot.Contains("Brass"))Tack.Add(WetSurface(Horse,I,TEXT("Edge")));
            else if(Slot.Contains("Leather"))Tack.Add(WetSurface(Horse,I,TEXT("Harness")));
        }
        for(auto* MI:Tack)if(MI)MI->SetScalarParameterValue("Shortening",FTreadPose::Shortening);
        Fibres=NewObject<UProceduralMeshComponent>(Horse->GetOwner());
        Fibres->SetupAttachment(Horse);
        Fibres->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Fibres->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/BBAEBIUS/Generated/M_ArenaVertex.M_ArenaVertex")));
        Fibres->SetCastShadow(false);
        Fibres->RegisterComponent();
        UE_LOG(LogTemp,Display,TEXT("COAT roots=%d wet=%d tail=%d"),Roots.Num(),int(Fur!=nullptr),int(Tail!=nullptr));
    }
    void Animate(USkeletalMeshComponent* H,float Heading,float Time,const Sand::Game& Game,float Dt){
        if(!H)return;
        if(!Fibres)Start(H,Heading);
        Fibres->SetVisibility(H->IsVisible());
        if(!H->IsVisible())return;
        const auto Sky=Game.atmosphere(Harness::Metres(H->GetComponentLocation()));
        if(LastRound!=Game.level||Game.roundTime<PreviousClock){
            Rain.reset();Next=0;LastRound=Game.level;
        }
        PreviousClock=Game.roundTime;
        const auto HeadingVector=Game.a.mounted?Game.a.face:Sand::dir(Game.horseYaw);
        const Sand::V Breeze={1.6f+Sky.rain*2.43f,2.8f*sinf(Time*.86f)+3.12f*Sky.snow};
        const float Speed=Game.a.mounted?Game.a.speed:Game.loose.speed;
        auto& Moist=Rain.step(Dt,{Speed,Sand::dot(Breeze,HeadingVector),Sand::dot(Breeze,HeadingVector.right()),
            Sky.rain,Sky.snow,Sand::cap(1.f-Sky.rain-Sky.snow),0.f,Sand::cap(1.f-Sky.snow*1.5f)});
        if(Time<Next)return;
        Next=Time+.015f;
        const float Wet=.19f*Sky.rain+.81f*Moist.root.wet;
        if(Fur)Fur->SetScalarParameterValue("Wetness",Wet);
        if(Tail)Tail->SetScalarParameterValue("Wetness",Moist.tail.wet);
        for(auto* Layer:Tack)if(Layer)Layer->SetScalarParameterValue("Wetness",Wet);
        const bool Initial=Tri.IsEmpty();
        for(int I=0;I<Delta.Num();I++)
            Delta[I]=Bind[I]*H->GetSocketTransform(Names[I],RTS_Component);
        P.Reset();N.Reset();C.Reset();
        FVector Up=FVector::UpVector;
        auto Add=[&](FVector Point,FVector Normal,FColor Shade){P.Add(Point);N.Add(Normal);C.Add(Shade);};
        int I=0;
        for(const auto& K:Roots){
            float T=K.Alpha/255.f;
            FVector P0=(Front*K.Z-Right*K.X+Up*K.Y)*100;
            FVector N0=Front*K.NZ-Right*K.NX+Up*K.NY;
            if(K.A>=32||K.B>=32)continue;
            auto Center=FMath::Lerp(Delta[K.B].TransformPosition(P0),Delta[K.A].TransformPosition(P0),double(T));
            FVector Nor=Delta[K.A].TransformVectorNoScale(N0).GetSafeNormal();
            FVector Tangent=(Nor^Up).GetSafeNormal();
            if(Tangent.IsNearlyZero())Tangent=Right;
            FVector Fall=Tangent^Nor;
            float S=.5f+.5f*sinf(I*43.92f);
            float Size=(.46f+S*.57f)*(K.Kind?6.3f:1.f);
            float Water=K.Kind?Moist.tail.wet:Wet;
            FVector Flow=Nor*(.64f-Water*.54f)-Fall*(.8f+Water*.32f)-Front*(.16+Speed*.014);
            if(K.Kind){
                Flow+=Right*(Moist.tail.sway+Moist.tail.rebound*sinf(Time*5.1f+P0.Z*.078f)*.47f)
                    -Up*Moist.tail.sag-Front*Moist.tail.trail;
            }
            Flow.Normalize();
            float L=(K.Kind?4:9)*(1-Water*.63f)*(.7f+.67f*S);
            L+=Moist.root.powder*Sand::cap(float(Nor.Z))*46.f;
            FColor Shade(uint8(L*1.45),uint8(L*.91),uint8(L*.72),uint8(112*Water));
            FVector Width=Tangent*(K.Kind?.16*(1.-.55*Moist.tail.clump):.076);
            int B=P.Num();
            Add(Center-Width,Nor,Shade);Add(Center+Width,Nor,Shade);Add(Center+Flow*Size,Nor,Shade);
            if(Initial)Tri.Append({B,B+2,B+1});
            ++I;
        }
        // The crest bends with the imported neck. Its 66 one-centimetre
        // stations retain all of the skinning weights of the coat vertices.
        if(Guides.Num()==66){
            FVector Spine[66];
            for(int J=0;J<66;++J){
                auto& Guide=Guides[J];
                FVector Seed=Front*(38.+J)+Up*(Guide.Height-.54);
                FVector Root=FVector::ZeroVector;
                for(int Joint=0;Joint<8;++Joint)
                    if(Guide.Weight[Joint]>.00001f)Root+=Delta[Joint].TransformPosition(Seed)*Guide.Weight[Joint];
                Spine[J]=Root;
            }
            // Each bunch has a common guide and twelve finer ribbons.
            // Only the distal fibres follow wet clumps, not the roots.
            constexpr int Bunches=96,Threads=12,Intervals=8;
            for(int Group=0;Group<Bunches;++Group){
                float U=(Group+.5f)/Bunches;
                float A=U*65.f;
                int Index=FMath::Min(64,int(A));
                FVector Guide=FMath::Lerp(Spine[Index],Spine[Index+1],double(A-Index));
                FVector Tangent=(Spine[FMath::Min(Index+3,65)]-Spine[FMath::Max(0,Index-2)]).GetSafeNormal();
                FVector Away=(Tangent^Right).GetSafeNormal();
                float Sign=Group%4==0?1.f:-1.f;
                float Flick=sinf(Time*5.74f+U*21.f)+.42f*sinf(Time*11.7f-17*U);
                float Feather=sinf(Group*32.316f);
                float Long=12.f+Feather*3.8f+5.7f*sinf(U*3.14f);
                float Clump=Moist.tip.clump;
                for(int Thread=0;Thread<Threads;++Thread){
                    const float Tone=.5f+.5f*sinf((Group*Threads+Thread)*13.571f);
                    const float Shift=(Thread+.5f)/Threads-.5f;
                    const float Part=sinf(Group*17.f+Thread*14.21f);
                    const float Wisps=Thread==0?1.f:0.f;
                    const float Length=Long*(.845f+.27f*Tone);
                    const int B=P.Num();
                    for(int K=0;K<=Intervals;++K){
                        const float X=K/float(Intervals),Tip=X*X;
                        const float Spread=1.f-.86f*Clump*X;
                        const float Fan=sinf(X*1.84f);
                        const float Lift=sinf(X*3.14159f);
                        const float Height=Lift*(6.7f+2.7f*Wisps+Tone*2.5f)*(1-.61f*Clump)
                            +Fan*(1.6f+1.2f*Part)-Tip*(Length+2.6f*Moist.tip.sag);
                        const float Out=Fan*(15.f+.8f*Feather+2.6f*U+2.45f*Moist.tip.rebound)
                            +(Part+Shift)*Spread*(.53f+X*1.86f)+X*1.4f;
                        const float Wind=Tip*(3.f+17.f*Moist.tip.trail+2.4f*Moist.tip.rebound*Flick);
                        const float Comb=Shift*1.8f+Tip*Spread*(Part*1.5f+Wisps*Flick*1.9f);
                        FVector Q=Guide+Right*(Sign*Out+Tip*Moist.tip.sway*6.f)+Tangent*Comb
                                  +Away*(Height+Length*Tip)-Up*(Length*Tip)-Front*Wind;
                        FVector Width=Tangent*((.078+.065*Tone)*(1.-.87*Tip)*(1.-.34*Clump));
                        FVector Normal=(Right*(Sign*Fan)+Away*(1.-X*.66)+Tangent*Part*.34).GetSafeNormal();
                        float Snow=Moist.tip.powder*Sand::cap((Tone-.67f)*4.f)*(1-X);
                        float Value=(2.1f+4.f*Tone+1.3f*Wisps)*(1.f-.68f*Clump)+92.f*Snow;
                        FColor Shade(uint8(Value),uint8(Value*(.72+.27*Snow)),uint8(Value*(.61+.46*Snow)),uint8(160*Clump));
                        Add(Q-Width,Normal,Shade);Add(Q+Width,Normal,Shade);
                        if(K&&Initial){
                            int Base=B+2*K;
                            if(Sign>0)Tri.Append({Base-2,Base,Base+1,Base-2,Base+1,Base-1});
                            else Tri.Append({Base-2,Base+1,Base,Base-2,Base-1,Base+1});
                        }
                    }
                }
            }
        }
        if(Initial)Fibres->CreateMeshSection(0,P,Tri,N,TArray<FVector2D>(),C,TArray<FProcMeshTangent>(),false);
        else Fibres->UpdateMeshSection(0,P,N,TArray<FVector2D>(),C,TArray<FProcMeshTangent>());
    }
};
