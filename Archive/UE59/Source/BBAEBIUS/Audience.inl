// Render the cavea with true 3D bodies. Each figure has one body per LOD,
// poses for seated anticipation, celebration, protest and standing, plus an
// independent tempo and wardrobe. The crowd never enters the collision world.
#include "Engine/Texture2D.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"
#include "StaticMeshResources.h"
#include "Lookout.inl"

struct FAudience {
    static constexpr int Profiles=12,Levels=4,Frames=24,Clips=6,Width=1024;
    struct FVertex {
        FVector3f Pos,Normal;
        FVector2f Face,Weave;
        uint8 R,G,B,A,Torso,Neck,Eyelid,Reserve;
    };
    struct FSeats {
        TArray<FTransform> Transforms;
        TArray<uint8> Rank;
        TArray<int32> SeatId;
        TArray<FVector2f> Dye;
    };
    FGalleryLook Look;
    TArray<UMaterialInstanceDynamic*> Surface;
    TArray<UInstancedStaticMeshComponent*> Sections;
    uint32 Pending()const{
        uint32 Count=0;
        for(const auto* Section:Sections){
            if(Section->IsPSOPrecaching()||!Section->GetSceneProxy())++Count;
        }
        return Count;
    }
    using Wave=Sand::CrowdWave;
    UTexture2D* Applause=nullptr;
    float Last[Wave::Tiers][Wave::Sectors][Wave::KindCount]={};
    void ReactCells(const Wave& Crowd){
        if(!Applause)return;
        bool Dirty=false;
        for(int Y=0;Y<Wave::Tiers;++Y){
            for(int X=0;X<Wave::Sectors;++X){
                auto Cell=Crowd.at(X,Y);
                for(int K=0;K<Wave::KindCount;++K){
                    if(Last[Y][X][K]!=Cell.level[K])Dirty=true;
                    Last[Y][X][K]=Cell.level[K];
                }
            }
        }
        if(!Dirty)return;
        // One small upload shared by every LOD and profile. The render
        // thread owns this copy until the texture update has been consumed.
        static const FUpdateTextureRegion2D Region(0,0,0,0,Wave::Sectors,Wave::Tiers);
        auto* Copy=static_cast<uint8*>(FMemory::Malloc(sizeof(Last)));
        FMemory::Memcpy(Copy,Last,sizeof(Last));
        Applause->UpdateTextureRegions(0,1,&Region,sizeof(Last[0]),sizeof(Last[0][0]),Copy,
            [](uint8* P,const FUpdateTextureRegion2D*){FMemory::Free(P);});
    }
    // The main podium and knights share the lower belt. Each belt has
    // distinct aisles and a promenade. The last four rows are timber seats.
    static int Class(int Tier,int Row){
        return Tier==0?(Row<4?0:1):Tier==1?2:Row<12?3:4;
    }
    bool Place(FSeats* Seats){
        using namespace Roman;
        FRandomStream Random(81002);
        const Sand::AudienceWardrobe Wardrobe(8617);
        int32 ByClass[5]={},Total=0;
        for(int Bay=0;Bay<Bays;++Bay){
            const FVector Out=Axis(Step*Bay);
            const FVector Right=FVector::UpVector^Out;
            float Vacancy=Random.FRandRange(.027f,.205f);
            if(Bay%31==6)Vacancy+=.23f;
            for(int Tier=0;Tier<3;++Tier){
                const FTier& Belt=Tiers[Tier];
                for(int Row=0;Row<Belt.Rows;++Row){
                    int Group=Class(Tier,Row);
                    double Distance=Belt.At(Row);
                    double Length=2*Distance*FMath::Tan(Step*.5);
                    int Num=FMath::FloorToInt(Length/Belt.Pitch(Row));
                    double Pitch=Length/Num;
                    int Shadow=Tier==0&&Row<5?0:1;
                    int Shift=Random.RandRange(0,Profiles-1);
                    constexpr int Strides[]={1,5,7,11};
                    int Stride=Strides[Random.RandRange(0,3)];
                    double H=Belt.Height+Row*Belt.Rise;
                    for(int Seat=0;Seat<Num;++Seat){
                        double Y=Pitch*(Seat+.5)-Length*.5+Random.FRandRange(-4.f,4.f);
                        if(Bay%6==2&&FMath::Abs(Y)<121.)continue;
                        if(Random.FRand()<Vacancy)continue;
                        int Model=(Seat*Stride+Shift)%Profiles;
                        auto& Set=Seats[Shadow*Profiles+Model];
                        auto Foot=Out*(Distance+Random.FRandRange(-3.f,3.f))+Right*Y+FVector(0,0,H);
                        FVector Facing=(-Foot).GetSafeNormal2D();
                        auto Yaw=Facing.Rotation();
                        Yaw.Yaw+=Random.FRandRange(-12.f,12.f);
                        double Fat=Random.FRandRange(.878f,1.056f);
                        double Size=Random.FRandRange(.93f,1.058f);
                        Set.Transforms.Emplace(Yaw,Foot,FVector(Fat*Size,Fat*Size,Size));
                        int Sector=Sand::Spectacle::sector({float(Foot.X),float(Foot.Y),0});
                        Set.Rank.Add(uint8(Group+Sector*Wave::Tiers));
                        Set.SeatId.Add(Look.Seat(Foot,Yaw.Vector(),Size));
                        const int RowId=Row+(Tier==0?0:Tier==1?12:26);
                        const auto Garment=Wardrobe.make(RowId,0,Bay*Num+Seat);
                        Set.Dye.Emplace(float(Garment.dye+Garment.trim*16),
                                       float(Garment.tunic+8*Garment.shade+128*Garment.shawl));
                        ++ByClass[Group];++Total;
                    }
                }
            }
        }
        UE_LOG(LogTemp,Display,TEXT("GALLERY spectators=%d sectors=22 classes=5 rows=42 distribution=%d,%d,%d,%d,%d"),
            Total,ByClass[0],ByClass[1],ByClass[2],ByClass[3],ByClass[4]);
        for(int N:ByClass)if(N<=0)return false;
        return true;
    }
    inline static const FName SlotName=FName(TEXT("Spectator"));
    static void Write(FMeshDescription& Desc,const TArray<FVertex>& Vertices,
                      const TArray<uint32>& Indices,uint32 First){
        FStaticMeshAttributes Attributes(Desc);
        Attributes.Register();
        auto Positions=Attributes.GetVertexPositions();
        auto Normals=Attributes.GetVertexInstanceNormals();
        auto Tangents=Attributes.GetVertexInstanceTangents();
        auto Signs=Attributes.GetVertexInstanceBinormalSigns();
        auto Colors=Attributes.GetVertexInstanceColors();
        auto UVs=Attributes.GetVertexInstanceUVs();
        UVs.SetNumChannels(8);
        Desc.ReserveNewVertices(Vertices.Num());
        Desc.ReserveNewVertexInstances(Vertices.Num());
        Desc.ReserveNewTriangles(Indices.Num()/3);
        FPolygonGroupID Section=Desc.CreatePolygonGroup();
        Attributes.GetPolygonGroupMaterialSlotNames()[Section]=SlotName;
        TArray<FVertexInstanceID> Instances;
        Instances.Reserve(Vertices.Num());
        for(int K=0;K<Vertices.Num();++K){
            const auto& In=Vertices[K];
            FVertexID V=Desc.CreateVertex();
            Positions[V]=In.Pos;
            const FVertexInstanceID Inst=Desc.CreateVertexInstance(V);
            Instances.Add(Inst);
            Normals[Inst]=In.Normal;
            FVector3f X=FMath::Abs(In.Normal.Z)>.93f?FVector3f(1,0,0):FVector3f(0,0,1);
            Tangents[Inst]=(X^In.Normal).GetSafeNormal();
            Signs[Inst]=1.f;
            Colors[Inst]=FVector4f(In.R/255.f,In.G/255.f,In.B/255.f,1);
            UVs.Set(Inst,0,In.Face);
            UVs.Set(Inst,1,FVector2f(float((First+K)%Width),float((First+K)/Width)));
            UVs.Set(Inst,2,In.Weave);
            UVs.Set(Inst,3,FVector2f(In.R/255.f,In.G/255.f));
            UVs.Set(Inst,4,FVector2f(In.B/255.f,In.A/255.f));
            UVs.Set(Inst,5,FVector2f(In.Pos.X,In.Pos.Y));
            UVs.Set(Inst,6,FVector2f(In.Pos.Z,In.Torso/255.f));
            UVs.Set(Inst,7,FVector2f(In.Neck/255.f,In.Eyelid/255.f));
        }
        for(int I=0;I<Indices.Num();I+=3){
            FVertexInstanceID Tri[]={Instances[Indices[I]],Instances[Indices[I+1]],Instances[Indices[I+2]]};
            Desc.CreateTriangle(Section,Tri);
        }
    }
    static UStaticMesh* Create(AActor* Stage,UMaterialInstanceDynamic* Fabric,
                               TArray<const FMeshDescription*>& Models){
        auto* Model=NewObject<UStaticMesh>(Stage,NAME_None,RF_Transient);
        FStaticMaterial Slot(Fabric,SlotName);
        Slot.UVChannelData=FMeshUVChannelInfo(83.f);
        Model->GetStaticMaterials().Add(Slot);
        UStaticMesh::FBuildMeshDescriptionsParams Params;
        Params.bFastBuild=true;
        Params.bAllowCpuAccess=false;
        Params.bCommitMeshDescription=false;
        Params.bMarkPackageDirty=false;
        if(!Model->BuildFromMeshDescriptions(Models,Params))return nullptr;
        constexpr float Screen[Levels]={1.f,.155f,.047f,.018f};
        for(int I=0;I<Levels;++I){
            Model->GetRenderData()->ScreenSize[I].Default=Screen[I];
        }
        // Cover hands above the head and seated bodies behind the baseline.
        Model->SetPositiveBoundsExtension(FVector(45,33,54));
        Model->SetNegativeBoundsExtension(FVector(54,33,3));
        return Model;
    }

