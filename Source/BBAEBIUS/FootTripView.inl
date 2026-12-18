#include "FootTrip.h"

// Read the last completed two-foot pose and live Chaos transforms on the
// game thread. No static body search, simulated debris position or actor
// pointer survives the call.
struct FFootTrips {
    using Sensor=Sand::FootTrip;
    Sensor Solver;
    bool Tracking=false;
    static Sand::V Metres(FVector P){return {float(P.X*.01),float(P.Y*.01),float(P.Z*.01)};}

    static Sensor::Piece ReadBody(UBoxComponent* Shape){
        const auto& Basis=Shape->GetComponentTransform();
        const FVector Half=Shape->GetScaledBoxExtent();
        const FVector X=Basis.GetUnitAxis(EAxis::X),Y=Basis.GetUnitAxis(EAxis::Y),
                      Z=Basis.GetUnitAxis(EAxis::Z),P=Basis.GetLocation();
        const double Radius=FMath::Min(Half.X,Half.Y);
        const FVector Span=Z*FMath::Max(0.,Half.Z-Radius);
        const double Down=Half.X*FMath::Abs(X.Z)+Half.Y*FMath::Abs(Y.Z)+Half.Z*FMath::Abs(Z.Z);
        return {Shape->GetUniqueID(),{Metres(P-Span),Metres(P+Span),float(.01*Radius)},
            float(.01*(P.Z-Down)),Shape->GetMass()};
    }

    static Sensor::Pose ReadFeet(const FPerformer& Actor,const Sand::Fighter& F){
        Sensor::Pose Value{};
        const auto& Soles=Actor.Pose->GroundResult;
        if(!Actor.Skin->IsVisible()||!Actor.Pose->Ground.Active||!Soles.Evaluated||!Sensor::standing(F))return Value;
        Value.id=Actor.Skin->GetUniqueID();
        Value.root=F.p;
        // Trunk support proxy in the same world frame as both boot soles.
        Value.balance=Metres(Actor.Skin->GetSocketLocation(TEXT("pelvis"))*.72+
                             Actor.Skin->GetSocketLocation(TEXT("spine_01"))*.28);
        for(int I=0;I<2;++I){
            Value.sole[I]={Metres(Soles.Heel[I]+FVector(0,0,4.35)),Metres(Soles.ToeBox[I]),.045f};
            Value.load[I]=Soles.Load[I];
        }
        return Value;
    }

    void Clear(){
        if(Tracking)Solver.reset();
        Tracking=false;
    }
    // A spear joint can hold a body while Chaos is still simulating it.
    struct FFree { bool operator()(const USceneComponent*)const{return false;} };
    template<class THeld=FFree>
    void Step(Sand::Game& G,FPerformer& Hero,FPerformer& Rival,FTeamPerformers& Team,
              float Dt,bool Live,bool PlayerSliding=false,THeld Held={}){
        if(!Live||G.phase!=Sand::Fight||G.entry.holding()){Clear();return;}
        bool Any=Hero.Pieces||Rival.Pieces;
        if(!Any&&G.card.teams())for(const auto& Member:Team.Member)Any|=Member.Pieces>0;
        if(!Any){Clear();return;}
        if(Tracking&&G.boutId==Solver.bout&&G.roundTime==Solver.last)return;
        Tracking=true;
        Sensor::Frame Scene{};
        UBoxComponent* Bodies[Sensor::Count]{};
        FPerformer* Actors[Sensor::Actors]{};
        auto Collect=[&](FPerformer& Actor,const Sand::Fighter& F){
            const int Id=Sensor::actor(G,F);
            if(Id<0||!Actor.Skin||!Actor.Pose)return;
            Actors[Id]=&Actor;
            if(Id||!PlayerSliding)Scene.poses[Id]=ReadFeet(Actor,F);
            if(!Actor.Pieces)return;
            constexpr int Sites[]={Sand::Arm,Sand::Leg,Sand::ImpactSite::RightLeg,Sand::Head};
            for(int I=0;I<Sensor::Parts;++I){
                const int Index=Id*Sensor::Parts+I;
                if(!Sensor::present(F,I))continue;
                auto* Shape=Cast<UBoxComponent>(Actor.Wounds[Sites[I]].Loose.Get());
                if(!Shape||!Shape->IsRegistered()||Shape->GetAttachParent()||
                   !Shape->IsSimulatingPhysics()||Shape->GetCollisionEnabled()==ECollisionEnabled::NoCollision)continue;
                if(Held(Shape))continue;
                Bodies[Index]=Shape;
                Scene.pieces[Index]=ReadBody(Shape);
            }
        };
        Collect(Hero,G.a);Collect(Rival,G.b);
        if(G.card.teams())for(const auto& Lane:G.lanes){
            if(Sensor::actor(G,Lane.ally)>0)Collect(Team.Member[Lane.ally.slot],Lane.ally);
            if(Sensor::actor(G,Lane.rival)>0)Collect(Team.Member[Lane.rival.slot],Lane.rival);
        }
        Solver.step(G,Scene,Dt,[&](const Sensor::Event& E){
            auto* Shape=Bodies[E.part];
            if(!Shape)return;
            Shape->WakeAllRigidBodies();
            Shape->AddImpulseAtLocation(WorldPoint(E.momentum),WorldPoint(E.point));
#if !UE_BUILD_SHIPPING
            UE_LOG(LogTemp,Display,TEXT("ARENA_TRIP bout=%u walker=%d owner=%d part=%d foot=%d reaction=%d loss=%.4f impulse=%.3f"),
                G.boutId,E.walker,E.part/Sensor::Parts,E.part%Sensor::Parts,E.foot,
                int(E.reaction),E.loss,E.momentum.len());
#endif
        });
        for(int I=0;I<Sensor::Actors;++I)if(Actors[I]&&Scene.poses[I].id){
            const auto& Catch=Solver.legs[I].catchStep;
            auto& Body=Actors[I]->Pose->Ground.Balance;
            Body.side+=Catch.side;
            Body.twist+=Catch.twist;
            Body.back+=Catch.back;
            Body.step+=Catch.step;
        }
    }
};
