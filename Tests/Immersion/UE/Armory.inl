#include "Arms.h"
#include "Serialization/MemoryReader.h"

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
    // Fitted to Portrait24 ClaspR at .68. The grip channel runs through
    // the curled fingers on a slope, not through the wrist joint origin.
    Sword->SetRelativeLocation({0,-4.82,-7.10});
    Sword->SetAbsolute(false,true,false);
    M.size=0;
    if(Style<0||Style==3){
        Sand::lance(M);
        Lance=ForgePiece(Skin,"hand_r",M);
        Lance->AttachToComponent(Sword,FAttachmentTransformRules::SnapToTargetIncludingScale);
        Lance->SetVisibility(false);
        M.size=0;
    }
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
void FPerformer::Weapons(const Sand::Fighter& F,const Sand::Fighter& Enemy,const Sand::Relic& Drop,const FPerformer* Opponent){
    const FVector Front=WorldPoint(F.face)*.01;
    const FVector Side=WorldPoint(F.face.right())*.01;
    const FVector Up=FVector::UpVector;
    const bool Spear=F.mounted||F.infantryLance;
    if(!Fallen&&!F.disarmed&&Lance&&Spear!=RidingArmed){
        RidingArmed=Spear;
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
        if(Fallen){Release(Shield,FVector(32,32,9),10,-1);return;}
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
        if(F.block&&F.guardZone==Sand::Head)Dir+=Up*.24;
        if(F.block&&F.guardZone==Sand::Leg)Dir-=Up*.38;
        Dir=FMath::Lerp(Dir,Up+Front*.12,Low);
        Shield->SetWorldRotation(FRotationMatrix::MakeFromZX(Dir,Up).Rotator());
    }
    if(F.disarmed)return;
    FVector Axis=Front*.8+Side*.33+Up*(-.47+Pose->Stride*.82);
    if(!RidingArmed&&Pose->Motion.HighGrip>0)
        Axis=FMath::Lerp(Axis,Front*.93-Side*.04+Up*.31,double(Pose->Motion.HighGrip*Pose->Stride));
    if(RidingArmed)Axis=Front*.61+Side*.46+Up*(.94+.13*Pose->Lean);
    if(F.block)Axis=Up+Front*.22+(RidingArmed?Side*.49:-Side*.3);
    if(F.feint>0)Axis=Axis+Up*(1.1*FMath::Sin(UE_DOUBLE_PI*F.feint*4.));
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
        // Constrain lateral tracking about the body, not the offset hand.
        // Preserve the reach toward a shield directly in front of the fighter.
        if(Opponent&&!F.mounted&&!F.prone()){
            const FVector Base=WorldPoint(F.p);
            const FVector Relative=Point-Base;
            const double Depth=FMath::Max(55.,Relative|Front);
            const double Spread=(F.move==Sand::Thrust?.16:.24)*Depth;
            Point=Base+Front*Depth+Side*FMath::Clamp(Relative|Side,-Spread,Spread)+Up*(Relative|Up);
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
    if(!Spear&&!F.prone()&&F.move!=Sand::Bash&&(F.swing||F.bind)){
        // Cock the weapon out of the line of contact until the cut begins.
        // Deflection brings the edge back to guard with its full length.
        double Start=FMath::Clamp((F.swing-.38)/.155,0.,1.);
        double Catch=FMath::SmoothStep(0.,.16,double(F.bind));
        double Angle=1.39*Start;
        FVector Across=F.target==Sand::Leg?(Side-Up*.14).GetSafeNormal():(F.move==Sand::Thrust||F.weapon||F.force>.48f)?
            (Up+Side*.24).GetSafeNormal():(Side+Up*.36).GetSafeNormal();
        if(F.swing>.38f){
            FVector Draw=Front*FMath::Cos(Angle)+Across*FMath::Sin(Angle);
            double Blend=FMath::SmoothStep(0.,.6,Start);
            if(F.swing>.535f)Blend=1.;
            Axis=FMath::Lerp(Axis,Draw,Blend);
        }
        if(F.bind>0){
            double Lift=FMath::Clamp((.35-F.bind)/.12,0.,1.);
            double Bounce=1.19+.46*FMath::Sin(Lift*1.93);
            FVector Away=Front*FMath::Cos(Bounce)+Across*FMath::Sin(Bounce);
            // At 60 Hz only a small fraction of the rebound fits into one tick.
            // Begin from the displayed edge and move back along the shield normal.
            if(!BoundEdge.IsNearlyZero()){
                const double Time=FMath::Clamp((.35-F.bind)/.15,0.,1.);
                const double Retreat=Time*(1.65-.65*Time);
                const double Skid=.19*FMath::Sin(UE_DOUBLE_PI*Time);
                const auto Rotation=FQuat::FindBetweenNormals(BoundEdge,Away.GetSafeNormal());
                const FVector Arc=FQuat::Slerp(FQuat::Identity,Rotation,Retreat).RotateVector(BoundEdge);
                Away=(Arc+BoundNormal*Skid).GetSafeNormal();
            }
            Axis=FMath::Lerp(Axis,Away,Catch);
        }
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
    if(Pose&&!Fallen&&!Extra&&!F.disarmed&&Axis.IsNormalized()){
        const auto Basis=Skin->GetComponentQuat().Inverse();
        const auto LocalAxis=Basis.RotateVector(Axis);
        const auto LocalSide=Basis.RotateVector(Side);
        // Keep thumb on the blade side of the crossguard. Blend to the
        // forearm normal as a lateral cut approaches the right axis.
        FVector PalmSide=FVector::VectorPlaneProject(LocalSide,LocalAxis);
        const double Near=FMath::SmoothStep(0.,.46,PalmSide.Size());
        PalmSide=PalmSide+Basis.RotateVector(Up)*((1.-Near)*.68);
        const auto BladeBasis=FRotationMatrix::MakeFromXY(LocalAxis,PalmSide).ToQuat();
        const auto Channel=FRotationMatrix::MakeFromXY(FVector(1,.027,-.214),FVector::RightVector).ToQuat();
        Pose->Motion.RightGrip=(BladeBasis*Channel.Inverse()).GetNormalized();
        Pose->Motion.Gripping=true;
    }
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
