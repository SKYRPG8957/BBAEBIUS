// Included in FArenaRuntime. Reestablish presentation state separately from
// simulation, so loading cannot replay either a reward or the previous hit.
FRunJournal Journal;
unsigned SavedBout=0;
int64 SavedProgress=-1;
bool LocalSession()const{
    return !Verify&&!InputTest&&!Reel&&!TeamTest&&!NoonCheck&&!TrialReview&&
        !Meter.Run&&Probe.Frame<0&&!Practice.Reviewing&&!Dailies.Active()&&!Lounge.Active()&&!MatchCast;
}
bool Recordable()const{
    return LocalSession()&&!Title&&!Practice.Course.active&&!Arrival.active()&&!Story.active()&&
        !Boss.active()&&!Curtain.active()&&!Closing.playing(Duel)&&Duel.a.hp>0&&
        ((Duel.phase==Sand::Fight&&Duel.b.hp>0)||(InArmory()&&Visit.bout==Duel.boutId&&
            Visit.stage!=Sand::Shop::Visit::Depart&&!Visit.departed));
}
void ShowRecords(){
    CanContinue=Journal.Has(0)||Journal.Has(1);
    SaveLabel=CanContinue?Journal.Label(Journal.Latest()):FString();
}
int64 ProgressMark()const{
    if(Duel.phase==Sand::Fight)return 0;
    int64 Inventory=Duel.purse.gold*8LL+Duel.purse.weapon+1;
    for(int Id:Sand::Shop::Visit::slots)Inventory=4*Inventory+Duel.purse.model(Id);
    return 1+int(Visit.sold)+2*int(Visit.rested)+4*int(Duel.trials.answered)+8*int(Duel.packed.mask)+128*Inventory;
}
void SaveProgress(bool Manual){
    if(!Recordable()){
        if(Manual)Journal.Notify(BBA_TEXT("장면이 끝난 뒤 저장할 수 있습니다","Save after the scene ends"));
        return;
    }
    if(!Manual){
        if(Paused||(SavedBout==Duel.boutId&&SavedProgress==ProgressMark()))return;
        // Snapshot every accepted debit, including a materials-only failure.
        // The catalogue resumes after handover without replaying the charge.
        if(InArmory()&&Visit.stage!=Sand::Shop::Visit::Explore&&!Visit.shopping()&&
           Visit.stage!=Sand::Shop::Visit::Handover)return;
        if(Duel.phase==Sand::Fight&&Duel.roundTime<.1f)return;
    }
    if(!Journal.Write(Manual?FRunJournal::Manual:FRunJournal::Auto,Duel,Visit)){
        Journal.Notify(Manual?BBA_TEXT("저장 실패  ·  이전 기록이 유지됩니다","Save failed  ·  Previous save kept"):BBA_TEXT("자동 저장 실패  ·  이전 기록이 유지됩니다","Autosave failed  ·  Previous save kept"));
        return;
    }
    SavedBout=Duel.boutId;SavedProgress=ProgressMark();
    ShowRecords();
    if(Manual)Journal.Notify(BBA_TEXT("게임을 저장했습니다","Game saved"));
}
void RestoreRun(int Slot,int Keys){
    if(!Title||!LocalSession()||!Journal.Load(Slot,Duel,Visit)){
        StartMenu.flip(false);ShowRecords();return;
    }
    Store.Close();TrialScene.Close();Ending.Close();
    RetireGear();SkinImpact.Reset();Cuirass.Reset();
    Blade={};EdgeA={};EdgeB={};LastView={};Closing={};Loss={};Cadence.reset();
    Arrival={};Boss={};Boss.bout=Duel.boutId;
    Outcome.reset(Duel.boutId);Curtain={};ShowEpilogue=false;
    FallenBout=TraceBout=0;LastSlot=-1;LastFall={};
    Footwork[0]=FGroundContact{};Footwork[1]=FGroundContact{};
    Director=FFieldCamera{};Director.Fresh=true;Director.First=Duel.firstView;
    TrialBout=0;TrialHover=-1;TrialOver=0;
    if(Duel.phase==Sand::Reward)Duel.wait=FMath::Max(Duel.wait,2.7f);
    BlockedButtons=Keys;Visit.held=Keys;
    Title=Paused=Help=Confirm=PlayFilm=OpenRoom=false;
    StartMenu.flip(false);Panel.Close();
    Transition=true;Entrance=Slow=Intro=0;ReturnFade=.28f;
    SavedBout=Duel.boutId;SavedProgress=ProgressMark();
    ShowRecords();
}
