// Armour dimensions are tied to the measured reference pose of the cast.
// No per-frame remeshing. Each scale hangs from an independent hinge, and
// the miter and wrist roll on the manica are evaluated by M_Manica.
namespace Harness {
constexpr double Lift=6.15;
constexpr float Width=.236f,Depth=.184f;
static Sand::V Metres(FVector P){return {float(P.X*.01),float(P.Y*.01),float(P.Z*.01)};}
}

void FPerformer::Dress(Sand::Mesh& M){
    using namespace Sand;
    M.size=0;
    if(!Extra&&shellCorslet(M,Style)){
        ForgePiece(Skin,"spine_01",M,Metal);
    }else{
        // Far actors keep a light shell.
        for(int J=-2;J<7;J++){
            float H=.046f*J,W=.25f+.018f*sinf(J*.49f)+(J<1?.018f:0);
            V P=Up*H+V{.021f,0,0};
            M.rod(P,P+Up*.051f,W+.006f,W,Style%2?Steel:Iron,20,{0,1,0},.764f);
            M.rod(P,P+Up*.006f,W+.008f,W+.008f,Gilt,20,{0,1,0},.764f);
        }
        ForgePiece(Skin,"spine_01",M,Metal);
    }
    for(int J:{0,1}){
        if(!J||Extra){
            M.size=0;
            V End={.103f,J?.02f:-.02f,-.25f};
            M.rod(End*.26f,End,.067f,.051f,Iron,32);
            M.band(End*.26f,End,.08f,.071f,Gilt,.014f);
            M.band(End*.26f,End,.92f,.056f,Gilt,.014f);
            ForgePiece(Skin,J?"lowerarm_r":"lowerarm_l",M,Metal);
        }
        if(Extra)continue;
        M.size=0;
        ShinGuard::build(M,J!=0,Style<0?4:Style);
        ForgePiece(Skin,J?"calf_r":"calf_l",M,Metal);
    }
    if(Extra)return;
    // Generate the two unfolded halves along +Z exactly once, choosing +X
    // as the outside of the elbow. Bone spacing is read from the asset.
    auto Bind=[&](const TCHAR* Bone){
        return FTransform(Skin->GetSkeletalMeshAsset()->GetComposedRefPoseMatrix(Skin->GetBoneIndex(Bone))).GetLocation();
    };
    const FVector Shoulder=Bind(TEXT("upperarm_r"));
    const FVector Elbow=Bind(TEXT("lowerarm_r"));
    const FVector Hand=Bind(TEXT("hand_r"));
    float Length[2]={float((Elbow-Shoulder).Size()),float((Hand-Elbow).Size())};
    auto* Sleeve=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/BBAEBIUS/Generated/M_Manica.M_Manica"));
    Mesh Lower;
    M.size=0;
    if(Sleeve&&swordSleeve(M,Lower,Up*(-.01f*Length[0]),
                          {},Up*(.01f*Length[1]),{-1,0,0},false,0)){
        for(int I=0;I<2;++I){
            Cuff[I]=UMaterialInstanceDynamic::Create(Sleeve,Skin->GetOwner());
            Cuff[I]->SetScalarParameterValue("Length",Length[I]);
            Manica[I]=ForgePiece(Skin,I?"lowerarm_r":"upperarm_r",I?Lower:M,Cuff[I],0,-1,
                                 FVector::ZeroVector,I?1.f:-1.f);
            Manica[I]->SetBoundsScale(1.54f);
        }
        Manica[0]->SetRelativeLocation(Elbow-Shoulder);
    }else{
        UE_LOG(LogTemp,Error,TEXT("MANICA not built. Check arm lengths and cooked material."));
    }
    const FVector Shift(0,0,Harness::Lift);
    auto LegForm=[&](bool Right){
        const FVector Base=Bind(TEXT("pelvis"))+Shift;
        return CampaignBelt::Thigh{Harness::Metres(Bind(Right?TEXT("thigh_r"):TEXT("thigh_l"))-Base),
             Harness::Metres(Bind(Right?TEXT("calf_r"):TEXT("calf_l"))-Base)};
    };
    M.size=0;
    auto Fit=CampaignBelt::build(M,LegForm(false),LegForm(true),Harness::Width,Harness::Depth);
    ForgePiece(Skin,"pelvis",M,Metal,0,Fit.firstPanel)->SetRelativeLocation(Shift);
    int Stride=(M.size-Fit.firstPanel)/CampaignBelt::Count;
    check(Stride*CampaignBelt::Count==M.size-Fit.firstPanel);
    for(int I=0;I<CampaignBelt::Count;++I){
        const auto& Form=Fit.panels[I];
        FTab& Tab=Tabs[I];
        Tab.Rest=Tab.Open=Form.angle;
        Tab.Hinge=Form.anchor;
        Tab.Normal=V{Form.normal.x,Form.normal.y,0}.unit();
        const int Begin=Fit.firstPanel+I*Stride;
        const FVector Anchor=WorldPoint(Form.anchor);
        Tab.Mesh=ForgePiece(Skin,"pelvis",M,Metal,Begin,Begin+Stride,Anchor);
        Tab.Mesh->SetRelativeLocation(Shift+Anchor);
    }
    UE_LOG(LogTemp,Display,TEXT("ARMOUR style=%d belt=%d length_cm=%.2f/%.2f"),Style,Fit.triangles,Length[0],Length[1]);
}

