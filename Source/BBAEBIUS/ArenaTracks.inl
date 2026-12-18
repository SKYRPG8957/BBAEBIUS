#include "Engine/Texture2D.h"
#include "SurfaceContact.h"
#include "SkidSpray.h"

// Small non-streamed surface patch. The material holds the texture alive and
// the render thread owns each upload until the update callback releases it.
struct FArenaTracks {
    using Trace=Sand::SandTrace;
    Trace Prints;
    UTexture2D* Map=nullptr;
    Sand::SurfaceContact Surface;
    Sand::SkidSpray Skid;
    unsigned Bout=0;
    int Steps=0,Hooves=0,Scuffs=0;
    void Send(Trace::Box B){
        const int Stride=B.w*sizeof(Trace::Pixel);
        uint8* Copy=static_cast<uint8*>(FMemory::Malloc(Stride*B.h));
        for(int J=0;J<B.h;++J)
            FMemory::Memcpy(Copy+J*Stride,Prints.map.data()+B.x+(B.y+J)*Trace::Side,Stride);
        auto* Box=new FUpdateTextureRegion2D(B.x,B.y,0,0,B.w,B.h);
        Map->UpdateTextureRegions(0,1,Box,Stride,sizeof(Trace::Pixel),Copy,
            [](uint8* Data,const FUpdateTextureRegion2D* Region){FMemory::Free(Data);delete Region;});
    }
    void Upload(UMaterialInstanceDynamic* Ground){
        if(!Map){
            Map=UTexture2D::CreateTransient(Trace::Side,Trace::Side,PF_B8G8R8A8);
            Map->SRGB=false;Map->NeverStream=true;
            Map->Filter=TF_Bilinear;
            Map->AddressX=Map->AddressY=TA_Clamp;
            Map->UpdateResource();
            Ground->SetTextureParameterValue(TEXT("TrackMap"),Map);
        }
        if(Prints.full){
            Ground->SetVectorParameterValue(TEXT("TrackOrigin"),FLinearColor(Prints.cx,Prints.cy,1,0));
            Send({0,0,Trace::Side,Trace::Side});
            Prints.full=false;
        }else for(const auto& Box:Prints.dirty)Send(Box);
        Prints.dirty.clear();
    }
    void StepAt(int Id,Sand::V P,Sand::V Forward,bool Valid,bool Pressed,float Strength){
        const auto Mark=Surface.step(Id,P,Forward,Valid,Pressed,Strength);
        if(!Mark)return;
        Prints.stamp(Mark->print);
        if(!Mark->landing)return;
        if(Id>=Sand::SurfaceContact::HoofStart)++Hooves;
        else ++Steps;
    }
    void Pair(const FPerformer& Actor,int Id,const Sand::Fighter& F,const Sand::Game& G){
        const auto& Contact=Actor.Pose->GroundResult;
        if(!Actor.Pose->Ground.Active||!Contact.Evaluated)return;
        const bool Sliding=F.sliding()&&!F.mounted&&!F.prone()&&!F.legLost&&!F.ankle&&F.hp>0;
        Sand::V Slip[2];
        float Pressure[2];
        for(int I=0;I<2;++I){
            const auto& Toe=Contact.Forefoot[I];const auto& Heel=Contact.Heel[I];
            // A tilted sliding shoe rests on its front or heel, never
            // on the midpoint suspended between both samples.
            // Forefoot is 11 cm along the sole. Reach 16.4 cm
            // toward the toe cap while the shoe pitches down.
            constexpr double SoleExtension=(16.4-11.)/(11.+1.9);
            const auto Tip=Toe+(Toe-Heel)*SoleExtension;
            Slip[I]=FRollingStones::Metric(Tip.Z<Heel.Z?Tip:Heel);
            Pressure[I]=Contact.Load[I];
            const bool Down=Sliding?Pressure[I]>.15f&&Slip[I].z<=.054f:
                Pressure[I]>.55f&&FMath::Min(Toe.Z,Heel.Z)<2.6;
            StepAt(2*Id+I,Sliding?Slip[I]:FRollingStones::Metric(Toe*.57+Heel*.43),FRollingStones::Metric(Toe-Heel),
                true,Down,.59f+.41f*Sand::cap(F.speed*.28f));
        }
        if(Sliding)Skid.sample(Id,F.p,Slip,Pressure,G.climate,F.posture.pose.slide,(F.p-G.a.p).len());
    }
    void Update(const Sand::Game& G,UMaterialInstanceDynamic* Ground,const FPerformer& Hero,
                const FPerformer& Rival,const FTeamPerformers& Team,const FRollingStones& Gravel,float Dt){
        const bool Clear=Bout!=G.boutId;
        if(Clear){
            Surface.reset();
            Bout=G.boutId;
        }
        Skid.begin(G.boutId,Dt,G.card.bridge());
        Prints.window(G.a.p.x*100,G.a.p.y*100,Clear);
        if(G.card.bridge()){Upload(Ground);return;}
        Surface.begin(G.climate,Dt);
        Pair(Hero,0,G.a,G);Pair(Rival,1+G.b.slot,G.b,G);
        if(Team.Visible)for(const auto& Lane:G.lanes){
            Pair(Team.Member[Lane.ally.slot],1+Lane.ally.slot,Lane.ally,G);
            Pair(Team.Member[Lane.rival.slot],1+Lane.rival.slot,Lane.rival,G);
        }
        const Sand::V HoofDirection=G.a.mounted?G.a.face:Sand::dir(G.horseYaw);
        for(int K=0;K<4;++K){
            const auto& H=Gravel.Track[40+K];
            StepAt(Sand::SurfaceContact::HoofStart+K,H.P,HoofDirection,G.horseMoving()&&H.Valid,H.P.z<.103f,1);
        }
        for(const auto& S:Gravel.Field.stones){
            if(!S.awake||!S.grounded||S.v.len()<.15f)continue;
            Prints.stamp({Trace::Roll,S.p.x*100,S.p.y*100,1,0,.32f,100*S.radius});
            ++Scuffs;
        }
        Upload(Ground);
    }
};
