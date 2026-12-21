// The arena remains the background. The roster reads in a single column,
// leaving the character and both hands visible as the player rotates them.
#if !UE_BUILD_SHIPPING
    if(R.RoomTest.PortraitPass)return;
#endif
    const auto& Me=Room.seats[M.local];
    constexpr int Principal=Sand::Custom::Minwoo;
    constexpr int Count=Sand::Custom::ChampionCount;
    const auto& Stats=Sand::Custom::Champions[Me.hero];
    const TCHAR* Latin[]={TEXT("M U R M I L L O"),TEXT("T H R A E X"),TEXT("H O P L O M A C H U S"),
        TEXT("S E C U T O R"),TEXT("P R O V O C A T O R"),TEXT("E Q U I T E S"),TEXT("B B A E B I U S")};
    static_assert(UE_ARRAY_COUNT(Latin)==Count);
    const C Soot=Hue(0x090906),Clear=Soot.CopyWithNewOpacity(0),Leaf=Hue(0xf4cb86);
    const float Left=-X0/S,Top=-Y0/S,Bottom=(H-Y0)/S,Right=(W-X0)/S;
    Wash(Left,Top,341-Left,H/S,Soot.CopyWithNewOpacity(.98f),Soot.CopyWithNewOpacity(.88f));
    Wash(341,Top,364,H/S,Soot.CopyWithNewOpacity(.88f),Clear);
    Wash(1024,Top,Right-1024,H/S,Clear,Soot.CopyWithNewOpacity(.85f));
    Wash(Left,Top,W/S,212-Top,Soot.CopyWithNewOpacity(.65f),Clear,true);
    Wash(Left,523,W/S,Bottom-523,Clear,Soot.CopyWithNewOpacity(.87f),true);
    const bool Arming=L.DressingGear;
    Text(Teams[Me.team],76,56,15,TeamColor[Me.team],false);
    Text(Lobby::Player(Room,M.local),165,56,15,Shade,false);
    for(int I=0;I<2;++I){
        const bool Open=Arming==bool(I);
        const float X=I?276:142;
        const bool Hot=Target(I?Lobby::PageGear:Lobby::PageRole,0,X,118,133,66);
        Text(I?BBA_TEXT("무기","Weapon"):BBA_TEXT("검투사","Gladiator"),X,115,Open?25:21,Open?Ivory:Hot?Leaf:Shade);
        if(Open)Line(X-56,151,X+56,151,Leaf,2);
    }
    Wash(79,151,363,1,Leaf.CopyWithNewOpacity(.56f),Clear);
    if(!Arming){
        const float Stride=74;
        for(int J=0;J<Count;++J){
            const int I=(J+Principal)%Count;
            const float Y=205+Stride*J;
            const bool Active=Me.hero==I,Hot=Target(Lobby::Role,I,255,Y,364,Stride-3);
            if(Active)Lance(98,Y,340,68,Leaf);
            else if(Hot)Wash(80,Y-32,335,64,Leaf.CopyWithNewOpacity(.12f),Clear);
            auto* Portrait=L.Portraits.Images[I].Get();
            if(Portrait&&Portrait->GetResource()){
                DrawTexture(Portrait,X0+95*S,Y0+(Y-30)*S,60*S,60*S,0,0,1,1,
                    Active||Hot?C::White:C(.71f,.69f,.65f),BLEND_Opaque);
            }else{
                const TCHAR* Ordinal[]={TEXT("I"),TEXT("II"),TEXT("III"),TEXT("IV"),TEXT("V"),TEXT("VI"),TEXT("VII")};
                Text(Ordinal[J],122,Y,17,Active?Leaf:Shade);
            }
            Text(Classes[I],184,Y,Active?22:19,Active?Leaf:Hot?Ivory:Shade,false);
        }
    }else{
        for(int I=0;I<3;++I){
            const float Y=226.f+I*83;
            const bool Open=Room.allowed(I),Active=Me.weapon==I;
            const bool Hot=Open&&Target(Lobby::Kit,I,251,Y,365,76);
            if(Active)Lance(98,Y,335,65,Leaf);
            Text(Weapon[I],110,Y,22,Active?Leaf:Hot?Ivory:Open?Shade:Faint,false);
            if(!Open)Text(BBA_TEXT("사용 금지","Banned"),353,Y,14,Faint);
        }
        Wash(83,457,350,1,Leaf.CopyWithNewOpacity(.68f),Clear);
        Text(BBA_TEXT("무기 종류","Weapon class"),93,490,15,Shade,false);
        for(int I=0;I<2;++I){
            const float Y=556.f+I*72;
            const bool Active=Me.variant==I,Hot=Target(Lobby::Skin,I,251,Y,365,67);
            if(Active)Lance(98,Y,335,60,Leaf);
            Text(Arms[Me.weapon][I],110,Y,21,Active?Leaf:Hot?Ivory:Shade,false);
        }
    }
    const float Info=1129;
    Text(Latin[Me.hero],Info,465,13,Leaf,false);
    Text(Classes[Me.hero],Info,519,30,Ivory,false);
    Text(Arms[Me.weapon][Me.variant],Info,578,18,Paper,false);
    Wash(Info,608,236,1,Brass.CopyWithNewOpacity(.8f),Clear);
    Text(BBA_TEXT("체력","Health"),Info,637,15,Shade,false); Text(FString::FromInt(Stats.health),1297,637,16,Paper);
    Text(BBA_TEXT("공격력","Attack"),Info,672,15,Shade,false);
    Text(FString::Printf(TEXT("%d%%"),Stats.impact),1297,672,16,Stats.impact>100?Leaf:Paper);
    Text(Me.hero==Principal?BBA_TEXT("투구 없음","No helm"):Stats.plate?BBA_TEXT("중갑   방호 +12%","Heavy armour   +12% defence"):BBA_TEXT("투구 착용","Helmet"),Info,710,15,Shade,false);
    const bool Hover=Target(Lobby::CloseChoice,0,184,748,246,72);
    Text(TEXT("Enter"),79,748,17,Hover?Ivory:Leaf,false);
    Text(BBA_TEXT("선택 완료","Confirm"),160,748,18,Hover?Leaf:Paper,false);
    const bool Change=Target(Arming?Lobby::PageRole:Lobby::PageGear,0,377,748,137,65);
    Text(Arming?BBA_TEXT("Tab   검투사","Tab   Fighter"):BBA_TEXT("Tab   무기","Tab   Weapon"),377,748,15,Change?Leaf:Shade);
    if(!L.Turning&&FMath::Abs(L.PoseAngle)<.01f)Text(BBA_TEXT("드래그로 회전","Drag to turn"),792,752,14,Shade);
