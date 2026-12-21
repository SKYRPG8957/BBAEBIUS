// The right hand is the pivot. The neck lies to the rider's left.
// Turn the shaft in the plane spanned by its sagittal projection and the
// horse's right axis, so the blade and its contact segment always agree.
static void ClearMount(FPerformer& Rider,USkeletalMeshComponent* Animal,const FHorseCoat& Coat){
    if(!Animal||!Rider.Sword||!Rider.RidingArmed||Rider.Fallen||Coat.Bind.Num()!=32)return;
    const FTransform World=Animal->GetComponentTransform(),Local=World.Inverse();
    const FVector Start=Local.TransformPosition(Rider.Sword->GetComponentLocation());
    const FVector Line=Local.TransformVectorNoScale(Rider.Sword->GetUpVector());
    const FVector Side=Coat.Right;
    const double Lateral=Side|Line;
    FVector Forward=Line-Side*Lateral;
    const double Len=Forward.Size();
    if(Len<.005)return;
    Forward/=Len;
    const FVector Cross=Forward^Side;
    FTransform Pose[32];
    for(int i=0;i<32;i++)Pose[i]=Coat.Bind[i]*Animal->GetSocketTransform(Coat.Names[i],RTS_Component);
    double Lower=-50.,Upper=50.;
    for(const auto& K:Coat.Roots){
        if(K.A<4||K.A>8||K.B>=32||K.Kind||K.X>.04f)continue;
        FVector Ref=(Coat.Front*K.Z-Side*K.X+FVector::UpVector*K.Y)*100;
        FVector P=FMath::Lerp(Pose[K.B].TransformPosition(Ref),Pose[K.A].TransformPosition(Ref),K.Alpha/255.)-Start;
        double X=P|Forward,Y=P|Side,Z=P|Cross;
        double D2=X*X+Y*Y;
        if(D2>201.*201.||(X<0&&D2>75.*75.))continue;
        double R=D2>111.*111.?6.3:4.6;
        double R2=R*R-Z*Z;
        if(R2<=0||FMath::Abs(X)<=R||D2<=R2)continue;
        // Slope of a tangent to the cross section of the inflated shaft.
        double Span=FMath::Sqrt(R2*(D2-R2));
        if(X>0)Lower=FMath::Max(Lower,(X*Y+Span)/(X*X-R2));
        else Upper=FMath::Min(Upper,(X*Y-Span)/(X*X-R2));
    }
    double Before=Lateral/Len;
    double After=FMath::Clamp(Before,Lower,FMath::Max(Lower,Upper));
    if(FMath::Abs(After-Before)<.0001)return;
    FVector Adjusted=World.TransformVectorNoScale((Forward+Side*After).GetSafeNormal());
    Rider.Sword->SetWorldRotation(FRotationMatrix::MakeFromZX(Adjusted,World.TransformVectorNoScale(Side)).Rotator());
}
