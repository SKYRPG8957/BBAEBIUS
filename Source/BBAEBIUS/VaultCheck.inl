// A local, deterministic walk through the live armory. All inputs after
// the already-paid visit are ordinary player keys at 30 Hz.
static void SetUpRack(Sand::Game& G,Sand::Shop::Visit& Room,int Bout){
    using namespace Sand;
    G.series=Series::Story;G.field=G.playerView=G.extendedStory=true;
    G.restart();
    for(int Id:{Armorer::Sword,Armorer::Cuirass,Armorer::Shield,Armorer::Spear,Armorer::Mace}){
        G.round();G.purse.settle(G.boutId,G.level,false);
        G.purse.order(G.boutId,Id,1,G.upgrades);++G.level;
    }
    G.level=Bout-1;G.purse.equip(Armorer::Sword);
    G.phase=Reward;G.wait=1.2f;
    Room.begin(G,0);Room.openCatalog(G);Room.enterRoom(G);
    Room.position={-2.78f,-1.16f,0};Room.yaw=-Tau*.25f;
}
static int RackKeys(int N,float& Turn){
    using namespace Sand;
    auto Pan=[](int K){return Shop::Visit::ease((K-252)/30.f);};
    Turn=Tau*.5f*(Pan(N)-Pan(N-1));
    switch(N){
        case 42:return Sand::Shove;
        case 85:case 108:case 133:case 160:return Sand::Right;
        case 184:case 199:return Sand::Left;
        case 221:case 318:case 526:return Sand::Shove;
        case 230:return Sand::Back;
    }
    return ((N>=285&&N<=315)||(N>=504&&N<=517))?int(Sand::Forward):0;
}
#ifndef BBAEBIUS_VAULT_NATIVE
const bool VaultCheck=FParse::Param(FCommandLine::Get(),TEXT("ArenaVaultCheck"));
const bool VaultFilm=VaultCheck&&FParse::Param(FCommandLine::Get(),TEXT("ArenaVaultFilm"));
static constexpr int VaultEnd=930;
int VaultBout=3;
void VisitCheck(int N){
    if(N==1){
        Title=Paused=false;Intro=Entrance=ReturnFade=0;
        FParse::Value(FCommandLine::Get(),TEXT("ArenaVaultBout="),VaultBout);
        VaultBout=FMath::Clamp(VaultBout,2,int(Sand::NoonLength));
        SetUpRack(Duel,Visit,VaultBout);
        Director.Fresh=true;
        if(VaultFilm)IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir()/TEXT("VaultFilm")),true);
    }
    if(VaultFilm&&N<=VaultEnd)
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("VaultFilm")/
            FString::Printf(TEXT("Frame%04d.png"),N),false,false);
    if(N==28||N==72||N==101||N==125||N==154||N==179||N==226||N==290||
       N==330||N==388||N==460||N==502||N==524||N==575||N==634||N==691||
       N==740||N==770||N==797||N==822||N==848||N==890||N==929){
        if(!VaultFilm)Probe.Capture(*FString::Printf(TEXT("Vault%03d"),N));
        UE_LOG(LogTemp,Display,TEXT("ARENA_VAULT frame=%d level=%d rack=%d selected=%d weapon=%d cash=%d stage=%d rested=%d gate=%d rival=%d time=%.2f"),
            N,Duel.level,int(Visit.rack),Visit.rackId,Duel.purse.weapon,Duel.purse.gold,int(Visit.stage),int(Visit.rested),
            int(Arrival.shot),int(Boss.active()),Duel.roundTime);
    }
    if(N==VaultEnd+3){
        const bool Good=Duel.level==VaultBout&&Duel.purse.weapon==Sand::Armorer::Spear&&
            Duel.purse.gold==45&&Arrival.calls==1&&Boss.bout==Duel.boutId&&!Boss.active()&&Duel.roundTime>0;
        UE_LOG(LogTemp,Display,TEXT("ARENA_VAULT_END failures=%d"),int(!Good));
        FPlatformMisc::RequestExitWithStatus(false,Good?0:7);
    }
}
#endif
