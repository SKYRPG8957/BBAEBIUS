struct FSquall {
    UDirectionalLightComponent* Sun=nullptr;
    UExponentialHeightFogComponent* Fog=nullptr;
    UMaterialInstanceDynamic* Ground=nullptr;
    float Last=-1;
    TArray<FVector> P,N;
    TArray<FVector2D> UV;
    TArray<int32> Index;
    TArray<FColor> Colors;
    void Link(AActor* World){
        TInlineComponentArray<UDirectionalLightComponent*> Lamps(World);
        if(!Lamps.IsEmpty())Sun=Lamps[0];
        Fog=World->FindComponentByClass<UExponentialHeightFogComponent>();
        TInlineComponentArray<UProceduralMeshComponent*> Meshes(World);
        for(auto* Part:Meshes)if(Part->GetMaterial(0)&&Part->GetMaterial(0)->GetName()=="M_Silt"){
            Ground=WetSurface(Part,0,TEXT("Course"));
            UE_LOG(LogTemp,Display,TEXT("COURSE linked=%d"),int(Ground!=nullptr));
        }
    }
    void Render(UProceduralMeshComponent* Mesh,const Sand::Climate& Climate,FVector Eye,FVector Aim,float Clock){
        float Rain=Climate.rain,Snow=Climate.snow,Wet=Climate.water,Ice=Climate.ice,Storm=FMath::Max(Rain,Snow);
        float Flash=Climate.bolt>.29f|| (Climate.bolt>.115f&&Climate.bolt<.19f)?1:0;
        if(Ground){
            Ground->SetScalarParameterValue("Seconds",Clock);Ground->SetScalarParameterValue("Rain",Rain);
            Ground->SetScalarParameterValue("Wetness",Wet);Ground->SetScalarParameterValue("Ice",Ice);
        }
        if(Sun && FMath::Abs(Last-(Storm+Flash*2))>.01f){
            Last=Storm+Flash*2;
            Sun->SetIntensity(11.5f-8.5f*Storm+Flash*62);
            Sun->SetLightColor(FMath::Lerp(FLinearColor(1,.76f,.51f),FLinearColor(.54f,.72f,1),Storm));
            if(Fog)Fog->SetFogDensity(.025f+.054f*Storm);
        }
        if(Storm<.01f && !Flash){if(!Index.IsEmpty())Mesh->SetMeshSectionVisible(5,false);return;}
        bool New=Index.IsEmpty();
        P.Reset();Colors.Reset();
        FVector Forward=(Aim-Eye).GetSafeNormal(),Up=FVector::UpVector,Right=(Up^Forward).GetSafeNormal();
        FRandomStream R(9831);
        auto Sprite=[&](FVector Center,FVector Width,FVector Length,FColor Tint){
            int32 Start=P.Num();
            P.Append({Center-Width-Length,Center+Width-Length,Center+Width+Length,Center-Width+Length});
            for(int I=0;I<4;I++)Colors.Add(Tint);
            if(New){
                Index.Append({Start,Start+2,Start+1,Start,Start+3,Start+2});
                UV.Append({FVector2D(0,0),FVector2D(1,0),FVector2D(1,1),FVector2D(0,1)});
                for(int I=0;I<4;I++)N.Add(Up);
            }
        };
        for(int I=0;I<4600;I++){
            float H=R.FRand(),A=R.FRand(),B=R.FRand(),T=R.FRand(),D=R.FRand();
            float Lift=FMath::Fmod(H*1350+Clock*(Snow>.1f?112+74*T:1510+552*T),1350.f);
            float X=FMath::FloorToFloat(Eye.X/3000)*3000+A*3000;
            float Y=FMath::FloorToFloat(Eye.Y/3000)*3000+B*3000;
            auto Wrap=[](double V){return V-3000*floor((V+1500)/3000);};
            FVector Q=Eye+FVector(Wrap(X-Eye.X+Lift*.2),Wrap(Y-Eye.Y+Lift*.09+Snow*41*sinf(T*23+Clock)),810-Lift);
            float F=Sand::cap(float((Q-Eye).Size()-90)/175.f)*Sand::cap(Storm*1.35f-D*.36f);
            if(Q.Z<0||I>int(Storm*4600))F=0;
            FVector Length=Snow>.1f?Up*(1.1f+T*2):FVector(-5,-2,24)*(1+T*.62f);
            Sprite(Q,Right*((Snow>.1f?1.9f:.36f)*F),Length,FColor(152,185,212,uint8(Snow*27)));
        }
        for(int I=0;I<660;I++){
            float H=R.FRand(),Speed=R.FRand();
            float Phase=FMath::Fmod(H+Clock*(1+Speed),1.f);
            FVector V=Eye+Forward*(R.FRand()*930)+Right*R.FRandRange(-580.f,580.f);
            V.Z=.86+Phase*1.13;
            Sprite(V,Right*Rain*(1-Phase)*2,Up*(1-Phase)*2,FColor(123,146,153,1));
        }
        FVector Tip=WorldPoint(Climate.impact);
        for(int I=0;I<33;I++){
            FVector Next=Tip+FVector(R.FRandRange(-155.f,155.f),R.FRandRange(-141.f,141.f),253);
            Sprite((Tip+Next)*.5,Right*(Flash*23),(Next-Tip)*.78,FColor(173,210,255,255));
            Tip=Next;
        }
        if(New){
            Mesh->CreateMeshSection(5,P,Index,N,UV,Colors,TArray<FProcMeshTangent>(),false);
            Mesh->SetMaterial(5,Mesh->GetMaterial(2));
        }else{
            Mesh->SetMeshSectionVisible(5,true);
            Mesh->UpdateMeshSection(5,P,N,UV,Colors,TArray<FProcMeshTangent>());
        }
    }
};
