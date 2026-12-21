#include "FaceAnatomy.h"

// Per-actor mutable geometry. Portraits used by distant spectators keep
// their source geometry and never receive the duelists' animation.
struct FPortraitAct {
    struct FStrips {
        static constexpr int Width=25;
        TArray<FVector> Positions,Normals;
        TArray<FVector2D> UV;
        TArray<FColor> Pigment;
        TArray<int32> Triangles;
        bool BuildTopology=false;
        void Begin(){
            BuildTopology=Triangles.IsEmpty();
            Positions.Reset();Normals.Reset();UV.Reset();Pigment.Reset();
        }
        template<class Sample> void Sheet(int Rows,bool Left,Sample Vertex){
            const int Base=Positions.Num();
            for(int J=0;J<Rows;++J)for(int I=0;I<Width;++I){
                const double U=double(I)/(Width-1),V=double(J)/(Rows-1);
                FVector2D Coord;
                auto P=Vertex(U,V,Coord);
                Positions.Emplace(P.x,P.y,P.z);
                UV.Add(Coord);
                const double Arc=(U-.5)*(Left?-1.:1.);
                Normals.Add(FVector(1.,Arc*1.01,V*.31-.155).GetSafeNormal());
                if(!I||!J)continue;
                int K=Base+J*Width+I;
                if(BuildTopology){
                    int A=K-Width-1,B=K-Width,C=K-1;
                    if(Left)Swap(B,C);
                    Triangles.Append({A,C,B,B,C,K});
                }
            }
        }
        void Upload(UProceduralMeshComponent* Head,int Id,UMaterialInterface* Material){
            if(!Head->GetProcMeshSection(Id)){
                Head->SetMaterial(Id,Material);
                Head->CreateMeshSection(Id,Positions,Triangles,Normals,UV,Pigment,TArray<FProcMeshTangent>(),false);
            }else Head->UpdateMeshSection(Id,Positions,Normals,UV,Pigment,TArray<FProcMeshTangent>());
        }
    } Corneas,Lids,Margin;
    Sand::FaceAnatomy Fit;
    TArray<Sand::FaceAnatomy::Muscle> Weights;
    TArray<FVector> Current;
    UMaterialInstanceDynamic* Eye=nullptr;

    void Play(UProceduralMeshComponent* Head,const FPortrait& Source,USkeletalMeshComponent* Body,
              const Sand::FacePose& Act,FLinearColor Gaze){
        using Sand::FacePoint;
        auto Read=[&](int I){
            const auto P=Source.Points[I];
            return FacePoint{P.X,P.Y,P.Z};
        };
        if(Weights.IsEmpty()){
            Fit.fit(Read);
            Weights.Reserve(Source.Points.Num());
            for(int I=0;I<Source.Points.Num();++I)Weights.Add(Fit.weights(Read(I),I));
            auto* Glass=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/BBAEBIUS/Generated/M_Orbit.M_Orbit"));
            if(Glass)Eye=UMaterialInstanceDynamic::Create(Glass,Head);
            Current=Source.Points;
        }
        for(int I=0;I<Current.Num();++I){
            auto P=Weights[I].drive(Read(I),Act);
            Current[I]=FVector(P.x,P.y,P.z);
        }
        Head->UpdateMeshSection(0,Current,Source.Normals,Source.Tex,TArray<FColor>(),TArray<FProcMeshTangent>());
        if(!Eye)return;
        Gaze.R*=.77f;
        Gaze.G=.001f+(Gaze.G+.009f)*.73f;
        Eye->SetVectorParameterValue(TEXT("EyeLine"),Gaze);
        Corneas.Begin();Lids.Begin();Margin.Begin();
        for(bool Left:{false,true}){
            const auto& E=Fit.eyes[Left?1:0];
            const double Shut=Left?Act.blinkL:Act.blinkR;
            // Landmark irises contain the gaze of the painted sitter. Recentre
            // at rest, then track the game target with both eyes together.
            const auto Axis=E.surface(.478,.526);
            Corneas.Sheet(17,Left,[&](double U,double V,FVector2D& Coord){
                auto P=E.surface(U,V);
                Coord=FVector2D((P.y-Axis.y)*.115,(Axis.z-P.z)*.115);
                const double Rim=Sand::facialMask(U*6.)*Sand::facialMask((1.-U)*6.);
                const double Low=Sand::facialMask(V*5.);
                const double Lid=Sand::facialMask((1.-.68*Shut-V)*2.74);
                uint8 Shade=uint8(255.*(.21+.79*Rim*(.65+.35*Low)*(.27+.73*Lid)));
                Corneas.Pigment.Emplace(Shade,Shade,Shade,255);
                return P;
            });
            const auto Iris=Source.Tex[Left?473:468];
            const double Scale=FMath::Abs(Source.Tex[Left?263:33].X-Source.Tex[Left?362:133].X)/E.width;
            for(bool Top:{false,true}){
                Lids.Sheet(7,Left,[&](double U,double V,FVector2D& Coord){
                    const double Line=E.line(U);
                    const double Border=Top?1.:0.;
                    const double Coverage=(Top?1.-V:V)*(.024+.976*Shut);
                    auto P=E.surface(U,Border+(Line-Border)*Coverage);
                    const auto Rim=E.surface(U,Border);
                    const double Sign=Top?1.:-1.;
                    // Sample skin beyond the palpebral margin. Both lids
                    // glide over the same curved shell as they close.
                    const double SkinZ=Rim.z+Sign*(.165+.412*(Top?V:1.-V));
                    Coord=FVector2D(Iris.X-(P.y-E.iris.y)*Scale,
                                   Iris.Y-(SkinZ-E.iris.z)*Scale*1.5);
                    P.x+=.039+.029*FMath::Sin(V*UE_DOUBLE_PI);
                    P.z+=Sign*(.09*(Top?V:1.-V)-.015);
                    return P;
                });
                // The upper lash line and lower wet rim follow the moving
                // edges. Both disappear at the tear duct and outer corner.
                Margin.Sheet(3,Left,[&](double U,double V,FVector2D& Coord){
                    const double Line=E.line(U),Border=Top?1.:0.;
                    auto P=E.surface(U,Border+(Line-Border)*(.024+.976*Shut));
                    const double Sign=Top?1.:-1.;
                    P.x+=.061+.013*FMath::Sin(UE_DOUBLE_PI*V);
                    P.z+=Sign*(-.014+(V-.14)*(Top?.066:.044)*FMath::Sin(UE_DOUBLE_PI*U));
                    Coord=FVector2D(U,V);
                    Margin.Pigment.Add(Top?FColor(4,2,1,3):FColor(50,16,9,27));
                    return P;
                });
            }
        }
        Corneas.Upload(Head,1,Eye);
        Lids.Upload(Head,2,Head->GetMaterial(0));
        if(!Head->GetProcMeshSection(3))Head->SetMaterial(3,LoadObject<UMaterialInterface>(nullptr,
            TEXT("/Game/BBAEBIUS/Generated/M_ArenaVertex.M_ArenaVertex")));
        Margin.Upload(Head,3,Head->GetMaterial(3));
    }
};
