#include "FaceAnatomy.h"

// Per-actor mutable geometry. Portraits used by distant spectators keep
// their source geometry and never receive the duelists' animation.
struct FPortraitAct {
    struct FStrips {
        static constexpr int Width=45;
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
    TArray<FVector2D> SkinMap;
    TWeakObjectPtr<UProceduralMeshComponent> Owner;
    int Style=-1;

    void Play(UProceduralMeshComponent* Head,int Who,const Sand::FacePose& Act){
        if(Who<0||!Head||!Head->GetProcMeshSection(0))return;
        const auto& Source=FPortrait::For(Who);
        if(Owner.Get()!=Head||Style!=Who){
            Owner=Head;Style=Who;Weights.Reset();
        }
        using Sand::FacePoint;
        auto Read=[&](int I){
            const auto P=Source.Points[I];
            return FacePoint{P.X,P.Y,P.Z};
        };
        if(Weights.IsEmpty()){
            Fit.fit(Read);
            Weights.Reserve(Source.Points.Num());
            for(int I=0;I<Source.Points.Num();++I)Weights.Add(Fit.weights(Read(I),I));
            Current=Source.Points;
            // The atlas contains only the front projection. Wrap the
            // temple towards a second sample of its own cheek before the
            // first rear ring, instead of stretching the backdrop over it.
            SkinMap=Source.Tex;
            const double PerCm=(Source.Tex[454].X-Source.Tex[234].X)/
                (Source.Points[234].Y-Source.Points[454].Y);
            const double U0=Source.Tex[234].X+Source.Points[234].Y*PerCm;
            const double V0=Source.Tex[4].Y+Source.Points[4].Z*PerCm*1.5;
            const int FirstRing=507+(Source.Points.Num()-507)/13;
            for(int I=0;I<FirstRing;++I){
                const auto P=Source.Points[I];
                if(FMath::Abs(P.Y)<6.65||P.Z>9.||P.Z<-4.||P.X>7.25)continue;
                const double Mask=Sand::facialMask((7.25-P.X)/3.9)*
                    Sand::facialMask((FMath::Abs(P.Y)-6.65)*1.85);
                const double Width=FMath::Min(FMath::Abs(P.Y),5.1+.278*P.X+
                    1.31*Sand::facialMask((P.Z-2.8)/1.4));
                const FVector2D SideUV(U0-FMath::Sign(P.Y)*PerCm*Width,V0-P.Z*PerCm*1.5);
                SkinMap[I]=FMath::Lerp(SkinMap[I],SideUV,Mask);
            }
        }
        for(int I=0;I<Current.Num();++I){
            auto P=Weights[I].drive(Read(I),Act);
            Current[I]=FVector(P.x,P.y,P.z);
        }
        Head->UpdateMeshSection(0,Current,Source.Normals,SkinMap,TArray<FColor>(),TArray<FProcMeshTangent>());
        Corneas.Begin();Lids.Begin();Margin.Begin();
        for(bool Left:{false,true}){
            const auto& E=Fit.eyes[Left?1:0];
            const double Rest=.195+.08*Act.crease;
            const double Shut=Rest+(1.-Rest)*(Left?Act.blinkL:Act.blinkR);
            // Landmark irises contain the gaze of the painted sitter. Recentre
            // at rest, then track the game target with both eyes together.
            const auto Axis=E.surface(.495,.548);
            Corneas.Sheet(23,Left,[&](double U,double V,FVector2D& Coord){
                auto P=E.surface(U,V);
                Coord=FVector2D(U,V);
                const double Rim=Sand::facialMask(U*7.)*Sand::facialMask((1.-U)*6.);
                const double Low=Sand::facialMask(V*6.);
                const double Lid=Sand::facialMask((1.-.68*Shut-V)*2.2);
                const float Light=.17f+.83f*Rim*(.54+.46*Low)*(.18+.82*Lid);
                const double X=P.y-Axis.y-.43*Act.pupilRight+.014*E.side;
                const double Z=P.z-Axis.z-.26*Act.pupilUp;
                const double Radius=FMath::Sqrt(X*X+Z*Z);
                const double IrisRadius=Radius/.651;
                const float Fibre=.79f+.21f*FMath::Sin(37.*FMath::Atan2(Z,X)+IrisRadius*3.);
                const float Ring=Sand::facialMask((1.-IrisRadius)*6.);
                const float Core=Sand::facialMask((IrisRadius-.39)*11.);
                const float White=Sand::facialMask((IrisRadius-1.)*9.);
                const FLinearColor Brown(.074f,.036f,.014f);
                const FLinearColor IrisColour=Brown*(Fibre*Ring*Core)+FLinearColor(.006f,.004f,.003f);
                const FLinearColor Sclera(.161f,.123f,.095f);
                auto Colour=(IrisColour*(1.f-White)+Sclera*White)*Light;
                // A small, soft reflection of the high opening. It is
                // anchored to the globe, independent of eye direction.
                const double DX=(P.y-Axis.y+.18)/.067;
                const double DZ=(P.z-Axis.z-.151)/.051;
                const float Glint=.66f*Light*FMath::Exp(-(DX*DX+DZ*DZ));
                Colour+=FLinearColor(.77f,.82f,.85f)*Glint;
                Colour.A=.24f;
                Corneas.Pigment.Add(Colour.ToFColor(false));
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
                    P.x+=.043+.027*FMath::Sin(V*UE_DOUBLE_PI);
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
        // Slot 1 belongs to the moving throat. Use the shipped vertex
        // material for the eyes and the matching portrait atlas on both lids.
        if(!Head->GetProcMeshSection(2))Head->SetMaterial(2,LoadObject<UMaterialInterface>(nullptr,
            TEXT("/Game/BBAEBIUS/Generated/M_ArenaVertex.M_ArenaVertex")));
        Corneas.Upload(Head,2,Head->GetMaterial(2));
        Lids.Upload(Head,3,Head->GetMaterial(0));
        Margin.Upload(Head,4,Head->GetMaterial(2));
    }
};

struct FFighterFace {
    TWeakObjectPtr<USkeletalMeshComponent> Model;
    FPortraitAct Portrait;
    Sand::FacePerformance Performance;
    unsigned Bout=0,Contact=0;
    float Shock=0,Enunciation=0;
    bool Alive=true;

    void Drive(FPerformer& Actor,const Sand::Fighter& F,const Sand::Fighter& Other,
               const Sand::Game& G,float Dt,float Speech,bool Talking,bool Frontispiece=false){
        if(!Actor.Skin||!Actor.Skin->IsVisible()||F.headLost||Dt<=0)return;
        const bool AliveNow=F.hp>0||Talking||Frontispiece;
        if(Model.Get()!=Actor.Skin||Bout!=G.boutId||(!Alive&&AliveNow)){
            Model=Actor.Skin;
            Bout=G.boutId;
            Performance.reset(Actor.Style<0?0u:unsigned(Actor.Style+1));
            Shock=Enunciation=0;
            Contact=F.touchSerial;
        }
        Alive=AliveNow;
        Sand::FaceInput Input;
        if(!Alive)Input.state=Sand::FaceState::Unconscious;
        if(!Frontispiece){
            if(F.touchSerial!=Contact){
                Contact=F.touchSerial;
                if(F.hitAge<.15f)Shock=1;
            }
            Input.effort=Sand::cap((95.f-F.breath)/70.f);
            Input.airHunger=Sand::cap((55.f-F.breath)/48.f);
            Input.cold=Sand::cap((68.f-F.warmth)/45.f);
            Input.windup=Sand::cap(F.charging*1.8f+(F.swing>0?.72f:0.f));
            Input.parry=Sand::cap(F.parry*8.f);
            Input.impact=Shock;
            const FVector Target=WorldPoint(Other.p)+FVector(0,0,Other.mounted?219:146);
            const FTransform Head=Actor.Skin->GetSocketTransform(TEXT("head"));
            const FVector Local=Head.InverseTransformPositionNoScale(Target).GetSafeNormal();
            const float Wound=Sand::cap(Shock*2.7f)*(F.lastZone!=Sand::Head?
                Sand::cap((1.f-Shock)*2.85f):0);
            Input.lookRight=FMath::Clamp(float(Local.Y)*1.06f,-.81f,.81f)*(1-Wound)+
                (F.lastSide==1?.68f:-.68f)*Wound;
            Input.lookUp=FMath::Clamp(float(Local.Z)*1.4f,-.64f,.66f)*(1-Wound)-Wound;
            Shock*=FMath::Exp(-1.79f*Dt);
        }
        auto Face=Performance.update(Dt,Input);
        // Follow the recorded line, including its actual pauses. No audio
        // sampling through the output device and no RNG in the combat model.
        Enunciation+=((Talking?Speech:0)-Enunciation)*(1-FMath::Exp(-31.f*Dt));
        Face.jawOpen=Sand::cap(Face.jawOpen+.78f*Enunciation);
        if(Actor.CastHead){
            if(Actor.CastHead->IsVisible())Portrait.Play(Actor.CastHead,Actor.Style,Face);
        }else if(Actor.Style==-1){
            Actor.Skin->SetMorphTarget(TEXT("BlinkL"),Face.blinkL);
            Actor.Skin->SetMorphTarget(TEXT("BlinkR"),Face.blinkR);
            Actor.Skin->SetMorphTarget(TEXT("ActCrease"),Face.crease);
            Actor.Skin->SetMorphTarget(TEXT("JawOpen"),Face.jawOpen);
            Actor.Skin->SetMorphTarget(TEXT("ActCheek"),Face.cheek);
            Actor.Skin->SetMorphTarget(TEXT("ActNose"),Face.nose);
        }
    }
};
