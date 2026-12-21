    // Optional native input experiment. A separate run must still complete
    // every round in sequence, with the strategy chosen before the title.
    TUniquePtr<Sand::Game> Approach;
    int32 TrialStyle=0,Victories=0;
    int TacticKeys(){
        using namespace Sand;
        int Style=0;
        FParse::Value(FCommandLine::Get(),TEXT("PilotStyle="),Style);
        auto& G=Duel;
        const bool Trial=FParse::Param(FCommandLine::Get(),TEXT("TacticStudy"));
        if(Trial&&G.level==FinalRound&&G.liveContacts){
            if(!Approach&&G.phase==Fight&&G.distance()<10.f){
                Approach=MakeUnique<Game>(G);
                TrialStyle=1;
            }
            if(Approach&&((G.phase!=Fight&&G.wait>.5f)||G.roundTime-Approach->roundTime>21.f)){
                Victories+=G.phase==Champion?1:0;
                UE_LOG(LogTemp,Display,TEXT("TACTIC_RESULT style=%d phase=%d hero=%.1f rival=%.1f parries=%d hits=%d"),
                    TrialStyle,G.phase,G.a.hp,G.b.hp,G.parries-Approach->parries,G.hits-Approach->hits);
                if(++TrialStyle>12||Victories>=3){
                    UE_LOG(LogTemp,Display,TEXT("TACTIC_END wins=%d"),Victories);
                    FPlatformMisc::RequestExit(false);
                    return 0;
                }
                G=*Approach;
                ContactA.Valid=ContactB.Valid=false;
                Director.Fresh=true;
            }
            Style=TrialStyle;
        }
        return Sand::fieldButtons(G,G.liveContacts,Style);
    }
