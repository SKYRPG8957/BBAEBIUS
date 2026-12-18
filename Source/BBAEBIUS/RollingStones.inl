#include "Fieldstone.h"

// Game-thread bridge from evaluated skeletal contacts to the loose fieldstones.
// Two instanced meshes share the team's rock materials. Sleeping instances stay put.
struct FRollingStones {
    struct FShape {
        FVector Scale,Center;
        FQuat Spin;
        int Batch,Id;
        FTransform Transform(const Sand::Gravel::Rock& S)const{
            // The round solver proxy carries a slightly oblong render mesh.
            // Rest the ellipsoid on its actual support plane as it rolls.
            const FVector Pole=Spin.UnrotateVector(FVector::UpVector);
            const double Lift=S.grounded?((Pole*FVector(1.09,.94,.88)).Size()-1.)*S.radius*100.:0.;
            const FVector Anchor=WorldPoint(S.p)+FVector(0,0,Lift)-Spin.RotateVector(Center*Scale);
            return FTransform(Spin,Anchor,Scale);
        }
    };
    UInstancedStaticMeshComponent* Batch[2]{};
    TArray<FShape> Shapes;
    Sand::Gravel::Field Field;
    Sand::Gravel::Surface Floor;
    Sand::Dice Scatter;
    struct FGrain { Sand::V P,V;float Age; };
    FGrain Spray[112]{};
    int Cursor=0;
    struct FFoot {Sand::V P;bool Valid=false;};
    FFoot Track[44]{};
    float Last=-1,Loud=0,Rumble=0;
    bool Deck=false;
    static Sand::V Metric(FVector P){return {float(.01*P.X),float(.01*P.Y),float(.01*P.Z)};}
    int Place(Sand::V P,float Radius,int Type,float Yaw){
        auto* Inst=Batch[Type];
        const FBox Box=Inst->GetStaticMesh()->GetBoundingBox();
        P.z+=Radius;
        int Id=Field.add(P,Radius);
        FShape Shape{FVector(218,188,176)*Radius/Box.GetSize(),Box.GetCenter(),
            FQuat(FVector::UpVector,Yaw)*FQuat(FVector::RightVector,.94+sin(Yaw*4.45)*.81),Type,0};
        Shape.Id=Inst->AddInstance(Shape.Transform(Field.stones[Id]));
        Shapes.Add(Shape);
        return Id;
    }
    void Build(AActor* Stage,const Sand::Footing::Terrain& Terrain,const Sand::V* Poles){
        Floor.fixed=&Terrain;Floor.posts=Poles;Floor.count=172;
        for(int K=0;K<2;++K){
            auto* Inst=NewObject<UInstancedStaticMeshComponent>(Stage);
            Inst->SetMobility(EComponentMobility::Movable);
            Inst->SetStaticMesh(Island<UStaticMesh>(K?TEXT("Sculptures/SM_Fieldstone2"):TEXT("Sculptures/SM_Fieldstone1")));
            Inst->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Inst->SetCanEverAffectNavigation(false);
            Inst->SetCullDistances(3700,4900);
            Batch[K]=Inst;
        }
        Scatter.seed=57163;
        using namespace Sand;
        for(int I=0;I<448;++I){
            float A=Scatter.roll()*Tau,R=Scatter.roll(),B=Scatter.roll();
            V P=I<33?V{(2*R-1)*29,(B-.5f)*11,0}:
                dir(A)*(I<142?8+R*29:29+sqrtf(R)*88);
            float Size=.035f+.043f*Scatter.roll();
            if(P.len()<2.5f)continue;
            bool TooNear=false;
            for(auto& S:Field.stones)if((S.p-P).len()<Size+S.radius+.06f){TooNear=true;break;}
            for(int J=0;J<Floor.count&&!TooNear;++J){
                V D=Poles[J]-P;D.z=0;
                if(D.len()<Size+.12f)TooNear=true;
            }
            if(TooNear)continue;
            V Normal;
            P.z=Floor.support(P,Normal,Size);
            Place(P,Size,I%2,A);
        }
        for(auto* Inst:Batch)Inst->RegisterComponent();
        UE_LOG(LogTemp,Display,TEXT("ARENA_GRAVEL loose=%d"),Shapes.Num());
    }
    void SwitchDeck(bool On){
        if(Deck==On)return;
        if(On){
            for(int I=0;I<12;++I){
                const float X=-10.8f+1.89f*I;
                Place({X,1.89f*sinf(4.63f*I+.44f),Sand::DeckZ},.036f+.006f*(I%4),I%2,X);
            }
        }else{
            // Deck stones are appended last, so removal preserves every ground instance.
            for(int I=0;I<12;++I){
                const auto& S=Shapes.Last();Batch[S.Batch]->RemoveInstance(S.Id);
                Field.stones.pop_back();Shapes.Pop();
            }
        }
        Deck=On;
    }
    void Sweep(int Slot,FVector Socket,float Dt,bool Hoof){
        Sand::V P=Metric(Socket);
        auto& T=Track[Slot];
        if(T.Valid){
            for(auto& S:Field.stones){
                if(fabsf(P.x-S.p.x)>Dt*40+.22f||fabsf(P.y-S.p.y)>Dt*40+.22f)continue;
                S.strike(T.P,P,Dt,Hoof?Slot-20:Slot/2,Hoof);
            }
        }
        T={P,true};
    }
    void Feet(FPerformer& Cast,const Sand::Fighter& F,int Slot,float Dt){
        const auto& Pose=Cast.Pose->GroundResult;
        auto& Ground=Cast.Pose->Ground;
        if(!Pose.Evaluated||!Ground.Active){
            for(int I=0;I<4;++I)Track[4*Slot+I].Valid=false;
            return;
        }
        Field.support(Ground.Stones,F.p);
        for(int I=0;I<2;++I){
            const FVector Toe=Pose.ToeBox[I];
            const FVector Heel=Pose.Heel[I]+FVector(0,0,4.35);
            for(auto& S:Field.stones)if(S.samePlant)S.separate(Metric(Toe),Metric(Heel),2*Slot+I);
            Sweep(4*Slot+2*I,Toe,Dt,false);
            Sweep(4*Slot+2*I+1,Heel,Dt,false);
        }
    }
    void Step(const Sand::Game& G,FPerformer& Hero,FPerformer& Rival,FTeamPerformers& Team,
              const FWarHorse& Steed,float Dt,bool Title){
        using namespace Sand;
        const bool Bridge=G.card.bridge();
        if(Last>G.roundTime||Deck!=Bridge||Dt>.12f||Title){
            for(auto& T:Track)T.Valid=false;
        }
        Last=G.roundTime;
        SwitchDeck(Bridge);
        Floor.bridge=Bridge;Floor.ice=G.climate.ice;Floor.water=G.climate.water;
        Loud=0;Rumble=0;
        if(Title)return;
        Feet(Hero,G.a,0,Dt);Feet(Rival,G.b,1+G.b.slot,Dt);
        if(Team.Visible)for(const auto& Lane:G.lanes){
            Feet(Team.Member[Lane.ally.slot],Lane.ally,1+Lane.ally.slot,Dt);
            Feet(Team.Member[Lane.rival.slot],Lane.rival,1+Lane.rival.slot,Dt);
        }
        if(G.horseMoving()&&Steed.Horse&&Steed.Horse->IsVisible()){
            static const FName Hooves[]={"Front_Hoof_L","Front_Hoof_R","Hind_Hoof_L","Hind_Hoof_R"};
            for(int I=0;I<4;++I)if(Steed.Horse->DoesSocketExist(Hooves[I])){
                FVector P=Steed.Horse->GetSocketLocation(Hooves[I]);
                P.Z=FMath::Max(6.,P.Z-3.4);
                for(auto& S:Field.stones)if(S.samePlant)S.separate(Metric(P),Metric(P),20+I,true);
                Sweep(40+I,P,Dt,true);
            }
        }else for(int I=40;I<44;++I)Track[I].Valid=false;
        Field.advance(Dt,Floor);
        for(auto& Grain:Spray)if(Grain.Age>0){
            Grain.P=Grain.P+Grain.V*Dt;
            Grain.V.z-=9.81f*Dt;Grain.Age-=Dt;
            if(Grain.P.z<(Floor.onDeck(Grain.P)?DeckZ:0))Grain.Age=0;
        }
        bool BatchUpdate[2]{};
        for(int I=0;I<Shapes.Num();++I){
            auto& R=Field.stones[I];
            if(!R.dirty)continue;
            auto& S=Shapes[I];
            const double A=R.rotation.len();
            if(A>.000001){
                FQuat Delta(WorldPoint(R.rotation).GetSafeNormal(),A);
                S.Spin=(Delta*S.Spin).GetNormalized();
            }
            R.rotation={};
            Batch[S.Batch]->UpdateInstanceTransform(S.Id,S.Transform(R),false,false,false);
            BatchUpdate[S.Batch]=true;R.dirty=false;
            const float Proximity=1/(1+.21f*sq((G.a.p-R.p).len()));
            Loud=fmaxf(Loud,Proximity*cap((R.impact-.26f)*.31f));
            if(R.grounded)Rumble=fmaxf(Rumble,Proximity*cap(R.spin.len()*R.radius*.43f));
            if(R.impact>.46f&&Proximity>.018f&&!Floor.onDeck(R.p)){
                const int N=int(cap(3+R.impact*4,4,22));
                for(int J=0;J<N;++J){
                    V Dir=dir(Tau*Scatter.roll());
                    V P=R.p+Dir*(R.radius*.69f)-Up*(R.radius*.8f);
                    V V0=R.v*.19f+Dir*(.08f+Scatter.roll()*.64f)+Up*(.29f+Scatter.roll()*1.2f);
                    Spray[Cursor]={P,V0,.25f};
                    Cursor=(Cursor+1)%112;
                }
            }
            R.impact=0;
        }
        for(int I=0;I<2;++I)if(BatchUpdate[I])Batch[I]->MarkRenderStateDirty();
    }
    void Grains(Sand::Mesh& Mesh)const{
        using namespace Sand;
        const Tint Color=Floor.ice>.45f?0xd4e0da:Floor.water>.4f?0x67513b:0xdba970;
        for(const auto& G:Spray)if(G.Age>0){
            const float Width=.0044f*cap(G.Age*11);
            Mesh.rod(G.P,G.P+G.V*.009f,Width,0,Color,4,{1,0,0});
        }
    }
};
