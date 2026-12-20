// A small book of the games, kept off the centre reticle and the boss bar.
if(G.series==Sand::Series::Infinite&&G.extendedStory){
    using Bill=Sand::Game::Bill;
    const auto& Slip=G.circuit;
    const TCHAR* Place=TEXT("모래 경기장");
    const TCHAR* Terms=nullptr;
    switch(Slip.bill){
    case Bill::Sprint:Place=TEXT("속전속결");Terms=TEXT("32초 안에 승리");break;
    case Bill::Crossing:Place=TEXT("외나무다리");Terms=TEXT("다리 위에서 승리");break;
    case Bill::Counter:Place=TEXT("검술 시합");Terms=TEXT("받아친 뒤 승리");break;
    case Bill::Lances:Place=TEXT("기마 결투");Terms=TEXT("낙마 없이 적 기수를 떨어뜨리기");break;
    case Bill::Hunt:Place=TEXT("추격전");Terms=TEXT("40초 안에 승리");break;
    case Bill::Cohorts:Place=TEXT("기마 단체전");Terms=TEXT("아군 한 명 이상과 생존");break;
    case Bill::Tempest:Place=TEXT("폭우 속 결투");Terms=TEXT("두 번 이상 적중하고 승리");break;
    case Bill::Duel:Place=TEXT("검투사의 명예");Terms=TEXT("체력 절반을 지키고 승리");break;
    case Bill::Champion:Place=TEXT("투기장의 주인");Terms=TEXT("챔피언 격파");break;
    default:if(G.card.bridge())Place=TEXT("교량 결투");break;
    }
    const float Alpha=Sand::cap((5.7f-G.roundTime)*1.2f);
    const bool OnClock=Slip.deadline>0&&G.roundTime<Slip.deadline;
    if(Slip.flashUntil>G.roundTime)
        Text(G.trials.discipline==1?TEXT("반격  +28%"):TEXT("연격  +18%"),52,623,15,Gold,false);
    if(Alpha>0||OnClock){
        const float T=OnClock?1:Alpha;
        Text(FString::Printf(TEXT("제%llu전   %s"),G.boutNumber(),Place),52,52,19,C(.99f,.85f,.59f,T),false);
        if(G.trials.discipline&&Alpha>0)Text(G.trials.discipline==1?TEXT("반격의 기술"):TEXT("연격의 기술"),
            52,Terms?106:81,14,C(.99f,.85f,.59f,Alpha),false);
        if(Terms){
            const auto Clause=OnClock&&G.roundTime>4.4f?
                FString::Printf(TEXT("%.0f초 남음    +%d 금화"),FMath::CeilToFloat(Slip.deadline-G.roundTime),Slip.bounty):
                FString::Printf(TEXT("%s    +%d 금화"),Terms,Slip.bounty);
            Text(Clause,52,81,15,C(.99f,.95f,.86f,T),false);
        }
    }
}
if(G.b.mounted||G.a.mounted){
    for(int Side=0;Side<2;++Side){
        const bool Riding=Side?G.b.mounted:G.a.mounted;
        const int Strikes=Side?G.opposing.hits:G.mount.hits;
        if(!Riding)continue;
        const float X=Side?1240.f:51.f,Y=Side?64.f:661.f;
        Text(Side?TEXT("적 군마"):TEXT("군마"),X,Y,14,Paper,false);
        for(int I=0;I<3;++I){
            const float L=X+(Side?66.f:48.f)+I*26;
            Box(L,Y-2,23,5,C(.04f,.025f,.012f,.86f));
            if(I<3-Strikes)Box(L+1,Y-1,21,3,Gold);
        }
    }
}
