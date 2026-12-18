#include "SteelContact.h"
#include "ImpactRoute.h"

namespace Sand {
// The solver already chose the impact and published its velocity in metres/s.
// Integrate only a short luminous tail here. No new sweep or gameplay RNG.
struct GuardFlecks {
    struct Fleck {
        V start{},velocity{};
        float born=0,duration=0,width=0,tail=0,heat=0;
        V at(float elapsed)const{return start+velocity*elapsed-Up*(4.905f*elapsed*elapsed);}
        float fade(float now)const{
            const float elapsed=now-born;
            return duration>0&&elapsed>=0&&elapsed<duration?
                heat*sq(1-elapsed/duration):0;
        }
    };
    static constexpr int Capacity=48;
    Fleck marks[Capacity]{};
    int next=0;
    ImpactRoute events;
    int emit(const ImpactRoute::Pulse& p,float now,float wet){
        if(!p.guarded||!p.serial||p.surface!=ImpactRoute::Surface::Metal||
           !p.gear.fitted||!ImpactRoute::valid(p.point)||!ImpactRoute::valid(p.normal)||!ImpactRoute::valid(p.relative)||
           p.normal.len()<.9f||!std::isfinite(now)||!std::isfinite(wet))return 0;
        const auto n=p.normal.unit();
        using Part=SteelContact::Part;
        using Finish=SteelContact::Surface;
        // A Pulse is already the onset of a distinct strike, not an overlap.
        const auto response=SteelContact{}.touch(1.f/60,p.point,n,
            {Part::Sword,Finish::Steel,p.relative},{Part::Rim,Finish::Bronze,{}},wet);
        if(!response.onset||response.sparks<.064f)return 0;
        const float heat=response.sparks;
        const V axis=response.slideDirection.len()>.5f?response.slideDirection:
            cross(n,fabsf(n.z)>.9f?V{1,0,0}:Up).unit();
        const V side=cross(n,axis).unit();
        unsigned seed=0x7f4a7c15u*(p.serial+1u)^unsigned(p.body+1)*0x517cc1b7u;
        auto unit=[&](){seed=1664525u*seed+1013904223u;return float(seed>>8)*(1.f/16777216.f);};
        const int count=1+int(9.f*heat);
        for(int i=0;i<count;++i){
            const float travel=cap((dot(p.relative,axis)-.6f)/7.f);
            const float forward=(unit()*2-1)*(1.8f-travel)+travel*2.65f;
            const float wide=(unit()*2-1)*(1.15f+.64f*heat);
            const V path=n*(.62f+unit()*(1.55f+response.bounce))+axis*forward+side*wide;
            const V v=path*(.7f+.65f*heat);
            auto& mark=marks[next];next=(next+1)%Capacity;
            // The visible face, not the centre of a shield collision volume.
            mark={p.point+n*.004f+v*(.0015f+.0045f*unit()),v,now,
                .049f+(.028f+.052f*unit())*heat,
                .0013f+.0014f*unit(),.006f+.009f*unit(),.45f+.55f*heat};
        }
        return count;
    }
    int step(const Game& g,const ImpactRoute::Panels& panels){
        if(events.live&&(events.bout!=g.boutId||g.time<events.stamp)){
            for(auto& m:marks)m={};
            next=0;
        }
        const auto batch=events.read(g,panels);
        int count=0;
        for(int i=0;i<batch.size;++i)count+=emit(batch.events[i],g.time,g.climate.rain);
        return count;
    }
};
} // namespace Sand

