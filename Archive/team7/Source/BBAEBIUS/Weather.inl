#include "Materials/MaterialInstanceDynamic.h"
#include "HAL/IConsoleManager.h"
static UMaterialInstanceDynamic* WetSurface(UPrimitiveComponent* Part,int32 Index,const TCHAR* Key){
    FString N=FCString::Strcmp(Key,TEXT("Course"))==0?FString(TEXT("M_Course")):FString(TEXT("M_Wet"))+Key;
    UMaterialInterface* Mat=LoadObject<UMaterialInterface>(nullptr,*(TEXT("/Game/BBAEBIUS/Generated/")+N+"."+N));
    return Mat?Part->CreateDynamicMaterialInstance(Index,Mat):nullptr;
}
struct FHorseCoat{
    struct FRoot{float X,Y,Z,NX,NY,NZ;uint8 A,B,Alpha,Kind;};
    TArray<FRoot> Roots;
    TArray<FTransform> Bind,Delta;
    TArray<FName> Names;
    TArray<FVector> P,N;
    TArray<FColor> C;
    TArray<int32> Tri;
    UProceduralMeshComponent* Fibres=nullptr;
    UMaterialInstanceDynamic *Fur=nullptr,*Tail=nullptr;
    FVector Front,Right;
    float Next=0;
    void Start(USkeletalMeshComponent* Horse,float Heading){
        TArray<uint8> Bytes;
        static_assert(sizeof(FRoot)==28);
        if(FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Field/Coat.bin")))){
            Roots.SetNum(Bytes.Num()/28);
            FMemory::Memcpy(Roots.GetData(),Bytes.GetData(),Roots.Num()*28);
        }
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
            if(Original->GetName().Contains("Coat"))Fur=WetSurface(Horse,I,TEXT("Coat"));
            if(Original->GetName().Contains("Hair"))Tail=WetSurface(Horse,I,TEXT("Hair"));
        }
        Fibres=NewObject<UProceduralMeshComponent>(Horse->GetOwner());
        Fibres->SetupAttachment(Horse);
        Fibres->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Fibres->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/BBAEBIUS/Generated/M_ArenaVertex.M_ArenaVertex")));
        Fibres->SetCastShadow(false);
        Fibres->RegisterComponent();
        UE_LOG(LogTemp,Display,TEXT("COAT roots=%d wet=%d tail=%d"),Roots.Num(),int(Fur!=nullptr),int(Tail!=nullptr));
    }
    void Animate(USkeletalMeshComponent* H,float Heading,float Time,float Wet,float Speed){
        if(!H)return;
        if(!Fibres)Start(H,Heading);
        Fibres->SetVisibility(H->IsVisible());
        if(!H->IsVisible()||Time<Next)return;
        Next=Time+.024f;
        if(Fur)Fur->SetScalarParameterValue("Wetness",Wet);
        if(Tail)Tail->SetScalarParameterValue("Wetness",Wet);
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
            FVector Flow=(Nor*(.64f-Wet*.54f)-Fall*(.8f+Wet*.32f)-Front*(.16+Speed*.014)).GetSafeNormal();
            float L=(K.Kind?4:9)*(1-Wet*.63f)*(.7f+.67f*S);
            FColor Shade(uint8(L*1.45),uint8(L*.91),uint8(L*.72),uint8(112*Wet));
            FVector Width=Tangent*(K.Kind?.16:.076);
            int B=P.Num();
            Add(Center-Width,Nor,Shade);Add(Center+Width,Nor,Shade);Add(Center+Flow*Size,Nor,Shade);
            if(Initial)Tri.Append({B,B+2,B+1});
            ++I;
        }
        // The crest breaks into clumps in rain. Roots follow four neck joints.
        for(int J=0;J<450;J++){
            float U=J/450.f;
            FVector Seed=Front*(38+U*53)+Up*(157+U*59);
            int Joint=U<.22f?4:U<.63f?5:6;
            FVector Start=Delta[Joint].TransformPosition(Seed);
            float Sign=J%2?1.f:-1.f;
            float Wind=sinf(Time*5+U*12)*Speed*.31f;
            float Span=13+6*sinf(J*34.71f);
            int B=P.Num();
            for(int K=0;K<=5;K++){
                float X=K*.2f;
                FVector Offset=Right*(Sign*X*(10+5*Wet))+Up*(sinf(X*3.14f)*6*(1-Wet)-X*Span)-Front*X*(Wind+5+Speed*.65);
                FVector R=Start+Offset+Right*X*(2.6*sinf(52*U)+sinf(505*U)*(1-Wet));
                int Value=int(4+4*(1-Wet)*(1+sinf(J*7.514f)));
                FVector W=Front*(.42-.36*X);
                FColor Shade(Value,Value-2,Value-2,uint8(Wet*130));
                Add(R-W,Right*Sign,Shade);Add(R+W,Right*Sign,Shade);
                if(K&&Initial){
                    int A=B+2*K;Tri.Append({A-2,A,A+1,A-2,A+1,A-1});
                }
            }
        }
        if(Initial)Fibres->CreateMeshSection(0,P,Tri,N,TArray<FVector2D>(),C,TArray<FProcMeshTangent>(),false);
        else Fibres->UpdateMeshSection(0,P,N,TArray<FVector2D>(),C,TArray<FProcMeshTangent>());
    }
};
