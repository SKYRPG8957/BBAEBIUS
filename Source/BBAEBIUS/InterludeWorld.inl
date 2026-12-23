// The country outside the arena. The road, the farm, the outer wall and the
// stair to its rim are one place, so the arena on the horizon is the arena.
// Stage frame: +X runs down the road to the gate, metres, ground at zero.
struct FInterludeWorld {
    static constexpr double Reach=760,Wall=182,Rim=88,Landing=52;
    static constexpr double Run=.40,Rise=.18,StairY=62;
    static FTransform Base(){return FTransform(FRotator(0,90,0),FVector(0,-100*Reach,0));}
    static double Smooth(double T){T=FMath::Clamp(T,0.,1.);return T*T*(3-2*T);}
    static double Noise(double X,double Y){
        auto Hash=[](double A,double B){const double S=FMath::Sin(A*127.1+B*311.7)*43758.5453;return S-FMath::FloorToDouble(S);};
        const double I=FMath::FloorToDouble(X),J=FMath::FloorToDouble(Y),U=Smooth(X-I),V=Smooth(Y-J);
        return FMath::Lerp(FMath::Lerp(Hash(I,J),Hash(I+1,J),U),FMath::Lerp(Hash(I,J+1),Hash(I+1,J+1),U),V)*2-1;
    }
    static double Path(double X){return 5.2*FMath::Sin(X*.0131)*Smooth((FMath::Abs(X)-9)/45.);}
    static double Land(double X,double Y){
        const double Near=Smooth((FMath::Sqrt(X*X+Y*Y)-14)/50.);
        double H=Near*(2.3*Noise(X*.011+3,Y*.013)+.55*Noise(X*.041,Y*.047+9)+.10*Noise(X*.21,Y*.19));
        // An overlook behind the farm, where the road first shows the arena.
        const double R=FMath::Sqrt(FMath::Square((X+235)/78)+FMath::Square(Y/190));
        H+=27*FMath::Exp(-R*R*1.3);
        const double Off=FMath::Abs(Y-Path(X));
        H-=.16*(1-Smooth((Off-1.0)/1.5));
        const double Arena=FMath::Sqrt(FMath::Square(X-Reach)+Y*Y);
        H*=Smooth((Arena-205)/90);
        const double Far=FMath::Sqrt(FMath::Square(X-380)+Y*Y);
        const double Hill=Smooth((Far-600)/520);
        H+=Hill*(74+66*Noise(X*.0031+7,Y*.0033)+24*Noise(X*.011,Y*.012));
        return H;
    }
    // The outer stair climbs a buttress to the rim on the road side.
    static double StairTop(){return Reach-FMath::Sqrt(Wall*Wall-StairY*StairY);}
    static double StairFoot(){return StairTop()-1.5-(Rim-Landing)/Rise*Run;}
    static double Floor(double X,double Y,bool Built){
        if(Built){
            const double Arena=FMath::Sqrt(FMath::Square(X-Reach)+Y*Y);
            if(Arena<Wall+2.2&&Arena>Wall-14)return Rim;
            const double Foot=StairFoot();
            if(FMath::Abs(Y-StairY)<4&&X>Foot-9&&X<StairTop()+1)
                return FMath::Min(Rim,Landing+Rise*FMath::Max(0.,(X-Foot)/Run+.5));
        }
        return Land(X,Y);
    }
    static UProceduralMeshComponent* Add(AActor* Set,const TArray<FVector>& P,const TArray<int32>& I,const TArray<FVector>& N,
        const TArray<FVector2D>& UV,const TArray<FColor>& C,UMaterialInterface* Look,bool Shadow){
        auto* Mesh=NewObject<UProceduralMeshComponent>(Set);
        Mesh->SetupAttachment(Set->GetRootComponent());
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetCastShadow(Shadow);
        Mesh->SetMaterial(0,Look);
        Mesh->CreateMeshSection(0,P,I,N,UV,C,TArray<FProcMeshTangent>(),false);
        Mesh->RegisterComponent();
        return Mesh;
    }
    static FColor Dye(unsigned C,double Level,uint8 Metal=0){
        const FLinearColor L=FLinearColor::FromSRGBColor(FColor(C>>16,(C>>8)&255,C&255))*float(Level);
        FColor Out=L.ToFColor(false);Out.A=Metal;return Out;
    }
    // Vertex spacing is centimetres at the actors and tens of metres on the hills.
    static void Ground(AActor* Set,double CX,double CY,bool Low){
        auto Line=[&](double Centre,double From,double To){
            TArray<double> A;
            for(double Step=.32,X=Centre;X>From;X-=Step,Step*=Low?1.09:1.05)A.Insert(X,0);
            for(double Step=.32,X=Centre+Step;X<To;X+=Step,Step*=Low?1.09:1.05)A.Add(X);
            A.Insert(From,0);A.Add(To);return A;
        };
        const auto X=Line(CX,-900,2300),Y=Line(CY,-1620,1620);
        TArray<FVector> P,N;TArray<int32> I;TArray<FColor> C;TArray<FVector2D> UV;
        for(int J=0;J<Y.Num();++J)for(int K=0;K<X.Num();++K){
            const double H=Land(X[K],Y[J]);
            P.Emplace(X[K]*100,Y[J]*100,H*100-2);
            const double D=.6;
            N.Add(FVector(Land(X[K]-D,Y[J])-Land(X[K]+D,Y[J]),Land(X[K],Y[J]-D)-Land(X[K],Y[J]+D),2*D).GetSafeNormal());
            const double Off=FMath::Abs(Y[J]-Path(X[K]));
            const double Road=1-Smooth((Off-.9-.35*Noise(X[K]*.8,Y[J]*.8))/1.1);
            const double Mottle=.5+.5*Noise(X[K]*.083,Y[J]*.079);
            FLinearColor Earth=FMath::Lerp(FLinearColor(.105f,.072f,.030f),FLinearColor(.175f,.125f,.050f),float(Mottle));
            const double Far=Smooth((FMath::Sqrt(FMath::Square(X[K]-380)+Y[J]*Y[J])-640)/300);
            Earth=FMath::Lerp(Earth,FLinearColor(.058f,.066f,.036f),float(Far));
            Earth=FMath::Lerp(Earth,FLinearColor(.235f,.172f,.108f),float(Road*(1-Far)));
            Earth*=float(1+.16*Noise(X[K]*1.9,Y[J]*2.1));Earth.A=0;
            C.Add(Earth.ToFColor(false));UV.Emplace(X[K]*.25,Y[J]*.25);
        }
        const int W=X.Num();
        for(int J=0;J+1<Y.Num();++J)for(int K=0;K+1<W;++K){
            const int A=J*W+K;I.Append({A,A+W,A+1,A+1,A+W,A+W+1});
        }
        Add(Set,P,I,N,UV,C,ArenaFinish(TEXT("M_ArenaVertex")),true);
    }
    // Ripe wheat. Curved stalks, ears built from paired grains, long awns and
    // dry leaves. Close to the lens every grain is modelled, farther out a
    // lighter ear stands in. Patches lean with one travelling wind.
    struct FCrop {
        struct FTuft { FVector At; double Turn,Size; };
        TArray<TArray<FTuft>> Rows;
        TArray<UInstancedStaticMeshComponent*> Beds;
        static constexpr int Kinds=7; // per level of detail
        static UStaticMesh* Sheaf(AActor* Set,int Seed,bool Fine,const FVector& Sun){
            FRandomStream R(Seed);
            FMeshDescription Mesh;
            FStaticMeshAttributes Data(Mesh);Data.Register();
            auto Pos=Data.GetVertexPositions();auto Nor=Data.GetVertexInstanceNormals();
            auto Tint=Data.GetVertexInstanceColors();auto UV=Data.GetVertexInstanceUVs();
            const auto Group=Mesh.CreatePolygonGroup();
            Data.GetPolygonGroupMaterialSlotNames()[Group]=TEXT("Straw");
            // Straw glows when the light is behind it, so normals lean to the sun.
            auto Lit=[&](const FVector& Out){return (Out*.60+Sun*.72+FVector(0,0,.30)).GetSafeNormal();};
            auto Tri3=[&](const FVector (&P)[3],const FVector (&N)[3],const FLinearColor (&L)[3]){
                FVertexInstanceID Id[3];
                for(int K=0;K<3;++K){
                    const auto V=Mesh.CreateVertex();Pos[V]=FVector3f(P[K]);
                    Id[K]=Mesh.CreateVertexInstance(V);Nor[Id[K]]=FVector3f(Lit(N[K]));
                    Tint[Id[K]]=FVector4f(L[K].R,L[K].G,L[K].B,0);UV.Set(Id[K],0,FVector2f(0,0));
                }
                Mesh.CreateTriangle(Group,Id);
            };
            auto Quad=[&](FVector A,FVector B,FVector C,FVector D,FVector Na,FVector Nb,FVector Nc,FVector Nd,FLinearColor Lo,FLinearColor Hi){
                Tri3({A,B,C},{Na,Nb,Nc},{Lo,Lo,Hi});Tri3({A,C,D},{Na,Nc,Nd},{Lo,Hi,Hi});
            };
            // Awns are flat, so both faces are laid.
            auto Awn=[&](const FVector& A,const FVector& B,const FVector& End,const FVector& N,const FLinearColor& Lo,const FLinearColor& Hi){
                Tri3({A,B,End},{N,N,N},{Lo,Lo,Hi});Tri3({B,A,End},{N,N,N},{Lo,Lo,Hi});
            };
            // A grain: a pointed, six-cornered husk.
            auto Husk=[&](const FVector& At,const FVector& Along,const FVector& Side,double Long,double Fat,const FLinearColor& L){
                const FVector O=(Along^Side).GetSafeNormal(),Low=At,Top=At+Along*Long,Mid=At+Along*Long*.42;
                const FVector E[4]={Side,O,-Side,-O};
                for(int K=0;K<4;++K){
                    const FVector& U=E[K];const FVector& V=E[(K+1)%4];
                    Tri3({Low,Mid+U*Fat,Mid+V*Fat},{(U+V-Along).GetSafeNormal(),U,V},{L*.62f,L,L});
                    Tri3({Mid+V*Fat,Mid+U*Fat,Top},{V,U,(U+V+Along).GetSafeNormal()},{L,L,L*1.16f});
                }
            };
            const int Count=Fine?128:84,Bends=Fine?5:3,Faces=Fine?4:3;
            for(int S=0;S<Count;++S){
                const FVector Foot(R.FRandRange(-60.f,60.f),R.FRandRange(-60.f,60.f),-5);
                const double A=R.FRand()*UE_DOUBLE_PI*2,H=R.FRandRange(80.f,102.f)*(S%9==0?.82:1),Lean=R.FRandRange(3.f,15.f);
                const FVector D(FMath::Cos(A),FMath::Sin(A),0);
                const float Age=R.FRand();
                const FLinearColor Stem=FMath::Lerp(FLinearColor(.40f,.30f,.105f),FLinearColor(.56f,.42f,.17f),Age);
                const FLinearColor Ear=FMath::Lerp(FLinearColor(.52f,.345f,.115f),FLinearColor(.68f,.485f,.20f),R.FRand());
                auto At=[&](double T){return Foot+D*(Lean*T*T)+FVector(0,0,H*(T-.012*Lean/15*T*T));};
                auto Shade=[&](double T){return Stem*float(.34+.66*FMath::SmoothStep(0.,.75,T));};
                const FVector W(-D.Y,D.X,0);
                for(int K=0;K<Bends;++K){
                    const double T=double(K)/Bends,U=double(K+1)/Bends;const FVector P=At(T),Q=At(U);
                    const double Rp=FMath::Lerp(.24,.13,T)*(Fine?1:1.5),Rq=FMath::Lerp(.24,.13,U)*(Fine?1:1.5);
                    for(int F=0;F<Faces;++F){
                        const double X=UE_DOUBLE_PI*2*F/Faces,Y=UE_DOUBLE_PI*2*(F+1)/Faces;
                        const FVector M=D*FMath::Cos(X)+W*FMath::Sin(X),N=D*FMath::Cos(Y)+W*FMath::Sin(Y);
                        Quad(P+N*Rp,P+M*Rp,Q+M*Rq,Q+N*Rq,N,M,M,N,Shade(T),Shade(U));
                    }
                }
                // The ear carries on along the stalk and nods under its weight.
                const double Nod=R.FRandRange(.16f,.95f),Long=R.FRandRange(7.6f,10.4f);
                FVector P=At(1);const double First=FMath::Atan2(2*Lean,H);
                const int Pairs=Fine?9:4;
                for(int K=0;K<Pairs;++K){
                    const double T=(K+.5)/Pairs,Angle=First+Nod*T;
                    const FVector Along=D*FMath::Sin(Angle)+FVector(0,0,FMath::Cos(Angle));
                    const FVector Out=(Along^W).GetSafeNormal();
                    const double Full=FMath::Sin(UE_DOUBLE_PI*(.16+.74*T));
                    if(Fine)for(double Sd:{-1.,1.}){
                        const FVector Way=(Along+W*(Sd*.34)+Out*(K%2?.10:-.10)).GetSafeNormal();
                        const FVector Base=P+W*(Sd*.17)+Along*(Sd>0?.35:0);
                        Husk(Base,Way,W,1.55,.36*Full+.10,Ear*R.FRandRange(.86f,1.12f));
                        const FVector Tip=Base+Way*1.4,End=Tip+(Way*.92+Along*.35+W*R.FRandRange(-.10f,.10f)).GetSafeNormal()*R.FRandRange(6.f,9.5f);
                        const FVector B=((End-Tip)^Out).GetSafeNormal()*.045;
                        Awn(Tip-B,Tip+B,End,Out,Ear*1.1f,Ear*1.35f);
                        const FVector B2=((End-Tip)^W).GetSafeNormal()*.045;
                        Awn(Tip-B2,Tip+B2,End,W*Sd,Ear*1.1f,Ear*1.35f);
                    }else{
                        Husk(P,Along,W,Long/Pairs*1.5,.62*Full+.10,Ear*R.FRandRange(.86f,1.1f));
                        const FVector End=P+(Along+W*R.FRandRange(-.30f,.30f)+Out*R.FRandRange(-.2f,.2f)).GetSafeNormal()*R.FRandRange(8.f,12.f);
                        Awn(P-W*.11,P+W*.11,End,Out,Ear,Ear*1.3f);
                    }
                    P+=Along*(Long/Pairs);
                }
                // Dry flag leaves arch out of the stalk and hang.
                for(int L=0;L<(Fine?2:1);++L){
                    if(R.FRand()<.25f)continue;
                    const double T0=R.FRandRange(.34f,.74f),Turn=R.FRand()*UE_DOUBLE_PI*2,Span=R.FRandRange(11.f,20.f),Wide=R.FRandRange(.34f,.60f);
                    const FVector G(FMath::Cos(Turn),FMath::Sin(Turn),0),X(-G.Y,G.X,0),From=At(T0);
                    const FLinearColor Dry=FMath::Lerp(FLinearColor(.36f,.27f,.10f),FLinearColor(.50f,.385f,.165f),R.FRand());
                    const int Parts=Fine?5:3;
                    auto Leaf=[&](double U){return From+G*(Span*U*(1-.18*U))+FVector(0,0,Span*(.95*U-1.45*U*U));};
                    auto Half=[&](double U){return Wide*FMath::Sqrt(FMath::Max(0.,1-U*U))*(.55+.45*FMath::Min(1.,U*4));};
                    for(int K=0;K<Parts;++K){
                        const double U=double(K)/Parts,V=double(K+1)/Parts;
                        const FVector N=((Leaf(V)-Leaf(U))^X).GetSafeNormal();
                        Quad(Leaf(U)-X*Half(U),Leaf(U)+X*Half(U),Leaf(V)+X*Half(V),Leaf(V)-X*Half(V),N,N,N,N,Dry,Dry*1.08f);
                        Quad(Leaf(U)+X*Half(U),Leaf(U)-X*Half(U),Leaf(V)-X*Half(V),Leaf(V)+X*Half(V),-N,-N,-N,-N,Dry,Dry*1.08f);
                    }
                }
            }
            auto* Out=NewObject<UStaticMesh>(Set);
            auto& Slot=Out->GetStaticMaterials().Emplace_GetRef(ArenaFinish(TEXT("M_ArenaVertex")),TEXT("Straw"));
            Slot.UVChannelData=FMeshUVChannelInfo(82.f);
            TArray<const FMeshDescription*> All{&Mesh};
            UStaticMesh::FBuildMeshDescriptionsParams Options;
            Options.bCommitMeshDescription=false;Options.bFastBuild=true;Options.bMarkPackageDirty=false;
            return Out->BuildFromMeshDescriptions(All,Options)?Out:nullptr;
        }
        template<class Clear> void Sow(AActor* Set,double CX,double CY,double Radius,const FVector& Sun,bool Low,bool Shade,Clear Keep){
            FRandomStream R(771);
            for(int K=0;K<Kinds*2;++K){
                auto* Bed=NewObject<UInstancedStaticMeshComponent>(Set);
                Bed->SetupAttachment(Set->GetRootComponent());
                Bed->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Bed->SetMobility(EComponentMobility::Movable);
                Beds.Add(Bed);Rows.AddDefaulted();
            }
            const double Step=.90,Close=Low?0:7.5;
            const int Half=int(Radius/Step);
            for(int I=-Half;I<=Half;++I)for(int J=-Half;J<=Half;++J){
                const double X=CX+I*Step+R.FRandRange(-.22f,.22f),Y=CY+J*Step+R.FRandRange(-.22f,.22f);
                const double D2=FMath::Square(X-CX)+FMath::Square(Y-CY);
                if(D2>Radius*Radius||!Keep(X,Y))continue;
                // No turning: the normals carry this scene's sun.
                Rows[R.RandHelper(Kinds)+(D2<Close*Close?0:Kinds)].Add({FVector(X*100,Y*100,Land(X,Y)*100),0.,R.FRandRange(.86f,1.10f)});
            }
            for(int K=0;K<Kinds*2;++K){
                if(!Rows[K].Num())continue;
                Beds[K]->SetStaticMesh(Sheaf(Set,31+K,K<Kinds,Sun));
                Beds[K]->SetMaterial(0,ArenaFinish(TEXT("M_ArenaVertex")));
                Beds[K]->SetCastShadow(Shade);
                TArray<FTransform> T;Place(K,0,FVector2D(1,0),0,T);
                Beds[K]->AddInstances(T,false);Beds[K]->RegisterComponent();
            }
        }
        void Place(int K,double Time,FVector2D Wind,double Gust,TArray<FTransform>& Out)const{
            Out.SetNumUninitialized(Rows[K].Num());
            const double Speed=Wind.Size();
            const FVector2D D=Speed>.01?Wind/Speed:FVector2D(1,0);
            const FVector Axis(-D.Y,D.X,0);
            for(int I=0;I<Rows[K].Num();++I){
                const auto& T=Rows[K][I];
                const double Along=(T.At.X*D.X+T.At.Y*D.Y)*.01,Side=(T.At.Y*D.X-T.At.X*D.Y)*.01;
                const double Wave=FMath::Sin(Along*.55-Time*2.3+.6*FMath::Sin(Side*.21))+.45*FMath::Sin(Along*1.7+Side*.4-Time*5.1);
                const double Lean=FMath::Min(.42,.034*Speed*(1+Gust*.55*Wave));
                Out[I]=FTransform(FQuat(Axis,Lean)*FQuat(FVector::UpVector,T.Turn),T.At,FVector(T.Size));
            }
        }
        void Blow(double Time,FVector2D Wind,double Gust){
            TArray<FTransform> T;
            for(int K=0;K<Beds.Num();++K){
                if(!Rows[K].Num())continue;
                Place(K,Time,Wind,Gust,T);
                Beds[K]->BatchUpdateInstancesTransforms(0,T,false,true,false);
            }
        }
    } Crop;
    static void Plant(AActor* Set,const TCHAR* Name,TConstArrayView<FVector4> Spots,uint32 Seed){
        auto* Mesh=Island<UStaticMesh>(FString(TEXT("Sculptures/SM_"))+Name);
        auto* Batch=NewObject<UInstancedStaticMeshComponent>(Set);
        Batch->SetupAttachment(Set->GetRootComponent());
        Batch->SetStaticMesh(Mesh);
        Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        const FBox B=Mesh->GetBoundingBox();
        FRandomStream R(Seed);
        for(const auto& S:Spots){ // x, y, height, sink
            const double Scale=S.Z*100/B.GetSize().Z;
            FVector Foot=B.GetCenter();Foot.Z=B.Min.Z;
            const FQuat Q(FVector::UpVector,R.FRand()*6.28);
            Batch->AddInstance(FTransform(Q,FVector(S.X*100,S.Y*100,(Land(S.X,S.Y)-S.W)*100)-Q.RotateVector(Foot*Scale),FVector(Scale)));
        }
        Batch->RegisterComponent();
    }
    static void Build(AActor* Set,FMasonry& M,const TCHAR* Surface,const TCHAR* Finish=nullptr,unsigned Tint=0){
        if(!M.V.Num())return;
        TArray<FColor> C;if(Tint)C.Init(Dye(Tint,1),M.V.Num());
        auto* Mesh=NewObject<UProceduralMeshComponent>(Set);
        Mesh->SetupAttachment(Set->GetRootComponent());
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        auto* Look=Finish?ArenaFinish(Finish):nullptr;
        Mesh->SetMaterial(0,Look?Look:Island<UMaterialInterface>(Surface));
        Mesh->CreateMeshSection(0,M.V,M.Index,M.N,M.UV,C,M.Tangents,false);
        Mesh->RegisterComponent();
        M=FMasonry();
    }
    static void Farm(AActor* Set){
        FMasonry Stone,Oak,Mud;Sand::Mesh Straw;
        const FVector Z=FVector::UpVector;
        const FTransform House(FQuat(Z,-.42),FVector(1150,980,100*Land(11.5,9.8)));
        auto Box=[&](FMasonry& M,FVector P,FVector H,double Turn=0){
            const FQuat Q=House.GetRotation()*FQuat(Z,Turn);
            M.Block(House.TransformPosition(P),Q.GetAxisX()*H.X,Q.GetAxisY()*H.Y,Z*H.Z);
        };
        Box(Stone,{0,0,20},{330,245,42});
        for(double S:{-1.,1.}){
            Box(Mud,{0,S*222,150},{306,12,100});
            Box(Mud,{S*306,0.,150},{12,222,100});
            for(double X:{-306.,-102.,102.,306.})Box(Oak,{X,S*231,150},{9,9,104});
        }
        Box(Oak,{-110,-236,132},{44,5,84});
        Box(Oak,{110,-236,168},{37,5,33});
        Box(Oak,{0,-240,252},{330,9,9});Box(Oak,{0,240,252},{330,9,9});
        // Thatch: overlapping courses of loose bundles over a low pitch.
        FRandomStream R(97);
        const FTransform Roof=House;
        for(int Side=0;Side<2;++Side)for(int J=0;J<13;++J)for(int K=0;K<74;++K){
            const double S=Side?1:-1,T=J/12.,X=-372+K*10.2+R.FRandRange(-5.f,5.f);
            const FVector A(X,S*(292-292*T+R.FRandRange(-6.f,6.f)),236+178*T+R.FRandRange(-3.f,5.f));
            const FVector B(X+R.FRandRange(-7.f,7.f),S*(292-292*T-62),236+178*T+42);
            auto V=[&](FVector P){P=Roof.TransformPosition(P)*.01;return Sand::V{float(P.X),float(P.Y),float(P.Z)};};
            Straw.rod(V(A),V(B),.075f,.055f,Sand::shade(0x8d7443,R.FRandRange(.52f,1.05f)),5);
        }
        for(double S:{-1.,1.})for(int K=0;K<9;++K){
            const double T=K/8.;
            Box(Mud,{S*300,0,250+T*150},{10,240*(1-T)+6,11});
        }
        // Wood pile under the eave, chopping block, a fence along the lane.
        for(int J=0;J<5;++J)for(int K=0;K<11-J;++K){
            const FVector P=House.TransformPosition(FVector(-60+K*23+J*11,-292,18+J*20));
            const FVector D=House.GetRotation().GetAxisY()*30;
            auto V=[](FVector Q){return Sand::V{float(Q.X*.01),float(Q.Y*.01),float(Q.Z*.01)};};
            Straw.rod(V(P-D),V(P+D),.105f,.10f,Sand::shade(0x5d4028,R.FRandRange(.7f,1.2f)),9);
            Straw.rod(V(P-D*1.01),V(P-D*1.0),.094f,.094f,0xb08d5c,9);
        }
        for(int K=0;K<16;++K){
            const double X=-14+K*2.5,Y=Path(X)+2.35,H=Land(X,Y);
            if(K==5||K==6)continue;
            Straw.rod({float(X),float(Y),float(H-.2)},{float(X+.03*Noise(K,2)),float(Y),float(H+1.02)},.055f,.045f,0x5c4632,8);
            if(K==15||K==4)continue;
            const double X2=X+2.5,Y2=Path(X2)+2.35,H2=Land(X2,Y2);
            for(float Up:{.48f,.86f})
                Straw.rod({float(X),float(Y),float(H+Up)},{float(X2),float(Y2),float(H2+Up+.05*Noise(K,Up*9))},.036f,.030f,0x66503a,7);
        }
        Build(Set,Stone,TEXT("Surfaces/M_Stone"),TEXT("M_ForumBlock"));
        Build(Set,Oak,TEXT("Surfaces/M_OldOak"));
        Build(Set,Mud,TEXT("Surfaces/M_Brick"),TEXT("M_ArenaVertex"),0xa98c67);
        auto* Bits=ForumPiece(Set->GetRootComponent(),Straw);
        Bits->SetMaterial(0,ArenaFinish(TEXT("M_ArenaVertex")));
    }
    // Four storeys of arches around the bowl the matches use.
    static void Facade(AActor* Set,bool Low,bool Climb){
        FMasonry Block,Trim,Dark,Metal,Mast,Cloth;
        constexpr int Bays=80;
        const double Span=2*UE_DOUBLE_PI/Bays;
        const FVector Z=FVector::UpVector,Hub(100*Reach,0,0);
        const double R=100*Wall;
        const double Floors[]={-120,1690,3340,4960,6480,8800};
        for(int I=0;I<Bays;++I){
            const double A=(I+.5)*Span;
            // The far side is never seen from the road. The rim is.
            const bool Front=FMath::Cos(A)<.35;
            const FVector X(FMath::Cos(A),FMath::Sin(A),0),Y=Z^X;
            auto Belt=[&](FMasonry& M,double D,double H,double Depth,double Height){
                ArenaStory::Masonry::course(X,Y,Z,tan(.5*Span),D,H,Depth,Height,
                    [&](FVector P,FVector Q,FVector S,FVector T){M.Face(Hub+P,Hub+Q,Hub+S,Hub+T);});
            };
            auto Put=[&](FMasonry& M,double D,double L,double H,double Depth,double Width,double Height){
                M.Block(Hub+X*D+Y*L+Z*(H+Height*.5),X*Depth*.5,Y*Width*.5,Z*Height*.5);
            };
            Belt(Block,R-230,8660,700,140);
            if(!Front)continue;
            const double W=2*R*tan(.5*Span);
            for(int F=0;F<5;++F){
                const double Lo=Floors[F],Hi=Floors[F+1],Tall=Hi-Lo;
                Belt(Trim,R+22,Hi-96,250,34);Belt(Trim,R+40,Hi-62,300,38);
                Belt(Block,R-40,Hi-24,170,24);
                // Nothing of the arcade stands behind the great gate.
                if(F<2&&X.X<0&&FMath::Abs(X.Y*R)<1500)continue;
                if(F==4){
                    Belt(Block,R-60,Lo,150,Tall-96);
                    Put(Trim,R+24,-W*.5,Lo,52,118,Tall-90);
                    if(I%2){Put(Dark,R+16,0,Lo+720,12,190,300);Put(Trim,R+34,0,Lo+660,60,270,46);}
                    else Put(Metal,R+40,0,Lo+840,30,330,330);
                    continue;
                }
                const double Half=W*.5-250,Spring=Tall-255-Half;
                for(double S:{-1.,1.}){
                    Put(Block,R-90,S*(W*.5-122),Lo,300,248,Tall-90);
                }
                Put(Trim,R+66,-W*.5,Lo,70,128,Tall-96);
                Put(Trim,R+70,-W*.5,Lo+Tall-170,96,164,52);
                Put(Trim,R+70,-W*.5,Lo,96,164,58);
                for(double S:{-1.,1.})Put(Trim,R-84,S*(Half+42),Lo+Spring-24,320,110,28);
                LayStoneArch(Block,Trim,Hub+X*(R-66)+Z*(Lo+Spring),X,Y,Half,64,118,Low?9:17,14);
                // Spandrels up to the cornice.
                constexpr int Pieces=12;
                for(int K=0;K<Pieces;++K){
                    auto Edge=[&](int J){const double T=UE_DOUBLE_PI*J/Pieces;
                        return Hub+X*(R+44)+Y*(FMath::Cos(T)*(Half+58))+Z*(Lo+Spring+FMath::Sin(T)*(Half+58));};
                    const FVector P=Edge(K),Q=Edge(K+1);
                    const double Top=Lo+Tall-92;
                    const FVector U=Q+Z*(Top-Q.Z),V=P+Z*(Top-P.Z);
                    Block.Face(V,U,Q,P);
                }
                Belt(Dark,R-330,Lo,40,Tall-60);
                Belt(Block,R-190,Lo-8,330,12);
            }
        }
        {
            // The great gate at the end of the road.
            const double X=(Reach-Wall)*100;
            for(double S:{-1.,1.}){
                Block.Block({X-330,S*1870,1900},{520,0,0},{0,560,0},{0,0,1960});
                Trim.Block({X-380,S*1870,150},{560,0,0},{0,640,0},{0,0,170});
                Trim.Block({X-380,S*1870,3790},{590,0,0},{0,650,0},{0,0,70});
                for(double Y:{-330.,330.}){
                    Trim.Block({X-905,S*1870+Y,1780},{46,0,0},{0,62,0},{0,0,1420});
                    Trim.Block({X-905,S*1870+Y,3240},{66,0,0},{0,92,0},{0,0,52});
                }
                Metal.Block({X-872,S*1870,2500},{14,0,0},{0,170,0},{0,0,170});
                // Heavy banners on a pole, folded, with a cut hem.
                Metal.Block({X-930,S*1870,2275},{11,0,0},{0,236,0},{0,0,11});
                constexpr int Across=28,Down=14;
                auto Hang=[&](int I,int J){
                    const double U=double(I)/Across*2-1,T=double(J)/Down;
                    const double Fold=FMath::Sin(U*9.4+S)+.45*FMath::Sin(U*17.3+T*2.2);
                    const double Hem=J==Down?58*FMath::Abs(FMath::Frac((I+.0)/7)*2-1):0;
                    return FVector(X-932-(9+20*T)*Fold-16*T,S*1870+U*(196-14*T),2268-1500*T+Hem);
                };
                for(int I=0;I<Across;++I)for(int J=0;J<Down;++J)
                    Cloth.Face(Hang(I,J),Hang(I+1,J),Hang(I+1,J+1),Hang(I,J+1));
            }
            LayStoneArch(Block,Trim,{X-300,0,1900},{1,0,0},{0,1,0},1310,190,520,27,60);
            for(int K=0;K<18;++K){
                auto Edge=[&](int J){const double T=UE_DOUBLE_PI*J/18;return FVector(X-800,FMath::Cos(T)*1490,1900+FMath::Sin(T)*1490);};
                const FVector P=Edge(K),Q=Edge(K+1);
                Block.Face({P.X,P.Y,3960},{Q.X,Q.Y,3960},Q,P);
            }
            Block.Block({X-250,0,4120},{570,0,0},{0,2500,0},{0,0,170});
            Trim.Block({X-280,0,4330},{660,0,0},{0,2620,0},{0,0,46});
            Dark.Block({X+210,0,1650},{12,0,0},{0,1320,0},{0,0,1660});
            // Oak leaves, one a little open on the dark.
            for(double S:{-1.,1.})for(int K=0;K<9;++K){
                const double Y=S*(80+K*139),H=1900+FMath::Sqrt(FMath::Max(0.,1310.*1310-FMath::Square(FMath::Max(0.,FMath::Abs(Y)-66))))+30;
                Mast.Block({X+30-(S>0?26*(8-K):0),Y,H*.5},{16,0,0},{0,66,0},{0,0,H*.5});
                for(int J=0;J<6;++J)if(420+J*430<H)Metal.Block({X+8-(S>0?26*(8-K):0),Y,300+J*430.},{9,0,0},{0,69,0},{0,0,22});
            }
        }
        // Awning masts and long banners give the crown a skyline.
        for(int I=0;I<80;++I){
            const double A=I*Span;const FVector X(FMath::Cos(A),FMath::Sin(A),0),Y=Z^X;
            const FVector P=Hub+X*(R+150);
            if(FMath::Abs(P.Y-StairY*100)<700&&P.X<Reach*100)continue;
            Mast.Block(P+Z*9250,X*15,Y*15,Z*1250);
            Mast.Block(P-X*130+Z*10440,X*150,Y*9,Z*9);
            if(FMath::Cos(A)<.35&&I%2==0)for(int K=0;K<9;++K){
                auto V=[&](double T,double S){return P+X*(26+22*FMath::Sin(T*5+I))+Y*(S*(150-26*T))+Z*(8650-T*1900);};
                const double T=K/9.,U=(K+1)/9.;
                Cloth.Face(V(T,-1),V(T,1),V(U,1),V(U,-1));
            }
        }
        // Buttress and the open stair, wide enough to feel exposed. From the
        // road it would only read as a stray slab, so it stands for the climb.
        if(Climb){
        const double Foot=StairFoot()*100,SY=StairY*100;
        const int Steps=int((Rim-Landing)/Rise);
        Block.Block({Foot-450,SY,(Landing*100-200)*.5},{450,0,0},{0,400,0},{0,0,(Landing*100+200)*.5});
        Block.Block({Foot-450,SY,Landing*100-24},{470,0,0},{0,420,0},{0,0,22});
        for(int K=0;K<Steps;++K){
            const double H=(Landing+Rise*(K+1))*100,X=Foot+(K+.5)*Run*100;
            const double Wear=1.6*FMath::Sin(K*2.7);
            Trim.Block({X-2.5,SY,H-3.4},{Run*50+4.5,0,0},{0,322+Wear,0},{0,0,3.4});
            Block.Block({X+1,SY,(H-6.8)*.5-40},{Run*50,0,0},{0,318,0},{0,0,(H-6.8)*.5+40});
            if(K%14==3)for(double S:{-1.,1.})
                Block.Block({X,SY+S*362,(H+34)*.5-60},{Run*50*7,0,0},{0,40,0},{0,0,(H+34)*.5+60});
        }
        }
        // A low parapet and iron braziers around the rim. The stair opens it.
        for(int I=0;I<220;++I){
            const double A=(I+.5)*2*UE_DOUBLE_PI/220;
            const FVector X(FMath::Cos(A),FMath::Sin(A),0),Y=Z^X;
            const FVector P=Hub+X*(R+96)+Z*8800;
            if(FMath::Abs(P.Y-StairY*100)<420&&P.X<Reach*100)continue;
            Block.Block(P+Z*(I%2?46:28),X*42,Y*262,Z*(I%2?46:28));
        }
        Build(Set,Block,TEXT("Surfaces/M_Brick"),TEXT("M_ForumBlock"));
        Build(Set,Trim,TEXT("Surfaces/M_Stone"),TEXT("M_ForumMarble"));
        Build(Set,Dark,TEXT("Surfaces/M_Stone"),TEXT("M_ArenaVertex"),0x1a1512);
        Build(Set,Metal,TEXT("Surfaces/M_Bronze"));
        Build(Set,Mast,TEXT("Surfaces/M_OldOak"));
        Build(Set,Cloth,TEXT("Surfaces/M_Canvas"),TEXT("M_ArenaVertex"),0x861a1c);
    }
    // Interiors. The window is on +Y in the hearth and high on +Y in the cell,
    // so one low sun rakes across the bed or the straw.
    static void Room(AActor* Set,bool Prison){
        FMasonry Stonework,Trim,Oak,Iron,Linen;Sand::Mesh Straw;
        const double X=Prison?235:290,Y=Prison?185:225,H=Prison?290:275;
        FRandomStream R(Prison?12:44);
        const FVector Z=FVector::UpVector;
        auto Box=[&](FMasonry& M,FVector P,FVector S){M.Block(P,{S.X,0,0},{0,S.Y,0},{0,0,S.Z});};
        // Coursed blocks with proud and sunk faces, so raking light finds an edge.
        const double WX=Prison?30:40,WW=Prison?36:46,WLo=Prison?178:104,WHi=Prison?238:196;
        for(int Side=0;Side<4;++Side){
            const bool Long=Side<2;const double S=Side%2?1:-1,L=Long?X:Y,D=Long?Y:X;
            const double Course=Prison?36:29;
            for(int J=0;J*Course<H;++J){
                double At=-L-(J%2?34:0);
                while(At<L){
                    const double W=R.FRandRange(46.f,78.f),C=At+W*.5,U=(J+.5)*Course;
                    At+=W;
                    if(Side==1&&FMath::Abs(C-WX)<WW+W*.42&&U>WLo-4&&U<WHi+4)continue;
                    if(!Prison&&Side==0&&FMath::Abs(C+130)<62&&U<196)continue;
                    const double Out=D+22+R.FRandRange(-3.2f,3.2f);
                    const FVector P=Long?FVector(C,S*Out,U):FVector(S*Out,C,U);
                    const FVector Half=Long?FVector(W*.5-.8,22,Course*.5-.8):FVector(22,W*.5-.8,Course*.5-.8);
                    Box(Stonework,P,Half);
                }
            }
        }
        // Shuttered mortar behind the joints keeps the outside light out.
        for(double S:{-1.,1.}){
            Box(Stonework,{S*(X+36),0,H*.5},{12,Y+60,H*.5+20});
        }
        Box(Stonework,{0,-Y-40,H*.5},{X+60,12,H*.5+20});
        Box(Stonework,{(WX-WW-X-60)*.5,Y+40,H*.5},{(X+60+WX-WW)*.5,8,H*.5+20});
        Box(Stonework,{(WX+WW+X+60)*.5,Y+40,H*.5},{(X+60-WX-WW)*.5,8,H*.5+20});
        Box(Stonework,{WX,Y+40,WLo*.5-10},{WW+2,8,WLo*.5+8});
        Box(Stonework,{WX,Y+40,(WHi+H+30)*.5},{WW+2,8,(H+30-WHi)*.5});
        Box(Trim,{WX,Y+16,WLo-5},{WW+12,34,6});
        Box(Stonework,{0,0,H+26},{X+60,Y+60,20});
        for(int I=-5;I<=5;++I)for(int J=-4;J<=4;++J){
            if(!Prison)continue;
            Box(Trim,{I*52.+R.FRandRange(-2.f,2.f),J*50.+(I%2?18:0),-6+R.FRandRange(-1.1f,1.f)},{25.2,24.2,6});
        }
        if(!Prison)Box(Oak,{0,0,-6},{X,Y,6});
        Box(Stonework,{0,0,-22},{X+60,Y+60,9});
        auto V=[](FVector Q){return Sand::V{float(Q.X*.01),float(Q.Y*.01),float(Q.Z*.01)};};
        if(Prison){
            for(int K=-2;K<=2;++K)Box(Iron,{WX+K*15.,Y+14,(WLo+WHi)*.5},{1.7,1.7,(WHi-WLo)*.5+4});
            for(int K=0;K<7;++K)Box(Iron,{-X+4,-46+K*15.,106},{1.8,1.8,106});
            for(double U:{52.,158.})Box(Iron,{-X+4,0,U},{2.6,50,3.2});
            // Chain on the wall, straw on the flags.
            for(int K=0;K<17;++K){
                const FVector P(-120+1.4*K,-Y+4+.06*K*K,178-6.2*K);
                Straw.rod(V(P-(K%2?FVector(3,0,3):FVector(0,3,3))),V(P+(K%2?FVector(3,0,-3):FVector(0,3,-3))),.012f,.012f,Sand::Iron,6);
            }
        }else{
            for(int K=-2;K<=2;++K)Box(Oak,{K*118.,0,H-10},{9,Y+20,11});
            Box(Oak,{0,0,H-30},{X,10,10});
            // Bed against the far wall, head to +X.
            Box(Oak,{96,108,30},{112,58,5});
            for(double A:{-1.,1.})for(double B:{-1.,1.})Box(Oak,{96+A*106,108+B*53,A>0?50.:22.},{5,5,A>0?50.:22.});
            Box(Oak,{202,108,74},{3,52,20});
            Box(Linen,{96,108,41},{106,54,8});
            Box(Oak,{-150,150,38},{38,30,3});
            for(double A:{-1.,1.})for(double B:{-1.,1.})Box(Oak,{-150+A*32,150+B*24,18},{3,3,18});
            for(double S:{-1.,1.})Box(Oak,{-130+S*56,-Y-6,100},{5,8,100});
            Box(Oak,{-130,-Y-10,98},{52,3,98});
        }
        const int Stalks=Prison?1500:260;
        for(int K=0;K<Stalks;++K){
            const double A=R.FRand()*6.28,D=FMath::Sqrt(R.FRand());
            const FVector C=Prison?FVector(62+118*D*FMath::Cos(A),36+92*D*FMath::Sin(A),1.5+(1-D)*11*R.FRand()):
                FVector(R.FRandRange(-260.f,260.f),R.FRandRange(-190.f,190.f),.6);
            const double B=R.FRand()*6.28,L=R.FRandRange(8.f,23.f);
            const FVector T(FMath::Cos(B)*L,FMath::Sin(B)*L,R.FRandRange(-1.5f,3.f)*(Prison?1:.2));
            Straw.rod(V(C-T),V(C+T),.0032f,.0026f,Sand::shade(0xa98a4c,R.FRandRange(.45f,1.15f)),4);
        }
        Build(Set,Stonework,TEXT("Surfaces/M_Brick"),TEXT("M_ForumBlock"));
        Build(Set,Trim,TEXT("Surfaces/M_Stone"),TEXT("M_ForumBlock"));
        Build(Set,Oak,TEXT("Surfaces/M_OldOak"));
        Build(Set,Iron,TEXT("Surfaces/M_Iron"));
        Build(Set,Linen,TEXT("Surfaces/M_Canvas"),TEXT("M_ArenaVertex"),0xb9a88c);
        ForumPiece(Set->GetRootComponent(),Straw)->SetMaterial(0,ArenaFinish(TEXT("M_ArenaVertex")));
    }
};
