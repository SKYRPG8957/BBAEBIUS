// The launcher replaces its install tree. Save games belong to the OS user,
// independently of build version and EXE location. Never stage this directory.
struct FRunJournal {
    using Codec=Sand::RunSave;
    using State=Codec::Info;
    static constexpr int Manual=0,Auto=1;
    FString Directory=FPaths::Combine(FPlatformProcess::UserSettingsDir(),TEXT("BBAEBIUS"),TEXT("SaveGames"));
    int Copy[2]={-1,-1};
    State Entry[2]{};
    FString Toast;
    double Until=0;
    FString File(int Slot,int Side)const{
        return Directory/FString::Printf(TEXT("%s-%d.bbr"),Slot==Manual?TEXT("Quicksave"):TEXT("Autosave"),Side);
    }
    bool Has(int Slot)const{return Slot>=0&&Slot<=1&&Copy[Slot]>=0;}
    int Latest()const{return Entry[Manual].sequence>=Entry[Auto].sequence?Manual:Auto;}
    static const TCHAR* Difficulty(Sand::StoryDifficulty Level){
        return Level==Sand::StoryDifficulty::Hard?BBA_TEXT("어려움","Hard"):
            Level==Sand::StoryDifficulty::Easy?BBA_TEXT("쉬움","Easy"):BBA_TEXT("중간","Normal");
    }
    FString Label(int Slot)const{
        if(!Has(Slot))return {};
        const auto& Stamp=Entry[Slot];
        const FString Mode=Stamp.series==Sand::Series::Story?
            BBA_FORMAT("스토리 %s","Story %s",Difficulty(Stamp.difficulty)):
            Stamp.series==Sand::Series::Infinite?BBA_TEXT("무한 도전","Endless"):BBA_TEXT("고전 결투","Classic duel");
        return BBA_FORMAT("%s  ·  %d전  ·  %s  ·  %d 금화","%s  ·  Bout %d  ·  %s  ·  %d gold",*Mode,Stamp.level,
            Stamp.room?BBA_TEXT("대장간","Forge"):BBA_TEXT("경기장","Arena"),Stamp.gold);
    }
    void Notify(const TCHAR* Message){Toast=Message;Until=FPlatformTime::Seconds()+2.7;}
    bool LoadFile(const FString& Path,Sand::Game& Game,Sand::Shop::Visit& Visit,State& Stamp)const{
        TUniquePtr<FArchive> Reader(IFileManager::Get().CreateFileReader(*Path));
        if(!Reader||Reader->TotalSize()<18||Reader->TotalSize()>Codec::MaxBytes)return false;
        TArray<uint8> Data;
        Data.SetNumUninitialized(int32(Reader->TotalSize()));
        Reader->Serialize(Data.GetData(),Data.Num());
        return !Reader->IsError()&&Codec::decode(Data.GetData(),Data.Num(),Game,Visit,Stamp);
    }
    void Scan(){
        auto Candidate=MakeUnique<Sand::Game>();
        Sand::Shop::Visit Stock;
        for(int Slot=0;Slot<2;++Slot){
            Copy[Slot]=-1;Entry[Slot]={};
            for(int Side=0;Side<2;++Side){
                State Stamp;
                if(LoadFile(File(Slot,Side),*Candidate,Stock,Stamp)&&Stamp.sequence>Entry[Slot].sequence){
                    Entry[Slot]=Stamp;Copy[Slot]=Side;
                }
            }
        }
    }
    bool Write(int Slot,Sand::Game& Game,Sand::Shop::Visit& Visit){
        // Write only the inactive generation. A crash, full drive or failed
        // verification cannot invalidate the last successful save.
        auto& Files=IFileManager::Get();
        if(!Files.DirectoryExists(*Directory)&&!Files.MakeDirectory(*Directory,true))return false;
        const auto Serial=Entry[Latest()].sequence+1;
        const auto Bytes=Codec::encode(Game,Visit,Serial);
        if(Bytes.empty())return false;
        const int Side=Copy[Slot]==0?1:0;
        const FString Dest=File(Slot,Side),Pending=Dest+TEXT(".pending");
        if(!FFileHelper::SaveArrayToFile(TArrayView<const uint8>(Bytes.data(),int32(Bytes.size())),*Pending))return false;
        State Stamp;
        auto VerifyState=MakeUnique<Sand::Game>();
        Sand::Shop::Visit VerifyVisit;
        if(!LoadFile(Pending,*VerifyState,VerifyVisit,Stamp)||Stamp.sequence!=Serial||
            !Files.Move(*Dest,*Pending,true,false,false,true))return false;
        Copy[Slot]=Side;Entry[Slot]=Stamp;
        return true;
    }
    bool Load(int Slot,Sand::Game& Game,Sand::Shop::Visit& Visit){
        if(!Has(Slot))return false;
        for(int I=0;I<2;++I){
            const int Pick=Copy[Slot]^I;
            if(LoadFile(File(Slot,Pick),Game,Visit,Entry[Slot])){
                Copy[Slot]=Pick;
                Notify(I?BBA_TEXT("이전 저장 기록을 복구했습니다","Previous save recovered"):BBA_TEXT("게임을 불러왔습니다","Game loaded"));
                return true;
            }
        }
        Scan();
        Notify(BBA_TEXT("저장 기록을 읽을 수 없습니다","Could not read save"));
        return false;
    }
};
