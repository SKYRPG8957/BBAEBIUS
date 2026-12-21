// Each combatant keeps their own rig, damage branches, weapon and Chaos bodies.
// Selection changes the opponent reference, not the identity of an actor.
struct FTeamPerformers {
    FPerformer Member[9];
    FGroundContact Ground[9];
    bool Visible=false;
    int Costume(int Slot)const{return (Slot*5+2)%6;}
    FPerformer& Select(Sand::Game& Match,FPerformer& Single){
        if(Match.card.teams()){
            if(!Visible&&Single.Skin){
                Single.Skin->GetOwner()->SetActorHiddenInGame(true);
                Single.Skin->SetComponentTickEnabled(false);
            }
            Visible=true;
            return Member[Match.b.slot];
        }
        if(Visible){
            for(int I=0;I<9;I++){
                if(Member[I].Skin)Member[I].Skin->GetOwner()->Destroy();
                Member[I]=FPerformer();
                Ground[I]=FGroundContact();
            }
            if(Single.Skin)Single.Skin->SetComponentTickEnabled(true);
            Visible=false;
        }
        return Single;
    }
    void Update(UWorld* World,Sand::Game& Match,const Sand::Footing::Terrain& Map,float Seconds,float Dt,bool Low){
        if(!Visible)return;
        for(auto& Lane:Match.lanes){
            auto& A=Lane.ally;
            auto& B=Lane.rival;
            auto& FriendCast=Member[A.slot];
            auto& FoeCast=Member[B.slot];
            FriendCast.Update(World,A,Costume(A.slot),Seconds,Dt,false,0,{},nullptr,false,Low);
            FoeCast.Update(World,B,Costume(B.slot),Seconds,Dt,false,0,{},nullptr,false,Low);
            Ground[A.slot].Update(FriendCast,A,FoeCast,B,Map,Match,Dt,false);
            Ground[B.slot].Update(FoeCast,B,FriendCast,A,Map,Match,Dt,false);
            FriendCast.Weapons(A,B,Match.shieldFor(A));
            FoeCast.Weapons(B,A,Match.shieldFor(B));
        }
    }
};

static Sand::Cordage::Form NetForm(const FPerformer& Actor,const Sand::Fighter& State){
    auto Metric=[](FVector P){return Sand::V{float(.01*P.X),float(.01*P.Y),float(.01*P.Z)};};
    auto Joint=[&](FName Name){return Metric(Actor.Skin->GetSocketLocation(Name));};
    Sand::Cordage::Form Body;
    Body.floor=State.p.z;Body.face=State.face;
    Body.waist=Joint("pelvis");Body.neck=Joint("neck_01");
    Body.limb(Body.waist,Body.neck,.249f);
    for(bool Left:{true,false}){
        if(!State.lostArm(!Left)){
            auto Shoulder=Joint(Left?"upperarm_l":"upperarm_r"),Elbow=Joint(Left?"lowerarm_l":"lowerarm_r");
            Body.limb(Shoulder,Elbow,.113f);
            Body.limb(Elbow,Joint(Left?"hand_l":"hand_r"),.109f);
        }
        if(State.lostLeg(!Left))continue;
        auto Knee=Joint(Left?"calf_l":"calf_r");
        Body.limb(Joint(Left?"thigh_l":"thigh_r"),Knee,.139f);
        if(!State.ankle||State.rightFoot==Left)Body.limb(Knee,Joint(Left?"foot_l":"foot_r"),.105f);
    }
    if(State.hasShield()&&Actor.Shield&&Actor.Shield->GetAttachParent()==Actor.Skin&&Actor.Shield->IsVisible()){
        auto* Shield=Actor.Shield;
        Body.shield(Metric(Shield->GetComponentLocation()),Metric(Shield->GetUpVector()*100),
            Metric(Shield->GetRightVector()*100),Metric(Shield->GetForwardVector()*100));
    }
    return Body;
}

