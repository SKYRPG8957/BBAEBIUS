#include "Galea.h"
#include "Arms.h"
#include "Scutum.h"
#include "SwordSleeve.h"
#include "Caliga.h"
#include "ShellCorslet.h"
#include "ShinGuard.h"
#include "Components/BoxComponent.h"
static UProceduralMeshComponent* ForgePiece(USkeletalMeshComponent* Parent,FName Socket,const Sand::Mesh& Source,
        UMaterialInterface* Finish=nullptr,int First=0,int End=-1,FVector Origin=FVector::ZeroVector,float Arm=0){
    auto* Item=NewObject<UProceduralMeshComponent>(Parent->GetOwner());
    Item->SetupAttachment(Parent,Socket);
    Item->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    TArray<FVector> P,N;
    TArray<FColor> Colors;
    TArray<FVector2D> UV,Plane,Station,Unused;
    TArray<FProcMeshTangent> Tangents;
    TArray<int32> Index;
    int Limit=End<0?Source.size:End;
    check(First>=0&&Limit<=Source.size&&First%3==0&&Limit%3==0);
    int Count=Limit-First;
    P.Reserve(Count);N.Reserve(Count);UV.Reserve(Count);Colors.Reserve(Count);
    Index.Reserve(Count);Tangents.Reserve(Count);
    if(Arm){Plane.Reserve(Count);Station.Reserve(Count);}
    for(int I=First;I<Limit;++I){
        const auto& Vert=Source.data[I];
        P.Add(WorldPoint(Vert.p)-Origin);N.Add(WorldPoint(Vert.n).GetSafeNormal());
        FVector Normal=N.Last();
        FVector Axis=FMath::Abs(Normal.Z)>.71?FVector::UpVector:FMath::Abs(Normal.Y)>.71?FVector::RightVector:FVector::ForwardVector;
        FVector X=Axis.Z==1?FVector::ForwardVector:(FVector::UpVector^Axis);
        FVector Y=Axis^X;
        UV.Emplace((P.Last()|X)/69.+.3,(P.Last()|Y)/69.+.2);
        Tangents.Emplace((X-Normal*(X|Normal)).GetSafeNormal(),(Normal|Axis)<0);
        if(Arm){
            Plane.Emplace(P.Last().X,P.Last().Y);
            Station.Emplace(P.Last().Z,Arm);
        }
        unsigned C=Vert.color;
        auto Linear=FLinearColor::FromSRGBColor(FColor(C>>16,(C>>8)&255,C&255));
        bool Alloy=C==Sand::Gilt||C==Sand::Steel||C==Sand::Brass||C==Sand::Iron||
            C==Sand::Edge||C==Sand::Gold||C==Sand::Silver||C==0xd9a65c||C==0x556274||
            C==0x9d6737||C==0xaf7236||C==0x7a858b||C==0x654335||C==0x4e5865||C==0xb79760;
        Linear.A=Alloy?.84f:C==Sand::Dark?.41f:.03f;
        Colors.Add(Linear.ToFColor(false));
        Index.Add((I%3==0?I:I%3==1?I+1:I-1)-First);
    }
    Item->CreateMeshSection(0,P,Index,N,UV,Plane,Station,Unused,Colors,Tangents,false);
    if(!Finish)Finish=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/BBAEBIUS/Generated/M_Patina.M_Patina"));
    Item->SetMaterial(0,Finish);
    Item->RegisterComponent();
    return Item;
}
void FPerformer::Equip(){
    if(!Extra){
        auto* Master=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/BBAEBIUS/Generated/M_Burnished.M_Burnished"));
        if(Master)Metal=UMaterialInstanceDynamic::Create(Master,Skin->GetOwner());
    }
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
    Sword=ForgePiece(Skin,"hand_r",M,Metal);
    Sword->SetRelativeLocation({4,-2,-5});
    M.size=0;
    if(Style<0||Style==3){
        Sand::lance(M);
        Lance=ForgePiece(Skin,"hand_r",M,Metal);
        Lance->AttachToComponent(Sword,FAttachmentTransformRules::SnapToTargetIncludingScale);
        Lance->SetVisibility(false);
        M.size=0;
    }
    if(Extra||!Sand::scutum(M,Style))Sand::buckler(M,Style);
    Shield=ForgePiece(Skin,"hand_l",M,Metal);
    Shield->SetRelativeLocation({4,0,-5});
    if(Equipment&4){
        M.size=0;
        using namespace Sand;
        V C={0,0,.083f};
        M.rod(C,C+Up*.024f,.156f,.155f,Leather,56,{1,0,0},.88f);
        for(float H:{.0f,.021f})M.rod(C+Up*H,C+Up*(H+.004f),.158f,.158f,Gilt,56,{1,0,0},.88f);
        Helm=ForgePiece(Skin,"head",M,Metal);
    }
    if(Style>=0 && !Extra){
        Skin->HideBoneByName("head",PBO_None);
        CastHead=FPortrait::For(Style).Spawn(Skin);
        M.size=0;
        Sand::Galea(Style).helmet(M);
        Helm=ForgePiece(Skin,"head",M,Metal);
        Helm->SetAbsolute(false,false,true);
    }else if(Style>=0){
        M.size=0;Sand::helmet(M,Style);
        Helm=ForgePiece(Skin,"head",M,Metal);
        Helm->SetRelativeLocation({-2,0,5.9});
        Helm->SetRelativeScale3D({1.23,1.17,1.18});
    }

    if(!Extra){
        for(FName FootSocket:{FName("foot_l"),FName("foot_r")}){
            M.size=0;
            Sand::caliga(M,FootSocket==FName("foot_l"));
            ForgePiece(Skin,FootSocket,M,Metal);
        }
        if(Style>=0){
            M.size=0;
            Sand::Galea(Style).focale(M);
            ForgePiece(Skin,"neck_01",M,Metal);
        }
    }
    if(Style>=0||(Equipment&2))Dress(M);
}
#include "ArmourMotion.inl"

