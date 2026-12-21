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
    const TCHAR* Sky[]={BBA_TEXT("맑음","Clear"),BBA_TEXT("폭우","Storm"),BBA_TEXT("눈","Snow")};
    const TCHAR* Weapon[]={BBA_TEXT("검","Sword"),BBA_TEXT("철퇴","Mace"),BBA_TEXT("창","Spear")};
    const TCHAR* Teams[]={BBA_TEXT("청 팀","Blue"),BBA_TEXT("홍 팀","Red")};
    const TCHAR* Classes[]={BBA_TEXT("무르밀로","Murmillo"),BBA_TEXT("트라엑스","Thraex"),BBA_TEXT("호플로마쿠스","Hoplomachus"),BBA_TEXT("세쿠토르","Secutor"),BBA_TEXT("프로보카토르","Provocator"),BBA_TEXT("에퀴테스","Eques"),BBA_TEXT("민우","Bbaebius")};
    static_assert(UE_ARRAY_COUNT(Classes)==Sand::Custom::ChampionCount);
    const TCHAR* Arms[][2]={{BBA_TEXT("글라디우스","Gladius"),BBA_TEXT("잎날검","Leaf blade")},{BBA_TEXT("날개철퇴","Flanged mace"),BBA_TEXT("별철퇴","Morning star")},{BBA_TEXT("월계창","Laurel spear"),BBA_TEXT("관통창","Piercing spear")}};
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
        if(Primary&&Wide>200)Ornament(Illumination::Signal,Left-2,Top-1,Wide+4,Tall+2,
            Over?C(1.7f,1.3f,1.07f):C::White);
        Line(Left,Top,Left+Wide,Top,FrameColor,1);
        Line(Left,Top+Tall,Left+Wide,Top+Tall,FrameColor,1);
        if(Primary||Pick||Over)for(float D:{-1.f,1.f}){
            const float End=X+D*Wide*.5f;
            Line(End,Top,End,Top+Tall,FrameColor,1);
            if(Primary&&Wide>=220&&!Pigments)Seal(End-D*18,Y,4,Brass);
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
        const bool Final=Watch&&Room.stage==Phase::Results;
        const auto& Players=Final&&R.MatchCast&&R.MatchCast->Entrants.round==Room.round?
            R.MatchCast->Entrants:Room;
        const int Total=Players.count(Team);
        const bool Mine=Room.seats[M.local].team==Team;
        const C Tint=TeamColor[Team];
        // Size the team history to its seats. Portraits, aliases, class,
        // equipment and readiness each have their own measured column.
        const float Panel=67+(Final?FMath::Max(1,Total):Room.limit)*35.f;
        Wash(X,Top,Wide,Panel,Hue(0x090908,.83f),Hue(0x090908,.45f),true);
        Wash(X,Top,Wide,55,TeamFill[Team],TeamFill[Team].CopyWithNewOpacity(.18f));
        Wash(X,Top,Wide,2,Tint,Tint.CopyWithNewOpacity(.13f));
        Ornament(Team?Illumination::Sheaf:Illumination::Eagle,X+13,Top+5,39,42);
        Text(Teams[Team],X+66,Top+27,20,Tint,false);
        Text(FString::Printf(TEXT("%d / %d"),Total,Room.limit),X+190,Top+28,16,Ivory);
        if(Watch)Text(BBA_FORMAT("%d명 생존","%d alive",Battle.alive(Room,Team)),X+355,Top+28,15,Tint);
        else if(Mine)Text(BBA_TEXT("내 팀","My team"),X+360,Top+28,15,Shade);
        else if(Total>=Room.limit)Text(BBA_TEXT("정원 마감","Full"),X+355,Top+28,14,Shade);
        else{
            const bool Hover=Target(Room.stage==Phase::Lobby?Lobby::TeamChoice:Lobby::Idle,Team,X+355,Top+28,132,40);
            Text(BBA_TEXT("팀 옮기기","Switch sides"),X+355,Top+28,15,Hover?Ivory:Brass);
        }
        int Row=0;
        for(int I=0;I<Sand::Custom::MaxPlayers;++I){
            const auto& Seat=Players.seats[I];
            if(!Seat.present||Seat.team!=Team)continue;
            const float Y=Top+78+Row++*35;
            if(I==M.local){
                Wash(X,Y-16,Wide,32,Tint.CopyWithNewOpacity(.20f),Tint.CopyWithNewOpacity(.04f));
                Box(X,Y-16,3,32,Tint);
            }
            const FString Tag=Lobby::Player(Players,I);
            auto* Icon=L.Portraits.Images[Seat.hero].Get();
            if(Icon&&Icon->GetResource())DrawTexture(Icon,X0+(X+11)*S,Y0+(Y-14)*S,28*S,28*S,0,0,1,1,C::White,BLEND_Opaque);
            else Text(FString::Printf(TEXT("%02d"),I+1),X+24,Y,12,I==M.local?Brass:Faint);
            Text(Tag,X+48,Y,14,I==M.local?Ivory:Shade,false,true,129);
            Text(Classes[Seat.hero],X+233,Y,12,Shade,true,true,100);
            Text(Weapon[Seat.weapon],X+305,Y,12,Tint,true,true,36);
            if(Watch){
                if(!Room.seats[I].present){Text(BBA_TEXT("퇴장","Leave"),X+382,Y,13,Shade);continue;}
                const auto& F=Battle.fighters[I];
                const float Hp=Sand::cap(F.hp/F.maxHp);
                if(Hp>0){
                    Box(X+339,Y-3,88,6,Quiet);
                    Box(X+339,Y-3,88*Hp,6,Tint);
                }else Text(BBA_TEXT("전사","Fallen"),X+382,Y,13,Faint);
            }else{
                Text(Room.stage==Phase::Loading?(Seat.ready?BBA_TEXT("준비","Ready"):BBA_TEXT("입장 중","Joining")):
                    I==0?BBA_TEXT("방장","Host"):Seat.ready?BBA_TEXT("준비 완료","Ready"):BBA_TEXT("대기","Waiting"),X+367,Y,13,
                    I==0?Brass:Seat.ready?Hue(0xa0d9aa):Faint,true,true,78);
                if(M.hosting&&I&&Room.stage==Phase::Lobby){
                    const bool Over=Target(Lobby::Kick,I,X+423,Y,32,31);
                    Text(TEXT("×"),X+423,Y,17,Over?Ivory:Faint);
                }
            }
        }
        for(;!Final&&Row<Room.limit;++Row){
            const float Y=Top+78+Row*35;
            Line(X+24,Y,X+Wide-24,Y,Quiet,1);
            if(Row==Total)Text(BBA_TEXT("빈자리","Open slot"),X+Wide*.5f,Y,13,Faint);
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
            Text(BBA_FORMAT("경기장 입장     %d / %d","Entering arena     %d / %d",Done,Total),720,118,22,Ivory);
        }else{
            const int Remaining=FMath::Max(1,FMath::CeilToInt(Room.countdown));
            Text(BBA_FORMAT("경기 시작     %d","Fight in     %d",Remaining),720,119,24,Brass);
        }
        if(M.hosting&&(Room.stage==Phase::Loading||Room.stage==Phase::Countdown))
            Button(BBA_TEXT("시작 취소","Cancel start"),Lobby::CancelStart,0,1288,743,174,51);
        Button(M.hosting?BBA_TEXT("방 닫기","Close room"):BBA_TEXT("방 나가기","Leave room"),Lobby::BackOut,0,151,743,174,51);
    }else if(L.Selecting&&L.Screen==Page::Joined&&M.joined()&&Room.stage==Phase::Lobby){
#include "PrivateChoose.inl"
    }else if(!L.InBattle()){
        if(L.Screen==Page::Joined){
            const C ShadeTop=Hue(0x0d0906,.93f),ShadeField=Hue(0x0d0906,.36f);
            Wash(-X0/S,-Y0/S,W/S,390+Y0/S,ShadeTop,ShadeField,true);
            Wash(-X0/S,390,W/S,(H-Y0)/S-390,ShadeField,ShadeTop,true);
            Wash(402,-Y0/S,310,H/S,Hue(0x0b0907,0.f),Hue(0x0b0907,.65f));
            Wash(712,-Y0/S,310,H/S,Hue(0x0b0907,.65f),Hue(0x0b0907,0.f));
        }else if(L.Screen!=Page::Entry||!L.Internet){
            DrawRect(Hue(0x080609,.82f),0,0,W,H);
            Ornament(Illumination::Sunset,-X0/S,-Y0/S,W/S,295);
            Ornament(Illumination::Sunset,-X0/S,(H-Y0)/S,W/S,-234);
        }else if(R.PortraitFade<1.f){
            DrawRect(Hue(0x090806,1.f-FMath::SmoothStep(0.f,1.f,R.PortraitFade)),0,0,W,H);
        }
        if(L.Screen==Page::Entry||L.Screen==Page::Connecting){
#include "PrivateDoor.inl"
        }else{
            Text(TEXT("B B A E B I U S"),76,48,14,Brass,false);
            Text(BBA_TEXT("사설 대전","Private match"),74,90,34,Ivory,false);
            const bool Edit=M.hosting&&Room.stage==Phase::Lobby;
            const auto& Me=Room.seats[M.local];
            if(M.hosting&&L.Direct){
                Text(BBA_TEXT("초대 번호","Invite code"),512,78,17,Shade);
                const FString Number=L.Ticket.Len()==6?L.Ticket.Left(3)+TEXT("  ")+L.Ticket.Right(3):FString(TEXT("—   —   —"));
                Text(Number,696,77,29,Brass);
                Plain(BBA_TEXT("번호 복사","Copy code"),L.Ticket.IsEmpty()?Lobby::Idle:Lobby::Copy,931,78,184);
                Text(BBA_TEXT("친구에게만 공유하세요","Share only with friends"),1228,78,14,Shade);
            }else if(M.hosting){
                const FString Endpoint=FPrivateLink::Address(Link.Addresses[L.Network],Link.Port);
                Text(Endpoint,568,77,18,Shade);
                if(Link.Addresses.Num()>1)Plain(BBA_TEXT("주소 변경","Edit address"),Lobby::Cycle,781,77,125);
                Text(BBA_FORMAT("입장 번호   %06u","Room code   %06u",Link.Code),996,77,19,Brass);
                Button(BBA_TEXT("초대장 복사","Copy invite"),Lobby::Copy,0,1257,77,211,45);
            }else Text(FString::Printf(TEXT("%s    ·    %s"),*Lobby::Player(Room,M.local),
                L.Direct?BBA_TEXT("인터넷  ·  직접 연결","Internet  ·  Direct"):TEXT("LAN")),1192,80,17,Shade);
            Roster(0,false);Roster(1,false);
            Text(BBA_TEXT("경기 규칙","Match rules"),720,181,23,Ivory);
            Gilt(565,212,310);
            Text(BBA_TEXT("팀당 인원","Per side"),720,248,16,Shade);
            Button(TEXT("−"),Edit?Lobby::Small:Lobby::Idle,0,609,294,72,40,false,false,21);
            Button(TEXT("+"),Edit?Lobby::Large:Lobby::Idle,0,831,294,72,40,false,false,21);
            Text(BBA_FORMAT("%d명","%d players",Room.limit),720,294,21,Ivory);
            Text(BBA_TEXT("날씨","Weather"),720,359,16,Shade);
            Text(BBA_TEXT("금지 무기","Banned weapons"),720,465,16,Shade);
            for(int I=0;I<3;++I){
                const float X=610+110*I;
                Button(Sky[I],Edit?Lobby::WeatherChoice:Lobby::Idle,I,X,405,99,42,Room.weather==I);
                Button(Weapon[I],Edit?Lobby::Ban:Lobby::Idle,I,X,512,99,42,false,!Room.allowed(I));
                if(!Room.allowed(I))Line(X-22,526,X+22,498,TeamColor[1],2);
            }
            if(!Room.bans)Text(BBA_TEXT("모든 무기 허용","All weapons allowed"),720,559,14,Shade);
            Gilt(75,609,1290);
            if(Room.stage==Phase::Lobby){
                const bool Select=Target(Lobby::Choose,0,338,668,522,98);
                if(Select)Lance(98,670,493,90,Brass);
                auto* Icon=L.Portraits.Images[Me.hero].Get();
                if(Icon&&Icon->GetResource())
                    DrawTexture(Icon,X0+96*S,Y0+630*S,78*S,78*S,0,0,1,1,C::White,BLEND_Opaque);
                Text(Classes[Me.hero],202,648,21,Select?Brass:Ivory,false);
                Text(Arms[Me.weapon][Me.variant],203,690,16,Shade,false);
                Text(BBA_TEXT("검투사와 무기 변경","Change fighter and gear"),538,667,16,Select?Ivory:Brass);
            }else Text(Classes[Me.hero],171,670,19,Ivory);
            if(Room.stage==Phase::Loading){
                int Done=0;
                for(const auto& Member:Room.seats)if(Member.present&&Member.ready)++Done;
                const int Total=Room.count(0)+Room.count(1);
                Text(BBA_FORMAT("전투 준비    %d / %d 명","Ready    %d / %d",Done,Total),1060,661,21,Brass);
                Text(L.Loaded<Total?BBA_FORMAT("내 PC에서 검투사 불러오는 중    %d / %d","Loading fighters    %d / %d",L.Loaded,Total):
                    FString(BBA_TEXT("다른 참가자를 기다리고 있습니다.","Waiting for the other players.")),1060,704,14,Shade);
                if(M.hosting)Plain(BBA_TEXT("시작 취소","Cancel start"),Lobby::CancelStart,1301,661,132);
            }else if(Room.stage==Phase::Countdown||Room.stage==Phase::Playing){
                Text(BBA_FORMAT("경기 시작    %d","Fight in    %d",FMath::Max(1,FMath::CeilToInt(Room.countdown))),M.hosting?1060:1135,670,28,Brass);
                if(M.hosting&&Room.stage==Phase::Countdown)Plain(BBA_TEXT("시작 취소","Cancel start"),Lobby::CancelStart,1301,670,132);
            }else{
                const bool CanStart=Room.canStart()==Lobby::Problem::Ok;
                Button(M.hosting?BBA_TEXT("경기 시작","Start match"):Me.ready?BBA_TEXT("준비 취소","Unready"):BBA_TEXT("준비 완료","Ready"),
                    Lobby::Ready,0,1178,670,368,61,false,!M.hosting||CanStart,21);
                if(M.hosting&&!CanStart)Text(L.Why(Room.canStart()),1178,731,15,Shade);
                else if(!M.hosting)Text(BBA_TEXT("규칙이나 팀이 바뀌면 다시 준비하세요.","Ready up again if teams or rules change."),1178,731,14,Shade);
            }
        }
        if(L.Screen==Page::Joined)Plain(M.hosting?BBA_TEXT("방 닫기","Close room"):BBA_TEXT("방 나가기","Leave room"),Lobby::BackOut,136,764,143);
    }else{
        const auto& Me=Room.seats[M.local];
        const auto& Self=Battle.fighters[M.local];
        const bool Results=Room.stage==Phase::Results;
        if(!Results&&!L.Scoreboard){
            const int Friend=Me.team;
            const int A=Battle.alive(Room,0),B=Battle.alive(Room,1);
            Ornament(Illumination::Sunset,-X0/S,-Y0/S,W/S,151,C(1,1,1,.76f));
            for(int Side=0;Side<2;++Side){
                const int D=Side?1:-1;
                const float Center=720+D*128;
                const int Living=Side?B:A;
                const C Tint=TeamColor[Side];
                Text(Teams[Side],Center+D*28,43,15,Tint);
                Text(FString::FromInt(Living),Center-D*32,41,25,Ivory);
                const int N=Room.count(Side);
                for(int J=0;J<N;++J){
                    const float X=720+D*(77+J*121.f/N);
                    Line(X,67,X+D*108.f/N,67,J<Living?Tint:Faint,2.7f);
                }
                Ornament(Side?Illumination::Sheaf:Illumination::Eagle,720+D*228-21,19,42,45);
            }
            Text(FString::Printf(TEXT("%02d:%02d"),int(Battle.time)/60,int(Battle.time)%60),720,43,16,Ivory);
            Gilt(677,68,86);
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
                const bool NameVisible=Range<7.f||(Room.seats[I].team==Friend&&Range<11.f);
                const float Span=NameVisible?FMath::Max(72.f,18+13.f*Lobby::Player(Room,I).Len()):FMath::Clamp(80.f-Range*2.8f,32.f,66.f);
                if(Y<109||Y>727||X<Span*.5f+12||X>1428-Span*.5f||(X<476&&Y>644))continue;
                Labels.Add({I,X,Y,Span,Range});
            }
            Labels.Sort([](const Plate& A,const Plate& B){return A.Range<B.Range;});
            int Used=0;
            for(int N=0;N<Labels.Num();++N){
                auto Mark=Labels[N];
                const float StartY=Mark.Y;
                for(int J=0;J<Used;){
                    const auto& Prior=Labels[J++];
                    if(FMath::Abs(Prior.X-Mark.X)>(Prior.Span+Mark.Span)*.5f+6||
                       FMath::Abs(Prior.Y-Mark.Y)>=31.f)continue;
                    Mark.Y=Prior.Y-32.f;
                    J=0;
                }
                if(Mark.Y<105.f||StartY-Mark.Y>66.f)continue;
                Labels[Used++]=Mark;
                const int I=Mark.Seat;
                const float X=Mark.X,Y=Mark.Y,Span=Mark.Span;
                const auto& Fighter=Battle.fighters[I];
                const C Tint=TeamColor[Room.seats[I].team];
                if(Span>=72){
                    Box(X-Span*.5f,Y-23,Span,22,Hue(0x100c09,.65f));
                    Text(Lobby::Player(Room,I),X,Y-12,12,Tint);
                }
                Box(X-Span*.5f-1,Y-1,Span+2,5,Dark);
                Box(X-Span*.5f,Y,Span*Sand::cap(Fighter.hp/Fighter.maxHp),3,Tint);
                if(I==R.MatchCast->Other)Seal(X-Span*.5f-9,Y+1,3.5f,Brass);
            }
            if(Sand::bodyActive(Self)){
                Ornament(Illumination::Sunset,-X0/S,(H-Y0)/S,540,-237,C(1,1,1,.73f));
                Ornament(Illumination::Mark,42,690,54,69);
                Text(Lobby::Player(Room,M.local),109,689,16,TeamColor[Friend],false);
                Text(Classes[Me.hero],312,689,14,Shade);
                const float HP=Sand::cap(Self.hp/Self.maxHp);
                const auto Gauge=[&](const Illumination::Stamp& Style,float Y,float Height,float Fill,C Tint){
                    Box(108,Y,268,Height,Dark);
                    if(Fill>0){
                        Box(108,Y,268*Fill,Height,Tint);
                        Ornament(Style,108,Y,268*Fill,Height);
                    }
                    for(float End:{107.f,376.f})Line(End,Y-1,End,Y+Height+1,Brass,1);
                };
                Gauge(Illumination::Life,712,10,HP,Hue(0xb4402e));
                Gauge(Illumination::Guard,731,5,Sand::cap(Self.breath/100),Hue(0xe0b563));
                Gauge(Illumination::Breath,745,5,Sand::cap(Self.guard/100),Hue(0x7da4b3));
                Text(FString::FromInt(FMath::CeilToInt(Self.hp)),405,717,16,Ivory);
                int Notes=0;
                const auto Damage=[&](const TCHAR* Label,float Wear,bool Broken){
                    if(!Broken&&Wear<.50f)return;
                    const float Y=658.f-Notes++*27;
                    Text(FString(Label)+(Broken?BBA_TEXT(" 파손"," broken"):BBA_TEXT(" 균열"," cracked")),111,Y,14,Broken?TeamColor[1]:Brass,false);
                };
                Damage(BBA_TEXT("방패","Shield"),Self.gear.shieldWear,Self.gear.shieldBroken);
                Damage(BBA_TEXT("무기","Weapon"),Self.gear.weaponWear,Self.gear.weaponBroken);
                if(Me.hero!=Sand::Custom::Minwoo)Damage(BBA_TEXT("투구","Helm"),Self.armorWear(Sand::Head),Self.armorBroken(Sand::Head));
                Damage(BBA_TEXT("흉갑","Cuirass"),Self.armorWear(Sand::Chest),Self.armorBroken(Sand::Chest));
                if(R.MatchCast->Cursor.show||Self.held||Self.swing){
                    const auto Selected=Self.swing?Self.cut:R.MatchCast->Cursor.line;
                    TravelMark(Selected,720,405,31,Brass);
                }else Seal(720,405,3,Ivory.CopyWithNewOpacity(.66f));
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
                Text(BBA_TEXT("전사했습니다","You fell in battle"),720,691,25,Ivory);
                Text(BBA_TEXT("경기가 끝날 때까지 관전합니다.","Spectating until the match ends."),720,735,16,Shade);
            }
        }else{
            DrawRect(Hue(0x060506,.68f),0,0,W,H);
            Roster(0,true);Roster(1,true);
            if(Results){
                const bool Draw=Room.winner!=0&&Room.winner!=1;
                // The middle third belongs to the outcome. Keep names
                // and survivor counts on the team rosters at the sides.
                const bool Won=!Draw&&Room.winner==Me.team;
                const C Accent=Draw?Brass:Won?Hue(0xf3cb7d):Hue(0xb73e2b);
                Text(BBA_FORMAT("제%u전    /    %02d:%02d","Bout %u    /    %02d:%02d",unsigned(Room.round),
                    int(Battle.time)/60,int(Battle.time)%60),720,191,18,Brass);
                Text(Draw?BBA_TEXT("무승부","Draw"):Won?BBA_TEXT("승리","Victory"):BBA_TEXT("패배","Defeat"),720,291,62,Ivory);
                Line(581,354,710,354,Accent,1.6f);Line(730,354,859,354,Accent,1.6f);
                Seal(720,354,5,Accent);
                if(!Draw)Text(FString(Teams[Room.winner])+BBA_TEXT(" 승리"," wins"),720,405,22,TeamColor[Room.winner]);
                const int RemainingA=Battle.alive(Room,0),RemainingB=Battle.alive(Room,1);
                Text(BBA_TEXT("생존","Alive"),720,479,15,Shade);
                Text(FString::FromInt(RemainingA),648,479,23,TeamColor[0]);
                Text(FString::FromInt(RemainingB),792,479,23,TeamColor[1]);
                if(!Sand::bodyActive(Self)&&Self.touchSerial){
                    const auto& Hit=Self.touch(Self.touchSerial);
                    if(!Hit.guarded&&!Hit.parried&&Hit.depth>0&&!Hit.measured.shield){
                        const TCHAR* Part=Sand::Language::authored(Sand::DefeatScene::region(Hit));
                        const TCHAR* How=Sand::Language::authored(Sand::DefeatScene::blow(Hit.action));
                        Text(BBA_FORMAT("마지막 피격    %s %s","Last hit    %s %s",Part,How),720,547,16,Shade);
                    }
                }
                if(M.hosting)Button(BBA_TEXT("대기실로 돌아가기","Back to lobby"),Lobby::Ready,0,720,647,372,63,false,true,20);
                else Text(BBA_TEXT("방장이 다음 경기를 준비하고 있습니다.","The host is preparing the next match."),720,647,18,Shade);
                Plain(M.hosting?BBA_TEXT("방 닫기","Close room"):BBA_TEXT("방 나가기","Leave room"),Lobby::BackOut,720,733,152);
            }else{
                Gilt(558,251,324);
                Text(BBA_TEXT("생존 인원","Survivors"),720,323,22,Shade);
                Text(BBA_FORMAT("%d   대   %d","%d   vs   %d",Battle.alive(Room,0),Battle.alive(Room,1)),720,389,33,Ivory);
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
        const FString Question=L.Modal?BBA_FORMAT("%s  (#%02d) 님을 내보낼까요?","Remove %s  (#%02d)?",*Lobby::Player(Room,L.Modal),L.Modal+1):
            M.hosting?BBA_TEXT("방을 닫을까요?","Close this room?"):BBA_TEXT("방을 나갈까요?","Leave this room?");
        Text(Question,720,341,28,Ivory);
        if(!L.Modal)Text(M.hosting?BBA_TEXT("모든 참가자의 연결이 종료됩니다.","All players will be disconnected."):BBA_TEXT("경기 중에는 다시 들어올 수 없습니다.","You cannot rejoin mid-match."),720,403,17,Shade);
        Button(BBA_TEXT("취소","Cancel"),Lobby::ConfirmNo,0,573,491,239,56);
        Button(L.Modal?BBA_TEXT("내보내기","Remove"):M.hosting?BBA_TEXT("방 닫기","Close room"):BBA_TEXT("나가기","Leave"),Lobby::ConfirmYes,0,867,491,239,56,false,true);
    }
    return;
}
