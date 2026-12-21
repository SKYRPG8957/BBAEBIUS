// Keep the fighter visible at the threshold. Name and room number are
    // separate fields. Never submit a pasted invitation on arrival.
    if(L.Screen==Page::Connecting){
        const bool Hosting=Link.Match.hosting;
        Text(Hosting?BBA_TEXT("방을 여는 중","Opening room"):BBA_TEXT("방장에게 연결하는 중","Connecting to host"),720,343,30,Ivory);
        Gilt(510,390,420);
        Plain(BBA_TEXT("취소","Cancel"),Lobby::BackOut,720,489,160);
    }else if(L.Internet){
        const float Left=-X0/S,Top=-Y0/S,Height=H/S;
        const C Black=Hue(0x090806),Clear=Black.CopyWithNewOpacity(0);
        Wash(Left,Top,530-Left,Height,Black.CopyWithNewOpacity(.988f),Black.CopyWithNewOpacity(.903f));
        Wash(530,Top,447,Height,Black.CopyWithNewOpacity(.903f),Clear);
        Wash(Left,600,W/S,(H-Y0)/S-600,Clear,Black.CopyWithNewOpacity(.89f),true);
        Text(BBA_TEXT("사설 대전","Private match"),102,93,34,Ivory,false);
        Text(BBA_TEXT("최대 10 대 10","Up to 10 vs 10"),516,102,16,Shade);
        Text(BBA_TEXT("인터넷","Internet"),145,178,18,Brass);
        const bool Lan=Target(Lobby::LanTab,0,340,179,218,60);
        Text(BBA_TEXT("같은 네트워크","Local network"),340,178,17,Lan?Ivory:Shade);
        Wash(96,209,570,1,Brass.CopyWithNewOpacity(.55f),Clear);
        Line(98,209,194,209,Brass,2.f);

        const bool Pointed=Target(Lobby::NameField,0,316,271,450,54);
        const bool Change=Target(Lobby::Language,0,575,271,80,53);
        Text(BBA_TEXT("닉네임","Nickname"),102,270,16,Shade,false);
        const FString Nick=L.Editing();
        if(L.EditingName&&L.SelectAll&&!Nick.IsEmpty())Wash(218,246,304,47,Hue(0xb79051,.32f),Clear);
        Text(Nick.IsEmpty()&&!L.EditingName?FString(BBA_TEXT("자동 이름","Auto name")):
            Nick+(L.EditingName&&FMath::Fmod(R.Clock,1.f)<.56f?TEXT("|"):TEXT("")),
            226,270,19,Nick.IsEmpty()?Shade:Ivory,false);
        Line(221,295,516,295,L.EditingName||Pointed?Brass:Edge,1.25f);
        Text(L.NameInput.korean?BBA_TEXT("한글","Korean"):BBA_TEXT("영문","English"),575,272,15,Change?Ivory:Brass);
        if(L.EditingName)Text(BBA_TEXT("최대 8자     F2   한영 전환","8 characters max     F2   KR / EN"),226,324,14,Shade,false);

        const bool Host=Target(Lobby::MakeRoom,0,344,396,505,81);
        if(Host)Lance(114,396,510,76,Brass);
        Text(BBA_TEXT("방 만들기","Host a room"),106,394,25,Host?Brass:Ivory,false);
        Text(BBA_TEXT("날씨와 금지 무기 설정","Choose weather and weapon bans"),383,395,15,Host?Ivory:Shade,false);
        Wash(97,457,565,1,Brass.CopyWithNewOpacity(.48f),Clear);
        Text(BBA_TEXT("초대 번호","Invite code"),105,509,19,Ivory,false);
        Plain(BBA_TEXT("붙여넣기","Paste"),Lobby::Paste,547,509,126);
        const bool Focused=Target(Lobby::AddressField,0,342,574,510,77);
        const bool Ready=L.JoinCode.Len()==6&&L.JoinCode[0]!='0';
        for(int I=0;I<6;++I){
            const float X=134+79*I+(I>=3?33:0);
            const bool Caret=!L.EditingName&&I==L.JoinCode.Len();
            if(!L.EditingName&&L.SelectAll&&I<L.JoinCode.Len())Box(X-29,541,58,66,Hue(0xb79051,.22f));
            Line(X-29,611,X+29,611,Caret||Focused||Ready?Brass:Edge,Caret?2.6f:1.35f);
            if(I<L.JoinCode.Len())Text(L.JoinCode.Mid(I,1),X,571,33,Ivory);
            else if(Caret&&FMath::Fmod(R.Clock,1.f)<.58f)Line(X,557,X,590,Brass,1.6f);
        }
        Line(340,577,355,577,Brass,1.4f);
        const bool Go=Ready&&Target(Lobby::Go,0,340,674,502,68);
        if(Ready)Lance(114,674,504,65,Brass);
        Text(BBA_TEXT("참가하기","Join"),107,674,22,Go?Ivory:Ready?Brass:Faint,false);
        if(Ready)Text(TEXT("Enter"),551,674,16,Shade);
        Plain(BBA_TEXT("돌아가기","Back"),Lobby::BackOut,149,760,144);
        if(L.MessageTime<=0)Text(BBA_TEXT("주소록에 접속 주소만 등록하고 게임은 직접 연결합니다.","Only your address goes to the directory. Players connect directly."),1090,758,14,Shade);
    }else{
        Text(BBA_TEXT("사설 대전","Private match"),76,75,32,Ivory,false);
        Button(BBA_TEXT("인터넷","Internet"),Lobby::OnlineTab,0,476,74,164,46,L.Internet);
        Button(BBA_TEXT("같은 네트워크","Local network"),Lobby::LanTab,0,672,74,205,46,!L.Internet);
        Text(BBA_TEXT("최대  10  대  10","Up to 10 vs 10"),1268,75,18,Shade);
        Gilt(75,122,1290);
        const FString Nick=L.Editing();
        Text(BBA_TEXT("닉네임","Nickname"),93,177,17,Brass,false);
        const bool Pointed=Target(Lobby::NameField,0,368,178,369,46);
        Box(184,155,369,46,L.EditingName&&L.SelectAll?Hue(0x4d3824,.8f):Dark);
        Line(184,201,553,201,Pointed||L.EditingName?Brass:Edge,1.6f);
        Text(Nick.IsEmpty()&&!L.EditingName?FString(BBA_TEXT("자동 이름","Auto name")):
            Nick+(L.EditingName&&FMath::Fmod(R.Clock,1.f)<.58f?TEXT("|"):TEXT("")),206,177,18,Nick.IsEmpty()?Shade:Ivory,false);
        Button(L.NameInput.korean?BBA_TEXT("한글","Korean"):BBA_TEXT("영문","English"),Lobby::Language,0,620,178,100,45,L.EditingName);
        Text(BBA_TEXT("한글 · 영문 · 숫자 · 밑줄    최대 8자      F2  한영 전환","Korean, English, digits, underscore    8 max      F2  KR / EN"),1038,178,15,Shade);
        Gilt(75,232,1290);
        Button(BBA_TEXT("LAN 방 만들기","Host on LAN"),Lobby::MakeRoom,0,378,292,536,55,false,true,20);
        Text(BBA_TEXT("초대장으로 참가","Join by invite"),109,374,21,Ivory,false);
        Plain(BBA_TEXT("초대장 붙여넣기","Paste invite"),Lobby::Paste,562,374,172);
        const auto Field=[&](bool Secret,const TCHAR* Label,const FString& Value,float Y){
            const bool Select=!L.EditingName&&Secret==L.EditCode;
            const bool Over=Target(Secret?Lobby::PinField:Lobby::AddressField,0,378,Y,536,56);
            Box(110,Y-28,536,56,Dark);
            Text(Label,132,Y,16,Select?Brass:Shade,false);
            if(Select&&L.SelectAll&&!Value.IsEmpty())Box(261,Y-19,365,38,Hue(0x765023,.54f));
            const FString Shown=Value.IsEmpty()?(Secret?BBA_TEXT("숫자 6자리","Six digits"):BBA_TEXT("IPv4 주소","IPv4 address")):Value;
            Text(Shown,274,Y,18,Value.IsEmpty()?Faint:Ivory,false);
            Line(110,Y+28,646,Y+28,Select||Over?Brass:Edge,Select?2:1);
        };
        Field(false,BBA_TEXT("방장 주소","Host address"),L.Address,449);
        Field(true,BBA_TEXT("입장 번호","Room code"),L.Pin,526);
        Button(BBA_TEXT("참가하기","Join"),Lobby::Go,0,378,624,536,59,false,false,20);
        Line(717,274,717,676,Edge,1);
        Text(BBA_TEXT("같은 네트워크의 방","LAN rooms"),787,291,23,Ivory,false);
        Plain(Link.SearchLeft>0?BBA_TEXT("검색 중…","Searching…"):BBA_TEXT("방 찾기","Find rooms"),Lobby::FindRooms,1265,291,137);
        if(!Link.Rooms.Num()){
            Seal(1057,412,14,Brass);
            Text(Link.SearchLeft>0?BBA_TEXT("열린 방을 찾고 있습니다.","Searching for open rooms."):BBA_TEXT("‘방 찾기’를 눌러 주변 방을 검색하세요.","Select Find rooms to scan your network."),1057,478,17,Shade);
            Text(BBA_TEXT("방을 선택한 뒤 입장 번호를 입력하세요.","Choose a room and enter its code."),1057,522,15,Faint);
        }
        for(int I=0;I<5;++I){
            const int Id=5*L.PageIndex+I;
            if(!Link.Rooms.IsValidIndex(Id))break;
            const auto& Server=Link.Rooms[Id];
            const float Y=357+I*62;
            const FString Where=FPrivateLink::Address(Server.Ip,Server.Port);
            const bool Hot=Target(Lobby::Listed,Id,1057,Y,540,55);
            Box(787,Y-27,540,54,Hot||L.Address==Where?Hue(0x4a3421):Dark);
            Text(Where,807,Y,16,Ivory,false);
            Text(FString::Printf(TEXT("%d / %d"),Server.Players,Server.Limit*2),1128,Y,16,Shade);
            Text(Server.Playing?BBA_TEXT("경기 중","In progress"):Sky[Server.Weather],1259,Y,15,Brass);
        }
        if(Link.Rooms.Num()>5){
            Plain(BBA_TEXT("이전","Prev"),Lobby::PrevPage,975,667,92);
            Text(FString::FromInt(L.PageIndex+1),1057,667,16,Ivory);
            Plain(BBA_TEXT("다음","Next"),Lobby::NextPage,1140,667,92);
        }

        Plain(BBA_TEXT("돌아가기","Back"),Lobby::BackOut,136,758,143);
    }