void FPerformer::Weapons(const Sand::Fighter& F,const Sand::Fighter& Enemy,const Sand::Relic& Drop,const FPerformer* Opponent){
    const FVector Front=WorldPoint(F.face)*.01;
    const FVector Side=WorldPoint(F.face.right())*.01;
    const FVector Up=FVector::UpVector;
    if(!Fallen&&!F.disarmed&&Lance&&F.longWeapon()!=RidingArmed){
        RidingArmed=F.longWeapon();
        Sword->SetVisibility(!RidingArmed,false);
        Lance->SetVisibility(RidingArmed,false);
    }
    if(Fallen||F.disarmed){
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
        if(RidingArmed)Release(Sword,FVector(5,6,133),62,1);
        else Release(Sword,FVector(4,7,65),47,1);
        if(Fallen){Release(Shield,FVector(35,35,8.5),7,-1);return;}
    }
    if(Drop.active){
        if(Shield->GetAttachParent())Shield->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
        Shield->SetWorldLocationAndRotation(WorldPoint(Drop.p),FRotationMatrix::MakeFromZ(Up*cosf(Drop.pitch)+Front*sinf(Drop.pitch)).Rotator());
    }
    if(!Drop.active){
        FVector Dir=FMath::Lerp(Front*.49-Side,Front-Side*.15,double(Pose->Weight));
        // Roll a grounded shield onto its rim, then onto the face. Avoid
        // bisecting the ground when its bearer braces a hand under the chest.
        double Low=FMath::Clamp((42.-Shield->GetComponentLocation().Z)/34.,0.,1.);
        double Rest=Pose->Motion.Strength;
        if(Rest>.02 && Pose->Motion.Clip<=ECapture::BackB){
            Dir=FMath::Lerp(Dir,-Side*.55+Up*.89,Rest);
        }
        if(F.block&&F.guardTime>0){
            if(F.guardZone==Sand::Head)Dir+=Up*.24;
            if(F.guardZone==Sand::Leg)Dir-=Up*.38;
        }
        if(F.prone()&&F.block){
            const double Raise=FMath::Clamp(double(Pose->Weight),0.,1.);
            Dir=FMath::Lerp(Dir,Front+Up*.34,Raise);
            Low*=1.-Raise*.83;
        }
        Dir=FMath::Lerp(Dir,Up+Front*.12,Low);
        Shield->SetWorldRotation(FRotationMatrix::MakeFromZX(Dir,Up).Rotator());
    }
    if(F.disarmed)return;
    FVector Axis=Front*.8+Side*.33+Up*(-.47+Pose->Stride*.82);
    if(RidingArmed)Axis=Front*.61+Side*.46+Up*(.94+.13*Pose->Lean);
    if(RidingArmed&&F.spear)Axis=Front*.89+Up*.27+Side*.03;
    if(F.block)Axis=Up+Front*.22+(RidingArmed?Side*.49:-Side*.3);
    if(F.feint)Axis=FMath::Lerp(Axis,Up*.98+Side*.5-Front*.22,double(F.feintWeight()));
    if(F.charging)Axis=Front*(.8-F.charging)+Up*F.charging+Side*.54;
    if(F.swing){
        float T=F.swing>.38f?-(F.swing-.38f)/F.wind:1-F.swing/.38f;
        float H=F.target==Sand::Head?157:F.target==Sand::Leg?58:119;
        FVector Point=WorldPoint(Enemy.p)+Up*H;
        if(Opponent&&Opponent->Skin&&!Opponent->Fallen){
            auto Socket=[&](FName Bone){return Opponent->Skin->GetSocketLocation(Bone);};
            switch(F.target){
                case Sand::Head:Point=Socket("head")+Up*4;break;
                case Sand::Leg:{
                    bool Right=Enemy.missingLeg(false);
                    if(F.prone()&&!Enemy.missingFoot(Right))Point=Socket(Right?"foot_r":"foot_l");
                    else Point=Socket(Right?"calf_r":"calf_l")+Up*6;
                    break;
                }
                case Sand::Arm:
                    Point=Socket(Enemy.severed?"lowerarm_r":"lowerarm_l");break;
                default:Point=FMath::Lerp(Socket("spine_01"),Socket("neck_01"),.46);break;
            }
        }
        FVector Goal=Point-Sword->GetComponentLocation();
        if((Goal|Front)<0)Goal=Front*150;
        FVector Hit=Goal.GetSafeNormal();
        if(fabsf(T)>.54f && F.move!=Sand::Thrust){
            float Return=Sand::cap((fabsf(T)-.54f)*2.175f);
            Hit=FMath::Lerp(Hit,Front+Up*.3,double(Return)).GetSafeNormal();
        }
        if(F.move==Sand::Thrust){
            if(RidingArmed){
                double Lift=F.target==Sand::Head?1.19:F.target==Sand::Leg?.025:.24;
                double Outside=F.target==Sand::Head?.43:.78;
                Axis=Hit+(Up*Lift+Side*Outside)*(T*T);
            }else Axis=Hit+Up*(T*T*.38);
        }
        else if(F.weapon||F.force>.48f)Axis=Hit*cosf(T*1.62f)-Up*sinf(T*1.62f);
        else Axis=Hit*cosf(T*1.79f)-Side*sinf(T*1.79f)-Up*(T*.34);
    }
    if(F.trauma.descending()){
        double U=F.trauma.low;
        Axis=FMath::Lerp(Axis,Front*.93+Side*(.82-U*1.28)-Up*.12,U);
    }
    if(F.prone() && !F.swing && F.trauma.low>.9f)
        Axis=Front+Side*.39+Up*(.18+.048*Pose->Motion.Inhale);
    Axis=Axis.GetSafeNormal();
    double Limit=FMath::Clamp((3.5-Sword->GetComponentLocation().Z)/(RidingArmed?100.*Sand::LanceTip:114.),-1.,.35);
    if(Axis.Z<Limit){
        FVector Across=Axis.GetSafeNormal2D();
        if(Across.IsNearlyZero())Across=Front;
        Axis=Across*FMath::Sqrt(1.-Limit*Limit)+Up*Limit;
    }
    Sword->SetWorldRotation(FRotationMatrix::MakeFromZX(Axis,Side).Rotator());
}

