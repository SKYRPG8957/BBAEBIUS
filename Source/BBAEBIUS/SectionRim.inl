// Close the skinned cut by tracing the same bind-space plane as M_SectionSkin.
// Intersect each shared edge before applying its *two* sets of skin weights.
// We only do this on separation. The attached backing then follows the joint,
// the other half follows its own rigid body, even after a pole releases it.
struct FSectionRim {
    struct FSegment {FVector A,B;bool Cloth;};
    TArray<FSegment> Lines;
    using Plane=Sand::CutPlane;

    // Mirrors Scripts/BuildSections.py. A forearm crossing the abdomen in
    // the live pose must not contribute a single triangle to a waist cut.
    static bool Local(const FVector& Point,int Id,bool Cloth){
        const double Z=Point.Z;
        auto Ramp=[&](double A,double B){return FMath::Clamp((Z-A)/(B-A),0.,1.);};
        auto Smooth=[&](double A,double B){double U=Ramp(A,B);return U*U*(3.-2.*U);};
        const double Border=26.1-5.1*Ramp(100,124)+6*Ramp(126,138)
            +FMath::Clamp(Point.X*.28,-1.25,1.7)*Smooth(101,114)*(1-Smooth(120,130));
        bool Arm=!Cloth&&Z>56&&Z<144&&FMath::Abs(Point.Y)>Border;
        if(Id==Plane::Waist)return !Arm;
        if(!Arm&&Z>=94)return false;
        return Id==(Arm?0:2)+(Point.Y<0?0:1);
    }

    void Trace(USkeletalMeshComponent* Skin,int Id,FVector At,FVector Direction,
               FVector Live,double Width){
        FSkinImpact::FView View;
        if(!View.Open(Skin,true))return;
        const auto Slots=Skin->GetMaterialSlotNames();
        const auto* Indices=View.LOD->MultiSizeIndexContainer.GetIndexBuffer();
        const double Limit=FMath::Max(9.,Width*2.3+3.);
        for(int L=0;L<View.LOD->RenderSections.Num();++L){
            const auto& S=View.LOD->RenderSections[L];
            if(S.bDisabled||!Slots.IsValidIndex(S.MaterialIndex)||!Skin->IsMaterialSectionShown(S.MaterialIndex,0)||
               S.BaseIndex>uint32(Indices->Num())||S.NumTriangles>(uint32(Indices->Num())-S.BaseIndex)/3)continue;
            const FName Slot=Slots[S.MaterialIndex];
            const bool Cloth=Slot==TEXT("Shorts")||Slot==TEXT("Sash")||Slot==TEXT("Weave");
            if(!Cloth&&Slot!=TEXT("Skin")&&Slot!=TEXT("Nails"))continue;
            if(Cloth&&Id<Plane::LeftLeg)continue;
            for(uint32 I=S.BaseIndex;I<S.BaseIndex+3*S.NumTriangles;I+=3){
                const uint32 Ix[]={Indices->Get(I),Indices->Get(I+1),Indices->Get(I+2)};
                if(FMath::Max3(Ix[0],Ix[1],Ix[2])>=View.LOD->GetNumVertices())continue;
                FVector Rest[3];double D[3];
                for(int K=0;K<3;++K){
                    Rest[K]=FVector(View.Bind(Ix[K]));
                    D[K]=(Rest[K]-At)|Direction;
                }
                if((D[0]>=0)==(D[1]>=0)&&(D[1]>=0)==(D[2]>=0))continue;
                int E=0;
                for(;E<3;++E)if((D[E]>=0)!=(D[(E+1)%3]>=0)&&(D[E]>=0)!=(D[(E+2)%3]>=0))break;
                if(E==3)continue;
                const int Y=(E+1)%3,Z=(E+2)%3;
                const double U=D[E]/(D[E]-D[Y]),V=D[E]/(D[E]-D[Z]);
                const FVector A=FMath::Lerp(Rest[E],Rest[Y],U);
                const FVector B=FMath::Lerp(Rest[E],Rest[Z],V);
                if(!Local((A+B)*.5,Id,Cloth)||FVector::DistSquared(A,B)<1.e-8)continue;
                FVector P[3];bool Valid=true;
                for(int K=0;K<3;++K){
                    FMatrix44f M;
                    if(!View.Matrix(L,Ix[K],M)){Valid=false;break;}
                    P[K]=View.World(M,View.Bind(Ix[K]));
                }
                if(!Valid)continue;
                auto X=FMath::Lerp(P[E],P[Y],U),W=FMath::Lerp(P[E],P[Z],V);
                if(X.ContainsNaN()||W.ContainsNaN()||FVector::DistSquared(X,Live)>Limit*Limit||
                    FVector::DistSquared(W,Live)>Limit*Limit)continue;
                Lines.Add({X,W,Cloth});
            }
        }
    }

