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
            Text(BBA_TEXT("S   일어나기 (취소)       SPACE   아침으로 건너뛰기","S   Get up       SPACE   Skip to morning"),720,743,16,Paper);
        else if(Visit.stage==State::Night||Visit.stage==State::Dawn)
            Text(BBA_TEXT("SPACE   아침으로 건너뛰기","SPACE   Skip to morning"),720,743,16,Paper);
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
        {BBA_TEXT("글라디우스","Gladius"),BBA_TEXT("군용 철퇴","War mace"),BBA_TEXT("청동 흉갑","Bronze cuirass"),TEXT(""),BBA_TEXT("장방패","Scutum"),BBA_TEXT("장창","Long spear"),BBA_TEXT("철제 반투구","Iron half helm")},
        {BBA_TEXT("잎날검","Leaf blade"),BBA_TEXT("가시 철퇴","Spiked mace"),BBA_TEXT("경갑","Light cuirass"),TEXT(""),BBA_TEXT("파르마","Parma"),BBA_TEXT("송곳창","Bodkin spear"),BBA_TEXT("깃장식 투구","Plumed helm")},
        {BBA_TEXT("시카","Sica"),BBA_TEXT("전투 망치","War hammer"),BBA_TEXT("근위병 갑주","Guard's plate"),TEXT(""),BBA_TEXT("원형 철방패","Iron round shield"),BBA_TEXT("삼지창","Trident"),BBA_TEXT("중장 면갑투구","Full helm")},
        {BBA_TEXT("파도날검","Wave blade"),BBA_TEXT("청동 구철퇴","Bronze mace"),TEXT(""),TEXT(""),TEXT(""),BBA_TEXT("날개창","Winged spear"),TEXT("")}};
    if(Visit.stage==State::Explore&&Visit.rack){
        Text(BBA_TEXT("무 기 고","Armoury"),720,71,25,Candle);
        const int Pick=Visit.rackId;
        if(Visit.stored(Pick)){
            int Index=0,Total=0;
            for(int Id:State::slots)if(Visit.stored(Id)){
                ++Total;if(Id==Pick)Index=Total;
            }
            const int Form=Visit.shown[Pick];
            const bool Wearing=Visit.wearing(Wallet,Pick,Form);
            const unsigned Owned=Wallet.owned(Pick);
            Text(BBA_FORMAT("%s     ·     %d단계","%s     ·     Tier %d",Goods[Form][Pick],Wallet.tier(Pick)),720,646,25,Paper);
            Text(Wearing?BBA_TEXT("장착 중","Equipped"):BBA_TEXT("E    장착","E    Equip"),720,692,19,Candle);
            if(Total>1||(Owned&(Owned-1)))Text(FString::Printf(TEXT("A   ‹    %d / %d    ›   D%s"),Index,Total,
                (Owned&(Owned-1))?BBA_TEXT("          W   다른 장비","          W   Next item"):TEXT("")),720,749,16,Paper);
        }else{
            Text(BBA_TEXT("상인에게 산 장비를 여기에 보관합니다.","Gear you buy from the smith is kept here."),720,689,20,Paper);
        }
        Text(BBA_TEXT("S    돌아가기","S    Back"),1304,749,16,Paper);
        return;
    }
    const float CoinX=1440.f-50;
    FString Cash=BBA_FORMAT("%d 금화","%d gold",Wallet.gold);
    // Keep the balance on the shadow side of the till.
    if(!Trading)Text(Cash,CoinX-68,70,21,Candle);
    if(Visit.age<3.8f&&!Visit.seen){
        const float T=1-Sand::Shop::Visit::ease((Visit.age-2.8f)/1.f);
        Text(BBA_FORMAT("승리 보상   +%d","Victory   +%d",Wallet.earned),CoinX-68,96,14,C(.97f,.84f,.59f,T));
        if(G.trialBonus+G.circuit.paid>0)Text(BBA_FORMAT("추가 상금   +%d","Bonus   +%d",G.trialBonus+G.circuit.paid),CoinX-68,120,14,C(.97f,.84f,.59f,T));
    }
    if(Visit.stage==State::Explore){
        if(Visit.rackPan>0)return;
        Text(Visit.atRack()?BBA_TEXT("E    무기고","E    Armoury"):BBA_TEXT("Q    무기고","Q    Armoury"),119,70,19,Candle);
        const auto Guide=Visit.guide();
        // Give the nearby shopkeeper priority over distant door guidance.
        if(Visit.atCounter()&&Visit.canSpeak()){
            Text(BBA_TEXT("E    대장장이와 거래하기","E    Trade with the smith"),720,713,21,Candle);
        }else if(Visit.canRest()&&Visit.atBed()){
            Text(BBA_TEXT("E    침대에 눕기     ·     문으로 바로 출정 가능","E    Rest     ·     Or leave by the door"),720,713,21,Candle);
        }else if(Visit.atDoor()){
            Text(Visit.rested?BBA_TEXT("E    출정","E    Set out"):BBA_TEXT("E    경기장으로","E    To the arena"),720,713,21,Candle);
        }else if(Guide.target==State::Guide::Arrive){
            Text(Sand::Language::authored(Guide.task),720,706,21,Paper);
        }else if(Guide.action&&Guide.task){
            Text(Sand::Language::authored(Guide.task),720,678,19,Paper);
            Text(Sand::Language::authored(Guide.action),720,721,17,Candle);
        }
#if WITH_ENGINE
        if(Guide.saving&&R.ShowDebug)Text(Sand::Language::authored(Guide.saving),720,757,14,Ash);
#endif
    }else if(Visit.stage==State::Depart){
        if(Visit.fade()<.35f)Text(BBA_TEXT("경기장으로 출정합니다.","Heading to the arena."),720,713,20,Paper);
    }else if(Visit.stage==State::Handover){
        if(!MerchantLine(709,true))Text(Item==0?BBA_TEXT("자, 받아.  날은 방금 갈아 뒀어.","Here. Just sharpened it for you."):
            Item==1?BBA_TEXT("손잡이는 꽉 쥐어.  꽤 묵직할 거야.","Hold on tight. It's heavier than it looks."):
            Item==4?BBA_TEXT("테두리 쪽으로 받아내게.","Catch the blow on the rim."):
            Item==5?BBA_TEXT("창끝이 땅에 닿지 않게 조심해.","Keep the point off the ground."):
            Item==Stock::Helmet?BBA_TEXT("턱끈을 단단히 매게.","Tighten that chin strap."):BBA_TEXT("자네 몸에 맞춰 끈을 조여 뒀어.","I've fitted the straps for you."),720,699,22,Paper);
    }else if(Visit.stage==State::Approach){
        if(!MerchantLine(709,true))Text(BBA_TEXT("뭘 찾나?","What are you after?"),720,700,22,Paper);
    }else if(Trading){
        if(!Stock::item(Item)||Visit.form<0||Visit.form>=Stock::forms(Item))return;
#include "SmithLedger.inl"
    }
    if(Visit.fade()>0)DrawRect(C(0,0,0,Visit.fade()),0,0,W,H);
    return;
}
