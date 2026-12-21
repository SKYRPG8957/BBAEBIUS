#include "Arms.h"
#include "Serialization/MemoryReader.h"
#include "Portrait.inl"
#include "Components/BoxComponent.h"
static UProceduralMeshComponent* ForgePiece(USkeletalMeshComponent* Parent,FName Socket,const Sand::Mesh& Source){
    auto* Item=NewObject<UProceduralMeshComponent>(Parent->GetOwner());
    Item->SetupAttachment(Parent,Socket);
    Item->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    TArray<FVector> P,N;
    TArray<FColor> Colors;
    TArray<FVector2D> UV;
    TArray<FProcMeshTangent> Tangents;
    TArray<int32> Index;
    for(int I=0;I<Source.size;I++){
        const auto& Vert=Source.data[I];
        P.Add(WorldPoint(Vert.p));N.Add(WorldPoint(Vert.n)*.01);
        FVector Normal=N.Last();
        FVector Axis=FMath::Abs(Normal.Z)>.71?FVector::UpVector:FMath::Abs(Normal.Y)>.71?FVector::RightVector:FVector::ForwardVector;
        FVector X=Axis.Z==1?FVector::ForwardVector:(FVector::UpVector^Axis);
        FVector Y=Axis^X;
        UV.Emplace((P.Last()|X)/69.+.3,(P.Last()|Y)/69.+.2);
        Tangents.Emplace((X-Normal*(X|Normal)).GetSafeNormal(),(Normal|Axis)<0);
        unsigned C=Vert.color;
        auto Linear=FLinearColor::FromSRGBColor(FColor(C>>16,(C>>8)&255,C&255));
        Linear.A=C==Sand::Leather||C==Sand::Wine?.05f:C==Sand::Dark?.42f:
            (C==Sand::Gilt||C==Sand::Steel||C==Sand::Brass||C==Sand::Iron||C==Sand::Edge)?.79f:.03f;
        Colors.Add(Linear.ToFColor(false));
        Index.Add(I%3==0?I:I%3==1?I+1:I-1);
    }
    Item->CreateMeshSection(0,P,Index,N,UV,Colors,Tangents,false);
    Item->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/BBAEBIUS/Generated/M_Patina.M_Patina")));
    Item->RegisterComponent();
    return Item;
}
void FPerformer::Equip(){
    Sand::Mesh M;
    Sand::blade(M,Style==1||Style==4);
    if(Equipment&1){
        using namespace Sand;
        for(float Sign:{-1.f,1.f}){
            V X={Sign*.009f,0,0};
            M.rod(Up*.153f+X,Up*.77f+X,.003f,.001f,Gilt,8);
            M.rod(Up*.11f,Up*.07f+V{0,Sign*.133f,0},.017f,.006f,Gilt,12);
        }
    }
    Sword=ForgePiece(Skin,"hand_r",M);
    Sword->SetRelativeLocation({4,-2,-5});
    M.size=0;
    Sand::buckler(M,Style);
    Shield=ForgePiece(Skin,"hand_l",M);
    Shield->SetRelativeLocation({4,0,-5});
    if(Equipment&4){
        M.size=0;
        using namespace Sand;
        V C={0,0,.083f};
        M.rod(C,C+Up*.024f,.156f,.155f,Leather,56,{1,0,0},.88f);
        for(float H:{.0f,.021f})M.rod(C+Up*H,C+Up*(H+.004f),.158f,.158f,Gilt,56,{1,0,0},.88f);
        Helm=ForgePiece(Skin,"head",M);
    }
    if(Style>=0 && !Extra){
        Skin->HideBoneByName("head",PBO_None);
        CastHead=FPortrait::For(Style).Spawn(Skin);
        M.size=0;
        using namespace Sand;
        for(int K=0;K<9;K++){
            float A=K*.17f,B=(K+1)*.17f;
            M.rod(Up*(.124f+.059f*sinf(A)),Up*(.124f+.059f*sinf(B)),.12f*cosf(A),.12f*cosf(B),Style==4?Gilt:Iron,44,{1,0,0},.864f);
        }
        M.rod(Up*.111f,Up*.126f,.122f,.122f,Gilt,48,{1,0,0},.87f);
        for(int J:{-1,1}){
            V P={.004f,.096f*J,.117f};
            M.rod(P,P+V{-.01f,.002f*J,-.142f},.043f,.029f,Iron,16,{1,0,0},.19f);
        }
        Helm=ForgePiece(Skin,"head",M);
        Helm->SetAbsolute(false,false,true);
    }else if(Style>=0){
        M.size=0;Sand::helmet(M,Style);
        Helm=ForgePiece(Skin,"head",M);
        Helm->SetRelativeLocation({-2,0,5.9});
        Helm->SetRelativeScale3D({1.23,1.17,1.18});
    }
    if(Style<0){
        // Strapped caligae follow the animated foot including the separated branch.
        using namespace Sand;
        for(FName FootSocket:{FName("foot_l"),FName("foot_r")}){
            M.size=0;
            M.rod({.068f,0,-.113f},{.068f,0,-.092f},.148f,.147f,Leather,36,{1,0,0},.445f);
            M.rod({.068f,0,-.107f},{.068f,0,-.103f},.149f,.149f,Gilt,36,{1,0,0},.45f);
            for(int Strap=0;Strap<4;Strap++){
                float X=.052f+Strap*.033f;
                for(float Side:{-1.f,1.f}){
                    V Bottom={X,Side*.059f,-.1f};
                    V Top={X-.018f,0,-.026f-Strap*.009f};
                    M.rod(Bottom,Top,.014f,.012f,Leather,8);
                    M.rod(Bottom+Up*.013f,Bottom+Up*.019f,.015f,.015f,Gilt,8);
                }
            }
            for(int K=0;K<3;++K){
                V P=Up*(-.04f+K*.03f);
                M.rod(P,P+Up*.018f,.067f,.065f,Leather,26);
            }
            ForgePiece(Skin,FootSocket,M);
        }
    }
    if(Style>=0&&!Extra){
        using namespace Sand;
        M.size=0;
        for(int K=0;K<6;++K){
            float W=.175f-.014f*K;
            V P=Up*(-.074f+.019f*K);
            M.rod(P,P+Up*.026f,W,W-.008f,K==0?Gilt:K%2?Leather:Dark,32,{0,1,0},.85f);
        }
        ForgePiece(Skin,"neck_01",M);
    }
    if(Style>=0||(Equipment&2)){
        // Overlapping armour lames follow the rib cage. Arm guards rotate with each forearm.
        using namespace Sand;
        M.size=0;
        for(int J=-2;J<7;J++){
            float H=.046f*J,W=.25f+.018f*sinf(J*.49f)+(J<1?.018f:0);
            V P=Up*H+V{.021f,0,0};
            M.rod(P,P+Up*.051f,W+.006f,W,Style%2?Steel:Iron,48,{0,1,0},.764f);
            M.rod(P,P+Up*.006f,W+.008f,W+.008f,Gilt,48,{0,1,0},.764f);
            for(float Sign:{-1.f,1.f}){
                V Rivet=P+V{W*.64f,W*Sign*.544f,.025f};
                M.rod(Rivet,Rivet+V{.012f,.003f*Sign,0},.008f,.006f,Gilt,10);
            }
        }
        ForgePiece(Skin,"spine_01",M);
        for(int J:{0,1}){
            M.size=0;
            V End={.103f,J?.02f:-.02f,-.25f};
            M.rod(End*.26f,End,.067f,.051f,Iron,32);
            M.band(End*.26f,End,.08f,.071f,Gilt,.014f);
            M.band(End*.26f,End,.92f,.056f,Gilt,.014f);
            ForgePiece(Skin,J?"lowerarm_r":"lowerarm_l",M);
            M.size=0;
            for(int K=0;K<3;K++){
                V P={0,J?.028f:-.028f,-.045f*K};
                M.rod(P,P+Up*.064f,.106f,.082f,K%2?Iron:Gilt,32);
            }
            ForgePiece(Skin,J?"upperarm_r":"upperarm_l",M);
            M.size=0;
            if(Style<0||Extra)continue;
            V shin={-.031f,0,-.32f};
            M.rod(shin*.18f,shin,.089f,.065f,Iron,32);
            M.band(shin*.18f,shin,.07f,.094f,Gilt,.022f);
            M.band(shin*.18f,shin,.83f,.074f,Gilt,.014f);
            M.band(shin*.18f,shin,.93f,.064f,Leather,.022f);
            ForgePiece(Skin,J?"calf_r":"calf_l",M);
            M.size=0;
            M.rod({.064f,0,-.112f},{.064f,0,-.087f},.142f,.139f,Leather,36,{1,0,0},.43f);
            M.box({.096f,0,-.056f},{.024f,0,0},{0,.06f,0},{0,0,.04f},Leather);
            M.rod({.006f,0,-.061f},{0,0,.017f},.067f,.062f,Leather,32);
            ForgePiece(Skin,J?"foot_r":"foot_l",M);
        }
    }
}
void FPerformer::Weapons(const Sand::Fighter& F,const Sand::Fighter& Enemy,const Sand::Relic& Drop){
    const FVector Front=WorldPoint(F.face)*.01;
    const FVector Side=WorldPoint(F.face.right())*.01;
    const FVector Up=FVector::UpVector;
    if(Fallen){
        auto Release=[&](UProceduralMeshComponent* Gear,FVector Half,float Center,double Spin){
            if(Gear->GetAttachParent()!=Skin)return;
            auto* Shape=NewObject<UBoxComponent>(Skin->GetOwner());
            Shape->SetWorldTransform(FTransform(Gear->GetComponentQuat(),Gear->GetComponentLocation()+Gear->GetUpVector()*Center));
            Shape->InitBoxExtent(Half);
            Shape->SetCollisionProfileName("PhysicsActor");
            Shape->SetCollisionResponseToAllChannels(ECR_Ignore);
            Shape->SetCollisionResponseToChannel(ECC_WorldStatic,ECR_Block);
            Shape->RegisterComponent();
            Gear->AttachToComponent(Shape,FAttachmentTransformRules::KeepWorldTransform);
            Shape->SetSimulatePhysics(true);
            Shape->SetAngularDamping(2.4f);
            Shape->SetPhysicsLinearVelocity(Front*48+Side*Spin*92+Up*30);
            Shape->SetPhysicsAngularVelocityInDegrees(Side*230*Spin+Up*115);
        };
        Release(Sword,FVector(4,7,65),47,1);
        Release(Shield,FVector(32,32,9),10,-1);
        return;
    }
    if(Drop.active){
        if(Shield->GetAttachParent())Shield->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
        Shield->SetWorldLocationAndRotation(WorldPoint(Drop.p),FRotationMatrix::MakeFromZ(Up*cosf(Drop.pitch)+Front*sinf(Drop.pitch)).Rotator());
    }
    if(!Drop.active){
        FVector Dir=FMath::Lerp(Front*.49-Side,Front-Side*.15,double(Pose->Weight));
        Shield->SetWorldRotation(FRotationMatrix::MakeFromZX(Dir,Up).Rotator());
    }
    FVector Axis=Front*.8+Side*.33+Up*(-.47+Pose->Stride*.82);
    if(F.block)Axis=Up+Front*.22-Side*.3;
    if(F.charging)Axis=Front*(.8-F.charging)+Up*F.charging+Side*.54;
    if(F.swing){
        float T=F.swing>.38f?-(F.swing-.38f)/F.wind:1-F.swing/.38f;
        float H=F.target==Sand::Head?157:F.target==Sand::Leg?58:119;
        FVector Goal=WorldPoint(Enemy.p)+Up*H-Sword->GetComponentLocation();
        if((Goal|Front)<0)Goal=Front*150;
        FVector Hit=Goal.GetSafeNormal();
        if(fabsf(T)>.54f && F.move!=Sand::Thrust){
            float Return=Sand::cap((fabsf(T)-.54f)*2.175f);
            Hit=FMath::Lerp(Hit,Front+Up*.3,double(Return)).GetSafeNormal();
        }
        if(F.move==Sand::Thrust)Axis=Hit+Up*(T*T*.38);
        else if(F.weapon||F.force>.48f)Axis=Hit*cosf(T*1.62f)-Up*sinf(T*1.62f);
        else Axis=Hit*cosf(T*1.79f)-Side*sinf(T*1.79f)-Up*(T*.34);
    }
    if(F.trauma.descending()){
        double U=F.trauma.low;
        Axis=FMath::Lerp(Axis,Front*.93+Side*(.82-U*1.28)-Up*.12,U);
    }
    Sword->SetWorldRotation(FRotationMatrix::MakeFromZX(Axis,Side).Rotator());
}

