    // Diagnostic only. Use the animated coat's actual roots, never the
    // bounding box of the whole horse, to bracket the neck and muzzle.
    void MeasureLance(){
        auto* Animal=Steed.Horse;
        if(!Animal||!Hero.Sword||!Hero.RidingArmed||!Duel.a.mounted||
           Duel.a.swing<.19f||Duel.a.swing>.53f||Coat.Bind.Num()!=32)return;
        const auto Local=Animal->GetComponentTransform().Inverse();
        const FVector Start=Local.TransformPosition(Hero.Sword->GetComponentLocation());
        const FVector Axis=Local.TransformVectorNoScale(Hero.Sword->GetUpVector());
        const FVector Project=Axis-Coat.Right*(Coat.Right|Axis);
        const double Plane=Project.SizeSquared();
        constexpr int Bins=134;
        double Low[Bins],High[Bins];
        for(int i=0;i<Bins;i++){Low[i]=1e6;High[i]=-1e6;}
        double Near=1e6;
        FTransform Skin[32];
        for(int i=0;i<32;i++)Skin[i]=Coat.Bind[i]*Animal->GetSocketTransform(Coat.Names[i],RTS_Component);
        for(const auto& K:Coat.Roots){
            if(K.A<4||K.A>8||K.B>=32||K.Kind)continue;
            FVector Ref=(Coat.Front*K.Z-Coat.Right*K.X+FVector::UpVector*K.Y)*100;
            FVector V=FMath::Lerp(Skin[K.B].TransformPosition(Ref),Skin[K.A].TransformPosition(Ref),K.Alpha/255.)-Start;
            double T=FMath::Clamp(V|Axis,-70.,196.);
            Near=FMath::Min(Near,(V-Axis*T).Size()-(T>116.?4.2:2.));
            if(Plane<.01)continue;
            double U=(V|Project)/Plane;
            int Bin=FMath::RoundToInt((U+70.)*.5);
            if(Bin<0||Bin>=Bins)continue;
            double Side=V|Coat.Right;
            if((V-Coat.Right*Side-Project*U).SizeSquared()>16.)continue;
            Low[Bin]=FMath::Min(Side,Low[Bin]);
            High[Bin]=FMath::Max(Side,High[Bin]);
        }
        double Depth=0,Along=0;
        for(int i=0;i<Bins;i++){
            double T=i*2.-70.,Side=(Coat.Right|Axis)*T;
            double Overlap=FMath::Min(Side-Low[i],High[i]-Side);
            if(Overlap>Depth){Depth=Overlap;Along=T;}
        }
        UE_LOG(LogTemp,Display,TEXT("LANCE_CHECK t=%.3f skinGap=%.2f inside=%.2f shaft=%.1f"),
               Duel.a.swing,Near,Depth,Along);
    }