void FPerformer::Tailor(const Sand::Fighter& F,float Wet,float Dt){
    if(Extra||!Skin)return;
    if(FMath::Abs(LastWet-Wet)>.002f){
        LastWet=Wet;
        if(Metal)Metal->SetScalarParameterValue("Wetness",Wet);
        for(auto* Part:Cuff)if(Part)Part->SetScalarParameterValue("Wetness",Wet);
    }
    if(!Tabs[0].Mesh)return;
    const FTransform Pelvis=Skin->GetSocketTransform("pelvis");
    auto Thigh=[&](bool Right){
        auto Point=[&](FName Bone){
            return Harness::Metres(Pelvis.InverseTransformPositionNoScale(Skin->GetSocketLocation(Bone))-
                                   FVector(0,0,Harness::Lift));
        };
        if(F.missingLeg(Right))return Sand::CampaignBelt::Thigh{{0,0,-.3f},{0,0,-.6f},.02f};
        return Sand::CampaignBelt::Thigh{Point(Right?"thigh_r":"thigh_l"),Point(Right?"calf_r":"calf_l")};
    };
    auto Left=Thigh(false),Right=Thigh(true);
    for(int I=0;I<Sand::CampaignBelt::Count;++I){
        auto& Tab=Tabs[I];
        float Span=Sand::Tau*(I+.5f)/Sand::CampaignBelt::Count;
        float Desired=Sand::CampaignBelt::lift(Span,Tab.Normal,Tab.Hinge,Left,Right);
        // Lift immediately with the thighs and fall back more slowly.
        float Open=FMath::Max(Desired,FMath::Lerp(Tab.Open,Desired,1-FMath::Exp(-17.f*Dt)));
        if(FMath::Abs(Tab.Open-Open)>.0005f){
            Tab.Open=Open;
            auto Axis=WorldPoint(Tab.Normal.right()).GetSafeNormal();
            Tab.Mesh->SetRelativeRotation(FQuat(Axis,Tab.Rest-Open));
        }
    }
    if(!Manica[0]||F.disarmed)return;
    auto Upper=Skin->GetSocketTransform("upperarm_r");
    auto Lower=Skin->GetSocketTransform("lowerarm_r");
    auto Hand=Skin->GetSocketTransform("hand_r");
    const FVector Elbow=Lower.GetLocation();
    const FVector A=(Elbow-Upper.GetLocation()).GetSafeNormal();
    const FVector B=(Hand.GetLocation()-Elbow).GetSafeNormal();
    if(A.IsNearlyZero()||B.IsNearlyZero())return;
    // The flexion axis becomes ill-conditioned near extension. Keep its
    // previous orientation on a straight arm and unwind only with load.
    FVector Side=B^A;
    double Signal=Side.Length();
    FVector Hint=LastHinge.IsNearlyZero()?Upper.GetUnitAxis(EAxis::Y):LastHinge;
    Hint=FVector::VectorPlaneProject(Hint,A).GetSafeNormal();
    if(Hint.IsNearlyZero())Hint=FVector::VectorPlaneProject(Upper.GetUnitAxis(EAxis::X),A).GetSafeNormal();
    if(Signal<.17){
        double Alpha=FMath::SmoothStep(.018,.17,Signal);
        if((Side|Hint)<0)Side=-Side;
        Side=FMath::Lerp(Hint,Side.GetSafeNormal(),Alpha);
    }
    Side=Side.GetSafeNormal();
    if(Side.IsNearlyZero())return;
    LastHinge=Side;
    double Bend=FMath::Atan2(Signal,FMath::Clamp(A|B,-1.,1.));
    if(((B^A)|Side)<0)Bend=-Bend;
    const float Half=float(FMath::Clamp(Bend*.5,-.09,1.227));
    const FQuat Delta=Hand.GetRotation()*Lower.GetRotation().Inverse();
    const double Twist=FMath::UnwindRadians(Delta.GetTwistAngle(B));
    for(int I=0;I<2;++I){
        const FVector Axis=I?B:A;
        const auto Facing=FRotationMatrix::MakeFromZY(Axis,Side).ToQuat();
        Manica[I]->SetWorldLocationAndRotation(Elbow,Facing);
        Cuff[I]->SetScalarParameterValue("HalfAngle",Half);
    }
    Cuff[1]->SetScalarParameterValue("Wrist",float(FMath::Clamp(.7*Twist,-1.35,1.35)));
}
