// The selected catalog item is also shown on the merchant’s moving tray.
if(R.InArmory()){
    auto& Visit=R.Visit;
    Visit.openCatalog(G);
    Visit.enterRoom(G);
    using State=Sand::Shop::Visit;
    // Quantise shared edges exactly once. A one-pixel overlap darkened every
    // seam on the counter and also covered the small serif strokes.
    auto Shade=[&](float Low,float High,float Opacity,bool Reverse=false){
        const int First=int(Low+.5f),Last=int(High+.5f);
        for(int I=0;I<64;++I){
            const int L=First+(Last-First)*I/64;
            const int U=First+(Last-First)*(I+1)/64;
            const float T=(I+.5f)/64;
            const float A=Opacity*State::ease((Reverse?1-T:T)*(Reverse?1.67f:2.32f));
            if(U>L)DrawRect(C(.008f,.004f,.002f,A),0,L,W,U-L);
        }
    };
    if(Visit.resting()){
        Shade(H*.782f,H,.61f);
        // Keep the controls legible over the eyelid fade, not behind it.
        DrawRect(C(0,0,0,Visit.fade()),0,0,W,H);
        if(Visit.stage==State::Recline)
            Text(TEXT("S   일어나기 (취소)       SPACE   아침으로 건너뛰기"),720,743,16,Paper);
        else if(Visit.stage==State::Night||Visit.stage==State::Dawn)
            Text(TEXT("SPACE   아침으로 건너뛰기"),720,743,16,Paper);
        return;
    }
    const auto& Wallet=G.purse;
    const int Item=Visit.display;
    // Use a continuous feather under the captions. The brass figure must
    // read against the brightest lit wood without hiding either merchant hand.
    const bool Trading=Visit.stage==State::Inspect||Visit.stage==State::Exchange;
    // Align the dimmer to the same 16:9 safe area as the labels.
#if WITH_ENGINE
    const float Top=Y0+S*(Trading?488.f+Visit.detail()*148.f:545.f);
    const float Bottom=Y0+810*S;
    const float Upper=Y0+202*S;
#else
    const float Top=H*(Trading?.602f:.672f),Bottom=H,Upper=H*.25f;
#endif
    Shade(Top,Bottom,Trading?.84f:.69f);
    if(Bottom<H)DrawRect(C(.008f,.004f,.002f,Trading?.84f:.69f),0,int(Bottom+.5f),W,H-int(Bottom+.5f));
    if(!Trading&&Visit.stage!=State::Approach&&Visit.stage!=State::Handover)Shade(0,Upper,.71f,true);
    const auto Candle=C(.99f,.78f,.43f,1);
    auto MerchantLine=[&](float Y,bool WithName){
#if WITH_ENGINE
        if(!SpokenLine.IsEmpty()&&Spoken.event.substr(0,5)=="shop."){
            Say(WithName?Speaker:FString(),SpokenLine,Y);
            return true;
        }
#else
        (void)Y;(void)WithName;
#endif
        return false;
    };
    using Stock=Sand::Armorer;
    const TCHAR* Goods[Stock::Forms][Stock::Count]={
        {TEXT("글라디우스"),TEXT("군용 철퇴"),TEXT("청동 흉갑"),TEXT(""),TEXT("장방패"),TEXT("장창"),TEXT("철제 반투구")},
        {TEXT("잎날검"),TEXT("가시 철퇴"),TEXT("경갑"),TEXT(""),TEXT("파르마"),TEXT("송곳창"),TEXT("깃장식 투구")},
        {TEXT("시카"),TEXT("전투 망치"),TEXT("근위병 갑주"),TEXT(""),TEXT("원형 철방패"),TEXT("삼지창"),TEXT("중장 면갑투구")},
        {TEXT("파도날검"),TEXT("청동 구철퇴"),TEXT(""),TEXT(""),TEXT(""),TEXT("날개창"),TEXT("")}};
    if(Visit.stage==State::Explore&&Visit.rack){
        Text(TEXT("무 기 고"),720,71,25,Candle);
        const int Pick=Visit.rackId;
        if(Visit.stored(Pick)){
            int Index=0,Total=0;
            for(int Id:State::slots)if(Visit.stored(Id)){
                ++Total;if(Id==Pick)Index=Total;
            }
            const int Form=Visit.shown[Pick];
            const bool Wearing=Visit.wearing(Wallet,Pick,Form);
            const unsigned Owned=Wallet.owned(Pick);
            Text(FString::Printf(TEXT("%s     ·     %d단계"),Goods[Form][Pick],Wallet.tier(Pick)),720,646,25,Paper);
            Text(Wearing?TEXT("장착 중"):TEXT("E    장착"),720,692,19,Candle);
            if(Total>1||(Owned&(Owned-1)))Text(FString::Printf(TEXT("A   ‹    %d / %d    ›   D%s"),Index,Total,
                (Owned&(Owned-1))?TEXT("          W   다른 장비"):TEXT("")),720,749,16,Paper);
        }else{
            Text(TEXT("상인에게 산 장비를 여기에 보관합니다."),720,689,20,Paper);
        }
        Text(TEXT("S    돌아가기"),1304,749,16,Paper);
        return;
    }
    const float CoinX=1440.f-50;
    FString Cash=FString::Printf(TEXT("%d 금화"),Wallet.gold);
    // Keep the balance on the shadow side of the till.
    Text(Cash,CoinX-68,70,21,Candle);
    if(Visit.age<3.8f&&!Visit.seen){
        const float T=1-Sand::Shop::Visit::ease((Visit.age-2.8f)/1.f);
        Text(FString::Printf(TEXT("승리 보상   +%d"),Wallet.earned),CoinX-68,96,14,C(.97f,.84f,.59f,T));
        if(G.trialBonus+G.circuit.paid>0)Text(FString::Printf(TEXT("추가 상금   +%d"),G.trialBonus+G.circuit.paid),CoinX-68,120,14,C(.97f,.84f,.59f,T));
    }
    if(Visit.stage==State::Explore){
        if(Visit.rackPan>0)return;
        Text(Visit.atRack()?TEXT("E    무기고"):TEXT("Q    무기고"),119,70,19,Candle);
        const auto Guide=Visit.guide();
        // Give the nearby shopkeeper priority over distant door guidance.
        if(Visit.atCounter()&&Visit.canSpeak()){
            Text(Visit.sold?TEXT("E    경기 준비"):TEXT("E    대장장이와 거래하기"),720,713,21,Candle);
        }else if(Visit.canRest()&&Visit.atBed()){
            Text(TEXT("E    침대에 눕기     ·     문으로 바로 출정 가능"),720,713,21,Candle);
        }else if(Visit.atDoor()){
            Text(Visit.rested?TEXT("E    출정"):TEXT("E    경기장으로"),720,713,21,Candle);
        }else if(Guide.target==State::Guide::Arrive){
            Text(Guide.task,720,706,21,Paper);
        }else if(Guide.action&&Guide.task){
            Text(Guide.task,720,678,19,Paper);
            Text(Guide.action,720,721,17,Candle);
        }
#if WITH_ENGINE
        if(Guide.saving&&R.ShowDebug)Text(Guide.saving,720,757,14,Ash);
#endif
    }else if(Visit.stage==State::Depart){
        if(Visit.fade()<.35f)Text(TEXT("경기장으로 출정합니다."),720,713,20,Paper);
    }else if(Visit.stage==State::Handover||(Visit.stage==State::Withdraw&&Visit.sold&&!Visit.supplies)){
        if(!MerchantLine(709,true))Text(Item==0?TEXT("자, 받아.  날은 방금 갈아 뒀어."):
            Item==1?TEXT("손잡이는 꽉 쥐어.  꽤 묵직할 거야."):
            Item==4?TEXT("테두리 쪽으로 받아내게."):
            Item==5?TEXT("창끝이 땅에 닿지 않게 조심해."):
            Item==Stock::Helmet?TEXT("턱끈을 단단히 매게."):TEXT("자네 몸에 맞춰 끈을 조여 뒀어."),720,699,22,Paper);
    }else if(Visit.stage==State::Approach){
        if(!MerchantLine(709,true))Text(TEXT("뭘 찾나?"),720,700,22,Paper);
    }else if(Trading){
        if(!Stock::item(Item)||Visit.form<0||Visit.form>=Stock::forms(Item))return;
        using Market=Sand::Shop::Market;
        const int Form=Visit.form;
        const TCHAR* Name=Goods[Form][Item];
        if(Visit.detail()>.35f){
            if(!MerchantLine(743,false))Text(Name,720,741,18,Candle);
            return;
        }
        // A single register, set in columns. No redraw of the 3D scene or
        // round-trip to the merchant is required to compare two prices.
        const int PageIndex=Visit.tab();
        const TCHAR* Pages[]={TEXT("무기"),TEXT("방어구"),TEXT("투구 상점"),TEXT("경기 준비")};
        const TCHAR* Labels[]={TEXT("검"),TEXT("둔기"),TEXT("흉갑"),TEXT(""),TEXT("방패"),TEXT("창"),TEXT("머리 보호구")};
        const TCHAR* Detail[Stock::Forms][Stock::Count]={
            {TEXT("베기와 찌르기가 고른 짧은 검"),TEXT("방패를 두드려 자세를 무너뜨린다"),TEXT("가슴과 옆구리를 감싸는 청동판"),TEXT(""),
             TEXT("넓은 방어 범위  ·  이동 속도 −4.5%"),TEXT("먼 거리에서 먼저 내지르는 창"),TEXT("머리 방호 16%  ·  이동 속도 유지")},
            {TEXT("베기 +13%  ·  찌르기 −4%"),TEXT("타격 +10%  ·  긴 준비 동작"),TEXT("이동 속도 +10.5%  ·  얇은 가죽"),TEXT(""),
             TEXT("이동 속도 +4.6%  ·  작은 방어 범위"),TEXT("찌르기 +17%  ·  휘두르기 −11%"),TEXT("머리 방호 25%  ·  이동 속도 −2.5%")},
            {TEXT("베기 +7%  ·  짧고 굽은 날"),TEXT("강타 +31%  ·  긴 준비 동작"),TEXT("중갑과 투구  ·  이동 속도 −9.5%"),TEXT(""),
             TEXT("방어 시 소모량 −17%"),TEXT("휘두르기 +17%  ·  갈라진 세 갈래 날"),TEXT("머리 방호 38%  ·  이동 속도 −6%")},
            {TEXT("베기 +18%  ·  찌르기 −14%"),TEXT("빠른 휘두르기  ·  강타 −13%"),TEXT(""),TEXT(""),TEXT(""),
             TEXT("찌르기 +8%  ·  휘두르기 +4%"),TEXT("")}};
        auto PanelRect=[&](float X,float Y,float Width,float Height,auto Col){
#if WITH_ENGINE
            DrawRect(Col,X0+X*S,Y0+Y*S,Width*S,Height*S);
#else
            DrawRect(Col,X,Y,Width,Height);
#endif
        };
        const auto Muted=C(.72f,.66f,.55f,1);
        const auto Bronze=C(.82f,.58f,.28f,.56f);
        auto TintCell=[&](Market::Rect A,auto Col){PanelRect(A.x-A.w*.5f,A.y-A.h*.5f,A.w,A.h,Col);};
        // Carry the fade out to the display edge on ultrawide monitors.
#if WITH_ENGINE
        DrawRect(C(.014f,.009f,.006f,.94f),0,0,X0+S*768,H);
        for(int K=0;K<60;++K)
            PanelRect(768+K*2,-Y0/S,2,H/S,C(.014f,.009f,.006f,.94f*(1-State::ease(K/60.f))));
#endif
        Text(TEXT("무기고의 대장장이"),396,58,27,Paper);
        for(int I=0;I<Market::Tabs;++I){
            auto Tab=Market::tab(I);
            if(Visit.sold&&I!=Market::PrepTab){
                Text(Pages[I],Tab.x,Tab.y,18,C(.37f,.32f,.28f,1));
                continue;
            }
            if(Visit.hover==Market::FirstTab+I)TintCell(Tab,C(.43f,.32f,.18f,.19f));
            Text(Pages[I],Tab.x,Tab.y,I==PageIndex?22:19,I==PageIndex?Candle:Muted);
            PanelRect(Tab.x-Tab.w*.5f,161,Tab.w,I==PageIndex?3:1,I==PageIndex?Candle:Bronze);
        }
        if(Visit.supplies){
            using Kit=Sand::BoutSupplies;
            const TCHAR* KitNames[]={TEXT("손잡이 송진"),TEXT("방패 받침끈"),TEXT("아마포 붕대"),TEXT("가죽 발목끈")};
            const TCHAR* Effects[]={TEXT("무기 공격 시 기력 소모 −20%"),TEXT("막을 때 방어력 소모 −25%"),
                TEXT("출혈 피해 −30%"),TEXT("회피 기력 소모 14 → 10")};
            const auto I=Visit.supply;
            const auto Seal=Market::Order;
            const auto Price=Kit::price(I);
            const bool Packed=G.packed.has(I),Enough=Wallet.gold>=Price;
            for(int J=0;J<Kit::Count;++J){
                const auto Row=Market::service(J);
                const bool Active=I==J,Hover=Visit.hover==Market::FirstSupply+J;
                const bool Done=G.packed.has(J);
                if(Active||Hover)TintCell(Row,Active?C(.35f,.14f,.047f,.53f):C(.42f,.26f,.12f,.23f));
                if(Active)PanelRect(53,Row.y-28,3,56,Candle);
                PanelRect(53,Row.y+43,686,1,C(.57f,.39f,.20f,.26f));
                Text(FString::Printf(TEXT("%d"),J+1),84,Row.y,16,Muted);
                Text(KitNames[J],194,Row.y,21,Active?Candle:Paper);
                Text(Effects[J],436,Row.y,16,Muted);
                Text(Done?FString(TEXT("준비됨")):FString::Printf(TEXT("%d 금화"),Kit::price(J)),668,Row.y,18,Done?Candle:Paper);
            }
            Text(TEXT("다음 한 경기 동안 적용됩니다"),396,589,20,Paper);
            if(Visit.denial>0&&!Packed&&!Enough)
                Text(FString::Printf(TEXT("금화 %d개가 부족합니다"),Price-Wallet.gold),396,636,18,C(1,.57f,.38f,1));
            else Text(TEXT("장비 주문과 별개로 종류마다 한 번씩 구매할 수 있습니다"),396,636,16,Muted);
            Text(KitNames[I],Seal.x,583,26,Paper);
            TintCell(Seal,Packed||!Enough?C(.055f,.037f,.024f,.91f):
                Visit.hover==Market::Buy?C(.52f,.10f,.043f,.99f):C(.34f,.052f,.026f,.96f));
            for(float Edge:{-1.f,1.f})PanelRect(Seal.x-Seal.w*.5f,Seal.y+Edge*Seal.h*.5f,Seal.w,1,Bronze);
            const auto Offer=Packed?FString(TEXT("준비 완료")):FString::Printf(TEXT("E   구매     %d 금화"),Price);
            Text(Offer,Seal.x,Seal.y,20,Packed||!Enough?Muted:Paper);
            if(!Packed&&Enough)Text(FString::Printf(TEXT("구매 후    %d 금화"),Wallet.gold-Price),Seal.x,717,17,Candle);
            Text(TEXT("S   돌아가기"),Market::Back.x,Market::Back.y,18,Visit.hover==Market::Leave?Candle:Paper);
            Text(Visit.sold?TEXT("1 – 4   선택"):TEXT("Tab   매대       1 – 4   선택"),510,Market::Back.y,16,Muted);
            return;
        }
        for(int Col=0;Col<Market::count(PageIndex);++Col){
            const int Id=Market::family(PageIndex,Col);
            const auto First=Market::cell(PageIndex,Col,0);
            Text(Labels[Id],First.x,190,15,Muted);
            for(int Row=0;Row<Stock::forms(Id);++Row){
                const auto Cell=Market::cell(PageIndex,Col,Row);
                const bool Selected=Id==Item&&Row==Form,Over=Visit.hover==Stock::shelf(Id,Row);
                const bool Have=Wallet.has(Id,Row);
                const int Cost=Wallet.quote(Id,Row);
                if(Selected||Over){
                    TintCell(Cell,Selected?C(.30f,.064f,.038f,.88f):C(.24f,.17f,.11f,.47f));
                    if(Selected)PanelRect(Cell.x-Cell.w*.5f,Cell.y-Cell.h*.5f,3,Cell.h,Candle);
                }
                Text(Goods[Row][Id],Cell.x,Cell.y-13,20,Selected?Paper:Over?Candle:Paper);
                const FString Tag=Have?FString(Visit.wearing(Wallet,Id,Row)?TEXT("장착 중"):TEXT("보유")):
                    FString::Printf(TEXT("%d 금화"),Cost);
                Text(Tag,Cell.x,Cell.y+16,16,Have?Muted:Cost<=Wallet.gold?Candle:C(.96f,.52f,.39f,1));
            }
        }
        PanelRect(55,561,685,1,Bronze);
        Text(Detail[Form][Item],396,599,19,Paper);
        const bool Owned=Wallet.has(Item,Form);
        const bool Worn=Visit.wearing(Wallet,Item,Form);
        const bool Limit=Owned&&State::atLimit(Wallet,Item);
        const int Price=Wallet.quote(Item,Form);
        if(Visit.denial>0&&Price>Wallet.gold)
            Text(FString::Printf(TEXT("금화 %d개가 부족합니다"),Price-Wallet.gold),396,644,18,C(1,.57f,.38f,1));
        else if(Limit)Text(TEXT("최대 단계"),396,644,17,Candle);
        else if(Owned)Text(FString::Printf(TEXT("현재 %d단계"),Wallet.tier(Item)),396,644,17,Candle);
        else Text(TEXT("한 경기마다 장비 한 점을 사거나 강화할 수 있습니다"),396,644,16,Muted);
        const auto Seal=Market::Order;
        Text(Name,Seal.x,588,26,Paper);
        const bool CanOrder=Owned?!Worn:Price<=Wallet.gold;
        TintCell(Seal,!CanOrder?C(.055f,.037f,.024f,.91f):Visit.hover==Market::Buy?C(.52f,.10f,.043f,.99f):C(.34f,.052f,.026f,.96f));
        PanelRect(Seal.x-Seal.w*.5f,Seal.y-Seal.h*.5f,Seal.w,1,Bronze);
        PanelRect(Seal.x-Seal.w*.5f,Seal.y+Seal.h*.5f,Seal.w,1,Bronze);
        const FString Offer=Owned?FString(Worn?TEXT("장착 중"):TEXT("E   장착     무료")):
            FString::Printf(TEXT("E   구매     %d 금화"),Price);
        Text(Offer,Seal.x,Seal.y,20,CanOrder?Paper:Muted);
        if(Owned&&!Limit)
            Text(FString::Printf(TEXT("Shift + E    강화    %d 금화"),Price),Seal.x,Market::Upgrade.y,17,Visit.hover==Market::Improve?Paper:Candle);
        if(!MerchantLine(779,false)&&Stock::primary(Item))Text(TEXT("F   길게 눌러 살펴보기"),Seal.x,765,15,Muted);
        Text(TEXT("S   돌아가기"),Market::Back.x,Market::Back.y,18,Visit.hover==Market::Leave?Candle:Paper);
        Text(TEXT("Tab   매대      A D   종류      W   장비"),510,Market::Back.y,16,Muted);
    }
    if(Visit.fade()>0)DrawRect(C(0,0,0,Visit.fade()),0,0,W,H);
    return;
}
