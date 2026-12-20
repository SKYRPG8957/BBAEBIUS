// The trainer and the counter share the same lens, lights and room.
if(R.ChoosingTrial()){
    const int Offer=G.trialOffer();
    const TCHAR* Question[][2]={
        {TEXT("해 지기 전까지 한 가지만 더 가르쳐 주마."),TEXT("버티는 법이냐, 쓰러뜨리는 법이냐?")},
        {TEXT("내일 맞붙을 놈을 네가 골라라."),TEXT("굽은 칼이 좋으냐, 긴 창이 좋으냐?")},
        {TEXT("귀족 하나가 네게 내기를 걸었다."),TEXT("상처 하나 없이 이길 수 있겠느냐?")},
        {TEXT("해 질 무렵엔 비가 쏟아질 게다."),TEXT("지금 나가겠느냐?")},
        {TEXT("오늘은 모래판 위에 다리를 놓았다."),TEXT("말을 두고 올라갈 테냐?")},
        {TEXT("챔피언을 꺾었으니 한 수 더 가르쳐 주마."),TEXT("다음 열 경기를 어떻게 싸우겠느냐?")}};
    const TCHAR* Reply[][2]={
        {TEXT("막는 법을 익히겠습니다."),TEXT("일격에 쓰러뜨리고 싶습니다.")},
        {TEXT("트라엑스와 붙겠습니다."),TEXT("호플로마쿠스가 좋겠습니다.")},
        {TEXT("선금부터 받겠습니다."),TEXT("상처 하나 입지 않겠습니다.")},
        {TEXT("모래가 말랐을 때 나가죠."),TEXT("비가 올 때까지 기다리겠습니다.")},
        {TEXT("다리 위에서 싸우겠습니다."),TEXT("모래판에서 싸우겠습니다.")},
        {TEXT("받아친 뒤 빈틈을 노리겠습니다."),TEXT("공세를 이어 가겠습니다.")}};
    const TCHAR* Detail[][2]={
        {TEXT("다음 결투     최대 체력 +12%     공격력 −8%"),TEXT("다음 결투     공격력 +12%     최대 체력 −8%")},
        {TEXT("굽은 검과 작은 방패를 상대한다"),TEXT("긴 창과 원형 방패를 상대한다")},
        {TEXT("지금 45금 획득     다음 결투 최대 체력 −12%"),TEXT("체력을 잃지 않고 승리하면 120금 획득")},
        {TEXT("다음 결투     맑은 하늘과 마른 모래"),TEXT("다음 결투     폭우와 미끄러운 모래")},
        {TEXT("다리 위에서 도보로 승리하면 65금 획득"),TEXT("원형 경기장에서 도보로 진행")},
        {TEXT("받아치면 기력 18 회복. 1.4초 안에 반격하면 위력 +28%"),TEXT("2.25초 안에 다른 공격이나 다른 부위로 연속 적중 시 위력 +18%")}};
    const C Dusk(.004f,.003f,.002f),Leaf=C::FromSRGBColor(FColor(245,199,124));
    const float End=(W-X0)/S;
    Wash(431,-Y0/S,422,H/S,Dusk.CopyWithNewOpacity(0),Dusk.CopyWithNewOpacity(.81f));
    Wash(853,-Y0/S,End-853,H/S,Dusk.CopyWithNewOpacity(.81f),Dusk.CopyWithNewOpacity(.95f));
    Wash(-X0/S,580,W/S,(H-Y0)/S-580,Dusk.CopyWithNewOpacity(0),Dusk.CopyWithNewOpacity(.61f),true);
    const float Left=762;
    Text(TEXT("검투사 교관"),Left,170,17,Leaf,false);
    Wash(910,170,350,1,Leaf.CopyWithNewOpacity(.58f),Leaf.CopyWithNewOpacity(0));
    Text(Question[Offer][0],Left,231,24,Paper,false);
    Text(Question[Offer][1],Left,278,24,Paper,false);
    for(int I=0;I<3;++I){
        const float Y=R.TrialChoice[I].y;
        const bool Hot=I==R.TrialOver;
        if(Hot)Lance(Left,Y,597,59,Leaf);
        Text(FString::FromInt(I+1),Left+13,Y,15,Hot?Leaf:Ash);
        Text(I==2?TEXT("오늘은 무기고로 가겠습니다."):Reply[Offer][I],Left+53,Y,20,
            Hot?Leaf:Paper,false);
    }
    Text(R.TrialOver==2?TEXT("제안을 거절하고 무기고로 이동"):Detail[Offer][R.TrialOver],Left,625,16,Leaf,false);
    Text(FString::Printf(TEXT("%llu연승      %d 금화"),G.totalWins(),G.purse.gold),65,743,16,Paper,false);
    Text(TEXT("Enter    대답하기"),1263,743,15,Paper);
    return;
}
