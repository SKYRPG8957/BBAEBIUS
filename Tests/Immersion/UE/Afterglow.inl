struct FAfterglow {
    TArray<FVector> P,N;
    TArray<FVector2D> UV;
    TArray<FColor> Tint;
    TArray<int32> Index;
    void Frame(UProceduralMeshComponent* Part,const Sand::Game& G,FVector Eye,FVector Aim,float Time){
        bool First=Index.IsEmpty();
        P.Reset();Tint.Reset();
        FVector View=(Aim-Eye).GetSafeNormal();
        FVector Across=(FVector::UpVector^View).GetSafeNormal(),Up=View^Across;
        auto Quad=[&](FVector Center,FVector X,FVector Y,FColor C){
            int Base=P.Num();
            if(First){
                for(int K:{0,2,1,0,3,2})Index.Add(Base+K);
                UV.Append({FVector2D(0,0),FVector2D(1,0),FVector2D(1,1),FVector2D(0,1)});
                for(int J=0;J<4;J++)N.Add(FVector::UpVector);
            }
            P.Append({Center-X-Y,Center+X-Y,Center+X+Y,Center-X+Y});
            for(int J=0;J<4;J++)Tint.Add(C);
        };
        // Four oil lamps. Wind pulls the tip toward the open grille.
        // Preserve the section layout if a new round removes the passage.
        for(int I=0;I<4;++I){
            FVector Bowl(-11600.+(I/2)*615.,I%2?301.:-301.,202.);
            for(int J=0;J<10;++J){
                if(!G.entry.enabled||(Bowl-Eye).SizeSquared()>2250000.){
                    Quad(FVector::ZeroVector,FVector::ZeroVector,FVector::ZeroVector,FColor::Black);
                    continue;
                }
                const float Phase=Time*(6.7f+I*.4f)+I*4.5f;
                const float T=J/9.f;
                const float Flutter=FMath::Sin(Phase-4*T)*3.8f+FMath::Sin(2.3f*Phase+T)*1.5f;
                const float Height=21.f+FMath::Cos(Phase*1.34f)*4.f+FMath::Sin(Phase*2.1f)*1.9f;
                FVector At=Bowl+FVector(T*(Flutter+G.entry.outside*4.f),2.*T*FMath::Sin(Phase*.9f),T*Height);
                const float W=10.f-7.f*T;
                Quad(At,Across*W,Up*(W+3),FColor(255,uint8(147-72*T),21,uint8(130-100*T)));
            }
        }
        FRandomStream Stream(806);
        for(int J=0;J<290;J++){
            float Phase=J*27.11f;
            FVector Seed(Stream.FRandRange(-1180,1180),Stream.FRandRange(-1180,1180),Stream.FRandRange(10,375));
            Seed+=FVector(91*sinf(Phase+Time*.21f),48*cosf(Phase+Time*.7f),23*cosf(Phase+Time*.45f));
            float Glow=FMath::Square(FMath::Max(0.f,sinf(Time+Phase)));
            float Size=Stream.FRandRange(.24f,1.44f)*Glow;
            if((Seed-Eye).Length()<78)Size=0;
            Quad(Seed,Across*Size,Up*Size,FColor(255,180,75,26));
        }
        for(auto& D:G.dust){
            if(D.life<=0||D.type==1){
                Quad(FVector::ZeroVector,FVector::ZeroVector,FVector::ZeroVector,FColor::Black);
                continue;
            }
            FVector Center=WorldPoint(D.p);
            float Fade=Sand::cap(D.life*4);
            if(D.type==2){
                Fade=Sand::cap(D.life*11.f);
                FVector Streak=WorldPoint(D.v)*.0105;
                Quad(Center-Streak,(Streak^View).GetSafeNormal()*(D.size*62.f*Fade),
                    Streak,FColor(255,uint8(92+74*Fade),uint8(28+31*Fade),uint8(204*Fade)));
            }else{
                float Size=D.size*580*(1.4f-D.life);
                Quad(Center,Across*Size,Up*Size*.78,FColor(uint8(48*Fade),uint8(27*Fade),uint8(13*Fade),0));
            }
        }
        if(First){
            Part->CreateMeshSection(2,P,Index,N,UV,Tint,TArray<FProcMeshTangent>(),false);
            Part->SetMaterial(2,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/BBAEBIUS/Generated/M_Cinders.M_Cinders")));
        }else Part->UpdateMeshSection(2,P,N,UV,Tint,TArray<FProcMeshTangent>());
    }
};
