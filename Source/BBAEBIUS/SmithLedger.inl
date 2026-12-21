// Merchant's order book. The full tray stays in view. Drawing and input
// share their centres and row heights at every aspect ratio.
using Market=Sand::Shop::Market;
using Result=Stock::Result;
const int Form=Visit.form;
const TCHAR* Name=Goods[Form][Item];
if(Visit.detail()>.35f){
    if(!MerchantLine(743,false))Text(Name,720,741,18,Candle);
    return;
}
const int PageIndex=Visit.tab();
const TCHAR* Pages[]={BBA_TEXT("무기","Weapon"),BBA_TEXT("방어구","Armour"),BBA_TEXT("투구 상점","Helmets"),BBA_TEXT("소모품","Supplies")};
const TCHAR* Labels[]={BBA_TEXT("검","Sword"),BBA_TEXT("둔기","Blunt"),BBA_TEXT("흉갑","Cuirass"),TEXT(""),BBA_TEXT("방패","Shield"),BBA_TEXT("창","Spear"),BBA_TEXT("투구","Helm")};
auto PanelRect=[&](float X,float Y,float Width,float Height,auto Col){
#if WITH_ENGINE
    DrawRect(Col,X0+X*S,Y0+Y*S,Width*S,Height*S);
#else
    DrawRect(Col,X,Y,Width,Height);
#endif
};
auto Label=[&](const FString& Value,float X,float Y,float Size,auto Color,float Max=420.f){
#if WITH_ENGINE
    Text(Value,X,Y,Size,Color,false,true,Max);
#else
    (void)Max;Text(Value,X,Y,Size,Color);
#endif
};
const auto Muted=C(.62f,.57f,.50f,1),Dull=C(.79f,.72f,.60f,1);
const auto Ochre=C(.81f,.49f,.22f,.88f),Rule=C(.76f,.58f,.38f,.26f),Scarlet=C(1,.51f,.32f,1);
const auto Good=C(.67f,.87f,.67f,1);
auto Tint=[&](Market::Rect A,auto Col){PanelRect(A.x-A.w*.5f,A.y-A.h*.5f,A.w,A.h,Col);};
#if WITH_ENGINE
    DrawRect(C(.014f,.010f,.007f,.952f),0,0,X0+S*569,H);
    for(int K=0;K<64;++K){
        const float V=1-State::ease(K/64.f);
        PanelRect(569+K*2,-Y0/S,2,H/S,C(.014f,.010f,.007f,.95f*V));
    }
    // The price, chances and changes in strength share one quiet dark field.
    Shade(Y0+475*S,Y0+807*S,.83f);
