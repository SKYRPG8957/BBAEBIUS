// The trainer and the counter share the same lens, lights and room.
if(R.ChoosingTrial()){
    const int Offer=G.trialOffer();
    const TCHAR* Question[][2]={
        {BBA_TEXT("해 지기 전까지 한 가지만 더 가르쳐 주마.","There's time for one more lesson before dark."),BBA_TEXT("버티는 법이냐, 쓰러뜨리는 법이냐?","Stand your ground or knock a man down?")},
        {BBA_TEXT("내일 맞붙을 놈을 네가 골라라.","Pick your opponent for tomorrow."),BBA_TEXT("굽은 칼이 좋으냐, 긴 창이 좋으냐?","A curved blade or a long spear?")},
        {BBA_TEXT("귀족 하나가 네게 내기를 걸었다.","A nobleman has a wager for you."),BBA_TEXT("상처 하나 없이 이길 수 있겠느냐?","Can you win without taking a scratch?")},
        {BBA_TEXT("해 질 무렵엔 비가 쏟아질 게다.","It'll pour at sundown."),BBA_TEXT("지금 나가겠느냐?","Will you go now?")},
        {BBA_TEXT("오늘은 모래판 위에 다리를 놓았다.","They've raised a bridge over the sand."),BBA_TEXT("말을 두고 올라갈 테냐?","Will you cross it without your horse?")},
        {BBA_TEXT("챔피언을 꺾었으니 한 수 더 가르쳐 주마.","You've beaten the champion. One more lesson."),BBA_TEXT("다음 열 경기를 어떻게 싸우겠느냐?","How will you fight your next ten bouts?")}};
    const TCHAR* Reply[][2]={
        {BBA_TEXT("막는 법을 익히겠습니다.","Teach me to hold my guard."),BBA_TEXT("일격에 쓰러뜨리고 싶습니다.","I want to end it in one blow.")},
        {BBA_TEXT("트라엑스와 붙겠습니다.","I'll face the Thraex."),BBA_TEXT("호플로마쿠스가 좋겠습니다.","I'll take the Hoplomachus.")},
        {BBA_TEXT("선금부터 받겠습니다.","Pay me up front."),BBA_TEXT("상처 하나 입지 않겠습니다.","He won't lay a finger on me.")},
        {BBA_TEXT("모래가 말랐을 때 나가죠.","I'll go while the sand is dry."),BBA_TEXT("비가 올 때까지 기다리겠습니다.","I'll wait for the rain.")},
        {BBA_TEXT("다리 위에서 싸우겠습니다.","I'll fight on the bridge."),BBA_TEXT("모래판에서 싸우겠습니다.","I'll take the sand.")},
        {BBA_TEXT("받아친 뒤 빈틈을 노리겠습니다.","I'll parry and hit the opening."),BBA_TEXT("공세를 이어 가겠습니다.","I'll press the attack.")}};
    const TCHAR* Detail[][2]={
        {BBA_TEXT("다음 결투     최대 체력 +12%     공격력 −8%","Next duel     Max health +12%     Attack −8%"),BBA_TEXT("다음 결투     공격력 +12%     최대 체력 −8%","Next duel     Attack +12%     Max health −8%")},
        {BBA_TEXT("굽은 검과 작은 방패를 상대한다","Face a curved sword and a small shield"),BBA_TEXT("긴 창과 원형 방패를 상대한다","Face a long spear and a round shield")},
        {BBA_TEXT("지금 45금 획득     다음 결투 최대 체력 −12%","Take 45 gold now     Max health −12% next duel"),BBA_TEXT("체력을 잃지 않고 승리하면 120금 획득","Win unharmed for 120 gold")},
        {BBA_TEXT("다음 결투     맑은 하늘과 마른 모래","Next duel     Clear sky and dry sand"),BBA_TEXT("다음 결투     폭우와 미끄러운 모래","Next duel     Heavy rain and slippery sand")},
        {BBA_TEXT("다리 위에서 도보로 승리하면 65금 획득","Win on foot on the bridge for 65 gold"),BBA_TEXT("원형 경기장에서 도보로 진행","Fight on foot in the round arena")},
        {BBA_TEXT("받아치면 기력 18 회복. 1.4초 안에 반격하면 위력 +28%","Parry for 18 stamina. Counter within 1.4 s for +28% power"),BBA_TEXT("2.25초 안에 다른 공격이나 다른 부위로 연속 적중 시 위력 +18%","Switch attack or hit a different spot within 2.25 s for +18% power")}};
    const C Dusk(.004f,.003f,.002f),Leaf=C::FromSRGBColor(FColor(245,199,124));
    const float End=(W-X0)/S;
    Wash(431,-Y0/S,422,H/S,Dusk.CopyWithNewOpacity(0),Dusk.CopyWithNewOpacity(.81f));
    Wash(853,-Y0/S,End-853,H/S,Dusk.CopyWithNewOpacity(.81f),Dusk.CopyWithNewOpacity(.95f));
    Wash(-X0/S,580,W/S,(H-Y0)/S-580,Dusk.CopyWithNewOpacity(0),Dusk.CopyWithNewOpacity(.61f),true);
    const float Left=762;
    Text(BBA_TEXT("검투사 교관","Drillmaster"),Left,170,17,Leaf,false);
    Wash(910,170,350,1,Leaf.CopyWithNewOpacity(.58f),Leaf.CopyWithNewOpacity(0));
    Text(Question[Offer][0],Left,231,24,Paper,false);
    Text(Question[Offer][1],Left,278,24,Paper,false);
    for(int I=0;I<3;++I){
        const float Y=R.TrialChoice[I].y;
        const bool Hot=I==R.TrialOver;
        if(Hot)Lance(Left,Y,597,59,Leaf);
        Text(FString::FromInt(I+1),Left+13,Y,15,Hot?Leaf:Ash);
        Text(I==2?BBA_TEXT("오늘은 무기고로 가겠습니다.","I'm going to the armoury."):Reply[Offer][I],Left+53,Y,20,
            Hot?Leaf:Paper,false);
    }
    Text(R.TrialOver==2?BBA_TEXT("제안을 거절하고 무기고로 이동","Decline and go to the armoury"):Detail[Offer][R.TrialOver],Left,625,16,Leaf,false);
    Text(BBA_FORMAT("%llu연승      %d 금화","%llu wins      %d gold",G.totalWins(),G.purse.gold),65,743,16,Paper,false);
    Text(BBA_TEXT("Enter    대답하기","Enter    Answer"),1263,743,15,Paper);
    return;
}
