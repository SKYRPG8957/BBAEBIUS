// Coordinates are in the same 1440x810 book space as the front menu. The
// canvas registers the exact clickable rectangles it actually painted.
struct FPrivateLobby {
    using Fault=Sand::Custom::Fault;
    using Command=Sand::Custom::Action;
    using Phase=Sand::Custom::Stage;
    using Problem=Sand::Custom::Error;
    using MatchState=Sand::Custom::Session;
    enum class Page {Closed,Entry,Connecting,Joined};
    enum Button {Idle,BackOut,MakeRoom,FindRooms,AddressField,PinField,Paste,Go,Copy,Cycle,
        Small,Large,TeamChoice,Kit,WeatherChoice,Ban,Ready,CancelStart,Kick,ConfirmYes,ConfirmNo,Listed,PrevPage,NextPage,
        OnlineTab,LanTab,NameField,Language,Choose,CloseChoice,Role,Skin,PageRole,PageGear};
    #include "PrivateInvites.inl"
    struct Target {Folio::Area Place;Button Task=Idle;int Value=0;};
    static constexpr Folio::Area TitleButton{442,634,174,50};
    Page Screen=Page::Closed;
    TUniquePtr<FPrivateLink> Link;
    TArray<Target> Areas;
    FString Address,Pin,Message;
    float MouseX=-1,MouseY=-1,MessageTime=0;
    bool Over=false,EditCode=false,SelectAll=false,Scoreboard=false;
    int Modal=-1,Network=0,PageIndex=0,Loaded=0;
    bool DressingGear=false,Turning=false,Painted=false;
    float TurnFrom=0,PoseAngle=0;
    FRoomPortraits Portraits;
    unsigned LastNotice=0,SelectedGeneration=0;
    double Clock=0;
    bool Active()const{return Screen!=Page::Closed;}
    bool InBattle()const{return Screen==Page::Joined&&Link&&Link->Match.fighting();}
    bool WantsCursor()const{return !InBattle()||Link->Match.room.stage==Phase::Results||Modal>=0;}
    bool Point(Folio::Area Rect)const{return Rect.contains(MouseX,MouseY);}
    void Pointer(APlayerController* PC){
        int W=0,H=0;float X=0,Y=0;
        PC->GetViewportSize(W,H);
        const float Scale=FMath::Min(W/1440.f,H/810.f);
        MouseX=MouseY=-1;
        if(Scale>0&&PC->GetMousePosition(X,Y)){
            MouseX=(X-(W-1440*Scale)*.5f)/Scale;
            MouseY=(Y-(H-810*Scale)*.5f)/Scale;
        }
    }
    Target Clicked()const{
        for(int I=Areas.Num()-1;I>=0;--I)if(Point(Areas[I].Place))return Areas[I];
        return {};
    }
    void Toast(const FString& Msg){
        Message=Msg;MessageTime=3.5f;
    }
    const TCHAR* Why(Problem E)const{
        switch(E){
        case Problem::Ok:return TEXT("");
        case Problem::Busy:return BBA_TEXT("경기가 진행 중입니다.","Match in progress.");
        case Problem::Denied:return BBA_TEXT("방장만 바꿀 수 있습니다.","Only the host can change this.");
        case Problem::TeamFull:return BBA_TEXT("팀 인원 제한을 확인하세요.","Check the team size limit.");
        case Problem::Banned:return BBA_TEXT("이 방에서 금지된 무기입니다.","This weapon is banned.");
        case Problem::LastWeapon:return BBA_TEXT("무기 하나는 허용해야 합니다.","Allow at least one weapon.");
        case Problem::EmptyTeam:return BBA_TEXT("두 팀에 한 명씩 있어야 합니다.","Each side needs at least one player.");
        case Problem::NotReady:return BBA_TEXT("참가자 모두 준비를 마쳐야 합니다.","All players must be ready.");
        default:return BBA_TEXT("현재 선택할 수 없습니다.","Unavailable right now.");
        }
    }
    static const TCHAR* Explain(Fault F){
        switch(F){
        case Fault::Timeout:return BBA_TEXT("응답이 없습니다. 주소와 방화벽을 확인하세요.","No response. Check the address and firewall.");
        case Fault::WrongCode:return BBA_TEXT("입장 번호가 일치하지 않습니다.","Incorrect room code.");
        case Fault::Full:return BBA_TEXT("빈자리가 없습니다.","Room full.");
        case Fault::Busy:return BBA_TEXT("경기가 끝나고 다시 참가하세요.","Rejoin after the match.");
        case Fault::Kicked:return BBA_TEXT("방장이 내보냈습니다.","Removed by the host.");
        case Fault::Bind:return BBA_TEXT("방을 열 수 없습니다. 이미 켜 둔 방이 있는지 확인하세요.","Cannot host. Check for another open room.");
        case Fault::Connect:return BBA_TEXT("주소와 방장의 접속 상태를 확인하세요.","Check the host's address and connection.");
        case Fault::Overload:return BBA_TEXT("접속 요청이 많습니다. 잠시 뒤에 시도하세요.","Too many requests. Try again shortly.");
        case Fault::Version:case Fault::Malformed:return BBA_TEXT("서로 같은 버전의 게임인지 확인하세요.","All players need the same game version.");
        default:return BBA_TEXT("방장과의 연결이 종료됐습니다.","Disconnected from the host.");
        }
    }
    void ScreenTo(Page Next){
        Screen=Next;Areas.Reset();Modal=-1;MessageTime=0;LastNotice=0;
        if(Next==Page::Joined)Portraits.Load();
    }
    void Enter(){
        EndDirect();JoinCode.Reset();EditingName=false;
        ScreenTo(Page::Entry);Link=MakeUnique<FPrivateLink>();
        Address.Reset();Pin.Reset();PageIndex=Network=0;
        EditCode=SelectAll=false;Clock=FPlatformTime::Seconds();
    }
    void Leave(){
        NameInput.finish();EndDirect();JoinCode.Reset();
        ScreenTo(Page::Closed);Link.Reset();Pin.Reset();Address.Reset();
        Over=false;Scoreboard=false;
    }
    void Back(){
        const FString Previous=Address;
        Enter();Address=Previous;EditCode=!Address.IsEmpty();
    }
    void Listen(int Port=Sand::Custom::Wire::Port,uint32 Code=0,bool LocalOnly=false){
        EndDirect();Internet=false;
        Link=MakeUnique<FPrivateLink>();UseName();
        const auto Status=Link->Host(Port,Code,LocalOnly);
        if(Status==Fault::None){ScreenTo(Page::Joined);Network=0;}
        else Toast(Explain(Status));
    }
    FString InviteText()const{
        if(Direct)return Ticket;
        if(!Link||!Link->Addresses.IsValidIndex(Network))return {};
        return FPrivateLink::Address(Link->Addresses[Network],Link->Port)+FString::Printf(TEXT("#%06u"),Link->Code);
    }
    void PasteInvite(){
        FString S;
        FPlatformApplicationMisc::ClipboardPaste(S);
        S.TrimStartAndEndInline();
        if(S.Len()==6&&S.IsNumeric()&&EditCode){
            Pin=S;SelectAll=false;return;
        }
        Sand::Custom::Wire::Invite Parsed;
        if(S.Len()>30||!Sand::Custom::Wire::Invite::parse(TCHAR_TO_UTF8(*S),Parsed,false)){
            Toast(BBA_TEXT("방장이 복사한 초대장이나 IPv4 주소를 붙여 넣으세요.","Paste the host's invite or IPv4 address."));return;
        }
        Address=FPrivateLink::Address(Parsed.ip,Parsed.port);
        Pin=Parsed.pin?FString::Printf(TEXT("%06u"),Parsed.pin):FString();
        EditCode=true;SelectAll=false;
    }
    void Dial(){
        Sand::Custom::Wire::Invite Parsed;
        FString Whole=Address+TEXT("#")+Pin;
        if(!Sand::Custom::Wire::Invite::parse(TCHAR_TO_UTF8(*Whole),Parsed)){
            Toast(BBA_TEXT("IPv4 주소와 여섯 자리 입장 번호를 확인하세요.","Check the IPv4 address and six-digit code."));return;
        }
        EndDirect();Internet=false;
        Link=MakeUnique<FPrivateLink>();UseName();
        const auto Status=Link->Connect(Parsed);
        if(Status!=Fault::None){Toast(Explain(Status));return;}
        ScreenTo(Page::Connecting);
    }
    void Handle(Button Task,int Value=0){
        if(Task==Idle)return;
        if(Modal>=0){
            int Seat=Modal;
            Modal=-1;
            if(Task==ConfirmYes){
                if(Seat==0)Back();
                else if(Screen==Page::Joined&&Link&&(!Link->Match.sameGuest(Seat,SelectedGeneration)||
                        Link->Command(Command::Kick,Seat)!=Problem::Ok))Toast(BBA_TEXT("참가자가 바뀌어 내보내기를 취소했습니다.","Removal cancelled. The player changed."));
            }
            return;
        }
        if(Task==BackOut&&Selecting){Selecting=false;return;}
        if(Task==BackOut&&EditingName){UseName();return;}
        if(Task==BackOut){
            if(Screen==Page::Joined)Modal=0;
            else if(Screen==Page::Connecting)Back();
            else Leave();
            return;
        }
        if(Screen==Page::Entry){
            switch(Task){
            case OnlineTab:case LanTab:Internet=Task==OnlineTab;UseName();EditCode=false;return;
            case NameField:EditingName=true;SelectAll=true;return;
            case Language:EditingName=true;NameInput.toggle();return;
            case MakeRoom:if(Internet)HostDirect();else Listen();return;
            case FindRooms:
                PageIndex=0;UseName();Internet=false;
                if(!Link->Search())Toast(BBA_TEXT("방 검색을 시작할 수 없습니다. 직접 참가를 이용하세요.","Search unavailable. Join directly."));
                return;
            case PinField:case AddressField:UseName();EditCode=Task==PinField;SelectAll=true;return;
            case Paste:UseName();if(Internet)ClipboardKey();else PasteInvite();return;
            case Go:if(Internet)JoinDirect();else Dial();return;
            case NextPage:if((PageIndex+1)*5<Link->Rooms.Num())++PageIndex;return;
            case PrevPage:PageIndex=FMath::Max(0,PageIndex-1);return;
            case Listed:
                if(Link->Rooms.IsValidIndex(Value)){
                    const auto& Item=Link->Rooms[Value];
                    if(Item.Playing){Toast(Explain(Fault::Busy));return;}
                    if(Item.Players>=2*Item.Limit){Toast(Explain(Fault::Full));return;}
                    UseName();Internet=false;
                    Address=FPrivateLink::Address(Item.Ip,Item.Port);
                    EditCode=true;Pin.Reset();SelectAll=false;
                }
                return;
            default:return;
            }
        }
        if(Screen!=Page::Joined||!Link->Match.joined())return;
        auto& M=Link->Match;
        auto& R=M.room;
        switch(Task){
        case Choose:
            if(R.stage==Phase::Lobby){Portraits.Load();Selecting=true;DressingGear=Turning=false;PoseAngle=0;}
            return;
        case PageRole:DressingGear=false;return;
        case PageGear:DressingGear=true;return;
        case CloseChoice:Selecting=false;return;
        case Role:Link->Command(Command::Character,Value);return;
        case Skin:Link->Command(Command::Variant,Value);return;
        case Copy:if(M.hosting&&!InviteText().IsEmpty()){
            FPlatformApplicationMisc::ClipboardCopy(*InviteText());
            Toast(BBA_TEXT("초대장을 복사했습니다. 함께할 사람에게 전달하세요.","Invite copied. Share it with your friends."));
        }return;
        case Cycle:if(M.hosting&&Link->Addresses.Num()>1)Network=(Network+1)%Link->Addresses.Num();return;
        case TeamChoice:Link->Command(Command::Team,Value);return;
        case Kit:Link->Command(Command::Weapon,Value);return;
        case WeatherChoice:Link->Command(Command::Weather,Value);return;
        case Ban:Link->Command(Command::Ban,Value);return;
        case Small:case Large:Link->Command(Command::Limit,FMath::Clamp(R.limit+(Task==Large?1:-1),1,10));return;
        case Kick:
            if(M.hosting&&Value>0&&Value<Sand::Custom::MaxPlayers&&R.seats[Value].present){
                SelectedGeneration=M.generations[Value];Modal=Value;
            }
            return;
        case CancelStart:Link->Command(Command::Cancel);return;
        case Ready:
            if(M.hosting)Link->Command(R.stage==Phase::Results?Command::Return:Command::Start);
            else if(R.stage==Phase::Lobby)Link->Command(Command::Ready,!R.seats[M.local].ready);
            return;
        default:return;
        }
    }
    struct Stroke {uint32 Index;TCHAR Char;};
    using Typing=TArray<Stroke,TInlineAllocator<16>>;
    void Type(Typing& Events){
        // Simultaneous key presses must retain their order, including duplicate
        // digits and the final Enter that confirms an invitation.
        Events.Sort([](const Stroke& A,const Stroke& B){return A.Index<B.Index;});
        for(const auto& StrokeEvent:Events){
            const TCHAR C=StrokeEvent.Char;
            if(EditingName){
                if(C=='\t'||C=='\r'){UseName();continue;}
                if(C==127||SelectAll)NameInput.clear();
                else if(C=='\b')NameInput.erase();
                SelectAll=false;
                if(C>0&&C<127&&C!='\b')NameInput.type(char(C));
                continue;
            }
            if(Internet){
                if(C=='\t'){EditingName=true;SelectAll=true;continue;}
                if(C=='\r'){Handle(Go);return;}
                if(C=='\b'||C==127){
                    if(SelectAll||C==127)JoinCode.Reset();
                    else if(!JoinCode.IsEmpty())JoinCode.LeftChopInline(1);
                    SelectAll=false;continue;
                }
                if(C<'0'||C>'9')continue;
                if(SelectAll){JoinCode.Reset();SelectAll=false;}
                if(JoinCode.Len()<6)JoinCode.AppendChar(C);
                continue;
            }
            if(C=='\t'){EditCode=!EditCode;SelectAll=true;continue;}
            if(C=='\r'){
                if(!EditCode&&Pin.IsEmpty()&&!Address.IsEmpty()){EditCode=true;SelectAll=false;continue;}
                Handle(Go);return;
            }
            FString& Field=EditCode?Pin:Address;
            if(C=='\b'||C==127){
                if(SelectAll||C==127)Field.Reset();
                else if(!Field.IsEmpty())Field.LeftChopInline(1);
                SelectAll=false;continue;
            }
            if(EditCode&&(C<'0'||C>'9'))continue;
            if(SelectAll){Field.Reset();SelectAll=false;}
            if(Field.Len()<(EditCode?6:21))Field.AppendChar(C);
        }
    }
    void Keys(APlayerController* PC){
        const auto Press=[&](FKey K){return PC->WasInputKeyJustPressed(K);};
        const bool Ctrl=PC->IsInputKeyDown(EKeys::LeftControl)||PC->IsInputKeyDown(EKeys::RightControl);
        Scoreboard=PC->IsInputKeyDown(EKeys::Tab);
        if(Press(EKeys::Escape)){Handle(Modal>=0?ConfirmNo:BackOut);return;}
        if(Selecting&&Turning){
            if(!PC->IsInputKeyDown(EKeys::LeftMouseButton)||MouseX<0)Turning=false;
            else {PoseAngle=FMath::UnwindRadians(PoseAngle-(MouseX-TurnFrom)*.008f);TurnFrom=MouseX;}
        }
        if(Press(EKeys::LeftMouseButton)&&WantsCursor()){
            const Target Hit=Clicked();
            if(Hit.Task!=Idle)Handle(Hit.Task,Hit.Value);
            else if(Selecting&&MouseX>496&&MouseX<1210){Turning=true;TurnFrom=MouseX;}
            return;
        }
        if(Modal>=0){if(Press(EKeys::Enter))Handle(ConfirmYes);return;}
        if(Screen==Page::Entry){
            if(Ctrl&&Press(EKeys::V)){if(EditingName)PasteName();else Handle(Paste);return;}
            if(Ctrl&&Press(EKeys::A)){SelectAll=true;return;}
            if(Press(EKeys::F2)){Handle(Language);return;}
            if((!Internet&&!EditingName&&Press(EKeys::H))||Press(EKeys::F3)){Handle(MakeRoom);return;}
            if(Press(EKeys::F5)){Handle(FindRooms);return;}
            Typing Events;
            const auto Collect=[&](FKey Key,TCHAR Char){
                if(!PC->PlayerInput)return;
                const FKeyState* State=PC->PlayerInput->GetKeyState(Key);
                if(!State)return;
                for(uint32 Index:State->EventCounts[IE_Pressed])Events.Add(Stroke{Index,Char});
                if(Char=='\b')for(uint32 Index:State->EventCounts[IE_Repeat])Events.Add(Stroke{Index,Char});
            };
            static const FKey Row[]={EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,
                EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
            static const FKey Pad[]={EKeys::NumPadZero,EKeys::NumPadOne,EKeys::NumPadTwo,EKeys::NumPadThree,
                EKeys::NumPadFour,EKeys::NumPadFive,EKeys::NumPadSix,EKeys::NumPadSeven,EKeys::NumPadEight,EKeys::NumPadNine};
            for(int I=0;I<10;++I){
                Collect(Row[I],TCHAR('0'+I));Collect(Pad[I],TCHAR('0'+I));
            }
            if(EditingName&&!Ctrl){
                const bool Shift=PC->IsInputKeyDown(EKeys::LeftShift)||PC->IsInputKeyDown(EKeys::RightShift);
                static const FKey ABCs[]={EKeys::A,EKeys::B,EKeys::C,EKeys::D,EKeys::E,EKeys::F,EKeys::G,
                    EKeys::H,EKeys::I,EKeys::J,EKeys::K,EKeys::L,EKeys::M,EKeys::N,EKeys::O,EKeys::P,
                    EKeys::Q,EKeys::R,EKeys::S,EKeys::T,EKeys::U,EKeys::V,EKeys::W,EKeys::X,EKeys::Y,EKeys::Z};
                for(int I=0;I<26;++I)Collect(ABCs[I],TCHAR((Shift?'A':'a')+I));
                if(Shift)Collect(EKeys::Hyphen,'_');
            }
            Collect(EKeys::BackSpace,'\b');Collect(EKeys::Delete,127);
            Collect(EKeys::Decimal,'.');Collect(EKeys::Period,'.');
            Collect(EKeys::Semicolon,':');Collect(EKeys::Colon,':');
            Collect(EKeys::Tab,'\t');Collect(EKeys::Enter,'\r');
            Type(Events);
        }else if(Screen==Page::Connecting){
            if(Ctrl&&Press(EKeys::C))Handle(Copy);
        }else if(Screen==Page::Joined){
            auto& M=Link->Match;
            if(Selecting){
                if(Press(EKeys::Enter)){Handle(CloseChoice);return;}
                if(Press(EKeys::Tab)){DressingGear=!DressingGear;return;}
                const bool Backward=Press(EKeys::Up)||Press(EKeys::Left)||Press(EKeys::MouseScrollUp);
                const bool Forward=Press(EKeys::Down)||Press(EKeys::Right)||Press(EKeys::MouseScrollDown);
                const auto& Me=M.room.seats[M.local];
                if(DressingGear){
                    if(Press(EKeys::V))Handle(Skin,1-Me.variant);
                    if(Backward||Forward)for(int I=1;I<=3;++I){
                        int Next=(Me.weapon+3+(Backward?-I:I))%3;
                        if(M.room.allowed(Next)){Handle(Kit,Next);break;}
                    }
                }else if(Backward||Forward){
                    const int Count=Sand::Custom::ChampionCount;
                    Handle(Role,(Me.hero+(Backward?Count-1:1))%Count);
                }
                return;
            }
            if(M.room.stage==Phase::Lobby&&Press(EKeys::C)&&!Ctrl){Handle(Choose);return;}
            if(M.hosting&&Ctrl&&Press(EKeys::C)&&!InBattle()){Handle(Copy);return;}
            if(Press(EKeys::Enter)&&(M.room.stage==Phase::Lobby||M.room.stage==Phase::Results)){Handle(Ready);return;}
            if(M.room.stage==Phase::Lobby){
                if(Press(EKeys::Tab))Handle(TeamChoice,1-M.room.seats[M.local].team);
                for(int I=0;I<3;++I)if(Press(I==0?EKeys::One:I==1?EKeys::Two:EKeys::Three))Handle(Kit,I);
            }
        }
    }
    void Pump(float Dt,const Sand::Custom::Input& Input){
        MessageTime=FMath::Max(0.f,MessageTime-Dt);
        if(!Active()||!Link)return;
        if(Direct)CheckDirect();
        if(!Active()||!Link||Awaiting)return;
        Link->Tick(Dt,Input);
        auto& M=Link->Match;
        if(M.failed!=Fault::None){
            const Fault Reason=M.failed;
            Back();Toast(Explain(Reason));return;
        }
        if(Screen==Page::Connecting&&M.joined())ScreenTo(Page::Joined);
        if(M.room.stage!=Phase::Lobby)Selecting=false;
        if(Modal>0&&(!M.sameGuest(Modal,SelectedGeneration)||M.room.stage!=Phase::Lobby)){
            Modal=-1;Toast(BBA_TEXT("참가자나 경기 상태가 바뀌어 내보내기를 취소했습니다.","Removal cancelled. The player or match changed."));
        }
        if(M.noticeSerial!=LastNotice){LastNotice=M.noticeSerial;Toast(Why(M.notice));}
    }
};
