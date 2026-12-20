// A thin leather tread follows the foot socket. Deform the underside locally rather
// than scaling the foot bone. No edits to the shared skeletal mesh or its morph data.
struct FLeatherSole {
    using Shape=Sand::Footing::Sole;
    TWeakObjectPtr<UProceduralMeshComponent> Piece;
    TArray<FVector> Points,Normals;
    TArray<FVector2D> UV;
    TArray<FColor> Colors;
    TArray<FProcMeshTangent> Tangents;
    TArray<int32> Indices;
    float Dent[Shape::Size]{},Outside=1;
    bool Changed=false,Compressed=false;

    void Sample(const Sand::Footing::Patch& Patch,const FTransform& Bottom,double Floor,float Weight){
        if(!Compressed&&(!Patch.count||Weight<.01f))return;
        Compressed=false;
        for(int R=0;R<Shape::Rows;++R)for(int C=0;C<Shape::Cols;++C){
            int I=R*Shape::Cols+C;
            const float X=Shape::x(R);
            FVector W=Bottom.TransformPosition({X,Shape::y(R,C,Outside),Shape::curve(X)});
            const float D=Shape::dentAt(Patch,float(W.X),float(W.Y),float(W.Z-Floor),Weight);
            Compressed|=D>.001f;
            if(FMath::Abs(D-Dent[I])>.005f || (D==0&&Dent[I]!=0)){
                Dent[I]=D;Changed=true;
            }
        }
    }
    void Geometry(){
        constexpr int N=Shape::Size,W=Shape::Cols,H=Shape::Rows;
        const bool First=Points.IsEmpty();
        if(First){
            Points.SetNum(N*2);Normals.SetNum(N*2);Tangents.SetNum(N*2);
            Colors.Reserve(N*2);UV.Reserve(N*2);
        }
        auto Quad=[&](int A,int B,int C,int D){
            Indices.Append({A,B,C,A,C,D});
        };
        for(int I=0;I<N;++I){
            const int R=I/W,C=I%W;
            const float X=Shape::x(R),Y=Shape::y(R,C,Outside),Z=Shape::curve(X);
            Points[I]=FVector(X,Y,Z+Dent[I]);
            if(!First)continue;
            Points[N+I]=FVector(X,Y,Z+1.48f);
            if(C+1<W&&R+1<H){
                Quad(I,I+W,I+W+1,I+1);
                Quad(N+I,N+I+1,N+I+W+1,N+I+W);
            }
            if(R+1<H&&C==0)Quad(I,N+I,N+I+W,I+W);
            if(R+1<H&&C==W-1)Quad(I,I+W,N+I+W,N+I);
            if(C+1<W&&R==0)Quad(I,I+1,N+I+1,N+I);
            if(C+1<W&&R==H-1)Quad(I,N+I,N+I+1,I+1);
        }
        for(int I=0;I<(First?2*N:N);++I){
            const int R=(I%N)/W,C=I%W;
            const FVector X=Points[I+(R+1<H?W:0)]-Points[I-(R?W:0)];
            const FVector Y=Points[I+(C+1<W?1:0)]-Points[I-(C?1:0)];
            Normals[I]=(X^Y).GetSafeNormal()*(I<N?-1.:1.);
            Tangents[I]=FProcMeshTangent(X.GetSafeNormal(),I<N);
            if(First){
                UV.Emplace(double(R)/(H-1),double(C)/(W-1));
                const bool Edge=C==0||C==W-1||R==0||R==H-1;
                Colors.Add(Edge?FColor(27,12,4,8):FColor(14,6,3,6));
            }
        }
    }
    // Called only on the game thread after the worker has returned the solved pose.
    void Draw(USkeletalMeshComponent* Skin,FName Socket,const FTransform& Offset,bool Visible){
        UProceduralMeshComponent* Mesh=Piece.Get();
        if(Mesh&&Mesh->GetAttachParent()!=Skin)return; // Travels with a separated foot.
        if(!Visible){
            if(Mesh&&Mesh->IsVisible())Mesh->SetVisibility(false);
            return;
        }
        if(!Mesh){
            Mesh=NewObject<UProceduralMeshComponent>(Skin->GetOwner());
            Mesh->SetupAttachment(Skin,Socket);
            Mesh->SetRelativeTransform(Offset);
            Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Mesh->SetCanEverAffectNavigation(false);
            Geometry();
            Mesh->CreateMeshSection(0,Points,Indices,Normals,UV,Colors,Tangents,false);
            if(FPackageName::DoesPackageExist(TEXT("/Game/BBAEBIUS/Generated/M_Patina"))){
                Mesh->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,
                    TEXT("/Game/BBAEBIUS/Generated/M_Patina.M_Patina")));
            }else if(auto* Plain=LoadObject<UMaterialInterface>(nullptr,
                TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"))){
                auto* Leather=UMaterialInstanceDynamic::Create(Plain,Mesh);
                Leather->SetVectorParameterValue(TEXT("Color"),FLinearColor(.074f,.037f,.014f));
                Mesh->SetMaterial(0,Leather);
            }
            Mesh->RegisterComponent();
            Piece=Mesh;
        }else{
            if(!Mesh->IsVisible())Mesh->SetVisibility(true);
            if(Changed){
                Geometry();
                Mesh->UpdateMeshSection(0,Points,Normals,UV,Colors,Tangents);
            }
        }
        Changed=false;
    }
};