// The bridge's render deck and the Chaos box share their extent and top height.
struct FRaisedBridge {
    AActor* Owner=nullptr;
    void Set(UWorld* World,bool Needed){
        if(!Needed){
            if(Owner){Owner->Destroy();Owner=nullptr;}
            return;
        }
        if(Owner)return;
        const double X=100*Sand::DeckX+38,Y=100*Sand::DeckY+38,Z=100*Sand::DeckZ;
        Owner=World->SpawnActor<AActor>();
        auto* Floor=NewObject<UBoxComponent>(Owner);
        Owner->SetRootComponent(Floor);
        Floor->SetMobility(EComponentMobility::Static);
        Floor->InitBoxExtent(FVector(X,Y,21));
        Floor->SetCollisionProfileName(TEXT("BlockAll"));
        Floor->SetWorldLocation({0,0,Z-21});
        Floor->RegisterComponent();
        FMasonry Boards,Beam,Piers,Trim,Pale,Drape,Rope;
        auto Plank=[](FMasonry& M,FVector P,double Width,double Depth,double Height){
            M.Block(P,{Width,0,0},{0,Depth,0},{0,0,Height});
        };
        for(int I=0;I<52;++I){
            double A=-X+(2*I+1)*X/52.;
            Plank(Boards,{A,0,Z-9},X/52.-.34,Y,9);
            for(int Side:{-1,1})Plank(Trim,{A,(Y-24)*Side,Z+.15},2.6,2.6,.3);
        }
        // Six stone arches support the timber deck. Each trapezoid has its
        // own reveal so the seams read even when the sun is almost overhead.
        const double Half=(X-47)/6.;
        for(double Side:{-1.,1.})for(int Span=-3;Span<3;++Span){
            const FVector Hub((2*Span+1)*Half,Side*(Y-43),98);
            constexpr int Blocks=19;
            for(int J=0;J<Blocks;++J){
                const bool Key=J==Blocks/2;
                FMasonry& Mason=Key?Pale:Piers;
                const double R=Half-51.,Outer=R+(Key?55:43);
                auto Radius=[](double Angle){return FVector(cos(Angle),0,sin(Angle));};
                const FVector L=Radius((J+.012)*UE_DOUBLE_PI/Blocks),Rim=Radius((J+.988)*UE_DOUBLE_PI/Blocks);
                const FVector A=Hub+L*R,B=Hub+Rim*R,C=Hub+Rim*Outer,D=Hub+L*Outer;
                const FVector Depth(0,Key?63:49,0);
                Mason.Face(A+Depth,B+Depth,C+Depth,D+Depth);
                Mason.Face(D-Depth,C-Depth,B-Depth,A-Depth);
                Mason.Face(A-Depth,B-Depth,B+Depth,A+Depth);
                Mason.Face(D+Depth,C+Depth,C-Depth,D-Depth);
                Mason.Face(B+Depth,B-Depth,C-Depth,C+Depth);
                Mason.Face(A-Depth,A+Depth,D+Depth,D-Depth);
            }
            // Small weights pull the pleated pennants down beneath the rail.
            const double Front=Side*(Y+12),Mid=Hub.X;
            auto Cloth=[&](double U,double T){
                return FVector(Mid+U*72,Front+Side*(5*sin(11*U+T)+3*T),Z-18.-T*(65+47*(1.-FMath::Abs(U))));
            };
            for(int K=0;K<24;++K){
                double U=K/12.-1.,V=(K+1)/12.-1.;
                auto& Fabric=K==1||K==22||K==11||K==12?Trim:Drape;
                if(Side>0)Fabric.Face(Cloth(U,0),Cloth(V,0),Cloth(V,1),Cloth(U,1));
                else Fabric.Face(Cloth(U,1),Cloth(V,1),Cloth(V,0),Cloth(U,0));
                const FVector From=Cloth(U,1),To=Cloth(V,1);
                Trim.Block((From+To)*.5,(To-From)*.5,{0,1.1,0},{0,0,1.6});
            }
            Plank(Beam,{Mid,Front,Z-18},83.,6.,5.);
            for(double D:{-.5,.5})Plank(Trim,{Mid+D*150,Front,Z-18},4,7,6);
        }
        for(int I=-3;I<=3;++I){
            double A=(X-47)*I/3.;
            for(int Side:{-1,1}){
                double B=Side*(Y-43);
                Plank(Piers,{A,B,143},52,52,143);
                Plank(Piers,{A,B,20},78,76,20);
                Plank(Piers,{A,B,268},75,75,24);
                Plank(Pale,{A,B,96},62,63,8);
                Plank(Pale,{A,B,44},68,67,6);
                Plank(Pale,{A,B,290},71,69,7);
                Plank(Trim,{A,B,249},68,74,4);
                Plank(Pale,{A,B+Side*52,171},22,5,68);
                Plank(Trim,{A,B+Side*57,176},8,3,46);
                for(int Knot=0;Knot<5;++Knot){
                    double H=Z+67+Knot*3.9;
                    Plank(Rope,{A,Side*(Y-11),H},11.8,12.2,1.55);
                }
                for(double H:{Z+28,Z+83}){
                    Plank(Trim,{A,Side*(Y-11),H},6.,13.,4.);
                    Plank(Trim,{A,Side*(Y-11),H},2.8,15.,2.8);
                }
                Plank(Beam,{A,Side*(Y-11),Z+35},10,10,64);
                Plank(Trim,{A,Side*(Y-11),Z+99},13,13,5);
                for(int S:{-1,1})if(FMath::Abs(I+S)<=3){
                    FVector Diagonal(S*96,0,69);
                    Beam.Block(FVector(A,B,210)+Diagonal*.5,Diagonal,{0,14,0},FVector(-69,0,S*96).GetSafeNormal()*12);
                }
            }
            Plank(Beam,{A,0,Z-62},31,Y+10,17);
        }
        for(int Side:{-1,1}){
            Plank(Beam,{0,Side*(Y-43),Z-31},X,20,14);
            Plank(Beam,{0,Side*(Y-11),Z+83},X,6,7);
            Plank(Beam,{0,Side*(Y-11),Z+28},X,5,4);
            Plank(Trim,{0,Side*(Y-12),Z+4},X,6,4);
            auto* Rail=NewObject<UBoxComponent>(Owner);
            Rail->SetMobility(EComponentMobility::Static);
            Rail->InitBoxExtent({X,7,45});
            Rail->SetWorldLocation({0,Side*(Y-11),Z+45});
            Rail->SetCollisionProfileName(TEXT("BlockAll"));
            Rail->RegisterComponent();
        }
        Boards.Build(Owner,TEXT("Surfaces/M_OldOak"));
        Beam.Build(Owner,TEXT("Surfaces/M_OldOak"));
        Piers.Build(Owner,TEXT("Surfaces/M_Stone"),TEXT("M_ForumBlock"));
        Trim.Build(Owner,TEXT("Surfaces/M_Bronze"));
        Pale.Build(Owner,TEXT("Surfaces/M_Stone"),TEXT("M_ForumMarble"));
        Drape.Build(Owner,TEXT("Surfaces/M_Canvas"),TEXT("M_ArenaVertex"),0x84172b);
        Rope.Build(Owner,TEXT("Surfaces/M_Canvas"),TEXT("M_ArenaVertex"),0xb18953);
    }
};