void FPerformer::Separate(FName Bone,Sand::V Push){
    const int32 Index=Skin->GetBoneIndex(Bone);
    if(Index!=4 && Index!=6 && Index!=9 && Index!=13 && Index!=11 && Index!=18 && Index!=16)return;
    const bool Crown=Index==4,ArmPiece=Index==13||Index==6;
    auto Bones=Skin->GetBoneSpaceTransforms();
    if(!Bones.IsValidIndex(Index))return;
    const FTransform Pivot=Skin->GetSocketTransform(Bone);
    const FName End=ArmPiece?(Index==6?"hand_r":"hand_l"):Index==9?"foot_r":"foot_l";
    FVector Link=Crown?Pivot.GetUnitAxis(EAxis::Z)*16:Skin->GetSocketLocation(End)-Pivot.GetLocation();
    if(Index==11||Index==18)Link=Pivot.GetUnitAxis(EAxis::X)*18;
    FVector Center=Pivot.GetLocation()+Link*.5;
    FTransform Frame(FRotationMatrix::MakeFromZ(Link).ToQuat(),Center);
    AActor* Owner=Skin->GetOwner();
    auto* Shape=NewObject<UBoxComponent>(Owner);
    Shape->SetWorldTransform(Frame);
    float Radius=Crown?13:ArmPiece?7:9;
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