#endif
Label(BBA_TEXT("대장간","Forge"),54,61,31,Paper);
Text(Cash,469,62,20,Candle);
for(int I=0;I<Market::Tabs;++I){
    const auto Tab=Market::tab(I);
    const bool Here=I==PageIndex;
    if(Visit.hover==Market::FirstTab+I)Tint(Tab,C(.42f,.26f,.12f,.19f));
    Text(Pages[I],Tab.x,Tab.y,Here?19:17,Here?Candle:Dull);
    PanelRect(Tab.x-Tab.w*.5f,156,Tab.w,Here?3:1,Here?Ochre:Rule);
}
auto Mark=[&](Market::Rect Box,bool Chosen,bool Over){
    if(Chosen||Over)Tint(Box,Chosen?C(.25f,.095f,.038f,.72f):C(.51f,.35f,.18f,.18f));
    if(Chosen)PanelRect(Box.x-Box.w*.5f,Box.y-Box.h*.5f+2,3,Box.h-4,Candle);
};
auto Action=[&](Market::Rect Box,bool Active,bool Over,const FString& Title){
    Tint(Box,!Active?C(.047f,.036f,.028f,.85f):Over?C(.47f,.123f,.043f,.98f):C(.255f,.041f,.018f,.98f));
    for(float Dir:{-1.f,1.f})PanelRect(Box.x-Box.w*.5f,Box.y+Dir*Box.h*.5f,Box.w,1,Active?Ochre:Rule);
#if WITH_ENGINE
    Text(Title,Box.x,Box.y,18,Active?Paper:Muted,true,true,Box.w-27);
#else
    Text(Title,Box.x,Box.y,18,Active?Paper:Muted);
#endif
};
PanelRect(46,696,502,1,Rule);
Text(BBA_TEXT("S   돌아가기","S   Back"),Market::Back.x,Market::Back.y,17,Visit.hover==Market::Leave?Candle:Paper);
const auto Seal=Market::Order;
if(Visit.supplies){
    using Kit=Sand::BoutSupplies;
    const TCHAR* SupplyNames[]={BBA_TEXT("손잡이 송진","Grip resin"),BBA_TEXT("방패 받침끈","Shield strap"),BBA_TEXT("아마포 붕대","Linen bandage"),BBA_TEXT("가죽 발목끈","Ankle wraps")};
    const TCHAR* Effects[]={BBA_TEXT("공격에 드는 기력   −20%","Attack stamina cost   −20%"),BBA_TEXT("막을 때 드는 방어력   −25%","Guard cost   −25%"),
        BBA_TEXT("출혈 피해   −30%","Bleed damage   −30%"),BBA_TEXT("회피에 드는 기력   14 → 10","Dodge cost   14 → 10")};
    const int I=Visit.supply,Price=Kit::price(I);
    const bool Packed=G.packed.has(I),Enough=Wallet.gold>=Price;
    for(int J=0;J<Kit::Count;++J){
        const auto Row=Market::service(J);
        const bool Chosen=I==J,Done=G.packed.has(J);
        Mark(Row,Chosen,Visit.hover==Market::FirstSupply+J);
        PanelRect(52,Row.y+56,490,1,Rule);
        Text(FString::Printf(TEXT("%d"),J+1),78,Row.y-12,15,Muted);
        Label(SupplyNames[J],112,Row.y-14,21,Chosen?Candle:Paper);
        Label(Effects[J],112,Row.y+20,16,Dull);
        Text(Done?FString(BBA_TEXT("준비됨","Ready")):BBA_FORMAT("%d 금화","%d gold",Kit::price(J)),473,Row.y-13,17,Done?Good:Candle);
    }
    Label(BBA_TEXT("다음 경기에서만 사용","Next bout only"),650,576,16,Candle);
    Label(SupplyNames[I],650,629,31,Paper);
    Label(Effects[I],650,687,20,Dull);
    if(!Packed&&!Enough)Text(BBA_FORMAT("금화 %d개가 부족합니다","Short by %d gold",Price-Wallet.gold),Seal.x,718,16,Scarlet);
    else if(!Packed)Text(BBA_FORMAT("남는 금화   %d","Gold left   %d",Wallet.gold-Price),Seal.x,718,16,Candle);
    Action(Seal,!Packed&&Enough,Visit.hover==Market::Buy,Packed?FString(BBA_TEXT("준비 완료","Ready")):
        BBA_FORMAT("E   구매     %d 금화","E   Buy     %d gold",Price));
    Text(BBA_TEXT("Tab   매대        1 – 4   선택","Tab   Counter        1 – 4   Select"),389,742,15,Dull);
    return;
}
for(int Col=0;Col<Market::count(PageIndex);++Col){
    const int Id=Market::family(PageIndex,Col);
    const auto First=Market::cell(PageIndex,Col,0);
    if(Col)PanelRect(48,First.y-First.h*.5f-7,494,1,Rule);
    for(int Row=0;Row<Stock::forms(Id);++Row){
        const auto Cell=Market::cell(PageIndex,Col,Row);
        const bool Chosen=Id==Item&&Row==Form,Over=Visit.hover==Stock::shelf(Id,Row);
        const bool Have=Wallet.has(Id,Row);
        const int Cost=Wallet.quote(Id,Row);
        Mark(Cell,Chosen,Over);
        if(!Row)Label(Labels[Id],62,Cell.y,14,Muted,73);
        Label(Goods[Row][Id],151,Cell.y,Chosen?20:18,Chosen?Candle:Over?Paper:Dull,241);
        const auto Tag=Have?FString(Visit.wearing(Wallet,Id,Row)?BBA_TEXT("장착 중","Equipped"):BBA_TEXT("보유","Owned")):
            BBA_FORMAT("%d 금화","%d gold",Cost);
        Text(Tag,475,Cell.y,16,Have?Good:Cost<=Wallet.gold?Dull:C(.85f,.52f,.37f,1));
    }
}
Text(BBA_TEXT("Tab   매대     A D   종류     W   장비","Tab  Counter    A D  Class    W  Item"),381,742,15,Dull);
const auto Quote=Sand::Shop::SmithQuote::forItem(G,Item,Form);
const auto Bill=Quote.bill;
const bool Owned=Bill.improve,Worn=Visit.wearing(Wallet,Item,Form),Limit=Owned&&State::atLimit(Wallet,Item);
const int Price=Bill.price;
const bool Enough=Price<=Wallet.gold;
const auto Now=Quote.now,After=Quote.after;
Label(Name,650,554,30,Paper,342);
Label(Limit?FString(BBA_TEXT("최대 단계","Max tier")):Owned?BBA_FORMAT("강화  %d → %d단계","Upgrade  %d → %d",Bill.tier,Bill.tier+1):
    BBA_FORMAT("장착 시   %d단계","Equip at tier %d",Bill.tier+1),652,602,16,Candle);
