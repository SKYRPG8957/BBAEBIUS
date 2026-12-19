// Mounted under the arena's geometry, never on the hidden rehearsal rig.
// The blade's only practice target is Pell::collect. This component has no
// physics, blood state, AI, rewards or separate collision channel.
struct FTrainingPell {
    TWeakObjectPtr<UProceduralMeshComponent> Base,Bundle,Bar;
    unsigned Bout=0,Contact=0;
    float Wobble=0,Side=0,Load=0;
    Sand::V Point{},Spray{};
    void Close(){
        for(auto* Part:{&Base,&Bundle,&Bar}){
            if(auto* Item=Part->Get())Item->DestroyComponent();
            Part->Reset();
        }
        Wobble=0;Bout=Contact=0;
    }
    void Place(USceneComponent* Parent,const Sand::Game& Game,float Dt,bool Drill){
        using Post=Sand::Pell;
        if(!Base.IsValid()||!Bundle.IsValid()||!Bar.IsValid()){
            Close();
            Sand::Mesh M;
            Post::base(M);Base=ForumPiece(Parent,M);
            M.size=0;Post::figure(M);Bundle=ForumPiece(Parent,M);
            M.size=0;Post::rotor(M);Bar=ForumPiece(Parent,M);
        }
        const auto& Target=Game.b;
        const FVector Origin=WorldPoint(Sand::Training::Anchor);
        if(Bout!=Game.boutId){Bout=Game.boutId;Contact=0;Wobble=0;}
        Wobble=FMath::Max(0.f,Wobble-Dt);
        if(Contact!=Target.touchSerial){
            Contact=Target.touchSerial;
            const auto& Hit=Target.touch(Contact);
            if(Hit.straw&&Hit.measured.valid()){
                Wobble=.77f;Load=Hit.depth;
                Point=Hit.measured.point;
                Spray=(Hit.measured.normal*.85f+Hit.measured.relative.unit()*.55f).unit();
                Side=FMath::Clamp(Spray.y*1.8f,-1.f,1.f);
            }
        }
        const float Elapsed=.77f-Wobble;
        const float Twist=.21f*Load*FMath::Sin(Elapsed*20.f)*FMath::Exp(-Elapsed*5.7f);
        const FQuat Lean(FVector::RightVector,Twist),Roll(FVector::ForwardVector,-Side*Twist);
        const FVector Pivot=FVector::UpVector*(Post::Hub*100);
        Base->SetWorldLocation(Origin);
        Bundle->SetWorldLocationAndRotation(Origin+Pivot-(Roll*Lean).RotateVector(Pivot),Roll*Lean);
        Bar->SetVisibility(Drill);
        if(Drill)Bar->SetWorldLocationAndRotation(Origin,FQuat(FVector::UpVector,
                Post::angle(Target.swing,Target.wind)));
    }
    void Chaff(Sand::Mesh& M)const{
        if(Wobble<=0)return;
        Sand::Dice D{7854+Contact};
        const float T=.77f-Wobble;
        for(int I=0;I<39;++I){
            const auto Axis=Sand::dir(D.roll()*Sand::Tau);
            const auto Velocity=Axis*(.30f+1.14f*D.roll())+
                Sand::Up*(.12f+D.roll()*1.88f)+Spray*(.30f+.9f*Load);
            auto P=Point+Axis*(.078f*D.roll())+Velocity*T-Sand::Up*(4.905f*T*T);
            const float A=I*1.754f+T*(8.f+19.f*D.roll());
            const auto Delta=(Axis*cosf(A)+Sand::Up*sinf(A))*(.009f+.030f*D.roll());
            const auto Across=Axis.right()*.0036f;
            if(P.z<.002f+FMath::Abs(Delta.z))continue;
            const auto Dye=I%3?0xdfae68u:0xa77738u;
            M.tri(P-Delta,P+Delta+Across,P+Delta-Across,Dye);
            M.tri(P-Delta,P+Delta-Across,P+Delta+Across,Dye);
        }
    }
};
