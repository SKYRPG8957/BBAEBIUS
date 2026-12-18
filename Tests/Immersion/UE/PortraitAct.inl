#include "FaceAnatomy.h"

// Per-actor mutable geometry. Portraits used by distant spectators keep
// their source geometry and never receive the duelists' animation.
struct FPortraitAct {
    struct FStrips {
        static constexpr int Width=25;
        TArray<FVector> Positions,Normals;
        TArray<FVector2D> UV,Chart;
        TArray<int32> Triangles;
        bool BuildTopology=false;
        void Begin(){
            BuildTopology=Triangles.IsEmpty();
            Positions.Reset();Normals.Reset();UV.Reset();Chart.Reset();
        }
        template<class Sample> void Sheet(int Rows,bool Left,Sample Vertex){
            const int Base=Positions.Num();
            for(int J=0;J<Rows;++J)for(int I=0;I<Width;++I){
                const double U=double(I)/(Width-1),V=double(J)/(Rows-1);
                FVector2D Coord;
                auto P=Vertex(U,V,Coord);
                Positions.Emplace(P.x,P.y,P.z);
                UV.Add(Coord);
                // The face material uses the sign of UV1.x to choose its eye chart.
                Chart.Emplace(Left?.03:-.03,0.);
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
                Head->CreateMeshSection(Id,Positions,Triangles,Normals,UV,Chart,TArray<FVector2D>(),TArray<FVector2D>(),TArray<FColor>(),TArray<FProcMeshTangent>(),false);
            }else Head->UpdateMeshSection(Id,Positions,Normals,UV,Chart,TArray<FVector2D>(),TArray<FVector2D>(),TArray<FColor>(),TArray<FProcMeshTangent>());
        }
    } Corneas,Lids;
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
            const int Index=Body->GetMaterialIndex(TEXT("Eye"));
            if(Index!=INDEX_NONE){
                // Each combatant owns one eye surface on its skeletal mesh.
                // UE disallows using a dynamic instance as the parent of another.
                auto* Surface=Body->GetMaterial(Index);
                Eye=Cast<UMaterialInstanceDynamic>(Surface);
                if(!Eye&&Surface)Eye=UMaterialInstanceDynamic::Create(Surface,Head);
            }
            Current=Source.Points;
        }
        for(int I=0;I<Current.Num();++I){
            auto P=Weights[I].drive(Read(I),Act);
            Current[I]=FVector(P.x,P.y,P.z);
        }
        Head->UpdateMeshSection(0,Current,Source.Normals,Source.Tex,TArray<FColor>(),TArray<FProcMeshTangent>());
        if(!Eye)return;
        Eye->SetVectorParameterValue(TEXT("EyeLine"),Gaze);
        Corneas.Begin();Lids.Begin();
        for(bool Left:{false,true}){
            const auto& E=Fit.eyes[Left?1:0];
            const double Shut=Left?Act.blinkL:Act.blinkR;
            Corneas.Sheet(11,Left,[&](double U,double V,FVector2D& Coord){
                auto P=E.surface(U,V);
                // Project into optical coordinates before applying each chart's
                // rotation and scale. Keep the tear ducts on the calibrated cap.
                double X=FMath::Clamp((E.iris.y-P.y)*58./E.width,-30.,30.);
                double Y=FMath::Clamp((E.iris.z-P.z)*58./E.width,-13.,13.);
                const auto Origin=Left?FVector2D(0.263143547350,0.567892380182):FVector2D(0.049371919344,0.441208714537);
                const auto Right=Left?FVector2D(0.001408292803,-0.000000139810):FVector2D(0.000010217204,-0.001361919582);
                const auto Down=Left?FVector2D(0.000004101484,0.001307820719):FVector2D(-0.001317876872,0.000016777943);
                Coord=Origin+Right*X+Down*Y;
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
            }
        }
        Corneas.Upload(Head,1,Eye);
        Lids.Upload(Head,2,Head->GetMaterial(0));
    }
};
