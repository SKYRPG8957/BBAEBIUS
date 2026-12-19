// Win64 Development only. Real loopback sockets and the same widgets and
// rendering path as play. No network probes or scripted inputs in Shipping.
struct FPrivateCheck {
    using LType=FPrivateLobby;
    using Action=Sand::Custom::Action;
    using State=Sand::Custom::Stage;
    using Fault=Sand::Custom::Fault;
    FString Mode;
    TUniquePtr<FPrivateLink> Peer;
    TUniquePtr<FPrivateLobby> Invitee;
    bool DirectTest=false,Profiled=false;
    int Gallery=-1;
    const bool FrontPass=FParse::Param(FCommandLine::Get(),TEXT("RoomFrontQA"));
    const bool PortraitPass=FParse::Param(FCommandLine::Get(),TEXT("RoomPortraitQA"));
    const bool InternetTest=FParse::Param(FCommandLine::Get(),TEXT("RoomOnlineQA"));
    int Counter=0,Port=27816,Code=0,Round=0,Done=0;
    bool Twin=false,HostView=false,Full=false,Matched=false,Fought=false,Won=false,Returned=false,Ready=false;
    bool PeerReady=false,StartSent=false,GotHit=false,HadContact=false,LanJoined=false,Bad=false,Visited=false;
    double Since=0,Opened=0,Results=0;
    float LastShot=-1,Peak=0;
    unsigned Sampled=0;
    bool Cancelled=false,Rearm=false;
    unsigned LastRound=0;
    const bool Measure=FParse::Param(FCommandLine::Get(),TEXT("RoomMeasure"));
    double LastDisplay=0;
    TArray<float> Intervals;
    FPrivateCheck(){
        FParse::Value(FCommandLine::Get(),TEXT("ArenaRoomTest="),Mode);
        Twin=Mode==TEXT("TwinHost")||Mode==TEXT("TwinGuest");
        DirectTest=Mode==TEXT("Direct");
        if(!Twin&&!DirectTest&&Mode!=TEXT("Pair")&&Mode!=TEXT("Guest")&&Mode!=TEXT("Full")&&Mode!=TEXT("Door")){Mode.Reset();return;}
        Full=Mode==TEXT("Full");HostView=Mode!=TEXT("Guest")&&Mode!=TEXT("TwinGuest");
        FParse::Value(FCommandLine::Get(),TEXT("RoomPort="),Port);
        FParse::Value(FCommandLine::Get(),TEXT("RoomTestCode="),Code);
        if(Code<100000||Code>999999)Code=int(100000+FGuid::NewGuid().C%900000);
    }
    bool Enabled()const{return !Mode.IsEmpty();}
    void Capture(const TCHAR* Name){
        if(Measure||!FApp::CanEverRender())return;
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("MP53-%s-%s.png"),*Mode,Name),false,false);
    }
    void Finish(bool Ok){
        if(Bad)return;
        Bad=true;
        if(Ok&&PortraitPass)Ok=DirectTest&&Profiled&&FRoomPortraits::Bake();
        if(Measure&&Intervals.Num()){
            Intervals.Sort();
            double Total=0;
            for(float Milliseconds:Intervals)Total+=Milliseconds;
            const int Samples=Intervals.Num();
            const auto* Pool=IConsoleManager::Get().FindConsoleVariable(TEXT("r.Streaming.PoolSize"));
            UE_LOG(LogTemp,Display,TEXT("ARENA_ROOM ticks=%d hz=%.2f median_ms=%.2f p95_ms=%.2f peak_ms=%.2f pool=%d"),
                Samples,1000.*Samples/Total,Intervals[Samples/2],Intervals[(Samples-1)*95/100],Intervals.Last(),Pool?Pool->GetInt():0);
        }
        UE_LOG(LogTemp,Display,TEXT("ARENA_ROOM_END mode=%s ok=%d frame=%d lan=%d round=%d hit=%d contact=%d elapsed=%.2f samples=%u returned=%d"),
            *Mode,int(Ok),Counter,int(LanJoined),Round,int(GotHit),int(HadContact),Peak,Sampled,int(Returned));
        FPlatformMisc::RequestExitWithStatus(false,Ok?0:1);
    }
    void Before(LType& L){
        ++Counter;
        if(Counter==1)Since=FPlatformTime::Seconds();
        if(FPlatformTime::Seconds()-Since>185){Finish(false);return;}
        if(FrontPass&&Counter<250){
            if(Counter==8||Counter==45||Counter==105||Counter==240)
                Capture(*FString::Printf(TEXT("Title%03d"),Counter));
            return;
        }
        const int At=FrontPass?Counter-249:Counter;
        if(At==12)Capture(TEXT("Title"));
        if(At==18){
            L.Enter();L.Internet=false;
            LType::Typing Test;
            const FString Sample=TEXT("127.0.0.1:27816\t7734.19\b2");
            for(int I=Sample.Len()-1;I>=0;--I)Test.Add(LType::Stroke{uint32(I),Sample[I]});
            L.Type(Test);
            if(L.Address!=TEXT("127.0.0.1:27816")||L.Pin!=TEXT("773412")){Finish(false);return;}
            L.Address.Reset();L.Pin.Reset();L.EditCode=L.SelectAll=false;
            L.Internet=HostView||DirectTest;
            L.NameInput.assign({{0xbc30,0xbe44,0xc6b0,0xc2a4}});
            if(HostView){
                LType::Typing Digits;
                for(int I=7;I>=1;--I)Digits.Add(LType::Stroke{uint32(I),TCHAR('0'+I)});
                L.Type(Digits);
                if(L.JoinCode!=TEXT("123456")){Finish(false);return;}
                L.JoinCode.Reset();
            }
        }
        if(At==23)Capture(TEXT("Entry"));
        if(At!=29)return;
        if(Mode==TEXT("Door")){L.Leave();Finish(true);return;}
        if(DirectTest){
            L.HostDirect(!InternetTest);
            if(!L.Direct){Finish(false);return;}
        }else if(HostView)L.Listen(Port,Code,true);
        if(Twin){
            if(HostView){
                if(!L.Link->Match.hosting){Finish(false);return;}
                for(int I=1;I<Sand::Custom::TeamSize;++I)L.Handle(LType::Small);
                L.Handle(LType::WeatherChoice,1);L.Handle(LType::Ban,1);
            }else if(!L.Link->Search(true)){Finish(false);return;}
            Opened=FPlatformTime::Seconds();
            UE_LOG(LogTemp,Display,TEXT("ARENA_ROOM listening mode=%s managed=0"),*Mode);
            return;
        }
        if(!Full&&!DirectTest){
            Peer=MakeUnique<FPrivateLink>();
            if(HostView){
                Sand::Custom::Wire::Invite Addr{0x7f000001u,unsigned(Port),unsigned(Code)};
                if(Peer->Connect(Addr)!=Fault::None){Finish(false);return;}
            }else{
                if(Peer->Host(Port,Code,true)!=Fault::None||!L.Link->Search(true)){Finish(false);return;}
            }
        }
        auto& Server=HostView?*L.Link:*Peer;
        if(!Server.Match.hosting){Finish(false);return;}
        Server.Command(Action::Weather,1);Server.Command(Action::Ban,1);
        if(!Full)Server.Command(Action::Limit,1);
        UE_LOG(LogTemp,Display,TEXT("ARENA_ROOM listening mode=%s managed=%d"),*Mode,int(!Full));
        Opened=FPlatformTime::Seconds();
    }
    static Sand::Custom::Input Run(const Sand::Custom::Session& Match){
        if(!Match.fighting()||Match.room.stage!=State::Playing)return {};
        const float T=Match.battle.time;
        const int Foe=Match.battle.focus(Match.room,Match.local);
        const float Gap=Foe<0?0:(Match.battle.fighters[Foe].p-Match.battle.fighters[Match.local].p).len();
        int Keys=Gap>1.15f?Sand::Forward:0;
        if(Gap<2.15f&&FMath::Fmod(T,1.32f)<.52f)Keys|=Sand::Light;
        if(T>3.6f&&T<4.2f)Keys|=Sand::Guard;
        return {Keys,Match.room.seats[Match.local].team?Sand::Tau*.5f:0.f,.015f};
    }
    // Two independent game processes. Exercise the lobby actions twice on
    // the same socket, exchanging the permitted equipment and the weather.
    void TwinStep(LType& L,Sand::Custom::Input& Controls){
        const auto& Local=L.Link->Match;
        const auto& Room=Local.room;
        const double Now=FPlatformTime::Seconds();
        if(Room.stage==State::Lobby&&Won)return; // Observe owns the return
        if(Room.stage==State::Lobby){
            const bool Second=Room.round==1;
            const bool Rules=Room.limit==1&&Room.weather==(Second?2:1)&&Room.bans==(Second?1u:2u);
            if(!Rules)return;
            if(!HostView&&!Ready){
                L.Handle(LType::Kit,Second?1:2);
                L.Handle(LType::Ready);
                Ready=true;
            }
            if(Room.canStart()==Sand::Custom::Error::Ok&&Room.seats[1].weapon==(Second?1:2)){
                if(!Matched){Matched=true;Opened=Now;Capture(TEXT("Lobby"));}
                if(HostView&&!StartSent&&Now-Opened>1.35){L.Handle(LType::Ready);StartSent=true;}
            }
            return;
        }
        Controls=Run(Local);
        if(!Local.fighting())return;
        const auto& B=Local.battle;
        if(Room.round<1||Room.round>2||Room.weather!=int(Room.round)||B.climate.forced!=Room.weather||
           Room.seats[1].weapon!=(Room.round==1?2:1)||Room.seats[0].weapon!=(Room.round==1?0:2)||
           Room.bans!=(Room.round==1?2u:1u)||B.time>60){Finish(false);return;}
        if(Room.stage!=State::Results)return;
        if(!Won){
            Won=true;Results=Now;Capture(TEXT("Results"));
            UE_LOG(LogTemp,Display,TEXT("ARENA_ROOM twin round=%u weather=%d winner=%d hp=%.0f,%.0f time=%.2f"),
                Room.round,Room.weather,Room.winner,B.fighters[0].hp,B.fighters[1].hp,B.time);
        }
        if(HostView&&Now-Results>1.75)L.Handle(LType::Ready);
    }
    void Step(LType& L,Sand::Custom::Input& Controls,float Elapsed){
        if(!Opened||Bad||Done)return;
        if(DirectTest&&!Peer&&!Fought){
            if(!Invitee){
                if(L.Screen!=LType::Page::Joined||L.Ticket.IsEmpty())return;
                if(InternetTest&&(L.Ticket.Len()!=6||!L.Ticket.IsNumeric())){Finish(false);return;}
                Invitee=MakeUnique<LType>();
                Invitee->Enter();
                Invitee->JoinCode=L.Ticket;
                Invitee->NameInput.assign({{0xc544,0xd2f8,0xb9ac,0xc6b0,0xc2a4}});
                Invitee->JoinDirect(!InternetTest);
            }
            if(Invitee->Screen==LType::Page::Entry){
                UE_LOG(LogTemp,Error,TEXT("ARENA_ROOM invitee error %s"),*Invitee->Message);Finish(false);return;
            }
            Invitee->Pump(Elapsed,{});
            if(!Invitee->Link->Match.joined())return;
            Peer=MoveTemp(Invitee->Link);
            UE_LOG(LogTemp,Display,TEXT("ARENA_ROOM paired through direct QUIC internet=%d"),int(InternetTest));
        }
        if(Peer){
            Peer->Tick(Elapsed,Run(Peer->Match));
            if(Peer->Match.joined()&&Peer->Match.room.stage==State::Loading&&!PeerReady){
                Peer->Command(Action::Prepared);PeerReady=true;
            }
            if(Peer->Match.failed!=Fault::None){Finish(false);return;}
        }
        if(!HostView&&L.Screen==LType::Page::Entry&&!LanJoined&&L.Link->Rooms.Num()){
            L.Handle(LType::Listed,0);L.Pin=FString::FromInt(Code);
            LanJoined=true;Capture(TEXT("Lan"));
        }else if(!HostView&&L.Screen==LType::Page::Entry&&LanJoined&&!Visited){
            L.Handle(LType::Go);Visited=true;
        }
        auto& Local=L.Link->Match;
        if(!Local.joined())return;
        if(Twin){TwinStep(L,Controls);return;}
        auto& Host=HostView?Local:Peer->Match;
        const auto& Room=Host.room;
        const double Now=FPlatformTime::Seconds();
        if(Mode==TEXT("Pair")){
            if(!Cancelled&&Room.stage==State::Countdown&&Room.countdown<2.55f){
                L.Handle(LType::CancelStart);
                Cancelled=Rearm=true;return;
            }
            if(Rearm){
                if(Room.stage!=State::Lobby||Peer->Match.room.stage!=State::Lobby||
                    Room.seats[1].ready||Peer->Match.room.seats[1].ready)return;
                StartSent=Matched=Ready=PeerReady=Rearm=false;
                UE_LOG(LogTemp,Display,TEXT("ARENA_ROOM cancellation confirmed on both ends"));
            }
        }
        if(!Full&&!Ready){
            auto& Guest=HostView?Peer->Match:Local;
            if(Guest.joined()&&Guest.room.weather==1&&Guest.room.bans==2){
                auto& Client=HostView?*Peer:*L.Link;
                Client.Command(Action::Weapon,2);
                if(DirectTest){Client.Command(Action::Character,2);Client.Command(Action::Variant,1);}
                Client.Command(Action::Ready,1);
                Ready=true;
            }
        }
        if(DirectTest&&!Profiled&&Room.count(1)==1&&Room.seats[1].ready){
            if(Room.seats[1].hero!=2||Room.seats[1].variant!=1||!Room.seats[1].alias.units[0]){
                Finish(false);return;
            }
            ++Gallery;
            if(!Gallery)L.Handle(LType::Choose);
            if(Gallery<Sand::Custom::ChampionCount*12){
                const int Model=(Gallery/12+Sand::Custom::Minwoo)%Sand::Custom::ChampionCount;
                if(!(Gallery%12)){
                    L.Handle(LType::Role,Model);L.Handle(LType::Kit,Model%2?2:0);L.Handle(LType::Skin,Model%2);
                }
                if(Gallery%12==10)Capture(*FString::Printf(TEXT("Champion%d"),Model));
                return;
            }
            if(Gallery<Sand::Custom::ChampionCount*12+15){
                L.Handle(LType::PageGear);
                if(Gallery==Sand::Custom::ChampionCount*12+11)Capture(TEXT("Weapons"));
                return;
            }
            L.Handle(LType::Role,Sand::Custom::Minwoo);L.Handle(LType::Kit,0);L.Handle(LType::Skin,0);
            L.Handle(LType::CloseChoice);Profiled=true;Ready=false;return;
        }
        if(!StartSent&&Room.count(1)==(Full?10:1)&&Room.count(0)==(Full?10:1)&&Room.canStart()==Sand::Custom::Error::Ok){
            if(!Matched){
                Matched=true;Opened=Now;Capture(TEXT("Lobby"));
            }
            if(Now-Opened>(Full?1.2:1.6)){
                (HostView?*L.Link:*Peer).Command(Action::Start);
                StartSent=true;
            }
        }
        Controls=Run(Local);
        if(Local.fighting()&&Local.room.stage==State::Results){
            if(!Won){
                Won=true;Results=Now;Capture(TEXT("Results"));
                UE_LOG(LogTemp,Display,TEXT("ARENA_ROOM result team=%d count=%d/%d"),Room.winner,Room.count(0),Room.count(1));
            }
            if(Now-Results>1.3&&Room.stage==State::Results)(HostView?*L.Link:*Peer).Command(Action::Return);
        }
    }
    void Observe(LType& L){
        if(Bad||!Opened)return;
        if(Done){if(++Done>=9)Finish(Matched&&Fought&&Won&&Returned&&HadContact&&GotHit&&(Mode!=TEXT("Pair")||Cancelled));return;}
        if(!L.Link||L.Link->Match.failed!=Fault::None){Finish(false);return;}
        if(L.Screen==LType::Page::Entry&&L.MessageTime>0){
            UE_LOG(LogTemp,Error,TEXT("ARENA_ROOM error %s"),*L.Message);Finish(false);return;
        }
        const auto& M=L.Link->Match;
        if(!M.joined())return;
        if(M.room.stage==State::Countdown&&M.room.countdown<2.2f&&LastShot<0){
            Capture(TEXT("Countdown"));LastShot=0;
        }
        if(M.fighting()){
            const auto& B=M.battle;
            if(Measure&&M.room.stage==State::Playing&&B.time>.5f){
                const double Now=FPlatformTime::Seconds();
                if(LastDisplay>0){
                    const float Ms=float((Now-LastDisplay)*1000.);
                    Intervals.Add(Ms);
                    if(Ms>80)UE_LOG(LogTemp,Display,TEXT("ARENA_ROOM stall_ms=%.1f battle=%.3f"),Ms,B.time);
                }
                LastDisplay=Now;
            }else LastDisplay=0;
            if(LastRound!=M.room.round){
                LastRound=M.room.round;
                UE_LOG(LogTemp,Display,TEXT("ARENA_ROOM first battle frame=%.3f"),B.time);
            }
            Fought=true;Peak=FMath::Max(Peak,B.time);Round=M.room.round;Sampled=M.frames;
            if(LastShot<1&&B.time>.36f){Capture(TEXT("Field"));LastShot=1;}
            else if(LastShot<2&&B.time>2.7f){Capture(TEXT("Melee"));LastShot=2;}
            else if(LastShot<3&&B.time>5.2f){Capture(TEXT("Mid"));LastShot=3;}
            for(int I=0;I<Sand::Custom::MaxPlayers;++I)if(M.room.seats[I].present){
                const auto& Fighter=B.fighters[I];
                GotHit|=Fighter.hp<Fighter.maxHp;
                if(Fighter.touchSerial&&!HadContact){
                    HadContact=true;Capture(TEXT("Hit"));
                    UE_LOG(LogTemp,Display,TEXT("ARENA_ROOM contact seat=%d time=%.3f hp=%.2f"),I,B.time,Fighter.hp);
                }
            }
            if(!Full&&Peer&&Peer->Match.fighting()&&B.time>7.8f&&HadContact&&M.room.stage==State::Playing){
                const auto& Other=Peer->Match;
                if(FMath::Abs(Other.battle.time-B.time)>.5f){Finish(false);return;}
                if(HostView){
                    // The host sees the real client's departure and wins.
                    Peer.Reset();
                }else{
                    // Keep the guest connected through a normal end-of-round.
                    // A ten-second timeout would hide damage and resolution bugs.
                    if(B.time>45){Finish(false);return;}
                }
            }
        }
        if(Won&&M.room.stage==State::Lobby){
            if(Twin&&M.room.round==1){
                if(!Fought||!HadContact||!GotHit||!Matched){Finish(false);return;}
                if(HostView){
                    L.Handle(LType::Ban,1);L.Handle(LType::Ban,0);
                    L.Handle(LType::Kit,2);L.Handle(LType::WeatherChoice,2);
                }
                Ready=Won=Matched=StartSent=Fought=GotHit=HadContact=false;
                LastShot=-1;Peak=0;
                return;
            }
            if(!Returned){Capture(TEXT("Return"));Returned=true;Results=FPlatformTime::Seconds();}
            if(FPlatformTime::Seconds()-Results>(Twin&&HostView?2.4:1.5)){
                L.Leave();Peer.Reset();Invitee.Reset();Done=1;
            }
        }
    }
};