    UProceduralMeshComponent* Seal(USceneComponent* Parent,FName Joint,const FTransform& Space,
                                   FVector Center,FVector Axis,UMaterialInterface* Mat)const{
        if(!Mat||Lines.Num()<3)return nullptr;
        auto* Patch=NewObject<UProceduralMeshComponent>(Parent->GetOwner());
        Patch->SetupAttachment(Parent,Joint);
        Patch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Patch->SetCanEverAffectNavigation(false);
        Patch->CastShadow=false;
        TArray<FVector> Points,Normals;
        TArray<int32> Faces;
        TArray<FColor> Colors;
        const auto Put=[&](FVector P,FVector N,FColor C){
            Points.Add(Space.InverseTransformPosition(P));
            Normals.Add(Space.InverseTransformVectorNoScale(N).GetSafeNormal());
            Colors.Add(FLinearColor::FromSRGBColor(C).ToFColor(false));
        };
        auto Tri=[&](FVector A,FVector B,FVector C,FVector N,FColor Ink){
            const int I=Points.Num();
            Put(A,N,Ink);Put(B,N,Ink);Put(C,N,Ink);
            // The two halves use opposite normals and can be seen almost
            // edge-on. Also seal the back of the rim on one-sided materials.
            Faces.Add(I);Faces.Add(I+1);Faces.Add(I+2);
            Faces.Add(I);Faces.Add(I+2);Faces.Add(I+1);
        };
        for(const auto& S:Lines){
            const auto RA=(S.A-Center).GetSafeNormal(),RB=(S.B-Center).GetSafeNormal();
            auto A=S.A+.14*RA,B=S.B+.14*RB;
            const auto Wall=(RA+RB).GetSafeNormal();
            // Recess below the existing patterned cap to preserve the
            // cross section. The short return stops grazing light leaks.
            const auto Tint=S.Cloth?FColor(63,24,13):FColor(100,11,16);
            Tri(Center-Axis*.56,A,B,Axis,Tint);
            const auto U=A-.94*Axis-.23*RA,V=B-.94*Axis-.23*RB;
            Tri(A,B,U,Wall,Tint);Tri(B,V,U,Wall,Tint);
        }
        Patch->CreateMeshSection(0,Points,Faces,Normals,{},Colors,{},false);
        Patch->SetMaterial(0,Mat);
        Patch->RegisterComponent();
        return Patch;
    }

    static void Edge(UProceduralMeshComponent* Gear,int Index){
        if(!Gear||Index<0)return;
        const auto* Src=Gear->GetProcMeshSection(Index);
        if(!Src||!Src->ProcVertexBuffer.Num())return;
        auto Section=*Src;
        const auto Color=FLinearColor::FromSRGBColor(FColor(102,55,33)).ToFColor(false);
        for(auto& Point:Section.ProcVertexBuffer)Point.Color=Color;
        Gear->SetProcMeshSection(Index,Section);
    }
};