void FPerformer::Separate(FName Bone,Sand::V Push){
    const int32 Index=Skin->GetBoneIndex(Bone);
    if(Index!=4 && Index!=9 && Index!=13 && Index!=11 && Index!=18 && Index!=16)return;
    const bool Crown=Index==4,LeftArm=Index==13;
    auto Bones=Skin->GetBoneSpaceTransforms();
    if(!Bones.IsValidIndex(Index))return;
    const FTransform Pivot=Skin->GetSocketTransform(Bone);
    const FName End=LeftArm?"hand_l":Index==9?"foot_r":"foot_l";
    FVector Link=Crown?Pivot.GetUnitAxis(EAxis::Z)*16:Skin->GetSocketLocation(End)-Pivot.GetLocation();
    if(Index==11||Index==18)Link=Pivot.GetUnitAxis(EAxis::X)*18;
    FVector Center=Pivot.GetLocation()+Link*.5;
    FTransform Frame(FRotationMatrix::MakeFromZ(Link).ToQuat(),Center);
    AActor* Owner=Skin->GetOwner();
    auto* Shape=NewObject<UBoxComponent>(Owner);
    Shape->SetWorldTransform(Frame);
    float Radius=Crown?13:LeftArm?7:9;
    Shape->InitBoxExtent({Radius,Radius,Crown?14.:Link.Size()*.5+4});
    Shape->SetCollisionProfileName("PhysicsActor");
    Shape->SetCollisionResponseToAllChannels(ECR_Ignore);
    Shape->SetCollisionResponseToChannel(ECC_WorldStatic,ECR_Block);
    Shape->RegisterComponent();

    auto* Piece=NewObject<USkeletalMeshComponent>(Owner);
    Piece->SetupAttachment(Shape);
    Piece->SetRelativeTransform(Pivot.GetRelativeTransform(Frame));
    Piece->SetSkeletalMeshAsset(Skin->GetSkeletalMeshAsset());
    Piece->SetAnimInstanceClass(UCastMotion::StaticClass());
    Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Piece->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
    Piece->SetVisibility(false);
    Piece->RegisterComponent();
    auto* Frozen=CastChecked<UCastMotion>(Piece->GetAnimInstance());
    Frozen->Snapshot=MoveTemp(Bones);
    Frozen->Branch=Index;
    Piece->TickAnimation(.001f,false);
    Piece->RefreshBoneTransforms();
    Piece->bPauseAnims=true;
    const int Cards=Piece->GetMaterialIndex("Locks");
    if(Cards>=0)for(int L=0;L<Piece->GetSkeletalMeshAsset()->GetLODNum();L++)
        Piece->ShowMaterialSection(Cards,Cards,false,L);
    if(Crown&&CastHead)Piece->HideBoneByName("head",PBO_None);
    Piece->SetVisibility(true);
    TArray<USceneComponent*> Items;
    Skin->GetChildrenComponents(false,Items);
    for(auto* Item:Items){
        FName Socket=Item->GetAttachSocketName();
        if(Socket.IsNone()||Item==Sword||Item==Shield)continue;
        if(Socket==Bone || Skin->BoneIsChildOf(Socket,Bone)){
            Item->AttachToComponent(Piece,FAttachmentTransformRules::KeepRelativeTransform,Socket);
            if(Item==Hair){Item->RemoveTickPrerequisiteComponent(Skin);Item->AddTickPrerequisiteComponent(Piece);}
        }
    }
    FVector Fwd=WorldPoint(Push).GetSafeNormal(),Side=FVector::UpVector^Fwd;
    Shape->SetSimulatePhysics(true);
    Shape->SetAngularDamping(2.6f);
    Shape->SetPhysicsLinearVelocity(Fwd*(Crown?178:113)+Side*(Index==9?92:-89)+FVector(0,0,69));
    Shape->SetPhysicsAngularVelocityInDegrees(Side*194+Fwd*76);
    ++Pieces;
    UE_LOG(LogTemp,Display,TEXT("SEPARATE bone=%s count=%d body=%d length=%.1f"),
        *Bone.ToString(),Pieces,Shape->IsSimulatingPhysics(),Link.Size());
}