    bool ReadBody(FMemoryReader& Input,FMeshDescription& Desc,uint32& First){
        uint32 Count,Num;
        if(Input.TotalSize()-Input.Tell()<8)return false;
        Input<<Count<<Num;
        if(Count<16||Count>24576||Num%3||Num<3||Num>192000)return false;
        if(Input.TotalSize()-Input.Tell()<int64(Count*sizeof(FVertex)+Num*sizeof(uint32)))return false;
        TArray<FVertex> Vertices;
        TArray<uint32> Indices;
        Vertices.SetNumUninitialized(Count);
        Indices.SetNumUninitialized(Num);
        Input.Serialize(Vertices.GetData(),Count*sizeof(FVertex));
        Input.Serialize(Indices.GetData(),Num*sizeof(uint32));
        for(uint32 J:Indices)if(J>=Count)return false;
        for(const auto& V:Vertices){
            if(V.Pos.ContainsNaN()||V.Normal.ContainsNaN()||V.Pos.SizeSquared()>1.e6f)return false;
        }
        Write(Desc,Vertices,Indices,First);
        First+=Count;
        return true;
    }

    void AddSeats(AActor* Stage,UStaticMesh* Model,UMaterialInstanceDynamic* Material,
                  const FSeats& Seats,int I){
        auto* Block=NewObject<UInstancedStaticMeshComponent>(Stage);
        Block->SetMobility(EComponentMobility::Static);
        Block->SetStaticMesh(Model);
        Block->SetMaterial(0,Material);
        Block->SetCanEverAffectNavigation(false);
        Block->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Block->SetCastShadow(I<Profiles);
        Block->SetBoundsScale(1.08f);
        Block->InstancingRandomSeed=1481+I*149;
        Block->SetNumCustomDataFloats(5);
        Block->AddInstances(Seats.Transforms,false,true,false);
        for(int32 K=0;K<Seats.Rank.Num();++K){
            Block->SetCustomDataValue(K,0,Seats.Rank[K]);
            Block->SetCustomDataValue(K,1,float(Seats.SeatId[K]%FGalleryLook::Width));
            Block->SetCustomDataValue(K,2,float(Seats.SeatId[K]/FGalleryLook::Width));
            Block->SetCustomDataValue(K,3,Seats.Dye[K].X);
            Block->SetCustomDataValue(K,4,Seats.Dye[K].Y);
        }
        Block->RegisterComponent();
        Sections.Add(Block);
    }

