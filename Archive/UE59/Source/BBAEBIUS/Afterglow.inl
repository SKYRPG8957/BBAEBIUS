struct FAfterglow {
    TArray<FVector> P,N;
    TArray<FVector2D> UV;
    TArray<FColor> Tint;
    TArray<int32> Index;
    struct FSpark {FVector Point=FVector::ZeroVector,Speed=FVector::ZeroVector;float TimeLeft=0,Heat=0;};
    FSpark Filings[72];
    uint32 Cursor=0;
    FRandomStream Scatter{7582};
    float LastTime=0;
    int LastRound=0;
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
        const float Delta=FMath::Clamp(Time-LastTime,0.f,.13f);
        if(G.level!=LastRound||Time<LastTime)for(auto& Spark:Filings)Spark={};
        LastTime=Time;LastRound=G.level;
        for(auto& Contact:G.cues.metal){
            if(!Contact.onset||Contact.sparks<.06f)continue;
            FVector At=WorldPoint(Contact.point);
            FVector Along=WorldPoint(Contact.slideDirection).GetSafeNormal();
            FVector Bounce=WorldPoint(Contact.deflection).GetSafeNormal();
            for(int J=0;J<int(24*Contact.sparks);J++){
                auto& D=Filings[(Cursor++)%72];
                D.Point=At;
                D.Speed=(Along*Contact.slide+Bounce*.59+Scatter.VRand()*.71+FVector::UpVector*.17)
                    *Scatter.FRandRange(78.f,464.f);
                D.Heat=Scatter.FRandRange(.63f,1.f);
                D.TimeLeft=Scatter.FRandRange(.07f,.24f);
            }
        }
        for(auto& D:Filings){
            if(D.TimeLeft>0){
                D.TimeLeft=FMath::Max(0.f,D.TimeLeft-Delta);
                D.Speed.Z-=981.f*Delta;
                D.Point+=D.Speed*Delta;
                if(D.Point.Z<=.77){
                    D.Point.Z=.77;D.Speed.Z=FMath::Abs(D.Speed.Z)*.46;D.Speed*=.7;
                }
                D.Speed*=FMath::Exp(-2.4*Delta);
            }
            float Glow=Sand::cap(D.TimeLeft*6.f)*D.Heat;
            FVector Long=D.Speed*(.017*Glow);
            Quad(D.Point,(Long^View).GetSafeNormal()*(.33*Glow),Long,
                FColor(uint8(255*Glow),uint8(153*Glow*Glow),uint8(52*Glow*Glow),uint8(245*Glow)));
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
                FVector Streak=WorldPoint(D.v)*.034;
                Quad(Center,(Streak^View).GetSafeNormal()*(1.36*Fade),Streak,FColor(255,145,37,uint8(235*Fade)));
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
