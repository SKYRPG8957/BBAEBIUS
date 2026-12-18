#include "TrackMarks.h"
#include "Engine/Texture2D.h"

// Observe the displayed foot bones, including lateral steps, fore/hind hooves
// and withheld steps after a missing leg. The same landing leaves one mark
// in the traction grid and a detailed silhouette on the local surface.
struct FFieldPrints {
    Sand::TrackMarks Trail;
    unsigned FeetDown=0,HoofDown=0;
    UTexture2D* Soil=nullptr;
    UTexture2D* Tracks=nullptr;
    float Refresh=0;
    FVector2f Center=FVector2f(1.e5f,1.e5f);
    unsigned LastCount=0;
    static constexpr int Cells=Sand::ArenaSurface::width();
    static constexpr int Size=Sand::TrackMarks::Width;

    static UTexture2D* Map(int Extent,EPixelFormat Format){
        auto* Result=UTexture2D::CreateTransient(Extent,Extent,Format);
        if(!Result)return nullptr;
        Result->NeverStream=true;
        Result->SRGB=false;
        Result->Filter=TF_Bilinear;
        Result->AddressX=Result->AddressY=TA_Clamp;
        Result->UpdateResource();
        return Result;
    }
    static Sand::V Metres(FVector X){
        return {float(X.X*.01),float(X.Y*.01),float(X.Z*.01)};
    }
    void Feet(Sand::ArenaSurface& Field,const Sand::Fighter& F,const FPerformer& Body,int First){
        static const FName Names[]={TEXT("foot_l"),TEXT("foot_r")};
        for(int Side=0;Side<2;++Side){
            bool Live=Body.Skin&&F.hp>0&&!F.prone()&&!F.mounted&&!F.missingFoot(Side>0)&&!F.trauma.falling()&&F.speed>.22f;
            Sand::V Point,Axis=F.face;
            if(Live){
                auto Transform=Body.Skin->GetSocketTransform(Names[Side]);
                auto Heel=Metres(Transform.TransformPosition(FVector(-6,0,-10.8)));
                auto Toe=Metres(Transform.TransformPosition(FVector(18,0,-10.8)));
                Point=Sand::mix(Heel,Toe,.5f);
                Point.z=FMath::Min(Heel.z,Toe.z);
                Axis=(Toe-Heel).unit();
                if((Point-F.p).len()>1.42f)Live=false;
            }
            if(Trail.plant(Field,First+Side,Point,Axis,Live))FeetDown|=1u<<(First+Side);
        }
    }
    void Hooves(Sand::ArenaSurface& Field,const Sand::Game& G,const FWarHorse& Steed){
        const auto& F=G.a;
        const auto Location=F.mounted?F.p:G.parked;
        const auto Forward=F.mounted?F.face:Sand::dir(G.horseYaw);
        static const FName Names[]={TEXT("Front_Hoof_L"),TEXT("Front_Hoof_R"),TEXT("Hind_Hoof_L"),TEXT("Hind_Hoof_R")};
        for(int I=0;I<4;++I){
            bool Live=Steed.Horse&&(F.mounted?F.speed>.25f&&F.hp>0:G.parkedHorse&&G.loose.speed>.25f);
            Sand::V Point;
            if(Live){
                int Bone=Steed.Horse->GetBoneIndex(Names[I]);
                if(Bone==INDEX_NONE)Live=false;
                else {
                    Point=Metres(Steed.Horse->GetSocketLocation(Names[I]));
                    Point.z-=float(Steed.Horse->GetSkeletalMeshAsset()->GetComposedRefPoseMatrix(Bone).GetOrigin().Z*.01);
                    if((Point-Location).len()>2.7f)Live=false;
                }
            }
            if(Trail.plant(Field,4+I,Point,Forward,Live))HoofDown|=1u<<I;
        }
    }
    void Imprint(UMaterialInstanceDynamic* Ground,Sand::Game& G,const FPerformer& Hero,
                 const FPerformer& Other,const FWarHorse& Steed,float Dt,bool Title){
        if(!Ground||!G.ground||!G.field)return;
        if(!Soil||!Tracks){
            Soil=Map(Cells,PF_B8G8R8A8);
            Tracks=Map(Size,PF_G8);
            if(!Soil||!Tracks)return;
            Ground->SetTextureParameterValue("SoilGrid",Soil);
            Ground->SetTextureParameterValue("Imprints",Tracks);
            Ground->SetScalarParameterValue("PrintSpan",Sand::TrackMarks::Span*100.f);
            Ground->SetScalarParameterValue("GridActive",1.f);
        }
        FeetDown=HoofDown=0;
        const bool Changed=Trail.level!=G.level||Trail.previous>G.roundTime;
        Trail.begin(G.level,G.roundTime,G.a.p,Dt,G.atmosphere(G.a.p).rain,G.underfoot(G.a.p).ice);
        if(!Title && G.phase==Sand::Fight){
            Feet(*G.ground,G.a,Hero,0);
            Feet(*G.ground,G.b,Other,2);
        }
        if(!Title&&(G.phase==Sand::Fight||G.loose.speed>0))Hooves(*G.ground,G,Steed);
        G.cues.feet=FeetDown;G.cues.hooves=HoofDown;
        const bool Moved=Center.X!=Trail.center.x||Center.Y!=Trail.center.y;
        Refresh-=Dt;
        if(!Changed&&!Moved&&Refresh>0&&Trail.count==LastCount)return;
        Refresh=.1f;
        if(Changed||LastCount!=Trail.count||G.climate.water>0||G.climate.ice>0||Trail.count){
            static const FUpdateTextureRegion2D Region(0,0,0,0,Cells,Cells);
            auto* Data=static_cast<FColor*>(FMemory::Malloc(Cells*Cells*sizeof(FColor)));
            G.ground->raster([&](int I,float Wet,float Frozen,float FeetDepth,float HoofDepth){
                Data[I]=FColor(uint8(Wet*255.f+.5f),uint8(Frozen*255.f+.5f),
                               uint8(FeetDepth*25.5f+.5f),uint8(HoofDepth*12.75f+.5f));
            });
            Soil->UpdateTextureRegions(0,1,&Region,Cells*4,4,reinterpret_cast<uint8*>(Data),
                [](uint8* P,const FUpdateTextureRegion2D*){FMemory::Free(P);});
        }
        if(Moved||Changed||Trail.count){
            static const FUpdateTextureRegion2D Bounds(0,0,0,0,Size,Size);
            auto* Data=static_cast<uint8*>(FMemory::Malloc(Size*Size));
            Trail.raster(Data);
            Tracks->UpdateTextureRegions(0,1,&Bounds,Size,1,Data,
                [](uint8* P,const FUpdateTextureRegion2D*){FMemory::Free(P);});
            Center=FVector2f(Trail.center.x,Trail.center.y);
            Ground->SetVectorParameterValue("PrintCenter",FLinearColor(Center.X*100.f,Center.Y*100.f,0,0));
        }
        LastCount=Trail.count;
    }
};