#ifndef BBAEBIUS_FLECK_TEST
struct FAfterglow {
    Sand::GuardFlecks Flecks;
    TArray<FVector> P,N;
    TArray<FVector2D> UV;
    TArray<FColor> Tint;
    TArray<int32> Index;
    void Frame(UProceduralMeshComponent* Part,const Sand::Game& G,FVector Eye,FVector Aim,float Time,const Sand::ImpactRoute::Panels& Panels){
        bool First=Index.IsEmpty();
        P.Reset();Tint.Reset();
        FVector View=(Aim-Eye).GetSafeNormal();
        FVector Across=(FVector::UpVector^View).GetSafeNormal(),Up=View^Across;
        auto Quad=[&](FVector Center,FVector X,FVector Y,FColor C){
            int Base=P.Num();
            if(First){
                for(int K:{0,2,1,0,3,2})Index.Add(Base+K);
                UV.Append({FVector2D(0,0),FVector2D(1,0),FVector2D(1,1),FVector2D(0,1)});
                for(int J=0;J<4;J++)N.Add(FVector::UpVector);
            }
            P.Append({Center-X-Y,Center+X-Y,Center+X+Y,Center-X+Y});
            for(int J=0;J<4;J++)Tint.Add(C);
        };
        // Four oil lamps. Wind pulls the tip toward the open grille.
        // Preserve the section layout if a new round removes the passage.
        for(int I=0;I<4;++I){
            FVector Bowl(-11600.+(I/2)*615.,I%2?301.:-301.,202.);
            for(int J=0;J<10;++J){
                if(!G.entry.enabled||(Bowl-Eye).SizeSquared()>2250000.){
                    Quad(FVector::ZeroVector,FVector::ZeroVector,FVector::ZeroVector,FColor::Black);
                    continue;
                }
                const float Phase=Time*(6.7f+I*.4f)+I*4.5f;
                const float T=J/9.f;
                const float Flutter=FMath::Sin(Phase-4*T)*3.8f+FMath::Sin(2.3f*Phase+T)*1.5f;
                const float Height=21.f+FMath::Cos(Phase*1.34f)*4.f+FMath::Sin(Phase*2.1f)*1.9f;
                FVector At=Bowl+FVector(T*(Flutter+G.entry.outside*4.f),2.*T*FMath::Sin(Phase*.9f),T*Height);
                const float W=10.f-7.f*T;
                Quad(At,Across*W,Up*(W+3),FColor(255,uint8(147-72*T),21,uint8(130-100*T)));
            }
        }
        FRandomStream Stream(806);
        for(int J=0;J<290;J++){
            float Phase=J*27.11f;
            FVector Seed(Stream.FRandRange(-1180,1180),Stream.FRandRange(-1180,1180),Stream.FRandRange(10,375));
            Seed+=FVector(91*sinf(Phase+Time*.21f),48*cosf(Phase+Time*.7f),23*cosf(Phase+Time*.45f));
            float Glow=FMath::Square(FMath::Max(0.f,sinf(Time+Phase)));
            float Size=Stream.FRandRange(.24f,1.44f)*Glow;
            if((Seed-Eye).Length()<78)Size=0;
            Quad(Seed,Across*Size,Up*Size,FColor(255,180,75,26));
        }
        for(auto& D:G.dust){
            if(D.life<=0||D.type!=0){
                Quad(FVector::ZeroVector,FVector::ZeroVector,FVector::ZeroVector,FColor::Black);
                continue;
            }
            FVector Center=WorldPoint(D.p);
            float Fade=Sand::cap(D.life*4);
            const float Size=D.size*580*(1.4f-D.life);
            Quad(Center,Across*Size,Up*Size*.78,FColor(uint8(48*Fade),uint8(27*Fade),uint8(13*Fade),0));
        }
        const int Emitted=Flecks.step(G,Panels);
#if !UE_BUILD_SHIPPING
        if(Emitted&&FParse::Param(FCommandLine::Get(),TEXT("ArenaFractureCheck")))
            UE_LOG(LogTemp,Display,TEXT("ARENA_GUARD_FLECKS count=%d"),Emitted);
#else
        (void)Emitted;
#endif
        for(const auto& Fleck:Flecks.marks){
            const float Fade=Fleck.fade(G.time);
            if(Fade<.025f){
                Quad(FVector::ZeroVector,FVector::ZeroVector,FVector::ZeroVector,FColor::Black);
                continue;
            }
            const float Age=G.time-Fleck.born;
            const FVector Head=WorldPoint(Fleck.at(Age+.004f));
            const FVector End=WorldPoint(Fleck.at(FMath::Max(0.f,Age-Fleck.tail)));
            // Trim the ribbon to the actual motion after projection. Even
            // an end-on approach leaves only a point of warm light.
            const FVector Trail=FVector::VectorPlaneProject(Head-End,View);
            const double Width=Fleck.width*100.*(.55+.45*Fade);
            const FVector Stem=Trail.SizeSquared()>.01?Trail*.5:Up*Width;
            const FColor Spark(uint8(188+64*Fade),uint8(46+93*Fade),uint8(7+25*Fade),uint8(201*Fade));
            Quad((Head+End)*.5,(Stem^View).GetSafeNormal()*Width,Stem,Spark);
        }
        if(First){
            Part->CreateMeshSection(2,P,Index,N,UV,Tint,TArray<FProcMeshTangent>(),false);
            Part->SetMaterial(2,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/BBAEBIUS/Generated/M_Cinders.M_Cinders")));
        }else Part->UpdateMeshSection(2,P,N,UV,Tint,TArray<FProcMeshTangent>());
    }
};
#endif
