#include "SpectatorFocus.h"
#include "AudienceWardrobe.h"

// One shared table for all instanced spectators. Update a strip of seats
// at a time and let the vertex shader interpolate the last two samples.
// Each sample stores angles in radians plus its local presentation time.
struct FGalleryLook {
    using Focus=Sand::SpectatorFocus;
    static constexpr int Width=256,Rows=48,Groups=4,Size=Width*Rows;
    static constexpr float Rate=15.f;
    UTexture2D* Table=nullptr;
    TArray<Focus> People;
    TArray<FVector4f> Data;
    float Previous[Groups]={};
    int LastTick=-1;
    int LastMark=-1;
    bool Stats=FParse::Param(FCommandLine::Get(),TEXT("ArenaFieldStudy"))||
               FParse::Param(FCommandLine::Get(),TEXT("ArenaGalleryStudy"));

    int Seat(const FVector& Site,const FVector& Face,double Height){
        const Sand::V Eye{float(Site.X*.01),float(Site.Y*.01),float(Site.Z*.01+Height*1.41)};
        const Sand::V Front{float(Face.X),float(Face.Y),0};
        return People.Emplace(Focus::Seat{Eye,Front},uint32(People.Num()));
    }
    bool Build(){
        if(!People.Num()||People.Num()>Size*Groups)return false;
        Data.SetNumZeroed(Size*Groups*2);
        Table=UTexture2D::CreateTransient(Width*2,Rows*Groups,PF_A32B32G32R32F,NAME_None,
              TConstArrayView64<uint8>(reinterpret_cast<const uint8*>(Data.GetData()),Data.Num()*sizeof(FVector4f)));
        if(!Table)return false;
        Table->SRGB=false;
        Table->NeverStream=true;
        Table->Filter=TF_Nearest;
        Table->UpdateResource();
        return true;
    }
    static Focus::Runner Runner(const Sand::Fighter& F){
        const float High=F.mounted?2.08f:(F.hp<=0?.26f:F.prone()?.49f:1.34f-.81f*F.fall);
        return {F.p+Sand::Up*High,F.stride*F.speed+F.push};
    }
    void Update(float Clock,const Sand::Game& Game){
        if(!Table)return;
        const int Now=FMath::FloorToInt(Clock*Rate*Groups);
        if(Now==LastTick)return;
        if(Now<LastTick){
            for(auto& Person:People)Person.reset();
            for(auto& Last:Previous)Last=0;
            LastTick=-1;
        }
        const auto A=Runner(Game.a),B=Runner(Game.b);
        for(int K=FMath::Max(LastTick+1,Now-Groups+1);K<=Now;++K){
            const int Index=K%Groups,Start=Index*Size;
            const int End=FMath::Min(People.Num(),Start+Size);
            if(Start>=End)continue;
            const float Dt=FMath::Clamp(Clock-Previous[Index],.0001f,.14f);
            Previous[Index]=Clock;
            for(int I=Start;I<End;++I){
                const auto& Pose=People[I].step(Dt,A,B);
                Data[2*I]=Data[2*I+1];
                Data[2*I+1]=FVector4f(Pose.torsoYaw,Pose.headYaw,Pose.headPitch,Clock);
            }
            // Regions and texels passed across the game/render boundary
            // must survive teardown, including a map change on this tick.
            auto* Region=new FUpdateTextureRegion2D(0,Rows*Index,0,0,Width*2,Rows);
            auto* Copy=static_cast<uint8*>(FMemory::Malloc(Size*2*sizeof(FVector4f)));
            FMemory::Memcpy(Copy,Data.GetData()+2*Start,Size*2*sizeof(FVector4f));
            Table->UpdateTextureRegions(0,1,Region,Width*2*sizeof(FVector4f),sizeof(FVector4f),Copy,
                [](uint8* P,const FUpdateTextureRegion2D* R){FMemory::Free(P);delete R;});
        }
        LastTick=Now;
        if(Stats&&LastMark!=Now/60){
            LastMark=Now/60;
            int Aimed=0;float Low=0,High=0,Dip=0;
            for(int I=0;I<People.Num();++I){
                const auto& P=Data[2*I+1];
                float Yaw=P.X+P.Y;
                Low=FMath::Min(Low,Yaw);
                High=FMath::Max(High,Yaw);
                Dip=FMath::Min(Dip,P.Z);
                if(FMath::Abs(Yaw)>.01f||FMath::Abs(P.Z)>.01f)++Aimed;
            }
            UE_LOG(LogTemp,Display,TEXT("GALLERY_LOOK t=%.3f active=%d yaw=[%.2f,%.2f] pitch=%.2f"),
                   Clock,Aimed,FMath::RadiansToDegrees(Low),FMath::RadiansToDegrees(High),FMath::RadiansToDegrees(Dip));
        }
    }
};
