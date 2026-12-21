#include "Audience.h"
#include "GraphicsProfile.h"
#include "GalleryDistance.h"
#include "GalleryCast.h"
#include "Engine/Texture2D.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"
#include "StaticMeshResources.h"

// The local studio cast contains animated, indexed bodies at three detail
// levels. Each LOD has its own vertex-animation texture and matching UV index.
struct FGalleryActors {
    using File=Sand::CrowdFile;
    using Wave=Sand::CrowdWave;
    UTexture2D* Applause=nullptr;
    UMaterialInstanceDynamic* Cloth[File::People][File::Levels]{};
    FColor Last[Wave::Sectors*Wave::Tiers]{};
    UInstancedStaticMeshComponent* Groups[File::People]{};
    UInstancedStaticMeshComponent* Distant[File::People]{};
    bool Active=false, Reduced=false;
    int Population=0,InFront=0;

    static UTexture2D* Pixels(int Width,int Height,EPixelFormat Format,TConstArrayView64<uint8> Data){
        auto* T=UTexture2D::CreateTransient(Width,Height,Format,NAME_None,Data);
        if(T){
            T->SRGB=false;T->NeverStream=true;T->Filter=TF_Nearest;
            T->AddressX=T->AddressY=TA_Clamp;
            T->UpdateResource();
        }
        return T;
    }
    static void Describe(FMeshDescription& Mesh,const File::Body& Body,FName Slot,bool Far=false){
        FStaticMeshAttributes Attributes(Mesh);
        Attributes.Register();
        auto UV=Attributes.GetVertexInstanceUVs();
        UV.SetNumChannels(5);
        auto P=Attributes.GetVertexPositions();
        auto N=Attributes.GetVertexInstanceNormals();
        auto T=Attributes.GetVertexInstanceTangents();
        auto Sign=Attributes.GetVertexInstanceBinormalSigns();
        auto Group=Mesh.CreatePolygonGroup();
        Attributes.GetPolygonGroupMaterialSlotNames()[Group]=Slot;
        Mesh.ReserveNewVertices(Body.points);
        Mesh.ReserveNewVertexInstances(Body.points);
        Mesh.ReserveNewTriangles(Body.indices/3);
        TArray<FVertexInstanceID> Keys;
        Keys.Reserve(Body.points);
        auto Add=[&](const File::Vertex& V,uint32 I){
            auto Id=Mesh.CreateVertex();
            P[Id]={V.position[0],V.position[1],V.position[2]};
            auto Corner=Mesh.CreateVertexInstance(Id);
            Keys.Add(Corner);
            FVector3f Normal(V.normal[0],V.normal[1],V.normal[2]);
            if(!Normal.Normalize())Normal=FVector3f::UpVector;
            const FVector3f Ref=FMath::Abs(Normal.Z)>.95f?FVector3f::RightVector:FVector3f::UpVector;
            N[Corner]=Normal;T[Corner]=(Ref^Normal).GetSafeNormal();Sign[Corner]=1;
            UV.Set(Corner,0,FVector2f(V.face[0],V.face[1]));
            UV.Set(Corner,1,FVector2f(float(I%File::Width),float(I/File::Width)));
            UV.Set(Corner,2,FVector2f(V.fabric[0],V.fabric[1]));
            UV.Set(Corner,3,FVector2f(V.dye[0]/255.f,V.dye[1]/255.f));
            UV.Set(Corner,4,FVector2f(V.dye[2]/255.f,V.dye[3]/255.f));
        };
        if(Far){
            const Sand::DistantSpectator ReducedBody(Body);
            for(auto& V:ReducedBody.points)Add(V.vertex,V.track);
            auto& Tri=Sand::DistantSpectator::indices;
            for(uint32 I=0;I<UE_ARRAY_COUNT(Tri);I+=3){
                FVertexInstanceID Face[]={Keys[Tri[I]],Keys[Tri[I+1]],Keys[Tri[I+2]]};
                Mesh.CreateTriangle(Group,Face);
            }
            return;
        }
        const Sand::GalleryCast::Dye ClothDye(Body);
        for(uint32 I=0;I<Body.points;++I)Add(ClothDye.vertex(Body,I),I);
        for(uint32 I=0;I<Body.indices;I+=3){
            FVertexInstanceID Face[]={Keys[Body.index(I)],Keys[Body.index(I+1)],Keys[Body.index(I+2)]};
            Mesh.CreateTriangle(Group,Face);
        }
    }
    UStaticMesh* Model(AActor* Stage,UMaterialInterface* Base,const File& Studio,int Actor){
        auto* Mesh=NewObject<UStaticMesh>(Stage);
        FMeshDescription Shapes[File::Levels];
        TArray<const FMeshDescription*> Descriptions;
        for(int L=0;L<File::Levels;++L){
            const auto& B=Studio.bodies[L][Actor];
            auto* Offsets=Pixels(File::Width,B.height(),PF_FloatRGBA,TConstArrayView64<uint8>(B.deltas,B.bytes()));
            if(!Offsets)return nullptr;
            auto* M=UMaterialInstanceDynamic::Create(Base,Stage);
            M->SetTextureParameterValue("Applause",Applause);
            M->SetTextureParameterValue("Offsets",Offsets);
            M->SetScalarParameterValue("Rows",float(B.rows));
            M->SetScalarParameterValue("Clips",float(File::Clips));
            Cloth[Actor][L]=M;
            const FName Slot(*FString::Printf(TEXT("Seats%d"),L));
            auto& Material=Mesh->GetStaticMaterials().Emplace_GetRef(M,Slot);
            // Runtime-built meshes do not run the editor's UV density pass.
            Material.UVChannelData=FMeshUVChannelInfo(82.f);
            Describe(Shapes[L],B,Slot);
            Descriptions.Add(&Shapes[L]);
        }
        UStaticMesh::FBuildMeshDescriptionsParams Options;
        Options.bCommitMeshDescription=false;Options.bFastBuild=true;Options.bMarkPackageDirty=false;
        if(!Mesh->BuildFromMeshDescriptions(Descriptions,Options))return nullptr;
        auto* Render=Mesh->GetRenderData();
        if(!Render||Render->LODResources.Num()!=File::Levels)return nullptr;
        // Binding a low-detail mesh to a high-detail motion atlas tears limbs.
        for(int L=0;L<File::Levels;++L){
            const auto& Sections=Render->LODResources[L].Sections;
            if(Sections.Num()!=1||Sections[0].MaterialIndex!=L)return nullptr;
        }
        Render->ScreenSize[0].Default=1;
        Render->ScreenSize[1].Default=.086f;
        Render->ScreenSize[2].Default=.029f;
        return Mesh;
    }
    UStaticMesh* BackRows(AActor* Stage,const File& Studio,int Actor){
        auto* Mesh=NewObject<UStaticMesh>(Stage);
        const FName Slot(TEXT("FarSeats"));
        constexpr int L=File::Levels-1;
        auto& Material=Mesh->GetStaticMaterials().Emplace_GetRef(Cloth[Actor][L],Slot);
        Material.UVChannelData=FMeshUVChannelInfo(82.f);
        FMeshDescription Shape;
        Describe(Shape,Studio.bodies[L][Actor],Slot,true);
        TArray<const FMeshDescription*> Descriptions{&Shape};
        UStaticMesh::FBuildMeshDescriptionsParams Options;
        Options.bCommitMeshDescription=false;Options.bFastBuild=true;Options.bMarkPackageDirty=false;
        return Mesh->BuildFromMeshDescriptions(Descriptions,Options)?Mesh:nullptr;
    }
    bool Build(AActor* Stage,bool Low){
        using namespace Sand;
        TArray<uint8> Data;
        File Studio{};
        if(!FFileHelper::LoadFileToArray(Data,*(FPaths::ProjectContentDir()/TEXT("Field/Crowd.bin")))||
           !Studio.parse(Data.GetData(),Data.Num()))return false;
        if(!FPackageName::DoesPackageExist(TEXT("/Game/BBAEBIUS/Generated/M_Audience")))return false;
        auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/BBAEBIUS/Generated/M_Audience.M_Audience"));
        if(!Base)return false;
        uint8 Zero[Sectors*Wave::Tiers*4]{};
        Applause=Pixels(Sectors,Wave::Tiers,PF_B8G8R8A8,TConstArrayView64<uint8>(Zero,sizeof(Zero)));
        if(!Applause)return false;
        auto Group=[&](UStaticMesh* Mesh,int Id){
            auto* Part=NewObject<UInstancedStaticMeshComponent>(Stage);
            Part->SetStaticMesh(Mesh);
            Part->SetMobility(EComponentMobility::Movable);
            Part->SetCanEverAffectNavigation(false);
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->SetCastShadow(false);Part->SetVisibleInRayTracing(false);
            Part->SetBoundsScale(1.55f);
            Part->SetNumCustomDataFloats(1);
            Part->InstancingRandomSeed=12583+Id*101;
            return Part;
        };
        for(int I=0;I<File::People;++I){
            auto* Mesh=Model(Stage,Base,Studio,I);
            if(!Mesh)return false;
            Groups[I]=Group(Mesh,I);
            if(auto* Far=BackRows(Stage,Studio,I))Distant[I]=Group(Far,I+File::People);
        }
        Populate(Low);
        for(auto* Part:Groups)Part->RegisterComponent();
        for(auto* Part:Distant)if(Part)Part->RegisterComponent();
        Active=true;
        return true;
    }
    void SetReduced(bool Low){
        if(!Active||Low==Reduced)return;
        for(auto* Part:Groups)Part->ClearInstances();
        for(auto* Part:Distant)if(Part)Part->ClearInstances();
        Populate(Low);
    }
    void Populate(bool Low){
        using namespace Sand;
        Reduced=Low;
        for(auto* Part:Groups)Part->SetLODDistanceScale(Low?.25f:1.f);
        Sand::GalleryCast CastPlan;
        Dice D;int Total=0;InFront=0;
        for(int Band=0;Band<3;++Band)for(int Sector=0;Sector<Sectors;++Sector){
            const auto& Plan=Cavea[Band];
            for(int Row=0;Row<Plan.rows;++Row)for(int Seat=0;Seat<Plan.seats;++Seat){
                if(passage(Band,Row,Seat)||D.roll()<.083f)continue;
                const double Angle=AudienceSeats::galleryAngle(Band,Sector,Row,Seat,D.roll()*.21);
                FVector Out(FMath::Cos(Angle),FMath::Sin(Angle),0);
                if(AudienceSeats::reserved(Band,Row,Angle))continue;
                const int Actor=CastPlan.next(Band,Sector,Row,Seat,D.roll());
                const auto Origin=Out*(Plan.distance(Row)+D.roll()*9.-4.5)+FVector(0,0,Plan.height(Row));
                const auto Face=(-Out).RotateAngleAxis(32*D.roll()-16,FVector::UpVector).Rotation();
                const double Size=.895+D.roll()*.177;
                const bool Far=Low&&Distant[Actor]&&!DisplayProfile::Foreground(Band,Sector,Row,Seat);
                auto* Group=Far?Distant[Actor]:Groups[Actor];
                InFront+=int(!Far);
                const auto Fit=Sand::GalleryCast::shape(Band,Sector,Row,Seat,float(Size));
                int Id=Group->AddInstance(FTransform(Face,Origin,FVector(Fit.x,Fit.y,Fit.z)));
                Group->SetCustomDataValue(Id,0,float(Sector*Wave::Tiers+AudienceSeats::tierFor(Band,Row)),false);
                ++Total;
            }
        }
        Population=Total;
        UE_LOG(LogTemp,Display,TEXT("GALLERY spectators=%d sectors=%d tiers=5 rows=42 bands=3 actors=6 lod=3 clips=4 foreground=%d"),Total,Sectors,InFront);
    }
    void React(float Seconds,const Sand::Spectacle& S,const Sand::Game& G){
        for(auto& Group:Cloth)for(auto* M:Group){
            M->SetScalarParameterValue("Seconds",Seconds);
            M->SetScalarParameterValue("Wetness",G.climate.water);
        }
        constexpr int Width=Wave::Sectors;
        FColor Current[Width*Wave::Tiers];
        const auto Byte=[](float Value){return uint8(255*Sand::cap(Value));};
        for(int Y=0;Y<Wave::Tiers;++Y)for(int X=0;X<Width;++X){
            const auto W=S.wave.at(X,Y).level;
            Current[Y*Width+X]=FColor(Byte(W[Wave::Cheer]),Byte(W[Wave::Boo]),
                Byte(W[Wave::Flowers]),Byte(W[Wave::Rise]));
        }
        // The render command owns its copy. Never overwrite a submitted grid.
        if(FMemory::Memcmp(Last,Current,sizeof(Current))==0)return;
        FMemory::Memcpy(Last,Current,sizeof(Current));
        auto* Region=new FUpdateTextureRegion2D(0,0,0,0,Width,Wave::Tiers);
        auto* Grid=new FColor[Width*Wave::Tiers];
        FMemory::Memcpy(Grid,Current,sizeof(Current));
        Applause->UpdateTextureRegions(0,1,Region,Width*sizeof(FColor),sizeof(FColor),reinterpret_cast<uint8*>(Grid),
            [](uint8* P,const FUpdateTextureRegion2D* R){delete[] reinterpret_cast<FColor*>(P);delete R;});
    }
};
