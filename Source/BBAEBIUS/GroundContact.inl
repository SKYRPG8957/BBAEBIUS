// Only the game thread accesses sockets, collision or the arena surface index.
struct FGroundContact {
    TWeakObjectPtr<USkeletalMeshComponent> Previous;
    FVector LastShoulder[2]{};
    FVector LastRoot=FVector::ZeroVector;
    float LastRound=-1;
    Sand::Footing::Balance Sway;
    void Update(FPerformer& Cast,const Sand::Fighter& F,const FPerformer& Other,
                const Sand::Fighter& Enemy,const Sand::Footing::Terrain& Terrain,
                const Sand::Game& Game,float Dt,bool Title){
        auto& Frame=Cast.Pose->Ground;
        Frame={};
        Frame.ShieldArm=!F.severed;
        Frame.ShowSoles=true;
        Frame.Active=F.hp>0&&!F.ankle&&!F.legLost&&!F.bothLegsLost&&!Title&&!F.mounted&&!F.prone()&&!F.dodge&&
            !F.knock&&!F.trauma.falling()&&Game.phase==Sand::Fight;
        if(!Frame.Active){
            Previous.Reset();Sway={};
            return;
        }
        Frame.Shuffle=!F.swing&&!F.held&&!F.stun&&!F.broken;
        Frame.Speed=F.speed;
        auto* Skin=Cast.Skin;
        const FVector Root=Skin->GetComponentLocation();
        if(FMath::Abs(Root.Z)<3.)Frame.Stones=Terrain.nearby(float(Root.X),float(Root.Y));
        const FVector Forward=WorldPoint(F.face)*.01,Right=WorldPoint(F.face.right())*.01;
        const bool First=Previous.Get()!=Skin||LastRound>Game.roundTime||Dt>.15f||
            FVector::DistSquared(LastRoot,Root)>FMath::Square(130.);
        if(First)Sway={};
        Previous=Skin;LastRoot=Root;LastRound=Game.roundTime;
        const FVector Velocity=WorldPoint(F.stride*F.speed)*.01;
        const FVector Relative=Velocity-WorldPoint(Enemy.stride*Enemy.speed)*.01;
        bool Touch=false;
        float Closing=0,Side=0,Inward=0,Rearward=0;
        for(int I=0;I<2;++I){
            const float Sign=I?1.f:-1.f;
            const FVector P=Skin->GetSocketLocation(I?TEXT("upperarm_r"):TEXT("upperarm_l"));
            FVector From=LastShoulder[I];LastShoulder[I]=P;
            if(First||(!I&&F.severed)||P.Z<Root.Z+72||FVector::DistSquared(P,From)>4900)continue;
            auto Consider=[&](FVector Normal,FVector Approach){
                Normal=Normal.GetSafeNormal2D();
                if(Normal.IsNearlyZero())return;
                Touch=true;
                const float Speed=float(-FVector::DotProduct(Approach,Normal));
                if(Speed<=Closing)return;
                Side=Sign;Closing=Speed;
                Inward=float(Normal|Right);Rearward=float(-(Normal|Forward));
            };
            // The perimeter stones are instanced without collision. Use the same play radius.
            if(P.Size2D()+11>=Game.radius()*100)Consider(-P,Velocity);
            if(Enemy.hp>0&&Other.Skin&&FVector::DistSquared(Other.Skin->GetComponentLocation(),Root)<40000){
                // Combat meshes have query collision off. Test the other guard and torso explicitly.
                FVector Chest=Other.Skin->GetSocketLocation(TEXT("spine_01"))+FVector(0,0,22);
                if(FVector::DistSquared(P,Chest)<34*34)Consider(P-Chest,Relative);
                if(!Enemy.severed&&Enemy.block){
                    FVector Shield=Other.Skin->GetSocketLocation(TEXT("hand_l"));
                    if(FVector::DistSquared(P,Shield)<42*42)Consider(P-Shield,Relative);
                }
            }
            if(F.speed>.1f){
                FHitResult Hit;
                FCollisionQueryParams Params(SCENE_QUERY_STAT(ArenaShoulder),false,Skin->GetOwner());
                if(Skin->GetWorld()->SweepSingleByChannel(Hit,From,P,FQuat::Identity,ECC_WorldStatic,
                    FCollisionShape::MakeSphere(11),Params))Consider(Hit.ImpactNormal,Velocity);
            }
        }
        Sway.hit(Side,Inward,Rearward,Closing);
        Sway.advance(Dt,Touch);
        Frame.Balance=Sway;
    }
};
