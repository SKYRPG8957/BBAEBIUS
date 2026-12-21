// Methods of FPrivateLobby. Internet mode has a single opaque invitation
// field. The old port/PIN fields belong exclusively to the LAN page.
    TUniquePtr<FDirectRoom> Direct;
    Sand::Custom::NameEntry NameInput;
    FString JoinCode,Ticket;
    bool Internet=true,EditingName=false,Selecting=false,Awaiting=false;
    double Began=0;
    static FString AliasText(const Sand::Custom::Alias& Nick){
        FString S;
        for(auto C:Nick.units){
            if(!C)break;
            S.AppendChar(TCHAR(C));
        }
        return S;
    }
    static FString Player(const Sand::Custom::Room& Room,int Slot){
        if(Slot<0||Slot>=Sand::Custom::MaxPlayers||!Room.seats[Slot].present)return {};
        const FString Label=AliasText(Room.seats[Slot].alias);
        return Label.IsEmpty()?BBA_FORMAT("검투사 %02d","Fighter %02d",Slot+1):Label;
    }
    FString Editing()const{
        FString TextNow=AliasText(NameInput.text);
        if(NameInput.getPending())TextNow.AppendChar(TCHAR(NameInput.getPending()));
        return TextNow;
    }
    void UseName(){
        NameInput.finish();EditingName=false;SelectAll=false;
        Link->Alias=NameInput.text;
    }
    void PasteName(){
        FString S;
        FPlatformApplicationMisc::ClipboardPaste(S);
        S.TrimStartAndEndInline();
        Sand::Custom::Alias Value;
        bool Valid=S.Len()>0&&S.Len()<=Value.Limit;
        for(int I=0;Valid&&I<S.Len();++I){
            Valid=Value.accepts(S[I]);
            if(Valid)Value.units[I]=uint16(S[I]);
        }
        if(!Valid){Toast(BBA_TEXT("한글, 영문, 숫자, 밑줄로 1~8자까지 입력하세요.","Use 1–8 Korean or English letters, digits or underscores."));return;}
        NameInput.assign(Value);SelectAll=false;
    }
    void EndDirect(){
        Direct.Reset();Ticket.Reset();
        Awaiting=false;Selecting=false;Began=0;
    }
    void DirectError(const TCHAR* WhyText){
        Back();Toast(WhyText);
    }
    void HostDirect(bool Local=false){
        EndDirect();
        Link=MakeUnique<FPrivateLink>();UseName();
        const auto Status=Link->Host(0,0,true);
        if(Status!=Fault::None){DirectError(Explain(Status));return;}
        Direct=MakeUnique<FDirectRoom>();
        if(!Direct->Host(Link->Port,Link->Code,Local)){
            DirectError(BBA_TEXT("직접 연결 도구를 시작하지 못했습니다. 게임 폴더의 RoomLink.exe를 확인하세요.","Could not start RoomLink.exe. Check your game folder."));return;
        }
        ScreenTo(Page::Connecting);Awaiting=true;Began=FPlatformTime::Seconds();
    }
    void JoinDirect(bool Local=false){
        if(Local?(JoinCode.Len()!=40||!JoinCode.StartsWith(TEXT("BB3"))):
            (JoinCode.Len()!=6||!JoinCode.IsNumeric()||JoinCode[0]=='0')){
            Toast(BBA_TEXT("방장이 알려 준 여섯 자리 번호를 입력하세요.","Enter the six-digit code from the host."));return;
        }
        EndDirect();Link=MakeUnique<FPrivateLink>();UseName();
        Direct=MakeUnique<FDirectRoom>();
        if(!Direct->Join(JoinCode,Local)){
            DirectError(BBA_TEXT("직접 연결 도구를 시작하지 못했습니다. 게임 폴더의 RoomLink.exe를 확인하세요.","Could not start RoomLink.exe. Check your game folder."));return;
        }
        ScreenTo(Page::Connecting);Awaiting=true;Began=FPlatformTime::Seconds();
    }
    void ClipboardKey(){
        FString S;
        FPlatformApplicationMisc::ClipboardPaste(S);
        S.TrimStartAndEndInline();
        S=FDirectRoom::Compact(S);
        if(!S.IsNumeric()||S.Len()!=6||S[0]=='0'){
            Toast(BBA_TEXT("방장이 공유한 방 코드를 복사한 뒤 붙여 넣으세요.","Paste the room code from the host."));return;
        }
        JoinCode=S;SelectAll=false;
    }
    void CheckDirect(){
        if(!Direct)return;
        if(Awaiting&&FPlatformTime::Seconds()-Began>(Link->Match.hosting?20.:115.)){
            DirectError(BBA_TEXT("연결 시간 초과. 두 네트워크의 UDP 직접 연결을 확인하세요.","Timed out. Check that both networks allow direct UDP."));return;
        }
        FString S;
        if(!Direct->Read(S))return;
        if(Link->Match.hosting&&S.StartsWith(TEXT("ROOM "))){
            const FString Next=FDirectRoom::Compact(S.Mid(5));
            bool Valid=Next.Len()==6&&Next.IsNumeric()&&Next[0]!='0';
#if !UE_BUILD_SHIPPING
            Valid|=Next.Len()==40&&Next.StartsWith(TEXT("BB3"));
#endif
            if(!Valid){DirectError(Explain(Fault::Malformed));return;}
            Ticket=Next;
            if(Awaiting){ScreenTo(Page::Joined);Awaiting=false;}
            else Toast(BBA_TEXT("방 번호가 갱신됐습니다. 새 번호를 복사하세요.","Room code changed. Copy the new code."));
        }else if(!Link->Match.hosting&&Awaiting&&S.StartsWith(TEXT("READY "))){
            TArray<FString> Params;S.ParseIntoArrayWS(Params);
            Sand::Custom::Wire::Invite Parsed;
            if(Params.Num()!=3){DirectError(Explain(Fault::Malformed));return;}
            const FString Local=TEXT("127.0.0.1:")+Params[1]+TEXT("#")+Params[2];
            if(!Sand::Custom::Wire::Invite::parse(TCHAR_TO_UTF8(*Local),Parsed)||Parsed.ip!=0x7f000001u||Parsed.port<1024){
                DirectError(Explain(Fault::Malformed));return;
            }
            Awaiting=false;JoinCode.Reset();
            const auto Status=Link->Connect(Parsed);
            if(Status!=Fault::None)DirectError(Explain(Status));
        }
        else if(S==TEXT("NOBOOK"))DirectError(BBA_TEXT("주소록에 연결하지 못했습니다. 잠시 후 다시 시도하세요.","Directory unavailable. Try again shortly."));
        else if(S==TEXT("MISSING"))DirectError(BBA_TEXT("해당 번호로 열린 방이 없습니다. 여섯 자리 번호를 다시 확인하세요.","Room not found. Check the six-digit code."));
        else if(S==TEXT("WAIT"))DirectError(BBA_TEXT("짧은 시간에 너무 많이 시도했습니다. 1분 뒤 다시 시도하세요.","Too many attempts. Try again in one minute."));
        else if(S==TEXT("RENEW")){Ticket.Reset();Toast(BBA_TEXT("방 번호 재등록 중입니다. 진행 중인 경기는 유지됩니다.","Renewing the code. Your match will continue."));}
        else if(S==TEXT("BADCODE"))DirectError(BBA_TEXT("방 코드가 잘못되었습니다. 다시 복사해 주세요.","Invalid code. Copy it again."));
        else if(S==TEXT("NOSERVER"))DirectError(BBA_TEXT("외부 주소를 확인하지 못했습니다. 같은 네트워크에서는 LAN을 이용하세요.","Public address unavailable. Use LAN on the same network."));
        else if(S==TEXT("NOPEER"))DirectError(BBA_TEXT("직접 연결 실패. 이 네트워크 조합에서는 중계 없이 연결이 어려울 수 있습니다.","Direct connection failed. These networks may require a relay."));
        else DirectError(Explain(Fault::Closed));
    }
