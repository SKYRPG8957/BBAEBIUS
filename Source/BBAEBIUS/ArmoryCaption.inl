// Included in DrawHUD. Trade choices live on the real, moving tray.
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
            Text(TEXT("S   일어나기 (취소)       ENTER   아침으로 건너뛰기"),720,743,16,Paper);
        else if(Visit.stage==State::Night||Visit.stage==State::Dawn)
            Text(TEXT("ENTER   아침으로 건너뛰기"),720,743,16,Paper);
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
        {TEXT("글라디우스"),TEXT("군용 철퇴"),TEXT("청동 흉갑"),TEXT(""),TEXT("장방패"),TEXT("장창")},
        {TEXT("잎날검"),TEXT("가시 철퇴"),TEXT("경갑"),TEXT(""),TEXT("파르마"),TEXT("송곳창")},
        {TEXT("시카"),TEXT("전투 망치"),TEXT("근위병 갑주"),TEXT(""),TEXT("원형 철방패"),TEXT("삼지창")}};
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
        if(Visit.atCounter()&&!Visit.sold){
            Text(TEXT("E    말 걸기"),720,713,21,Candle);
        }else if(Visit.needsBed()&&Visit.atBed()){
            Text(TEXT("E    침대에 눕기"),720,713,21,Candle);
        }else if(!Visit.needsBed()&&Visit.atDoor()){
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
    }else if(Visit.stage==State::Handover||(Visit.stage==State::Withdraw&&Visit.sold)){
        if(!MerchantLine(709,true))Text(Item==0?TEXT("자, 받아.  날은 방금 갈아 뒀어."):
            Item==1?TEXT("손잡이는 꽉 쥐어.  꽤 묵직할 거야."):
            Item==4?TEXT("테두리 쪽으로 받아내게."):
            Item==5?TEXT("창끝이 땅에 닿지 않게 조심해."):TEXT("자네 몸에 맞춰 끈을 조여 뒀어."),720,699,22,Paper);
    }else if(Visit.stage==State::Approach){
        if(!MerchantLine(709,true))Text(TEXT("뭘 찾나?"),720,700,22,Paper);
    }else if(Trading){
        if(!Stock::item(Item))return;
        const TCHAR* Pitch[Stock::Forms][Stock::Count]={
            {TEXT("베기도 찌르기도 수월하지."),TEXT("방패를 든 놈한테 써 봐."),TEXT("청동판이 가슴을 지켜 줄 걸세."),TEXT(""),
             TEXT("묵직하지만 막을 때 힘이 덜 들어."),TEXT("한 걸음 밖에서 먼저 찌르게.")},
            {TEXT("날 끝이 넓어 크게 베기 좋지."),TEXT("조금 느려도 한 방이 묵직해."),TEXT("얇은 가죽이라 발이 가벼울 게야."),TEXT(""),
             TEXT("맞서기보다 빠져나갈 때 쓰게."),TEXT("휘두르지 말고 빈틈을 찔러.")},
            {TEXT("바짝 붙어서 굽은 날로 베게."),TEXT("머리 위까지 들어서 내리치게."),TEXT("투구까지 갖췄어. 달리기는 좀 버겁지."),TEXT(""),
             TEXT("넓은 테로 받아 흘리게."),TEXT("양쪽 날까지 써서 옆으로 쓸어 버려.")}};
        const int Form=Visit.form;
        const TCHAR* Name=Goods[Form][Item];
        if(Visit.detail()>.42f&&Visit.stage==State::Inspect){
            if(!MerchantLine(743,false))Text(Name,720,741,18,Candle);
            return;
        }
        const int Tier=Wallet.tier(Item);
        const bool Owned=Wallet.has(Item,Form);
        const bool Worn=Visit.wearing(Wallet,Item,Form);
        const bool Limit=Owned&&State::atLimit(Wallet,Item);
        const int Price=Wallet.quote(Item,Form);
        const bool Short=!Limit&&Wallet.gold<Price;
        const bool Refused=Visit.denial>0&&Short;
        const FString Offer=Limit?FString::Printf(TEXT("%s     ·     %d단계   최대"),Name,Tier):
            Owned?FString::Printf(TEXT("%s     ·     %d단계 강화     %d 금화"),Name,Tier+1,Price):
                 FString::Printf(TEXT("%s     ·     %d 금화"),Name,Price);
        Text(Offer,720,616,24,Refused?C(1,.57f,.38f,1):Candle);
        if(!MerchantLine(690,false)){
            if(Refused)Text(FString::Printf(TEXT("그 돈으론 안 돼.  금화 %d개가 더 있어야 해."),Price-Wallet.gold),720,677,20,Paper);
            else Text(Pitch[Form][Item],720,677,20,Paper);
        }
        if(Visit.stage==State::Inspect){
            const TCHAR* Action=!Owned?TEXT("E   구매"):Worn?TEXT("장착 중"):TEXT("E   무료 장착");
            const TCHAR* Improve=Owned&&!Limit?TEXT("      Shift + E   강화"):TEXT("");
            const TCHAR* Inspect=Stock::primary(Item)?TEXT("      F 유지   살펴보기"):TEXT("");
            Text(FString::Printf(TEXT("A D   품목      W   형태  %d/3      %s%s%s      Q   진열대 전환      S   뒤로"),
                Form+1,Action,Improve,Inspect),720,749,16,Paper);
        }
    }
    if(Visit.fade()>0)DrawRect(C(0,0,0,Visit.fade()),0,0,W,H);
    return;
}
