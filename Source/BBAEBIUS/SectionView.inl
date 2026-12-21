#include "KismetProceduralMeshLibrary.h"

// Cut parameters are in the original skinned asset's centimetre bind pose.
// Both instances read the same plane. No GPU readback or LOD-dependent index
// assumptions, and no more shrinking an entire arm for a strike at the wrist.
bool FPerformer::Divide(const Sand::Fighter& F,int Id){
    using Plane=Sand::CutPlane;
    if(Extra||Id<0||Id>=Plane::Count||Skin->GetNumBones()!=65)return false;
    const auto& Cut=F.cuts[Id];
    if(!Cut.bone||!Cut.sane(Id))return false;
    auto* Flesh=ArenaFinish(TEXT("M_SectionSkin"));
    auto* Cloth=ArenaFinish(TEXT("M_SectionCloth"));
    auto* Model=Skin->GetSkeletalMeshAsset();
    if(!Flesh||!Cloth||Skin->GetMaterialIndex(TEXT("Skin"))==INDEX_NONE||!Model)return false;
    const auto Rest=[&](int32 I){return FTransform(Model->GetComposedRefPoseMatrix(I));};
    const auto Name=[&](int32 I){return Skin->GetBoneName(I);};
    const auto Station=[&](const Plane& Edge,int Region){
        const FVector A=Rest(Edge.bone).GetLocation();
        if(Region==Plane::Waist){
            const double Z=Edge.bone==1?80.2+22.*Edge.along:104.2+33.*Edge.along;
            return FVector(A.X,0,Z);
        }
        if(Edge.bone==Plane::start(Region)+2)return A;
        return FMath::Lerp(A,Rest(Edge.bone+1).GetLocation(),double(Edge.along));
    };
    auto Bones=Skin->GetBoneSpaceTransforms();
    if(Bones.Num()!=65)return false;
    const int32 Index=Cut.bone,Base=Plane::start(Id);
    const bool Body=Id==Plane::Waist,Upper=Id<Plane::LeftLeg;
    const bool Right=Id==Plane::RightArm||Id==Plane::RightLeg;
    const bool End=!Body&&Index==Base+2;
    const FName Joint=Name(Index);
    const FTransform PoseAt=Skin->GetSocketTransform(Joint);
    const auto Bind=Rest(Index);
    const FVector Start=PoseAt.TransformPosition(Bind.InverseTransformPosition(Station(Cut,Id)));
    const FVector Axis=PoseAt.TransformVectorNoScale(Bind.InverseTransformVectorNoScale(WorldPoint(Cut.normal))).GetSafeNormal();
    if(Start.ContainsNaN()||Axis.IsNearlyZero()||Axis.ContainsNaN())return false;
    const auto Tip=Skin->GetSocketTransform(Body?FName(TEXT("foot_l")):Name(Base+2));
    FVector Far=Body?.5*(Tip.GetLocation()+Skin->GetSocketLocation(TEXT("foot_r"))):
        Tip.TransformPosition(Upper?FVector(1,1,-12.5):FVector(12,Right?1:-1,-5));
    auto* Owner=Skin->GetOwner();
    auto* Shape=NewObject<UBoxComponent>(Owner);
    const double Length=(Far-Start).Length();
    FTransform Frame(FRotationMatrix::MakeFromZ(Far-Start).ToQuat(),(Far+Start)*.5);
    bool Fitted=false;
    if(!Body&&Index==Base){
        auto Top=FLooseFit::Pose(PoseAt);
        Top.origin=FLooseFit::Metres(Start);
        const auto Bend=FLooseFit::Metres(Skin->GetSocketLocation(Name(Base+1)));
        Fitted=FLooseFit::Install(Shape,Sand::LooseFit::fit(Top,Bend,FLooseFit::Pose(Tip),Upper,false,Right),Frame);
    }else if(!Body&&!Upper&&End){
        const auto FootPose=FLooseFit::Pose(Tip);
        Fitted=FLooseFit::Install(Shape,Sand::LooseFit::fit(FootPose,FootPose.origin,FootPose,false,true,Right),Frame);
    }
    if(!Fitted){
        const double Radius=Body?19.:Upper?(End?4.6:6.1):8.6;
        Shape->InitBoxExtent({Radius,Body?14.:Radius,FMath::Max(3.,Length*.5+1.7)});
    }
    Shape->SetWorldTransform(Frame);
    Shape->SetCollisionProfileName(TEXT("PhysicsActor"));
    Shape->SetCollisionResponseToAllChannels(ECR_Ignore);
    Shape->SetCollisionObjectType(ECC_PhysicsBody);
    Shape->SetCollisionResponseToChannel(ECC_WorldStatic,ECR_Block);
    Shape->SetCollisionResponseToChannel(ECC_PhysicsBody,ECR_Block);
    Shape->SetUseCCD(true);
    Shape->SetMaxDepenetrationVelocity(NAME_None,90.f);
    Shape->RegisterComponent();
    const float Mass=Body?26.f:Upper?FMath::Clamp(float(Length)*.049f,.52f,3.8f):
        FMath::Clamp(float(Length)*.102f,1.18f,8.8f);
    Shape->SetMassOverrideInKg(NAME_None,Mass);
    auto* Piece=NewObject<USkeletalMeshComponent>(Owner);
    Piece->SetupAttachment(Shape);
    Piece->SetRelativeTransform(Skin->GetComponentTransform().GetRelativeTransform(Frame));
    Piece->SetSkeletalMeshAsset(Model);
    Piece->SetAnimInstanceClass(UCastMotion::StaticClass());
    Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Piece->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
    Piece->SetVisibility(false);
    Piece->RegisterComponent();
    auto* Frozen=CastChecked<UCastMotion>(Piece->GetAnimInstance());
    Frozen->Snapshot=MoveTemp(Bones);
    Frozen->Branch=0; // preserve all local bone transforms; the mask selects the piece
    Piece->TickAnimation(.001f,false);
    Piece->RefreshBoneTransforms();
    Piece->bPauseAnims=true;
    static const FName Params[]={TEXT("CutLeftArm"),TEXT("CutRightArm"),TEXT("CutLeftLeg"),
                                 TEXT("CutRightLeg"),TEXT("CutWaist")};
    const auto Slots=Skin->GetMaterialSlotNames();
    for(int I=0;I<Slots.Num();++I){
        const FName Slot=Slots[I];
        const bool BodySkin=Slot==TEXT("Skin")||Slot==TEXT("Nails");
        const bool Fabric=Slot==TEXT("Shorts")||Slot==TEXT("Weave")||Slot==TEXT("Sash");
        // Never turn a hidden undershirt back on when copying a costume.
        // Arm pieces contain no pieces of the sleeveless garments.
        const bool Visible=BodySkin||(Fabric&&!Upper);
        for(int L=0;L<Model->GetLODNum();++L)
            if(!Visible||!Skin->IsMaterialSectionShown(I,L))Piece->ShowMaterialSection(I,I,false,L);
        if(!Visible)continue;
        auto* Current=Skin->GetMaterial(I);
        FLinearColor Colour=FLinearColor::White;
        if(Current)Current->GetVectorParameterValue(FMaterialParameterInfo(TEXT("Variation")),Colour);
        for(int K=0;K<2;++K){
            auto* Target=K?Piece:Skin;
            auto* Dye=Target->CreateDynamicMaterialInstance(I,Fabric?Cloth:Flesh);
            if(!Dye)continue;
            Dye->SetVectorParameterValue(TEXT("Variation"),Colour);
            Dye->SetScalarParameterValue(TEXT("CutHalf"),K?float(Id):-1.f);
            for(int J=0;J<Plane::Count;++J){
                const auto& Where=F.cuts[J];
                if(!Where.bone||!Where.sane(J))continue;
                const auto N=WorldPoint(Where.normal).GetSafeNormal();
                const auto W=-FVector::DotProduct(N,Station(Where,J));
                Dye->SetVectorParameterValue(Params[J],FLinearColor(float(N.X),float(N.Y),float(N.Z),float(W)));
            }
        }
    }
    // Split only equipment attached to this specific chain. The same world
    // plane cuts a metal bracer, a greave or the belt without moving its owner.
    TArray<USceneComponent*> Parts;
    Skin->GetChildrenComponents(false,Parts);
    auto* Opaque=ArenaFinish(TEXT("M_ArenaVertex"));
    int Panels=0;
    for(auto* Part:Parts){
        if(Part==Shield||Part==Sword||!Part->IsVisible())continue;
        const FName Socket=Part->GetAttachSocketName();
        const int At=Skin->GetBoneIndex(Socket);
        if(At==INDEX_NONE)continue;
        const bool WaistGear=Body&&(At==1||At==2);
        const bool Lower=Body&&(Plane::accepts(Plane::LeftLeg,At)||Plane::accepts(Plane::RightLeg,At));
        const bool Local=!Body&&Plane::accepts(Id,At);
        if(!WaistGear&&!Lower&&!Local)continue;
        if(Lower||(Local&&At>Index)){
            Part->AttachToComponent(Piece,FAttachmentTransformRules::KeepWorldTransform,Socket);
        }else if(WaistGear||At==Index){
            auto* Panel=Cast<UProceduralMeshComponent>(Part);
            if(!Panel||!Panel->GetNumSections())continue;
            UProceduralMeshComponent* Other=nullptr;
            const int Existing=Panel->GetNumSections();
            UKismetProceduralMeshLibrary::SliceProceduralMesh(Panel,Start,-Axis,true,Other,
                EProcMeshSliceCapOption::CreateNewSectionForCap,Opaque);
            if(Panel->GetNumSections()>Existing){
                FSectionRim::Edge(Panel,Existing);
                if(Other)FSectionRim::Edge(Other,Other->GetNumSections()-1);
            }
            if(!Other)continue;
            Other->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Other->AttachToComponent(Piece,FAttachmentTransformRules::KeepWorldTransform,Socket);
            ++Panels;
        }
    }
    const int Site=Body?int(Sand::Chest):Upper?(Right?Sand::ImpactSite::RightArm:int(Sand::Arm)):
        Right?Sand::ImpactSite::RightLeg:int(Sand::Leg);
    auto& Source=Wounds[Site];
    Source.Parent=Joint;
    Source.Bind(PoseAt,Frame,Shape,Start,Axis,End&&!Upper);
    Source.Width=Cut.width(Id);
    FSectionRim Seam;
    Seam.Trace(Skin,Id,Station(Cut,Id),WorldPoint(Cut.normal).GetSafeNormal(),Start,100.*Source.Width);
    Source.Backing[0]=Seam.Seal(Skin,Joint,PoseAt,Start,Axis,Opaque);
    Source.Backing[1]=Seam.Seal(Shape,NAME_None,Frame,Start,-Axis,Opaque);
    UE_LOG(LogTemp,Display,TEXT("ARENA_RIM id=%d spans=%d skin=%d part=%d"),Id,Seam.Lines.Num(),
        int(Source.Backing[0].IsValid()),int(Source.Backing[1].IsValid()));
    if(Body){
        const auto Across=PoseAt.GetUnitAxis(EAxis::Y);
        Source.Along=PoseAt.InverseTransformVectorNoScale(Across);
        Source.PartAlong=Frame.InverseTransformVectorNoScale(Across);
    }
    Piece->SetVisibility(true);
    Shape->SetSimulatePhysics(true);
    Shape->SetAngularDamping(2.6f);
    const auto Push=WorldPoint(F.push).GetSafeNormal();
    const FVector Lateral=FVector::UpVector^Push;
    Shape->SetPhysicsLinearVelocity(Body?Push*39.+Lateral*18.:
        Push*113.+Lateral*(Right?41.:-41.)+FVector(0,0,69));
    Shape->SetPhysicsAngularVelocityInDegrees(Lateral*(Body?84.:194.)+Push*(Body?23.:76.));
    ++Pieces;
    UE_LOG(LogTemp,Display,TEXT("ARENA_PLANE id=%d bone=%d along=%.3f radius=%.2f panels=%d physics=%d count=%d"),
        Id,Index,Cut.along,Source.Width*100,Panels,int(Shape->IsSimulatingPhysics()),Pieces);
    return true;
}