auto Compare=[&](const TCHAR* Type,float Before,float NextValue,float Y,bool Inverse=false,bool Percent=true){
    Label(Type,652,Y,17,Dull,150);
    const float Scale=Percent?100.f:1.f;
    const bool Higher=NextValue>Before;
    const auto Ink=Before==NextValue?Dull:Higher!=Inverse?Good:Scarlet;
    Text(Percent?FString::Printf(TEXT("%.1f%%"),Scale*Before):FString::Printf(TEXT("%.1f"),Before),841,Y,16,Muted);
    Text(TEXT("→"),904,Y,16,Dull);
    Text(Percent?FString::Printf(TEXT("%.1f%%"),Scale*NextValue):FString::Printf(TEXT("%.1f"),NextValue),969,Y,18,Ink);
};
if(Stock::primary(Item)){
    Compare(Item==Stock::Mace?BBA_TEXT("휘두르기","Swing"):BBA_TEXT("베기","Slash"),Now.normal,After.normal,652);
    Compare(Item==Stock::Mace?BBA_TEXT("강타","Smash"):BBA_TEXT("찌르기","Thrust"),Now.heavy,After.heavy,698);
    Label(BBA_TEXT("기본 무기 대비 위력","Power vs base weapon"),652,744,14,Muted);
}else{
    if(Item==Stock::Helmet)Compare(BBA_TEXT("머리 충격 감소","Head protection"),Now.head,After.head,652);
    else Compare(BBA_TEXT("충격 감소","Protection"),Now.armor,After.armor,652);
    if(Item==Stock::Shield)Compare(BBA_TEXT("막기 소모량","Guard cost"),Now.block,After.block,698,true);
    else if(Item==Stock::Cuirass&&Now.reserve!=After.reserve)
        Compare(BBA_TEXT("추가 체력","Bonus health"),Now.reserve,After.reserve,698,false,false);
    else Compare(BBA_TEXT("이동 속도","Move speed"),Now.walk,After.walk,698);
}
const bool CanOrder=Owned?!Worn:Enough;
const auto Offer=Owned?FString(Worn?BBA_TEXT("장착 중","Equipped"):BBA_TEXT("E   장착     무료","E   Equip     Free")):
    BBA_FORMAT("E   구매     %d 금화","E   Buy     %d gold",Price);
Action(Seal,CanOrder,Visit.hover==Market::Buy,Offer);
if(Owned&&!Limit){
    const auto Improve=Market::Upgrade;
    Action(Improve,Enough,Visit.hover==Market::Improve,BBA_FORMAT("Shift + E    강화    %d 금화","Shift+E   Upgrade   %d gold",Price));
    Text(BBA_FORMAT("성공률   %d%%","Success   %d%%",Bill.success),Seal.x,562,19,Candle);
    if(Bill.fee)Text(BBA_FORMAT("실패 시 장비 유지  ·  재료비 %d 금화","Failure costs %d gold. Keep gear.",Bill.fee),Seal.x,599,15,Dull);
}else if(!Owned&&Enough)
    Text(BBA_FORMAT("남는 금화   %d","Gold left   %d",Wallet.gold-Price),Seal.x,716,16,Dull);
auto Notice=[&](const FString& Message,auto Color){
#if WITH_ENGINE
    for(int K=0;K<64;++K){
        const float V=1-State::ease((K-20.f)/44.f);
        PanelRect(569,-Y0/S+K*(2.65f+Y0/S/64),W/S,2.66f+Y0/S/64,C(.011f,.007f,.004f,.82f*V));
    }
#endif
    Text(Message,1010,64,20,Color);
};
if(Visit.denial>0&&!Enough)
    Notice(BBA_FORMAT("금화 %d개가 부족합니다","Short by %d gold",Price-Wallet.gold),Scarlet);
else if(Visit.receiptTime>0&&Visit.receipt!=Result::Refused&&Visit.receipt!=Result::Idle){
    const auto Message=Visit.receipt==Result::Failed?
        BBA_FORMAT("강화 실패    기존 단계 유지    −%d 금화","Upgrade failed    Tier kept    −%d gold",Visit.spent):
        Visit.receipt==Result::Tempered?BBA_FORMAT("강화 성공    %d단계    −%d 금화","Upgraded    Tier %d    −%d gold",Bill.tier,Visit.spent):
        Visit.receipt==Result::Equipped?FString(BBA_TEXT("장착 완료","Equipped")):BBA_FORMAT("구매 완료    −%d 금화","Purchased    −%d gold",Visit.spent);
    Notice(Message,Visit.receipt==Result::Failed?Scarlet:Good);
}
if(!MerchantLine(782,false)&&Stock::primary(Item))Text(BBA_TEXT("F   길게 눌러 살펴보기","Hold F   Inspect"),1214,779,14,Dull);
