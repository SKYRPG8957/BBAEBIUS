// Included in FArenaRuntime. Both PCM banks outlive the state that borrows
// them, including the last queued render. Files are read once on startup.
TArray<int16> InstrumentBank;
TArray<uint8> SpeechBank;
TArray<uint8> StandBank;
Sand::StandSound Stands;
Sand::SceneVoices Track;
#if !UE_BUILD_SHIPPING
unsigned LastSpoken=0;
#endif
FCrowdStoneView CrowdStones;
bool SilentDevice=FParse::Param(FCommandLine::Get(),TEXT("nosound"));
static FString CueText(std::string_view Span){
    if(Span.empty())return FString();
    const FUTF8ToTCHAR Decoded(Span.data(),int32(Span.size()));
    return FString(Decoded.Length(),Decoded.Get());
}
void LoadTracks(){
    static_assert(sizeof(int16)==2,"BBS1");
#if WITH_EDITOR
    const FString CrowdFile=FPaths::ProjectSavedDir()/TEXT("Stand.bsc");
    const FString Instruments=FPaths::ProjectSavedDir()/TEXT("Battle.bbs");
    const FString Speech=FPaths::ProjectSavedDir()/TEXT("Voice/Arena.vox");
#else
    const FString CrowdFile=FPaths::Combine(FPlatformProcess::BaseDir(),TEXT("Stand.bsc"));
    const FString Instruments=FPaths::Combine(FPlatformProcess::BaseDir(),TEXT("Battle.bbs"));
    const FString Speech=FPaths::Combine(FPlatformProcess::BaseDir(),TEXT("Arena.vox"));
#endif
    const int64 CrowdSize=IFileManager::Get().FileSize(*CrowdFile);
    if(CrowdSize>=16&&CrowdSize<=int64(Sand::StandSound::MaxBytes)){
        TUniquePtr<FArchive> Reader(IFileManager::Get().CreateFileReader(*CrowdFile));
        if(Reader&&Reader->TotalSize()==CrowdSize){
            StandBank.SetNumUninitialized(int32(CrowdSize));
            Reader->Serialize(StandBank.GetData(),CrowdSize);
            if(Reader->IsError()||!Stands.bind(StandBank.GetData(),StandBank.Num()))StandBank.Empty();
        }
    }
    Stands.ambience(Stands.ready());
    if(CrowdSize>=0&&!StandBank.Num())UE_LOG(LogTemp,Warning,TEXT("Invalid Stand.bsc. Keeping stadium ambience."));
    UE_LOG(LogTemp,Display,TEXT("ARENA_STANDS loaded=%d size=%d"),int32(Stands.ready()),StandBank.Num());
    constexpr int32 Words=Sand::BattleScore::BankWords;
    const int64 Length=IFileManager::Get().FileSize(*Instruments);
    bool Bound=false;
    if(Length==Words*2){
        TUniquePtr<FArchive> Reader(IFileManager::Get().CreateFileReader(*Instruments));
        if(Reader&&Reader->TotalSize()==Length){
            InstrumentBank.SetNumUninitialized(Words);
            Reader->Serialize(InstrumentBank.GetData(),Length);
            Bound=!Reader->IsError()&&Track.score.bind(InstrumentBank.GetData(),Words);
        }
    }
    if(!Bound)InstrumentBank.Empty();
    const int64 DialogueSize=IFileManager::Get().FileSize(*Speech);
    if(DialogueSize>=16&&DialogueSize<=int64(Sand::DialogueBank::MaxBytes)){
        TUniquePtr<FArchive> Reader(IFileManager::Get().CreateFileReader(*Speech));
        if(Reader&&Reader->TotalSize()==DialogueSize){
            SpeechBank.SetNumUninitialized(int32(DialogueSize));
            Reader->Serialize(SpeechBank.GetData(),DialogueSize);
            if(Reader->IsError()||!Track.voices.load(SpeechBank.GetData(),SpeechBank.Num()))SpeechBank.Empty();
        }
    }
    if(DialogueSize>=0&&!SpeechBank.Num())UE_LOG(LogTemp,Warning,TEXT("Invalid Arena.vox. Using scene captions."));
    UE_LOG(LogTemp,Display,TEXT("ARENA_CUES instruments=%d voices=%d rate=%d"),
        Bound?Sand::BattleScore::Tracks:0,int32(Track.voices.count()),Sand::BattleScore::Rate);
}
bool KingSpeaking()const{return !Title&&!Paused&&Track.king();}
void SyncTrack(){
    using Show=Sand::SceneVoices;
    const auto Where=Show::classify(Duel,Title,Arrival,Boss.active()||Pages.active(),Curtain.active(),InArmory());
    Track.begin(Duel,Where,Paused,Muted,Tune.score,MatchCast?0:Tune.dialogue);
    if(MatchCast&&Track.voices.active())Track.voices.stop();
    Mixer.bed.music=Track.ownsMusic()?0.f:Sand::cap(Tune.score*.01f);
    // Retire the old oscillator from the first sample, including the
    // 24 kHz bed's gain smoothing tail on a freshly opened title.
    if(Track.ownsMusic())Mixer.bed.musicLevel=0.f;
}
void SpectatorSound(){
    SyncTrack();
    if(!Paused&&!MatchCast){
        Closing.parting(Duel,[&](){return Track.parting(Duel);});
        if(Closing.owns(Duel)&&Closing.skipped&&(Closing.farewell||Closing.voiced))Track.voices.stop();
    }
    Track.audience(Spectators,[&](const Sand::Spectacle::Event& E){
        const Sand::V Offset=E.point-Duel.a.p;
        const float Distance=Offset.len();
        const float Pan=Sand::dot(Offset.unit(),Duel.forward().right());
        const float Gain=Sand::cap(.92f/(1.f+.38f*Distance))*(.5f+.5f*E.strength);
        if(Mixer.ready){
            Mixer.play(0,3,.38f*Gain,Pan,1.44f,Distance/343.f,.92f,-1,132);
            Mixer.play(6,3,.25f*Gain,Pan,1.35f,Distance/343.f+.027f,.72f,-1,114);
        }else Mixer.bed.gravel(Gain,0);
    },Closing.defer(Duel));
    Closing.speech(Duel,Track.voices.caption().duration);
}
void SceneSound(){
    SyncTrack();
    Stands.update(Duel,Spectators,Track.space,Paused,Tune.foley);
#if !UE_BUILD_SHIPPING
    if(StandCheck&&(CheckFrame==2448||CheckFrame==736||CheckFrame==1680)){
        const auto& Activity=Stands.activity();
        const auto& Started=Activity.starts;
        UE_LOG(LogTemp,Display,TEXT("ARENA_STANDS frame=%d active=%u rise=%u win=%u protest=%u boo=%u whoop=%u clap=%u murmur=%u"),
            CheckFrame,Activity.playing,Started[0],Started[1],Started[2],Started[3],Started[4],Started[5],Started[6]);
    }
#endif
    if(Paused||MatchCast||Practice.Course.active)return;
    if(Arrival.active())Track.entrance(Arrival.shot);
    else if(Pages.active()){if(Pages.call)Track.line(Pages.page().cue,true);}
    else if(Boss.active()){
        if(Boss.call){
            Track.introduce(Duel.level);
            Boss.speech(Track.voices.caption().duration);
        }
    }
    else if(InArmory())Track.merchant(Visit,&Duel.purse);
    else if(!Curtain.active()){Track.contact(Duel);Track.exchange(Duel);}
#if !UE_BUILD_SHIPPING
    const auto CurrentCue=Track.voices.caption();
    if(CurrentCue.id!=LastSpoken){
        LastSpoken=CurrentCue.id;
        if(LastSpoken)UE_LOG(LogTemp,Display,TEXT("ARENA_SPEECH frame=%d cue=%s id=%u duration=%.3f space=%d"),
            CheckFrame,*CueText(CurrentCue.event),unsigned(LastSpoken),CurrentCue.duration,int(Track.space));
    }
#endif
}
void MixVoices(int16* Stereo,int Frames){
    Stands.mix(Stereo,Frames,Muted);
    Loss.hush(Duel,Stereo,Frames,Muted||Paused||Title||Curtain.active());
    Track.mix(Stereo,Frames,Muted);
}
