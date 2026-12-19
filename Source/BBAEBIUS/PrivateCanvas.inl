// Included inside AArenaHUD::DrawHUD after the shared font and canvas helpers.
if(R.Lounge.Active()){
    using Lobby=FPrivateLobby;
    using Page=Lobby::Page;
    using Phase=Lobby::Phase;
    auto& L=R.Lounge;
    auto& Link=*L.Link;
    auto& M=Link.Match;
    const auto& Room=M.room;
    const auto& Battle=M.battle;
    L.Areas.Reset();
    const auto Hue=[](uint32 RGB,float Alpha=1.f){
        return C::FromSRGBColor(FColor(uint8(RGB>>16),uint8(RGB>>8),uint8(RGB))).CopyWithNewOpacity(Alpha);
    };
    const C Brass=Hue(0xe2b775),Ivory=Hue(0xfff3db),Shade=Hue(0xc7baa6),Faint=Hue(0x927e66);
    const C TeamColor[]={Hue(0x93cfe4),Hue(0xf1957f)};
    const C TeamFill[]={Hue(0x102636,.93f),Hue(0x381815,.93f)};
    const TCHAR* Sky[]={TEXT("맑음"),TEXT("폭우"),TEXT("눈")};
    const TCHAR* Weapon[]={TEXT("검"),TEXT("철퇴"),TEXT("창")};
    const TCHAR* Teams[]={TEXT("청 팀"),TEXT("홍 팀")};
    const C Edge=Hue(0xd8a967,.46f),Dark=Hue(0x0c0b0c,.94f),Quiet=Hue(0xf5e4cd,.08f);
    const auto Seal=[&](float X,float Y,float Size,C Col){
        for(int Side:{-1,1}){
            Line(X,Y-Size,X+Side*Size,Y,Col,1.35f);
            Line(X,Y+Size,X+Side*Size,Y,Col,1.35f);
        }
        Box(X-1.6f,Y-1.6f,3.2f,3.2f,Col);
    };
    const auto Gilt=[&](float X,float Y,float Wide){
        Line(X,Y,X+Wide*.5f-11,Y,Edge,1);
        Line(X+Wide*.5f+11,Y,X+Wide,Y,Edge,1);
        Seal(X+Wide*.5f,Y,5,Brass);
    };
    auto Target=[&](Lobby::Button Cmd,int Value,float X,float Y,float Wide,float Tall){
        const Folio::Area Rect{X,Y,Wide,Tall};
        if(Cmd==Lobby::Idle||(L.Modal>=0&&Cmd!=Lobby::ConfirmNo&&Cmd!=Lobby::ConfirmYes))return false;
        L.Areas.Add(Lobby::Target{Rect,Cmd,Value});
        return L.Point(Rect);
    };
    auto Button=[&](const FString& Label,Lobby::Button Cmd,int Value,float X,float Y,float Wide,float Tall,
                    bool Pick=false,bool Primary=false,float Size=17.f){
        const bool Enabled=Cmd!=Lobby::Idle;
        const bool Over=Target(Cmd,Value,X,Y,Wide,Tall);
        const float Left=X-Wide*.5f,Top=Y-Tall*.5f;
        const C Fill=Primary?Hue(Over?0x942f20:0x6e2119):Pick?Hue(0x503c24,.96f):
            Over?Hue(0x422f1e,.9f):Hue(0x181516,.88f);
        const C FrameColor=Over||Pick||Primary?Brass:Enabled?Edge:Quiet;
        Box(Left,Top,Wide,Tall,Fill);
        Line(Left,Top,Left+Wide,Top,FrameColor,1);
        Line(Left,Top+Tall,Left+Wide,Top+Tall,FrameColor,1);
        if(Primary||Pick||Over)for(float D:{-1.f,1.f}){
            const float End=X+D*Wide*.5f;
            Line(End,Top,End,Top+Tall,FrameColor,1);
            if(Primary&&Wide>=220)Seal(End-D*18,Y,4,Brass);
        }
        Text(Label,X,Y,Size,Over||Pick||Primary?Ivory:Enabled?Shade:Faint);
    };
    auto Plain=[&](const FString& Label,Lobby::Button Cmd,float X,float Y,float Wide){
        const bool Over=Target(Cmd,0,X,Y,Wide,42);
        Text(Label,X,Y,16,Over?Ivory:Brass);
        if(Over)Line(X-Wide*.38f,Y+18,X+Wide*.38f,Y+18,Brass,1);
    };
    auto Roster=[&](int Team,bool Watch){
        const float X=Team?925:75,Wide=440,Top=Watch?141:152;
        const int Total=Room.count(Team);
        const bool Mine=Room.seats[M.local].team==Team;
        const C Tint=TeamColor[Team];
        Box(X,Top,Wide,423,Dark);
        Box(X,Top,Wide,55,TeamFill[Team]);
        Line(X,Top,X+Wide,Top,Tint,2);
        Text(Teams[Team],X+25,Top+27,21,Tint,false);
        Text(FString::Printf(TEXT("%d / %d"),Total,Room.limit),X+137,Top+28,16,Ivory);
        if(Watch)Text(FString::Printf(TEXT("%d명 생존"),Battle.alive(Room,Team)),X+355,Top+28,15,Tint);
        else if(Mine)Text(TEXT("내 팀"),X+360,Top+28,16,Shade);
        else if(Total>=Room.limit)Text(TEXT("정원 마감"),X+355,Top+28,15,Shade);
        else Button(TEXT("팀 옮기기"),Room.stage==Phase::Lobby?Lobby::TeamChoice:Lobby::Idle,Team,X+355,Top+28,132,32,false,false,15);
        int Row=0;
        for(int I=0;I<Sand::Custom::MaxPlayers;++I){
            const auto& Seat=Room.seats[I];
            if(!Seat.present||Seat.team!=Team)continue;
            const float Y=Top+78+Row++*35;
            if(I==M.local){
                Box(X,Y-16,Wide,32,Tint.CopyWithNewOpacity(.12f));
                Box(X,Y-16,3,32,Tint);
            }
            const FString Tag=FString::Printf(TEXT("검투사 %02d%s"),I+1,I==M.local?TEXT("   나"):TEXT(""));
            Text(Tag,X+24,Y,15,I==M.local?Ivory:Shade,false);
            Text(Weapon[Seat.weapon],X+214,Y,15,Shade);
            if(Watch){
                const auto& F=Battle.fighters[I];
                const float Hp=Sand::cap(F.hp/F.maxHp);
                Box(X+270,Y-3,139,6,Quiet);
                if(Hp>0)Box(X+270,Y-3,139*Hp,6,Tint);
                else Text(TEXT("전사"),X+341,Y,14,Faint);
            }else{
                Text(Room.stage==Phase::Loading?(Seat.ready?TEXT("입장 가능"):TEXT("불러오는 중")):
                    I==0?TEXT("방장"):Seat.ready?TEXT("준비 완료"):TEXT("대기"),X+321,Y,14,
                    I==0?Brass:Seat.ready?Hue(0xa0d9aa):Faint);
                if(M.hosting&&I&&Room.stage==Phase::Lobby){
                    const bool Over=Target(Lobby::Kick,I,X+410,Y,45,31);
                    Text(TEXT("×"),X+410,Y,18,Over?Ivory:Faint);
                }
            }
        }
        for(;Row<Room.limit;++Row){
            const float Y=Top+78+Row*35;
            Line(X+24,Y,X+Wide-24,Y,Quiet,1);
            if(Row==Total)Text(TEXT("빈자리"),X+Wide*.5f,Y,13,Faint);
        }
    };
    if(R.MatchCast&&R.MatchCast->Lineup&&L.Screen==Page::Joined){
        // Show the actual field, with all controls and damage still locked.
        const int Side=Room.seats[M.local].team;
        const int Total=Room.count(0)+Room.count(1);
        int Done=0;
        for(const auto& SEntry:Room.seats)if(SEntry.present&&SEntry.ready)++Done;
        Box(486,38,468,113,Hue(0x0b0908,.82f));
        Text(FString::Printf(TEXT("%s    ·    %s    ·    %s"),Teams[Side],Weapon[Room.seats[M.local].weapon],Sky[Room.weather]),
            720,66,17,TeamColor[Side]);
        Gilt(519,89,402);
        if(Room.stage==Phase::Loading){
            Text(FString::Printf(TEXT("경기장 입장     %d / %d"),Done,Total),720,118,22,Ivory);
        }else{
            const int Remaining=FMath::Max(1,FMath::CeilToInt(Room.countdown));
            Text(FString::Printf(TEXT("경기 시작     %d"),Remaining),720,119,24,Brass);
        }
        if(M.hosting&&(Room.stage==Phase::Loading||Room.stage==Phase::Countdown))
            Button(TEXT("시작 취소"),Lobby::CancelStart,0,1288,743,174,51);
        Button(M.hosting?TEXT("방 닫기"):TEXT("방 나가기"),Lobby::BackOut,0,151,743,174,51);
    }else if(!L.InBattle()){
        DrawRect(Hue(0x070608,.78f),0,0,W,H);
        Text(TEXT("B B A E B I U S"),76,48,14,Brass,false);
        Text(TEXT("사설 대전"),74,90,34,Ivory,false);
        if(L.Screen==Page::Entry||L.Screen==Page::Connecting){
            Text(TEXT("1 대 1   —   10 대 10"),1216,83,18,Shade);
            Gilt(75,136,1290);
            Text(TEXT("내 PC에서 경기 열기"),109,205,25,Ivory,false);
            Button(TEXT("방 만들기"),Lobby::MakeRoom,0,378,278,536,63,false,true,21);
            Text(TEXT("초대장으로 참가"),109,385,23,Ivory,false);
            Plain(TEXT("초대장 붙여넣기"),Lobby::Paste,562,386,172);
            const auto Field=[&](bool Secret,const TCHAR* Label,const FString& Value,float Y){
                const bool Select=Secret==L.EditCode;
                const bool Over=Target(Secret?Lobby::PinField:Lobby::AddressField,0,378,Y,536,56);
                Box(110,Y-28,536,56,Dark);
                Text(Label,132,Y,16,Select?Brass:Shade,false);
                if(Select&&L.SelectAll&&!Value.IsEmpty())Box(261,Y-19,365,38,Hue(0x765023,.54f));
                const FString Shown=Value.IsEmpty()?(Secret?TEXT("숫자 6자리"):TEXT("IPv4 주소")):Value;
                Text(Shown,274,Y,18,Value.IsEmpty()?Faint:Ivory,false);
                Line(110,Y+28,646,Y+28,Select||Over?Brass:Edge,Select?2:1);
            };
            Field(false,TEXT("방장 주소"),L.Address,457);
            Field(true,TEXT("입장 번호"),L.Pin,528);
            Button(TEXT("참가하기"),Lobby::Go,0,378,622,536,60,false,false,20);
            Line(717,191,717,661,Edge,1);
            Text(TEXT("같은 네트워크의 방"),787,205,25,Ivory,false);
            Plain(Link.SearchLeft>0?TEXT("검색 중…"):TEXT("방 찾기"),Lobby::FindRooms,1265,204,137);
            if(!Link.Rooms.Num()){
                Seal(1057,366,14,Brass);
                Text(Link.SearchLeft>0?TEXT("열린 방을 찾고 있습니다."):TEXT("‘방 찾기’를 눌러 주변 방을 검색하세요."),1057,425,18,Shade);
                Text(TEXT("방을 선택한 뒤 입장 번호를 입력하세요."),1057,470,15,Faint);
            }
            for(int I=0;I<5;++I){
                const int Id=5*L.PageIndex+I;
                if(!Link.Rooms.IsValidIndex(Id))break;
                const auto& Server=Link.Rooms[Id];
                const float Y=282+I*69;
                const FString Where=FPrivateLink::Address(Server.Ip,Server.Port);
                const bool Hot=Target(Lobby::Listed,Id,1057,Y,540,61);
                Box(787,Y-30,540,60,Hot||L.Address==Where?Hue(0x4a3421):Dark);
                Text(Where,807,Y,16,Ivory,false);
                Text(FString::Printf(TEXT("%d / %d"),Server.Players,Server.Limit*2),1128,Y,16,Shade);
                Text(Server.Playing?TEXT("경기 중"):Sky[Server.Weather],1259,Y,15,Brass);
            }
            if(Link.Rooms.Num()>5){
                Plain(TEXT("이전"),Lobby::PrevPage,975,629,92);
                Text(FString::FromInt(L.PageIndex+1),1057,629,16,Ivory);
                Plain(TEXT("다음"),Lobby::NextPage,1140,629,92);
            }
            if(L.Screen==Page::Connecting){
                L.Areas.Reset();
                DrawRect(Hue(0x080609,.92f),0,0,W,H);
                Gilt(478,358,484);
                Text(TEXT("방장에게 연결 중"),720,415,29,Ivory);
                Text(TEXT("Esc   취소"),720,471,16,Shade);
            }
        }else{
            const bool Edit=M.hosting&&Room.stage==Phase::Lobby;
            const auto& Me=Room.seats[M.local];
            if(M.hosting){
                const FString Endpoint=FPrivateLink::Address(Link.Addresses[L.Network],Link.Port);
                Text(Endpoint,568,77,18,Shade);
                if(Link.Addresses.Num()>1)Plain(TEXT("주소 변경"),Lobby::Cycle,781,77,125);
                Text(FString::Printf(TEXT("입장 번호   %06u"),Link.Code),996,77,19,Brass);
                Button(TEXT("초대장 복사"),Lobby::Copy,0,1257,77,211,45);
            }else Text(FString::Printf(TEXT("검투사 %02d   ·   참가 중"),M.local+1),1220,80,18,Shade);
            Roster(0,false);Roster(1,false);
            Text(TEXT("경기 규칙"),720,181,23,Ivory);
            Gilt(565,212,310);
            Text(TEXT("팀당 인원"),720,248,16,Shade);
            Button(TEXT("−"),Edit?Lobby::Small:Lobby::Idle,0,609,294,72,40,false,false,21);
            Button(TEXT("+"),Edit?Lobby::Large:Lobby::Idle,0,831,294,72,40,false,false,21);
            Text(FString::Printf(TEXT("%d 명"),Room.limit),720,294,21,Ivory);
            Text(TEXT("날씨"),720,359,16,Shade);
            Text(TEXT("금지 무기"),720,465,16,Shade);
            for(int I=0;I<3;++I){
                const float X=610+110*I;
                Button(Sky[I],Edit?Lobby::WeatherChoice:Lobby::Idle,I,X,405,99,42,Room.weather==I);
                Button(Weapon[I],Edit?Lobby::Ban:Lobby::Idle,I,X,512,99,42,false,!Room.allowed(I));
                if(!Room.allowed(I))Line(X-22,526,X+22,498,TeamColor[1],2);
            }
            Text(Room.bans?TEXT("빗금 친 무기는 사용할 수 없습니다."):TEXT("모든 무기를 허용합니다."),720,559,14,Shade);
            Gilt(75,609,1290);
            Text(TEXT("내 무기"),91,670,19,Ivory,false);
            for(int I=0;I<3;++I){
                const float X=280+149*I;
                Button(Room.allowed(I)?FString(Weapon[I]):FString(Weapon[I])+TEXT("  ·  금지"),
                    Room.stage==Phase::Lobby&&Room.allowed(I)?Lobby::Kit:Lobby::Idle,I,X,670,137,48,Me.weapon==I);
            }
            if(Room.stage==Phase::Loading){
                int Done=0;
                for(const auto& Member:Room.seats)if(Member.present&&Member.ready)++Done;
                const int Total=Room.count(0)+Room.count(1);
                Text(FString::Printf(TEXT("전투 준비    %d / %d 명"),Done,Total),1060,661,21,Brass);
                Text(L.Loaded<Total?FString::Printf(TEXT("내 PC에서 검투사 불러오는 중    %d / %d"),L.Loaded,Total):
                    FString(TEXT("다른 참가자를 기다리고 있습니다.")),1060,704,14,Shade);
                if(M.hosting)Plain(TEXT("시작 취소"),Lobby::CancelStart,1301,661,132);
            }else if(Room.stage==Phase::Countdown||Room.stage==Phase::Playing){
                Text(FString::Printf(TEXT("경기 시작    %d"),FMath::Max(1,FMath::CeilToInt(Room.countdown))),M.hosting?1060:1135,670,28,Brass);
                if(M.hosting&&Room.stage==Phase::Countdown)Plain(TEXT("시작 취소"),Lobby::CancelStart,1301,670,132);
            }else{
                const bool CanStart=Room.canStart()==Lobby::Problem::Ok;
                Button(M.hosting?TEXT("경기 시작"):Me.ready?TEXT("준비 취소"):TEXT("준비 완료"),
                    Lobby::Ready,0,1178,670,368,61,false,!M.hosting||CanStart,21);
                if(M.hosting&&!CanStart)Text(L.Why(Room.canStart()),1178,731,15,Shade);
                else if(!M.hosting)Text(TEXT("규칙이나 팀이 바뀌면 다시 준비하세요."),1178,731,14,Shade);
            }
        }
        Plain(L.Screen==Page::Joined?(M.hosting?TEXT("방 닫기"):TEXT("방 나가기")):TEXT("돌아가기"),Lobby::BackOut,136,758,143);
    }else{
        const auto& Me=Room.seats[M.local];
        const auto& Self=Battle.fighters[M.local];
        const bool Results=Room.stage==Phase::Results;
        if(!Results&&!L.Scoreboard){
            const int Friend=Me.team;
            const int A=Battle.alive(Room,0),B=Battle.alive(Room,1);
            Box(537,21,366,49,Hue(0x090709,.83f));
            Line(537,70,708,70,TeamColor[0],2);Line(732,70,903,70,TeamColor[1],2);
            Text(FString::Printf(TEXT("청 팀    %d"),A),616,46,18,TeamColor[0]);
            Text(FString::Printf(TEXT("%02d:%02d"),int(Battle.time)/60,int(Battle.time)%60),720,46,15,Ivory);
            Text(FString::Printf(TEXT("%d    홍 팀"),B),824,46,18,TeamColor[1]);
            // Place the nearest labels first. Stack a pair that projects onto
            // the same line and hide distant overflow instead of drawing a pile.
            struct Plate {int Seat;float X,Y,Span,Range;};
            TArray<Plate,TInlineAllocator<Sand::Custom::MaxPlayers>> Labels;
            for(int I=0;I<Sand::Custom::MaxPlayers;++I){
                if(I==M.local||!Room.seats[I].present||!Sand::bodyActive(Battle.fighters[I]))continue;
                const auto& Fighter=R.MatchCast->Seats[I].Pose;
                const float Range=(Fighter.p-Self.p).len();
                if(Range>18.f&&Room.seats[I].team!=Friend)continue;
                FVector2D P;
                if(!PlayerOwner->ProjectWorldLocationToScreen(WorldPoint(Fighter.p)+FVector(0,0,208+100*Fighter.launchHeight()),P))continue;
                const float X=(P.X-X0)/S,Y=(P.Y-Y0)/S;
                if(Y<95||Y>728||X<42||X>1398||(X<389&&Y>668))continue;
                Labels.Add({I,X,Y,FMath::Clamp(80.f-Range*2.8f,32.f,74.f),Range});
            }
            Labels.Sort([](const Plate& A,const Plate& B){return A.Range<B.Range;});
            int Used=0;
            for(int N=0;N<Labels.Num();++N){
                auto Mark=Labels[N];
                const float StartY=Mark.Y;
                for(int J=0;J<Used;){
                    const auto& Prior=Labels[J++];
                    if(FMath::Abs(Prior.X-Mark.X)>(Prior.Span+Mark.Span)*.5f+6||
                       FMath::Abs(Prior.Y-Mark.Y)>=25.f)continue;
                    Mark.Y=Prior.Y-26.f;
                    J=0;
                }
                if(Mark.Y<95.f||StartY-Mark.Y>56.f)continue;
                Labels[Used++]=Mark;
                const int I=Mark.Seat;
                const float X=Mark.X,Y=Mark.Y,Span=Mark.Span;
                const auto& Fighter=Battle.fighters[I];
                const C Tint=TeamColor[Room.seats[I].team];
                if(Room.seats[I].team==Friend||Mark.Range<7.f){
                    Box(X-13,Y-20,26,18,Hue(0x0a0808,.60f));
                    Text(FString::Printf(TEXT("%02d"),I+1),X,Y-11,12,Tint);
                }
                Box(X-Span*.5f-1,Y-1,Span+2,6,Dark);
                Box(X-Span*.5f,Y,Span*Sand::cap(Fighter.hp/Fighter.maxHp),4,Tint);
            }
            if(Sand::bodyActive(Self)){
                Box(51,678,322,86,Hue(0x08080a,.68f));
                Text(FString::Printf(TEXT("%s    ·    검투사 %02d"),Teams[Friend],M.local+1),66,700,15,TeamColor[Friend],false);
                Text(Weapon[Me.weapon],337,700,15,Ivory);
                const auto Meter=[&](float Y,float Height,float Fill,C Tint){
                    Box(66,Y,292,Height,Quiet);Box(66,Y,292*Sand::cap(Fill),Height,Tint);
                };
                Meter(719,9,Self.hp/Self.maxHp,Hue(0xd55640));
                Meter(735,5,Self.breath/100.f,Hue(0xd5b16d));
                Meter(747,4,Self.guard/100.f,Hue(0x7da4b3));
                Seal(720,405,4,Ivory.CopyWithNewOpacity(.75f));
                if(R.MatchCast->Cursor.show){
                    for(int I=1;I<=5;++I){
                        const auto Axis=Sand::DirectionInput::axis(Sand::BladeLine(I));
                        const bool Selected=R.MatchCast->Cursor.line==Sand::BladeLine(I);
                        Line(720+Axis.x*31,405-Axis.y*31,720+Axis.x*43,405-Axis.y*43,
                             Selected?Brass:Shade.CopyWithNewOpacity(.5f),Selected?4.f:2.f);
                    }
                }
                if(R.MatchCast->Strike>0)for(int SX:{-1,1})for(int SY:{-1,1})
                    Line(720+SX*7,405+SY*7,720+SX*16,405+SY*16,Brass.CopyWithNewOpacity(Sand::cap(R.MatchCast->Strike*6)),2);
                if(R.MatchCast->Deflect>0){
                    const C Steel=Hue(0xc5eaff,Sand::cap(R.MatchCast->Deflect*7));
                    for(int SX:{-1,1}){
                        Line(720+SX*18,399,720+SX*21,410,Steel,2);
                        Line(720+SX*21,410,720+SX*13,416,Steel,2);
                    }
                }
                if(R.MatchCast->Hurt>0){
                    const float Impact=Sand::cap(R.MatchCast->Hurt*4);
                    for(int I=0;I<26;++I){
                        const C Stain=Hue(0x850d07,.46f*Impact*Sand::sq(1.f-I/26.f));
                        DrawRect(Stain,0,I*H/200,W,H/200+.4f);DrawRect(Stain,0,H-(I+1)*H/200,W,H/200+.4f);
                    }
                }
            }else{
                Text(TEXT("전사했습니다"),720,691,25,Ivory);
                Text(TEXT("경기가 끝날 때까지 관전합니다."),720,735,16,Shade);
            }
        }else{
            DrawRect(Hue(0x060506,.68f),0,0,W,H);
            Roster(0,true);Roster(1,true);
            Gilt(558,251,324);
            if(Results){
                const bool Draw=Room.winner==2;
                Text(Draw?TEXT("무승부"):Room.winner==Me.team?TEXT("승리"):TEXT("패배"),720,328,46,Ivory);
                if(!Draw)Text(FString(Teams[Room.winner])+TEXT(" 승리"),720,405,22,TeamColor[Room.winner]);
                if(M.hosting)Button(TEXT("대기실로 돌아가기"),Lobby::Ready,0,720,647,372,63,false,true,20);
                else Text(TEXT("방장이 다음 경기를 준비하고 있습니다."),720,647,18,Shade);
                Plain(M.hosting?TEXT("방 닫기"):TEXT("방 나가기"),Lobby::BackOut,720,733,152);
            }else{
                Text(TEXT("생존 인원"),720,323,22,Shade);
                Text(FString::Printf(TEXT("%d   대   %d"),Battle.alive(Room,0),Battle.alive(Room,1)),720,389,33,Ivory);
            }
        }
    }
    if(L.MessageTime>0&&L.Modal<0){
        Box(379,734,682,49,Dark);
        Text(L.Message,720,757,16,Brass);
    }
    if(L.Modal>=0){
        DrawRect(Hue(0x050406,.83f),0,0,W,H);
        Gilt(419,275,602);
        const FString Question=L.Modal?FString::Printf(TEXT("검투사 %02d를 내보낼까요?"),L.Modal+1):
            M.hosting?TEXT("방을 닫을까요?"):TEXT("방을 나갈까요?");
        Text(Question,720,341,28,Ivory);
        if(!L.Modal)Text(M.hosting?TEXT("모든 참가자의 연결이 종료됩니다."):TEXT("경기 중에는 다시 들어올 수 없습니다."),720,403,17,Shade);
        Button(TEXT("취소"),Lobby::ConfirmNo,0,573,491,239,56);
        Button(L.Modal?TEXT("내보내기"):M.hosting?TEXT("방 닫기"):TEXT("나가기"),Lobby::ConfirmYes,0,867,491,239,56,false,true);
    }
    return;
}
