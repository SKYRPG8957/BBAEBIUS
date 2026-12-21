// A small book of the games, kept off the centre reticle and the boss bar.
if(G.series==Sand::Series::Infinite&&G.extendedStory){
    using Bill=Sand::Game::Bill;
    const auto& Slip=G.circuit;
    const TCHAR* Place=BBA_TEXT("모래 경기장","Sand arena");
    const TCHAR* Terms=nullptr;
    switch(Slip.bill){
    case Bill::Sprint:Place=BBA_TEXT("속전속결","Against the clock");Terms=BBA_TEXT("32초 안에 승리","Win within 32 seconds");break;
    case Bill::Crossing:Place=BBA_TEXT("외나무다리","Narrow crossing");Terms=BBA_TEXT("다리 위에서 승리","Win on the bridge");break;
    case Bill::Counter:Place=BBA_TEXT("검술 시합","Swordplay");Terms=BBA_TEXT("받아친 뒤 승리","Win after a riposte");break;
    case Bill::Lances:Place=BBA_TEXT("기마 결투","Mounted duel");Terms=BBA_TEXT("낙마 없이 적 기수를 떨어뜨리기","Unhorse your foe and stay mounted");break;
    case Bill::Hunt:Place=BBA_TEXT("추격전","The chase");Terms=BBA_TEXT("40초 안에 승리","Win within 40 seconds");break;
    case Bill::Cohorts:Place=BBA_TEXT("기마 단체전","Mounted battle");Terms=BBA_TEXT("아군 한 명 이상과 생존","Keep at least one ally alive");break;
    case Bill::Tempest:Place=BBA_TEXT("폭우 속 결투","Downpour");Terms=BBA_TEXT("두 번 이상 적중하고 승리","Land at least two hits and win");break;
    case Bill::Duel:Place=BBA_TEXT("검투사의 명예","Gladiator's honour");Terms=BBA_TEXT("체력 절반을 지키고 승리","Win with at least half your health");break;
    case Bill::Champion:Place=BBA_TEXT("투기장의 주인","Master of the arena");Terms=BBA_TEXT("챔피언 격파","Defeat the champion");break;
    default:if(G.card.bridge())Place=BBA_TEXT("교량 결투","Bridge duel");break;
    }
    const float Alpha=Sand::cap((5.7f-G.roundTime)*1.2f);
    const bool OnClock=Slip.deadline>0&&G.roundTime<Slip.deadline;
    if(Slip.flashUntil>G.roundTime)
        Text(G.trials.discipline==1?BBA_TEXT("반격  +28%","Riposte  +28%"):BBA_TEXT("연격  +18%","Combo  +18%"),52,623,15,Gold,false);
    if(Alpha>0||OnClock){
        const float T=OnClock?1:Alpha;
        Text(BBA_FORMAT("제%llu전   %s","Bout %llu   %s",G.boutNumber(),Place),52,52,19,C(.99f,.85f,.59f,T),false);
        if(G.trials.discipline&&Alpha>0)Text(G.trials.discipline==1?BBA_TEXT("반격의 기술","Riposte"):BBA_TEXT("연격의 기술","Combo"),
            52,Terms?106:81,14,C(.99f,.85f,.59f,Alpha),false);
        if(Terms){
            const auto Clause=OnClock&&G.roundTime>4.4f?
                BBA_FORMAT("%.0f초 남음    +%d 금화","%.0f s left    +%d gold",FMath::CeilToFloat(Slip.deadline-G.roundTime),Slip.bounty):
                BBA_FORMAT("%s    +%d 금화","%s    +%d gold",Terms,Slip.bounty);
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
        Text(Side?BBA_TEXT("적 군마","Enemy horse"):BBA_TEXT("군마","Horse"),X,Y,14,Paper,false);
        for(int I=0;I<3;++I){
            const float L=X+(Side?66.f:48.f)+I*26;
            Box(L,Y-2,23,5,C(.04f,.025f,.012f,.86f));
            if(I<3-Strikes)Box(L+1,Y-1,21,3,Gold);
        }
    }
}
