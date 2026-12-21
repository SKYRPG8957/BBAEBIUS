// Projected portraits have per-person geometry as well as separate texture coordinates.
struct FPortrait{
    TArray<FVector> Points,Normals;
    TArray<FVector2D> Tex;
    TArray<int32> Indices;
    static const FPortrait& For(int Who){
        static TArray<FPortrait> Data;
        if(Data.IsEmpty()){
            TArray<uint8> Bytes;
            bool OK=FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Field/Heads.bin")));
            checkf(OK,TEXT("Missing Heads.bin"));
            FMemoryReader Read(Bytes,true);
            for(int I=0;I<6;I++){
                auto& Item=Data.AddDefaulted_GetRef();
                int32 Count=0,Faces=0;
                Read<<Count<<Faces;
                check(Count>478&&Count<4096&&Faces>1&&Faces<8192);
                for(int P=0;P<Count;P++){
                    float X,Y,Z,U,V;
                    Read<<X<<Y<<Z<<U<<V;
                    Item.Points.Emplace(X,Y,Z);
                    Item.Tex.Emplace(U,V);
                    Item.Normals.Add(FVector::ZeroVector);
                }
                for(int F=0;F<Faces;F++){
                    int32 A,B,C;
                    Read<<A<<B<<C;
                    auto V=Item.Points[A],W=Item.Points[B],U=Item.Points[C];
                    auto N=((W-V)^(U-V)).GetSafeNormal();
                    if((N|((V+W+U)/3-FVector(0,0,4)))<0){N=-N;Swap(B,C);}
                    Item.Indices.Append({A,C,B});
                    for(int K:{A,B,C})Item.Normals[K]+=N;
                }
                for(auto& N:Item.Normals)N.Normalize();
            }
        }
        return Data[Who%6];
    }
    static UMaterialInterface* Surface(){
        return LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/BBAEBIUS/Generated/M_Cast.M_Cast"));
    }
    UProceduralMeshComponent* Spawn(USkeletalMeshComponent* Skin)const{
        auto* Face=NewObject<UProceduralMeshComponent>(Skin->GetOwner());
        Face->SetupAttachment(Skin,"head");
        Face->SetAbsolute(false,false,true);
        Face->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Face->SetMaterial(0,Surface());
        Face->CreateMeshSection(0,Points,Indices,Normals,Tex,TArray<FColor>(),TArray<FProcMeshTangent>(),false);
        Face->RegisterComponent();
        return Face;
    }
};
