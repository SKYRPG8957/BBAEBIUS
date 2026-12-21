#include "GalleryActors.inl"

// Indexed geometry per seating sector. The shader moves shoulders, hands and
// heads at independent phases. Upper terraces use the same portrait atlas.
struct FGallery{
    FGalleryActors Actors;
    using Wave=Sand::CrowdWave;
    UMaterialInstanceDynamic* Fabric[Wave::Sectors]={};
    using Pose=std::array<float,Wave::KindCount>;
    Pose Applied[Wave::Sectors][Wave::Tiers]{},Prior[Wave::Sectors][Wave::Tiers]{};
    float LastSeconds=-1;
    TArray<FVector> P,N;
    TArray<int32> Index;
    TArray<FVector2D> Motion,UV,Seating;
    int Tier=0;
    TArray<FColor> Palette;
    FVector Origin,F,R;
    double Scale=1,Phase=0;
    void Point(FVector Local,FVector Normal,FColor Tone,double Flex,FVector2D Map=FVector2D::ZeroVector){
        P.Add(Origin+(F*Local.X+R*Local.Y+FVector::UpVector*Local.Z)*Scale);
        N.Add(F*Normal.X+R*Normal.Y+FVector::UpVector*Normal.Z);
        Palette.Add(Tone);Motion.Emplace(Flex,Phase);UV.Add(Map);
        // UV2.x selects the tier. UV2.y pins feet when the upper body rises.
        Seating.Emplace(double(Tier),FMath::Clamp((Local.Z-7.)/95.,0.,1.));
    }
    void Ring(FVector A,FVector B,double Low,double High,FColor Tone,int Count,double Start,double End,double Ratio=1){
        FVector Axis=(B-A).GetSafeNormal();
        FVector X=(FVector::RightVector^Axis).GetSafeNormal();
        if(X.IsNearlyZero())X=FVector::ForwardVector;
        FVector Y=Axis^X;
        int Base=P.Num();
        for(int I=0;I<Count;++I){
            double T=I*2*UE_DOUBLE_PI/Count;
            FVector Rad=X*(FMath::Cos(T)*Ratio)+Y*FMath::Sin(T);
            FVector Norm=(Rad+Axis*((Low-High)/(B-A).Size())).GetSafeNormal();
            Point(A+Rad*Low,Norm,Tone,Start);
            Point(B+Rad*High,Norm,Tone,End);
            int J=Base+2*I,K=Base+2*((I+1)%Count);
            Index.Append({J,J+1,K,K,J+1,K+1});
        }
    }
    void Person(Sand::Dice& D,int Id){
        constexpr unsigned Tints[]={0x9e4329,0x642525,0xc4a575,0x4b595e,0x34454f,0xb88654,0x958969,0x64564d,0x7b3636,0xa89176,0x846334};
        auto Tone=[](unsigned V,float L=1.f){
            auto C=FLinearColor::FromSRGBColor(FColor(V>>16,(V>>8)&255,V&255))*L;
            return C.ToFColor(false);
        };
        auto Robe=Tone(Tints[int(D.roll()*11)],.55f+.48f*D.roll());
        auto Sash=Tone(Tints[int(D.roll()*11)]);
        auto Flesh=Tone(Id==2?0x6f4532:Id==4?0x86563e:0xbd8762,.55f+.49f*D.roll());
        auto Hair=Tone(D.roll()<.82f?0x301e17:0x878075);
        double W=18+5*D.roll(),H=127+10*D.roll();
        for(int Sign:{-1,1}){
            double Y=Sign*11;
            Ring({3,Y,3},{0,Y,52},4.5,7,Flesh,5,0,0);
            Ring({4,Y,1},{4,Y,7},6,5,Tone(0x44281d),5,0,0,1.7);
        }
        Ring({0,0,38},{0,0,91},W*1.18,W*.86,Robe,10,0,.27,.77);
        Ring({0,0,39},{0,0,44},W*1.2,W*1.18,Sash,10,0,.02,.79);
        Ring({0,0,91},{0,0,H},W*.9,W*1.12,Robe,10,.27,.83,.72);
        Ring({W*.61,-W*.52,94},{W*.59,W*.67,H+2},4.3,6.8,Sash,5,.29,.84);
        Ring({0,0,H},{0,0,H+6},W*1.12,7,Sash,10,.83,.86,.72);
        Ring({0,0,88},{0,0,96},W*.93,W*.98,Tone(0x472d1d),10,.25,.32,.78);
        Ring({0,0,H+6},{0,0,H+8},10.5,8.5,Tone(0x5c402b),8,.86,.86);
        Ring({0,0,H+5},{0,0,H+19},7,6,Flesh,6,.86,1);
        for(int Sign:{-1,1}){
            double S=Sign;
            FVector Shoulder(0,S*W,H-3);
            float Raise=D.roll();
            FVector Elbow(8+16*D.roll(),S*(W+5+D.roll()*8),H-28+Raise*26);
            FVector Hand=Elbow+FVector(8+16*D.roll(), S*(-19+18*D.roll()),Raise>.64f?21.:Raise>.29f?6.:-18.);
            Ring(Shoulder,Elbow,9,6,Sash,6,.81*S,1.34*S);
            Ring(Shoulder+FVector(0,0,4),Elbow*.5+Shoulder*.5,9.4,10.2,Robe,7,.81*S,1.075*S);
            Ring(Elbow,Hand,5.4,3.3,Flesh,6,1.34*S,1.9*S);
            Ring(Hand,Hand+(Hand-Elbow).GetSafeNormal()*9,4.5,2,Flesh,5,1.9*S,2*S);
        }
        const auto& Face=FPortrait::For(Id);
        auto Center=Face.Tex[1];
        double Width=(Face.Tex[454].X-Face.Tex[234].X)*.49;
        double Height=(Face.Tex[152].Y-Face.Tex[10].Y)*.47;
        int First=P.Num();
        constexpr int Around=10;
        for(int K=0;K<5;K++){
            double Z=K*.5-1;
            double Size=K==0?.48:K==4?.74:1;
            for(int J=0;J<Around;J++){
                double Theta=2*UE_DOUBLE_PI*J/Around;
                double X=FMath::Cos(Theta),Y=FMath::Sin(Theta);
                FVector Loc(2+X*10.4*Size, Y*8.8*Size,H+22+Z*10.6);
                FVector2D Tex=Center+FVector2D(-Y*Width*Size,-Z*Height);
                Point(Loc,FVector(X,Y,Z*.6).GetSafeNormal(),Flesh,1,Tex);
                if(K){
                    int A=First+(K-1)*Around+J,B=First+(K-1)*Around+(J+1)%Around;
                    Index.Append({A,A+Around,B,B,A+Around,B+Around});
                }
            }
        }
        Ring({-3,0,H+12},{-3,0,H+29},8.4,10.1,Hair,9,1,1);
        Ring({1,0,H+28},{1,0,H+35},10.3,6,Hair,10,1,1,1.18);
        Ring({1,0,H+35},{1,0,H+36},6,.01,Hair,10,1,1);
    }
    void Build(AActor* Stage,bool Low){
        if(Actors.Build(Stage,Low))return;
        using namespace Sand;
        auto* Mat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/BBAEBIUS/Generated/M_GalleryWave.M_GalleryWave"));
        if(!Mat){
            UE_LOG(LogTemp,Error,TEXT("Missing M_GalleryWave. Run Scripts/BuildGallery.py in the UE editor."));
            return;
        }
        Dice D;int Total=0;
        for(int Sector=0;Sector<Wave::Sectors;Sector++){
            Fabric[Sector]=UMaterialInstanceDynamic::Create(Mat,Stage);
            for(int Band=0;Band<3;Band++){
                const auto& Plan=Cavea[Band];
                for(int Row=0;Row<Plan.rows;Row++){
                    Tier=AudienceSeats::tierFor(Band,Row);
                    for(int Seat=0;Seat<Plan.seats;Seat++){
                        if(passage(Band,Row,Seat)||D.roll()<.083f)continue;
                        if(Low&&!DisplayProfile::Foreground(Band,Sector,Row,Seat))continue;
                        const double Angle=AudienceSeats::galleryAngle(Band,Sector,Row,Seat,D.roll()*.21);
                        if(AudienceSeats::reserved(Band,Row,Angle))continue;
                        FVector Out(FMath::Cos(Angle),FMath::Sin(Angle),0);
                        Origin=Out*Plan.distance(Row)+FVector(0,0,Plan.height(Row));
                        Phase=FMath::FloorToDouble(Angle*1000)+D.roll()*.99;
                        F=(-Out).RotateAngleAxis(43*D.roll()-21,FVector::UpVector);
                        R=FVector::UpVector^F;
                        Scale=.885+D.roll()*.213;
                        Person(D,int(D.roll()*6));++Total;
                    }
                }
            }
            auto* Part=NewObject<UProceduralMeshComponent>(Stage);
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->SetMaterial(0,Fabric[Sector]);Part->SetCastShadow(false);
            Part->SetBoundsScale(1.08f);
            Part->CreateMeshSection(0,P,Index,N,Motion,UV,Seating,TArray<FVector2D>(),Palette,TArray<FProcMeshTangent>(),false);
            Part->RegisterComponent();
            P.Reset();N.Reset();Index.Reset();Motion.Reset();UV.Reset();Seating.Reset();Palette.Reset();
        }
        P.Empty();N.Empty();Index.Empty();Motion.Empty();UV.Empty();Seating.Empty();Palette.Empty();
        UE_LOG(LogTemp,Display,TEXT("GALLERY spectators=%d sectors=%d tiers=%d"),Total,Wave::Sectors,Wave::Tiers);
    }
    void React(float Seconds,const Sand::Spectacle& S,const Sand::Game& G){
        if(Actors.Active){Actors.React(Seconds,S,G);return;}
        static const FName Names[Wave::Tiers]={TEXT("Tier0"),TEXT("Tier1"),TEXT("Tier2"),TEXT("Tier3"),TEXT("Tier4")};
        static const FName PrevNames[Wave::Tiers]={TEXT("PrevTier0"),TEXT("PrevTier1"),TEXT("PrevTier2"),TEXT("PrevTier3"),TEXT("PrevTier4")};
        auto Color=[](const Pose& L){
            return FLinearColor(L[Wave::Cheer],L[Wave::Boo],L[Wave::Flowers],L[Wave::Rise]);
        };
        const bool First=LastSeconds<0;
        for(int Sector=0;Sector<Wave::Sectors;++Sector){
            auto* Material=Fabric[Sector];
            if(!Material)continue;
            Material->SetScalarParameterValue(TEXT("PrevSeconds"),First ? Seconds : LastSeconds);
            Material->SetScalarParameterValue(TEXT("Seconds"),Seconds);
            for(int T=0;T<Wave::Tiers;++T){
                const auto L=S.wave.at(Sector,T).level;
                auto& Last=Applied[Sector][T];
                auto& Prev=Prior[Sector][T];
                const auto& Before=First ? L : Last;
                // Also settle the history on the first frame of a held pose.
                if(Prev!=Before){
                    Material->SetVectorParameterValue(PrevNames[T],Color(Before));
                    Prev=Before;
                }
                if(Last==L)continue;
                Material->SetVectorParameterValue(Names[T],Color(L));
                Last=L;
            }
        }
        LastSeconds=Seconds;
    }
};
