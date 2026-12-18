// Included in FArenaRuntime. Both PCM banks outlive the state that borrows
// them, including the last queued render. Files are read once on startup.
TArray<int16> InstrumentBank;
TArray<uint8> SpeechBank;
Sand::SceneVoices Track;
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
    const FString Instruments=FPaths::ProjectSavedDir()/TEXT("Battle.bbs");
    const FString Speech=FPaths::ProjectSavedDir()/TEXT("Voice/Arena.vox");
#else
    const FString Instruments=FPaths::Combine(FPlatformProcess::BaseDir(),TEXT("Battle.bbs"));
    const FString Speech=FPaths::Combine(FPlatformProcess::BaseDir(),TEXT("Arena.vox"));
#endif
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
    const auto Where=Show::classify(Duel,Title,Arrival,Boss.active(),Curtain.active(),InArmory());
    Track.begin(Duel,Where,Paused,Muted,Tune.score,Tune.dialogue);
    Mixer.bed.music=Track.ownsMusic()?0.f:Sand::cap(Tune.score*.01f);
}
void SpectatorSound(){
    SyncTrack();
    Track.audience(Spectators,[&](const Sand::Spectacle::Event& E){
        const Sand::V Offset=E.point-Duel.a.p;
        const float Distance=Offset.len();
        const float Pan=Sand::dot(Offset.unit(),Duel.forward().right());
        const float Gain=Sand::cap(.92f/(1.f+.38f*Distance))*(.5f+.5f*E.strength);
        if(Mixer.ready){
            Mixer.play(0,3,.38f*Gain,Pan,1.44f,Distance/343.f,.92f,-1,132);
            Mixer.play(6,3,.25f*Gain,Pan,1.35f,Distance/343.f+.027f,.72f,-1,114);
        }else Mixer.bed.gravel(Gain,0);
    });
}
void SceneSound(){
    SyncTrack();
    if(Paused)return;
    if(Arrival.active())Track.entrance(Arrival.shot);
    else if(Boss.active()&&Boss.call)Track.introduce(Duel.level);
    else if(InArmory())Track.merchant(Visit);
    else Track.contact(Duel);
}
void MixVoices(int16* Stereo,int Frames){Track.mix(Stereo,Frames,Muted);}