    bool Read(AActor* Stage){
        static_assert(sizeof(FVertex)==48);
        auto* Fabric=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/BBAEBIUS/Generated/M_Audience.M_Audience"));
        if(!Fabric)return false;
        TArray<uint8> Data;
        if(!FFileHelper::LoadFileToArray(Data,*(FPaths::ProjectContentDir()/TEXT("Field/Citizens.bin")))||Data.Num()<12)return false;
        FMemoryReader Input(Data,true);
        uint32 Code;
        uint16 Shapes,Lods,Actions,Steps;
        Input<<Code<<Shapes<<Lods<<Actions<<Steps;
        if(Code!=0x34574342u||Shapes!=Profiles||Lods!=Levels||Steps!=Frames||Actions!=Clips)return false;
        FSeats Groups[Profiles*2];
        if(!Place(Groups)||!Look.Build())return false;
        static_assert(Wave::KindCount==4);
        Applause=UTexture2D::CreateTransient(Wave::Sectors,Wave::Tiers,PF_A32B32G32R32F,NAME_None,
            TConstArrayView64<uint8>(reinterpret_cast<uint8*>(Last),sizeof(Last)));
        if(!Applause)return false;
        Applause->SRGB=false;
        Applause->NeverStream=true;
        Applause->Filter=TF_Nearest;
        Applause->UpdateResource();
        for(int I=0;I<Profiles;++I){
            ANSICHAR HairName[17]={};
            uint32 Rows,First=0;
            if(Input.TotalSize()-Input.Tell()<52)return false;
            Input.Serialize(HairName,16);
            Input<<Rows;
            float Lids[8];
            Input.Serialize(Lids,sizeof(Lids));
            for(float V:Lids)if(!FMath::IsFinite(V)||V<=0||V>1.f)return false;
            if(!Rows||Rows>32)return false;
            for(int J=0;HairName[J];++J){
                const auto C=HairName[J];
                if(!(C>='a'&&C<='z')&&!(C>='0'&&C<='9'))return false;
            }
            const FString Scalp=ANSI_TO_TCHAR(HairName);
            const FString AssetPath=TEXT("/Game/BBAEBIUS/Generated/CrowdHair/")+Scalp+TEXT(".")+Scalp;
            auto* Hair=LoadObject<UTexture2D>(nullptr,*AssetPath);
            if(!Hair)return false;
            FMeshDescription Desc[Levels];
            TArray<const FMeshDescription*> LODs;
            for(int L=0;L<Levels;++L){
                if(!ReadBody(Input,Desc[L],First))return false;
                LODs.Add(&Desc[L]);
            }
            if((First+2+Width-1)/Width!=Rows)return false;
            int64 Size=Width*Rows*Frames*Clips*8;
            if(Input.TotalSize()-Input.Tell()<Size)return false;
            TConstArrayView64<uint8> Bytes(Data.GetData()+Input.Tell(),Size);
            auto* Poses=UTexture2D::CreateTransient(Width,Rows*Frames*Clips,PF_FloatRGBA,NAME_None,Bytes);
            if(!Poses)return false;
            Input.Seek(Input.Tell()+Size);
            Poses->SRGB=false;
            Poses->NeverStream=true;
            Poses->Filter=TF_Nearest;
            Poses->UpdateResource();
            auto* Material=UMaterialInstanceDynamic::Create(Fabric,Stage);
            Material->SetTextureParameterValue("Offsets",Poses);
            Material->SetTextureParameterValue("Applause",Applause);
            Material->SetTextureParameterValue("Sightlines",Look.Table);
            Material->SetVectorParameterValue("LidA",FLinearColor(Lids[0],Lids[1],Lids[2],Lids[3]));
            Material->SetVectorParameterValue("LidB",FLinearColor(Lids[4],Lids[5],Lids[6],Lids[7]));
            Material->SetTextureParameterValue("Scalp",Hair);
            Material->SetScalarParameterValue("Rows",float(Rows));
            Material->SetScalarParameterValue("Clips",float(Clips));
            Material->SetScalarParameterValue("Clap",I%3==0?1.f:0.f);
            Surface.Add(Material);
            auto* Model=Create(Stage,Material,LODs);
            if(!Model)return false;
            AddSeats(Stage,Model,Material,Groups[I],I);
            AddSeats(Stage,Model,Material,Groups[I+Profiles],I+Profiles);
        }
        return !Input.IsError()&&Input.Tell()==Input.TotalSize();
    }
    void Build(AActor* Stage){
        if(!Read(Stage)){UE_LOG(LogTemp,Error,TEXT("AUDIENCE could not load converted crowd. Check generated content before packaging."));}
        else UE_LOG(LogTemp,Display,TEXT("AUDIENCE posed_profiles=%d clips=6 samples=24 lods=4"),Surface.Num());
    }
    void React(float Seconds,const Sand::Spectacle& S,const Sand::Game& Game){
        const float Wet=Game.climate.water;
        Look.Update(Seconds,Game);
        ReactCells(S.wave);
        for(auto* Material:Surface){
            Material->SetScalarParameterValue("Seconds",Seconds);
            Material->SetScalarParameterValue("Wetness",Wet);
        }
    }
};
