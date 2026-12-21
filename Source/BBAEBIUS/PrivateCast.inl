// A view of the host's immutable sample. The original renderer has a local
// hero, a close-up opponent and nine fixed story lanes. Online seat IDs are
// never supplied to those lane arrays, and the other rigs stay with their
// seats even when the closest opponent changes.
struct FPrivateCast {
    static constexpr int Count=Sand::Custom::MaxPlayers;
    struct SeatView {
        FPerformer Actor;
        FGroundContact Ground;
        Sand::Relic Drop{};
        Sand::Fighter Pose{};
        bool Initialized=false;
        unsigned Seen=0;
        Sand::Fighter::Touch Transfer{};
        int Level=-1;
        float LastDistance=-100;
        void Detail(float Distance,bool Close){
            auto* Skin=Actor.Skin;
            if(!Skin||Actor.Fallen)return;
            const int Last=Skin->GetSkeletalMeshAsset()->GetLODNum()-1;
            if(Last<=0)return;
            // Preserve faces, carried equipment, collision and the combat rig.
            // Only vertex density scales with distance. Approach at full detail.
            const int Wanted=Close||Distance<3.8f?0:
                Distance<6.f?FMath::Min(Last,2):Distance<10.f?FMath::Max(1,Last-1):Last;
            if(Level==Wanted||(Level>=0&&Wanted>Level&&FMath::Abs(Distance-LastDistance)<.6f))return;
            Skin->SetForcedLOD(Wanted+1);Level=Wanted;LastDistance=Distance;
        }
        void Release(){
            if(Actor.Skin&&IsValid(Actor.Skin)){
                Actor.ResetGearView();
                Actor.Skin->GetOwner()->Destroy();
            }
            Actor=FPerformer{};Ground=FGroundContact{};Drop={};Initialized=false;Seen=0;Transfer={};
        }
    };
    // SK_Levy is generated from the same recorded performer. Some older
    // cooks provide only one reduced mesh. Never use those for a close-up.
    TWeakObjectPtr<USkeletalMesh> FieldBody;
    static USkeletalMesh* MatchBody(USkeletalMesh* Full){
        if(!Full)return nullptr;
        auto* Asset=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/BBAEBIUS/Generated/SK_Levy.SK_Levy"));
        if(!Asset)return nullptr;
        const auto* CloseData=Full->GetResourceForRendering();
        const auto* FieldData=Asset->GetResourceForRendering();
        if(!CloseData||!FieldData||!CloseData->LODRenderData.Num()||!FieldData->LODRenderData.Num())return nullptr;
#if !UE_BUILD_SHIPPING
        UE_LOG(LogTemp,Display,TEXT("ARENA_ROOM meshes base=%u field=%u last=%u levels=%d"),
            CloseData->LODRenderData[0].GetNumVertices(),FieldData->LODRenderData[0].GetNumVertices(),
            FieldData->LODRenderData.Last().GetNumVertices(),FieldData->LODRenderData.Num());
#endif
        if(FieldData->LODRenderData.Num()<2||Full->GetSkeleton()!=Asset->GetSkeleton()||
            CloseData->LODRenderData[0].GetNumVertices()!=FieldData->LODRenderData[0].GetNumVertices()||
            Asset->GetRefSkeleton().GetNum()!=Full->GetRefSkeleton().GetNum()||
            Asset->GetMaterials().Num()!=Full->GetMaterials().Num())return nullptr;
        for(int I=0;I<Full->GetMaterials().Num();++I)
            if(Full->GetMaterials()[I].MaterialSlotName!=Asset->GetMaterials()[I].MaterialSlotName)return nullptr;
        for(int I=0;I<Full->GetRefSkeleton().GetNum();++I)
            if(Full->GetRefSkeleton().GetBoneName(I)!=Asset->GetRefSkeleton().GetBoneName(I))return nullptr;
        return Asset;
    }
    TUniquePtr<Sand::Game> Saved;
    SeatView Seats[Count+1];
    FFieldCamera SavedView;
    int Other=Count;
    float Strike=0,Hurt=0,Deflect=0,FocusFor=0;
    unsigned LoadRevision=0;
    Sand::ImpactRoute::Batch Nearby{};
    Sand::DirectionInput Mouse;
    Sand::ReturnGesture ReturnInput;
    Sand::DirectionInput::Result Cursor{};
    unsigned Round=0;
    Sand::Custom::Room Entrants{};
    int Blocked=0;
    using Participant=Sand::Custom::Seat;
    static_assert(Sand::ArenaKit::Count==Sand::Custom::ChampionCount);
    static_assert(Sand::ArenaKit::Variants==Sand::Custom::VariantCount);
    static_assert(Sand::ArenaKit::Minwoo==Sand::Custom::Minwoo);
    // Negative styles retain the original facial mesh and materials. Remote
    // Minwoo uses its skinned hair cards instead of another full hair groom.
    static int Style(const Participant& S,bool Local=false){
        return S.hero==Sand::Custom::Minwoo?(Local?-1:-2):S.hero;
    }
    static int Gear(const Participant& S){return Sand::ArenaKit::pack(S.hero,S.weapon,S.variant);}
    int Built=0,Scan=0;
    bool Notified=false;
    TUniquePtr<Sand::Custom::Battle> Lineup;
    FRenderCommandFence FieldFence;
    int FieldFrames=0;
    // The title loads meshes but does not submit a field with twenty
    // performers and their effects. Wait for that first submission too.
    bool FieldDrawn(){
        if(!FApp::CanEverRender())return true;
        ++FieldFrames;
        if(FieldFrames==2)FieldFence.BeginFence(FRenderCommandFence::ESyncDepth::RHIThread);
        return FieldFrames>=4&&FieldFence.IsFenceComplete();
    }
    // Prepare real equipment and meshes while gameplay is still locked. Keep
    // ownership per seat and share the preparations with the live field.
    template<class RuntimeType> bool Prepare(RuntimeType& R,UWorld* World){
        const auto& M=R.Lounge.Link->Match;
        const auto& Local=M.room.seats[M.local];
        if(!Saved){
            Saved=MakeUnique<Sand::Game>(R.Duel);SavedView=R.Director;LoadRevision=M.revision;
            R.Duel.a.school=Local.weapon==2?Sand::School::Hoplomachus:Sand::School::Open;
            R.Duel.a.weapon=int(Local.weapon==1);R.Duel.purse.mace=Local.weapon==1;
            UCastMotion::PrimeMovement();
            Built=1;
            return false; // one title pass loads the local fighter's kit
        }
        const int Total=M.room.count(0)+M.room.count(1);
        if(!FApp::CanEverRender()){Built=Total;return true;}
        bool Adaptive=Total>4;
#if !UE_BUILD_SHIPPING
        if(FParse::Param(FCommandLine::Get(),TEXT("RoomBaseline")))Adaptive=false;
#endif
        if(!Scan&&Adaptive&&R.Hero.Skin){
            FieldBody=MatchBody(R.Hero.Skin->GetSkeletalMeshAsset());
#if !UE_BUILD_SHIPPING
            UE_LOG(LogTemp,Display,TEXT("ARENA_ROOM adaptive_mesh=%d"),int(FieldBody.IsValid()));
#endif
        }
        int Budget=Total>12?4:2;
        while(Scan<Count&&Budget>0){
            const int I=Scan++;
            const auto& Seat=M.room.seats[I];
            if(!Seat.present||I==M.local)continue;
            Sand::Fighter Model{};
            Model.slot=Seat.team==Local.team?5:0;
            Model.school=Seat.weapon==2?Sand::School::Hoplomachus:Sand::School::Open;
            Model.weapon=int(Seat.weapon==1);
            Model.p={0,0,-20.f};
            auto& Rig=Seats[I].Actor;
            Rig.Update(World,Model,Style(Seat),R.Clock,1.f/60,false,Gear(Seat),{},FieldBody.Get(),true);
            Rig.Skin->GetOwner()->SetActorHiddenInGame(true);
            Rig.Skin->SetComponentTickEnabled(false);
            ++Built;--Budget;
        }
        return Scan==Count;
    }
    template<class RuntimeType> void Begin(RuntimeType& R,APlayerController* PC,bool Preview){
        const auto& M=R.Lounge.Link->Match;
        if(!Saved){Saved=MakeUnique<Sand::Game>(R.Duel);SavedView=R.Director;}
        for(auto& Seat:Seats)if(Seat.Actor.Skin){
            Seat.Actor.Skin->SetComponentTickEnabled(true);
            Seat.Actor.Skin->GetOwner()->SetActorHiddenInGame(false);
        }
        R.RetireGear();
        R.Duel=Sand::Game{};
        auto& G=R.Duel;
        G.field=G.playerView=true;G.extendedStory=false;G.entry={};
        G.yaw=M.room.seats[M.local].team?Sand::Tau*.5f:0;
        G.elevation=.085f;G.phase=Sand::Fight;G.traceMelee=false;
        Round=M.room.round+unsigned(Preview);
        // Keep the lineup for the results even after the last rival quits.
        // Never restore a departed actor or insert an old seat into play.
        if(Entrants.round!=Round||!Entrants.seats[M.local].present){
            Entrants=M.room;Entrants.round=Round;
        }
        if(Preview){
            LoadRevision=M.revision;
            auto Setup=M.room;Setup.round=Round;
            Lineup=MakeUnique<Sand::Custom::Battle>();
            Lineup->start(Setup);
        }
        G.boutId=0x5200000u+Round;
        R.Director.Fresh=true;R.Title=false;R.Transition=true;
        R.OverSettings=false;R.Hover=Folio::Link::NoneHere;
        if(R.Rival.Skin){
            R.Rival.Skin->GetOwner()->SetActorHiddenInGame(true);
            R.Rival.Skin->SetComponentTickEnabled(false);
        }
        Mouse.reset();ReturnInput={};Cursor={};
        Blocked=ReadButtons(PC);
    }
    template<class RuntimeType> void End(RuntimeType& R){
        for(auto& Slot:Seats)if(Slot.Actor.Skin)Slot.Release();
        if(R.Rival.Skin)R.Rival.Skin->SetComponentTickEnabled(true);
        R.RetireGear();
        R.SkinImpact.Reset();R.Cuirass.Reset();
        if(Saved){R.Duel=*Saved;R.Director=SavedView;}
        R.Title=true;R.Director.Fresh=true;R.LastSlot=-1;R.Transition=true;
        R.Blade.cancel();R.Footwork[0]=FGroundContact{};R.Footwork[1]=FGroundContact{};
    }
    template<class RuntimeType> Sand::Custom::Input Controls(RuntimeType& R,APlayerController* PC,float Dt){
        auto& G=R.Duel;
        const auto Press=[&](FKey K){return PC->WasInputKeyJustPressed(K);};
        int Keys=ReadButtons(PC);
        const bool Active=R.Lounge.Modal<0&&FApp::HasFocus()&&R.Lounge.Link->Match.room.stage==Sand::Custom::Stage::Playing;
        if(!Active){Blocked|=Keys;Mouse.reset();ReturnInput={};Cursor={};return {0,G.yaw,G.elevation,Sand::BladeLine::Free,false,G.firstView,true};}
        Blocked&=Keys;Keys&=~Blocked;
        R.Director.Controls(Press(EKeys::V),(Keys&Sand::Focus)?0:
            int(Press(EKeys::MouseScrollUp))-int(Press(EKeys::MouseScrollDown)));
        G.firstView=R.Director.First;
        G.freeLook=PC->IsInputKeyDown(EKeys::LeftAlt)&&!G.firstView;
        float X=0,Y=0;PC->GetInputMouseDelta(X,Y);
        const auto Look=R.Tune.look(X,Y,(Keys&Sand::Focus)!=0);
        const bool Preparing=G.a.held||((Keys&(Sand::Light|Sand::Heavy))&&G.a.cool<=.16f&&!(Keys&Sand::Guard));
        const float Ratio=(Keys&Sand::Focus)?R.Tune.tracking*.01f:1.f;
        Cursor=Mouse.drag(Dt,X*Ratio,Y*Ratio,G.firstView,(Keys&Sand::Focus)!=0,Preparing);
        const unsigned Recut=ReturnInput.request(G,Keys,Dt,X*Ratio,Y*Ratio,Cursor.capture);
        if(Preparing&&!G.a.swing&&(G.firstView||(Keys&Sand::Focus)))
            ReturnInput.draw(G,Mouse.strokeLine());
        if(Cursor.capture||FMath::Abs(X)+FMath::Abs(Y)>.1f)R.Director.Manual=.17f;
        const float LookShare=Sand::chargeLook(Cursor.capture,Preparing);
        if(LookShare>0){
            const float Turn=float(!!(Keys&Sand::TurnRight)-!!(Keys&Sand::TurnLeft));
            G.rotateView(Sand::lookTurn(Look.yaw*LookShare)+Turn*Dt*2.5f,Look.pitch*LookShare);
            if(Cursor.recenter&&Other<Count)G.trackEnemy();
        }
        const auto Line=Recut?Sand::DirectionInput::opposite(G.a.cut):
            Preparing?Cursor.line:Sand::BladeLine::Free;
        return {Sand::bodyActive(G.a)?Keys:0,G.yaw,G.elevation,Line,G.freeLook,G.firstView,false,Recut};
    }
    template<class RuntimeType> void Present(RuntimeType& R,float Dt){
        auto& M=R.Lounge.Link->Match;
        auto& G=R.Duel;
        const auto& B=Lineup?*Lineup:M.battle;
        const int Self=M.local,Faction=M.room.seats[Self].team;
        Strike=FMath::Max(0.f,Strike-Dt);Hurt=FMath::Max(0.f,Hurt-Dt);
        G.clearAudioEvents();G.roundTime=B.time;G.time=G.elapsed=B.time;G.climate=B.climate;
        // The host alone moves fighters. A remote view rebuilds residue
        // from confirmed touches, including those outside its current lock.
        if(M.hosting&&!Lineup)G.ground=B.ground;
        else{
            if(G.ground.bout!=M.room.round)G.ground.reset(M.room.round);
            const float Frame=FMath::Min(.10f,Dt);
            G.ground.advance(Frame,B.climate.rain);
            for(int I=0;I<Count;++I)if(M.room.seats[I].present)
                G.ground.collect(I,B.fighters[I],0,Frame);
        }
        G.shake=FMath::Max(0.f,G.shake-Dt);G.cheer=FMath::Max(0.f,G.cheer-Dt*.58f);
        G.impact=FMath::Max(0.f,G.impact-Dt*4);
        Deflect=FMath::Max(0.f,Deflect-Dt);FocusFor=FMath::Max(0.f,FocusFor-Dt);
        Nearby={};
        bool Fresh[Count+1]{};
        int Next=B.focus(M.room,Self);
        if(FocusFor>0&&Other<Count&&M.room.seats[Other].present&&Sand::bodyActive(B.fighters[Other])&&
           (B.fighters[Self].p-B.fighters[Other].p).len()<3.2f)Next=Other;
        float Best=1.e6f;
        // Keep watching the same visible rival on death until they depart.
        if(Next<0&&Other<Count&&M.room.seats[Other].present)Next=Other;
        if(Next<0)for(int I=0;I<Count;++I){
            if(!M.room.seats[I].present||M.room.seats[I].team==Faction)continue;
            const float D=(B.fighters[I].p-B.fighters[Self].p).len()+(Sand::bodyActive(B.fighters[I])?0.f:100.f);
            if(D<Best){Best=D;Next=I;}
        }
        if(Next<0)Next=Count;
        for(int I=0;I<Count;++I){
            auto& Seat=Seats[I];
            if(!M.room.seats[I].present){
                if(Seat.Initialized)Seat.Release();
                continue;
            }
            const auto& Current=B.fighters[I];
            const Sand::V Old=Seat.Pose.p;
            Seat.Pose=Current;
            Seat.Pose.bareHead=M.room.seats[I].hero==Sand::Custom::Minwoo;
            Seat.Pose.slot=I!=Self&&M.room.seats[I].team==Faction?5:0;
            if(!M.hosting&&Seat.Initialized&&Current.hp>0&&(Current.p-Old).len()<1.75f){
                const float Weight=1.f-FMath::Exp(-(I==Self?62.f:30.f)*Dt);
                Seat.Pose.p=Sand::mix(Old,Current.p,Weight);
            }
            if(Current.severed&&!Current.slung()&&!Seat.Drop.active&&!Current.gear.shieldBroken)
                Seat.Drop.drop(Seat.Pose,3,Current.push);
            if(Seat.Drop.active)Seat.Drop.step(Dt);
            if(Current.touchSerial!=Seat.Seen){
                Seat.Seen=Current.touchSerial;
                Fresh[I]=true;
                const auto& Touch=Current.touch(Current.touchSerial);
                const bool Guard=Touch.guarded||Touch.parried;
                // The host resolves a stance, not a client socket sweep.
                // Attribute the print to the confirmed attacker, not focus.
                const int Source=B.lastHitBy[I];
                if(Source>=0&&Source<Count&&Source!=I&&M.room.seats[Source].present&&
                   Sand::WetEdge::cut(Touch))Seats[Source].Transfer=Touch;
                if(I==Self){
                    if(Guard)Deflect=.24f;
                    else Hurt=.32f;
                    G.shake=FMath::Max(G.shake,Guard?.06f:.18f);
                }
                if(B.lastHitBy[I]==Self){
                    if(Guard)Deflect=.19f;
                    else Strike=.23f;
                    G.shake=FMath::Max(G.shake,Guard?.045f:.12f);
                    Next=I;FocusFor=.48f;
                }
                G.cheer=.85f;
                if(I==Self||B.lastHitBy[I]==Self)G.impact=.67f;
            }
            Seat.Initialized=true;
        }
        if(Next!=Other){
            // Focus is a display lane, not a new match. A new opponent must
            // never inherit a previous wound emitter, sound or contact edge.
            Other=Next;
            const auto& Pose=Seats[Other].Pose;
            const unsigned Seen=Pose.touchSerial-unsigned(Fresh[Other]&&Pose.touchSerial);
            R.Flow.roster[1]={};R.Flow.roster[1].seen=Seen;
            R.Drops.outlets[1]={};
            R.Impacts.route.seen[1]=Seen;
            R.Impacts.route.swing[1]=Pose.swingSerial-unsigned(Pose.swingSerial&&(M.sounds[Other<Count?Other:Self]&Sand::Whoosh));
            R.EdgeB={};R.Footwork[1]=FGroundContact{};
        }
        G.a=Seats[Self].Pose;G.purse.mace=G.a.weapon!=0;
        if(Other==Count){
            Seats[Count].Pose={};
            Seats[Count].Pose.p={-50.f,0,-10.f};
        }
        G.b=Seats[Other].Pose;
        if(FieldBody.IsValid())for(int I=0;I<Count;++I){
            if(I==Self||!M.room.seats[I].present)continue;
            const float Distance=(Seats[I].Pose.p-G.a.p).len();
            Seats[I].Detail(Distance,I==Other&&Distance<6.5f);
        }
        for(int I=0;I<Count;++I){
            const int Flags=M.consume(I);
            if(!Flags||!M.room.seats[I].present)continue;
            const int Bit=I==Self?1:I==Other?2:0;
            if(!Bit){
                const auto& Victim=Seats[I].Pose;
                if(Fresh[I]&&(Flags&(Sand::Clash|Sand::Hit))&&(Victim.p-G.a.p).len()<15.f){
                    const auto& Touch=Victim.touch(Victim.touchSerial);
                    Nearby.add(Sand::ImpactRoute::describe(-1,Victim,Touch,{},5+6*Touch.load));
                }
                continue;
            }
            G.sounds|=Flags;
            if(Flags&Sand::StepDust)G.steps|=Bit;
            if(Flags&Sand::Whoosh)G.swishes|=Bit;
            if(Flags&(Sand::Clash|Sand::Hit)){
                G.contacts|=Bit;
                if(Flags&Sand::Clash)G.blocks|=Bit;
                const auto& Victim=B.fighters[I];
                G.strikeSpeed[Bit-1]=Victim.touchSerial?5+6*Victim.touch(Victim.touchSerial).load:6;
                if(Victim.touchSerial&&Victim.touch(Victim.touchSerial).parried)G.deflections|=Bit;
            }
        }
        G.debris[3]=Seats[Self].Drop;
    }
    template<class RuntimeType> void Others(RuntimeType& R,UWorld* World,float Dt){
        const auto& M=R.Lounge.Link->Match;
        const auto& G=R.Duel;
#if !UE_BUILD_SHIPPING
        const double BeginActors=FPlatformTime::Seconds();
#endif
        for(int I=0;I<Count;++I){
            if(I==M.local||I==Other||!M.room.seats[I].present)continue;
            auto& View=Seats[I];
            auto& Man=View.Actor;
            const auto& F=View.Pose;
#if !UE_BUILD_SHIPPING
            const double T0=FPlatformTime::Seconds();
#endif
            Man.Update(World,F,Style(M.room.seats[I]),R.Clock,Dt,false,Gear(M.room.seats[I]),{},FieldBody.Get(),true);
#if !UE_BUILD_SHIPPING
            const double T1=FPlatformTime::Seconds();
#endif
            if((G.a.p-F.p).len()<12.f)
                View.Ground.Update(Man,F,R.Hero,G.a,R.Terrain,G,Dt,false);
            else if(Man.Pose)Man.Pose->Ground={};
            Man.Weapons(F,G.a,View.Drop);
#if !UE_BUILD_SHIPPING
            if(R.RoomTest.Measure&&(FPlatformTime::Seconds()-T0)>.006)
                UE_LOG(LogTemp,Display,TEXT("ARENA_RIG seat=%d update=%.2f hands=%.2f"),I,(T1-T0)*1000.,(FPlatformTime::Seconds()-T1)*1000.);
#endif
        }
#if !UE_BUILD_SHIPPING
        if(R.RoomTest.Measure){
            const double Cost=(FPlatformTime::Seconds()-BeginActors)*1000.;
            if(Cost>12)UE_LOG(LogTemp,Display,TEXT("ARENA_ROOM ensemble_ms=%.1f"),Cost);
        }
#endif
    }
};
