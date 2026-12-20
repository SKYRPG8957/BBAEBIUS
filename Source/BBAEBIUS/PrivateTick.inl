// All gameplay inputs are diverted before story hit tests and pause handling.
// The simulation keeps advancing when a player opens the leave confirmation.
static bool TickPrivateRoom(FArenaRuntime& R,APlayerController* PC,UWorld* World,float Delta){
    auto& L=R.Lounge;
    L.Pointer(PC);
    const bool TitleAvailable=R.Title&&!R.Confirm&&!R.Help&&!R.Paused&&!R.Story.active()&&
        !R.Verify&&!R.InputTest&&!R.Reel&&!R.TeamTest&&R.Probe.Frame<0&&!R.Meter.Run;
    L.Over=TitleAvailable&&R.StartMenu.open&&!L.Active()&&L.Point(Folio::StartBook::area(Folio::StartBook::Multiplayer));
    const bool Open=TitleAvailable&&(R.OpenRoom||PC->WasInputKeyJustPressed(EKeys::Four)||
        (L.Over&&PC->WasInputKeyJustPressed(EKeys::LeftMouseButton)));
    R.OpenRoom=false;
#if !UE_BUILD_SHIPPING
    if(R.RoomTest.Enabled())R.RoomTest.Before(L);
    else
#endif
    if(L.Active())L.Keys(PC);
    else if(Open){R.Hover=Folio::Link::NoneHere;R.OverSettings=false;L.Enter();}
    else return false;
    const double Now=FPlatformTime::Seconds();
    const float Elapsed=L.Clock>0?float(FMath::Max(0.,Now-L.Clock)):0.f;
    L.Clock=Now;
    Sand::Custom::Input Controls{};
    if(R.MatchCast&&L.InBattle())Controls=R.MatchCast->Controls(R,PC,Delta);
#if !UE_BUILD_SHIPPING
    if(R.RoomTest.Enabled())R.RoomTest.Step(L,Controls,Elapsed);
#endif
    L.Pump(Elapsed,Controls);
    using Phase=Sand::Custom::Stage;
    const auto* Match=L.Link&&L.Active()&&L.Link->Match.joined()?&L.Link->Match:nullptr;
    const bool Loading=Match&&Match->room.stage==Phase::Loading;
    if(R.MatchCast){
        const bool Preview=R.MatchCast->Lineup&&Match&&Match->room.stage!=Phase::Lobby&&
            Match->revision==R.MatchCast->LoadRevision;
        if(!Preview&&(!L.InBattle()||R.MatchCast->Round!=Match->room.round)){
            R.MatchCast->End(R);R.MatchCast.Reset();L.Loaded=0;
        }
    }
    if(R.Primed&&(!Loading||R.Primed->LoadRevision!=Match->revision)){
        R.Primed->End(R);R.Primed.Reset();L.Loaded=0;
    }
    if(Loading&&!R.MatchCast){
        if(!R.Primed)R.Primed=MakeUnique<FPrivateCast>();
        const bool Built=R.Primed->Prepare(R,World);
        L.Loaded=R.Primed->Built;
        if(Built){
            R.MatchCast=MoveTemp(R.Primed);
            R.MatchCast->Begin(R,PC,true);
        }
    }
    R.Clock+=Delta;
    if(L.InBattle()){
        if(!R.MatchCast){
            R.MatchCast=MakeUnique<FPrivateCast>();
            R.MatchCast->Begin(R,PC,false);
        }
        if(R.MatchCast->Lineup){
            R.MatchCast->Lineup.Reset();
            R.MatchCast->Blocked=ReadButtons(PC);
        }
        L.Loaded=0;
    }
    if(R.MatchCast){
        R.MatchCast->Present(R,Delta);
        if(Loading&&!R.MatchCast->Notified&&R.MatchCast->FieldDrawn()){
            R.MatchCast->Notified=L.Link->Command(Sand::Custom::Action::Prepared)==Sand::Custom::Error::Ok;
        }
    }else{
        R.Duel.clearAudioEvents();
        R.Duel.time+=Delta;
    }
#if !UE_BUILD_SHIPPING
    if(R.RoomTest.Enabled())R.RoomTest.Observe(L);
#endif
    return true;
}
