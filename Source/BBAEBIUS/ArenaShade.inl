// One depth-tested draw for soft contact under nearby fighters. No light pass
// or shadow map, and no writes to the footprints, physics or injury model.
struct FArenaShade {
    UProceduralMeshComponent* Part=nullptr;
    TArray<FVector> Points,Normals;
    TArray<FVector2D> UV;
    TArray<int32> Faces;
    int Previous=0;
    bool Tried=false,Deck=false;
    double Floor(const Sand::Footing::Terrain& Map,FVector P)const{
        return Deck?100.*Sand::DeckZ:Map.sand(float(P.X),float(P.Y));
    }

    bool Begin(AActor* Owner,bool Enabled,bool Bridge){
        Deck=Bridge;
        if(!Enabled){
            if(Part&&Part->IsVisible())Part->SetVisibility(false);
            return false;
        }
        if(!Tried){
            Tried=true;
            static const TCHAR* Path=TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Translucent");
            if(!FPackageName::DoesPackageExist(Path))return false;
            auto* Base=LoadObject<UMaterialInterface>(nullptr,Path);
            if(!Base)return false;
            constexpr int Size=64;
            auto* Mask=UTexture2D::CreateTransient(Size,Size,PF_B8G8R8A8);
            if(!Mask)return false;
            Mask->SRGB=false;Mask->NeverStream=true;Mask->Filter=TF_Bilinear;
            Mask->AddressX=Mask->AddressY=TA_Clamp;
            auto& Mip=Mask->GetPlatformData()->Mips[0].BulkData;
            auto* Out=static_cast<FColor*>(Mip.Lock(LOCK_READ_WRITE));
            for(int Y=0;Y<Size;++Y)for(int X=0;X<Size;++X){
                const float U=(2*X+1.f)/Size-1,V=(2*Y+1.f)/Size-1;
                const float A=FMath::Max(0.f,1-U*U-V*V);
                *Out++=FColor(2,1,0,uint8(127*A*A));
            }
            Mip.Unlock();
            Mask->UpdateResource();
            Part=NewObject<UProceduralMeshComponent>(Owner);
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->SetCanEverAffectNavigation(false);
            Part->SetCastShadow(false);
            Part->SetVisibleInRayTracing(false);
            auto* Mat=UMaterialInstanceDynamic::Create(Base,Part);
            Mat->SetTextureParameterValue(TEXT("SlateUI"),Mask);
            Mat->SetVectorParameterValue(TEXT("BackColor"),FLinearColor::Transparent);
            Mat->SetVectorParameterValue(TEXT("TintColorAndOpacity"),FLinearColor::White);
            Mat->SetScalarParameterValue(TEXT("OpacityFromTexture"),1.f);
            Part->SetMaterial(0,Mat);
            Part->RegisterComponent();
            UE_LOG(LogTemp,Display,TEXT("ARENA_SHADE mask=%d"),Size);
        }
        Points.Reset();
        return Part!=nullptr;
    }
    void Spot(FVector P,FVector Axis,double Length,double Radius,const Sand::Footing::Terrain& Map){
        const FVector Across(-Axis.Y,Axis.X,0);
        // A small terrain-conforming lattice avoids clipping into curved dunes.
        for(int Y=-1;Y<=1;++Y)for(int X=-1;X<=1;++X){
            FVector V=P+Axis*(Length*X)+Across*(Radius*Y);
            if(Deck){
                const double XMax=100.*Sand::DeckX+37,YMax=100.*Sand::DeckY+37;
                V.X=FMath::Clamp(V.X,-XMax,XMax);V.Y=FMath::Clamp(V.Y,-YMax,YMax);
            }
            V.Z=Floor(Map,V)+(Deck?.65:1.25);
            Points.Add(V);
        }
    }
    void Add(const FPerformer& Actor,const Sand::Fighter& Fighter,const Sand::Footing::Terrain& Map){
        if(!Actor.Skin||Actor.Skin->GetOwner()->IsHidden())return;
        const FVector Forward(Fighter.face.x,Fighter.face.y,0);
        const FVector Root=WorldPoint(Fighter.p);
        if(Deck&&(FMath::Abs(Root.X)>100.*Sand::DeckX+38||FMath::Abs(Root.Y)>100.*Sand::DeckY+38))return;
        if(Fighter.mounted){
            Spot(Root,Forward,151,61,Map);
            return;
        }
        const FVector Pelvis=Actor.Skin->GetSocketLocation(TEXT("pelvis"));
        const bool Down=Actor.Fallen||Fighter.prone();
        Spot(Pelvis+FVector(-9.,10.,0.),Forward,Down?108.:52.,Down?57.:46.,Map);
        if(Down)return;
        for(int Side=0;Side<2;++Side){
            if(Fighter.lostLeg(Side!=0)||(Fighter.ankle&&Fighter.rightFoot==(Side!=0)))continue;
            const FVector Ankle=Actor.Skin->GetSocketLocation(Side?TEXT("foot_r"):TEXT("foot_l"));
            const double Lift=Ankle.Z-Floor(Map,Ankle);
            if(Lift>32.)continue;
            Spot(Ankle+Forward*6.,Forward,26.,14.,Map);
        }
    }
    void End(){
        Part->SetVisibility(!Points.IsEmpty());
        if(Points.IsEmpty())return;
        if(Previous==Points.Num()){
            Part->UpdateMeshSection(0,Points,Normals,UV,TArray<FColor>(),TArray<FProcMeshTangent>());
            return;
        }
        Previous=Points.Num();
        Faces.Reset();UV.Reset();Normals.Init(FVector::UpVector,Previous);
        for(int I=0;I<Previous;I+=9)for(int Y=0;Y<3;++Y)for(int X=0;X<3;++X){
            UV.Emplace(X*.5,Y*.5);
            if(X<2&&Y<2){
                const int K=I+Y*3+X;
                Faces.Append({K,K+3,K+1,K+1,K+3,K+4});
            }
        }
        Part->CreateMeshSection(0,Points,Faces,Normals,UV,TArray<FColor>(),TArray<FProcMeshTangent>(),false);
    }
};
