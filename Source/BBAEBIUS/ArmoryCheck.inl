// Development-only keys, observations and captures for the ordinary visit.
// Seed a defeated opponent; settlement, walking, payment, return and gear
// all run on the live client path. -ArenaShopFilm records the first 14 s.
// N advances only while the room is visible at 60 Hz. Use the same physical
// inputs as the player, including the second shelf and the morning exit.
static int ShopVisitKeys(int N,int Level,float& Turn){
    using namespace Sand;
    Turn=0;
    if(N==15)return ContinueRun|Light|One;
    if(N>=54&&N<112)return Sand::Forward;
    if(N>=117&&N<=173)return Shove; // Holding interact must not buy.
    if(Level==1){
        if(N==198||N==309||N==419)return Right;
        if(N==256)return Light;
        if(N==363||N==601)return Aim;
        if(N==478||N==779)return Heavy;
        if(N==540||(N>=667&&N<=681)||N==897||N==1112)return Shove;
        if(N>=830&&N<=868)return Back;
        if(N>=870&&N<=892)return Right;
        if(N>=1070&&N<=1104)return Sand::Forward;
        if(N==965)return Jump;
    }else{
        if(N==198)return Three;
        if(N==250)return Four;
        if(N==273)return Heavy;
        const int T=N-341;
        if(T>=0&&T<30)return Back;
        if(T>=30&&T<62)Turn=Tau/(4*32);
        if(T>=64&&T<123)return Sand::Forward;
        if(T==148)return Shove;
    }
    return 0;
}
static bool ShopExpired(int Frame,int Level,int N,bool Inside){
    // On the exit tick the level has advanced, but N still names the old room.
    return Frame>1980||(Inside&&N>(Level==1?1170:550));
}
#if !defined(BBAEBIUS_SHOP_NATIVE)
bool ShopTest=FParse::Param(FCommandLine::Get(),TEXT("ArenaShopTest"));
bool ShopFilm=FParse::Param(FCommandLine::Get(),TEXT("ArenaShopFilm"));
int ShopFrame=0,ShopFailures=0,ShopShots=0,ShopMovieFrames=0,ShopFights=0,ShopSaved=0;
bool ShopDone=false,ShopMorningSeen=false;
float ShopTurn=0;
FString ShopPending;
FDateTime ShopStamp;
void ShopRequire(bool Pass,const TCHAR* What){
    if(!Pass)++ShopFailures;
    UE_LOG(LogTemp,Display,TEXT("SHOP_CHECK %s pass=%d level=%d frame=%d gold=%d"),
        What,int(Pass),Duel.level,ShopFrame,Duel.purse.gold);
}
void ShopShot(const TCHAR* Name){
    if(ShopFilm)return;
    FString Folder=FPaths::ProjectSavedDir()/TEXT("Armory");
    auto& IO=IFileManager::Get();
    IO.MakeDirectory(*Folder,true);
    if(!ShopPending.IsEmpty())ShopRequire(false,TEXT("capture_overlap"));
    ShopPending=Folder/FString::Printf(TEXT("%02d_%s.png"),++ShopShots,Name);
    ShopStamp=IO.GetTimeStamp(*ShopPending);
    FScreenshotRequest::RequestScreenshot(ShopPending,false,false);
}
int ShopKeys(){
    using namespace Sand;
    ++CheckFrame;
    ShopTurn=0;
    if(ShopDone)return 0;
    if(CheckFrame==1){
        Duel.series=Series::Story;Duel.field=Duel.playerView=Duel.extendedStory=true;
        Duel.requestEntry=false;Duel.restart();
        Duel.climate.forced=Climate::Clear;
    }
    if(CheckFrame<46)return 0;
    Title=false;Entrance=0;Intro=0;
    auto& G=Duel;
    G.think=5;
    if(G.phase==Fight){
        ++ShopFights;ShopFrame=0;
        if(ShopFights==32&&G.level<3)G.b.hp=0;
        return 0;
    }
    ShopFights=0;
    if(!InArmory())return 0;
    return ShopVisitKeys(++ShopFrame,G.level,ShopTurn);
}
void ShopObserve(){
    using V=Sand::Shop::Visit;
    if(ShopDone)return;
    if(!ShopPending.IsEmpty()){
        auto& IO=IFileManager::Get();
        if(IO.FileSize(*ShopPending)>1024&&IO.GetTimeStamp(*ShopPending)!=ShopStamp){
            ++ShopSaved;ShopPending.Empty();
        }
    }
    if(ShopFilm&&CheckFrame%2==0&&CheckFrame<=840){
        FString Folder=FPaths::ProjectSavedDir()/TEXT("ShopFilm");
        if(!ShopMovieFrames)IFileManager::Get().MakeDirectory(*Folder,true);
        FScreenshotRequest::RequestScreenshot(Folder/FString::Printf(TEXT("%04d.png"),ShopMovieFrames++),false,false);
    }
    auto Finish=[&](){
        ShopDone=true;
        if(ShopFilm)ShopRequire(ShopMovieFrames==420,TEXT("movie_length"));
        else ShopRequire(ShopShots==14&&ShopSaved==ShopShots,TEXT("fresh_screenshots"));
        UE_LOG(LogTemp,Display,TEXT("ARENA_SHOP_END failures=%d shots=%d files=%d movie=%d frames=%d"),
            ShopFailures,ShopShots,ShopSaved,ShopMovieFrames,CheckFrame);
        FPlatformMisc::RequestExitWithStatus(false,ShopFailures?1:0);
    };
    // Paid rest and morning exit finish at global frame 1264. A second
    // visit tests cancellation and exit without payment or forced sleep.
    if(ShopExpired(CheckFrame,Duel.level,ShopFrame,InArmory())){ShopRequire(false,TEXT("timeout"));Finish();return;}
    if(CheckFrame==37)ShopShot(TEXT("Title"));
    const auto& G=Duel;
    const auto& P=G.purse;
    if(G.phase==Sand::Fight){
        // The gate cinematic holds the same simulation frame for many draws.
        if(ShopFights==0&&G.level==2&&!ShopMorningSeen){
            ShopMorningSeen=true;
            ShopRequire(ShopFrame==1136&&CheckFrame==1264&&!Store.Room&&Visit.departed&&Visit.rested&&
                P.gold==15&&G.upgrades[0]==1,TEXT("morning_exit"));
        }
        if(ShopFights==21&&G.level==2){
            ShopRequire(ShopMorningSeen&&!Store.Room&&P.gold==15&&G.upgrades[0]==1&&G.a.power>1.18f&&
                !G.a.weapon&&Hero.Sword&&Hero.Sword->IsVisible(),TEXT("second_bout"));
            ShopShot(TEXT("Equipped"));
        }else if(ShopFights==26&&G.level==3){
            ShopRequire(!Store.Room&&P.gold==123&&G.upgrades[0]==1&&!G.upgrades[1],TEXT("no_purchase"));
            Finish();
        }
        return;
    }
    if(!InArmory())return;
    const int N=ShopFrame;
    if(N==49){
        ShopRequire(P.gold==(G.level==1?100:123)&&!Visit.seen&&Visit.lodging&&Visit.catalog&&Store.Room&&Store.Tray&&
            !Store.Tray->IsVisible(),TEXT("distance_guard"));
        if(G.level==1)ShopShot(TEXT("Room"));
    }
    if(N==183){
        ShopRequire(Visit.stage==V::Inspect&&Visit.display==0&&!Visit.sold&&Store.Hands&&
            Store.Hands->IsVisible()&&Store.Goods[0]&&Store.Goods[0]->IsVisible(),TEXT("interact"));
        if(G.level==1)ShopShot(TEXT("Gladius"));
    }
    if(N==248){
        const int Item=G.level==1?1:2;
        ShopRequire(Visit.stage==V::Inspect&&Visit.display==Item&&Store.Goods[Item]&&Store.Goods[Item]->IsVisible()&&
            Store.Goods[0]&&!Store.Goods[0]->IsVisible(),TEXT("browse"));
        ShopShot(G.level==1?TEXT("Mace"):TEXT("Cuirass"));
    }
    if(G.level==1){
        if(N==284){
            ShopRequire(P.gold==100&&P.price(Sand::Armorer::Mace)-P.gold==45&&Visit.denial>0&&!P.boughtBout&&!P.mace,TEXT("insufficient"));
            ShopShot(TEXT("Declined"));
        }
        auto Shelf=[&](int Product,const TCHAR* Label){
            ShopRequire(Visit.stage==V::Inspect&&Visit.display==Product&&Store.Goods[Product]&&
                Store.Goods[Product]->IsVisible()&&!Visit.sold&&P.gold==100,Label);
        };
        if(N==354)Shelf(Sand::Armorer::Cuirass,TEXT("cuirass"));
        if(N==409)Shelf(Sand::Armorer::Shield,TEXT("shield"));
        if(N==466){
            Shelf(Sand::Armorer::Spear,TEXT("spear"));
            ShopShot(TEXT("Spear"));
        }
        if(N==529)ShopRequire(Visit.stage==V::Explore&&!Visit.sold&&P.gold==100,TEXT("browse_cancel"));
        if(N==650)Shelf(Sand::Armorer::Sword,TEXT("sword_return"));
        if(N==722){
            ShopRequire(Visit.sold&&P.gold==15&&P.boughtBout==G.boutId&&P.tier(Sand::Armorer::Sword)==1&&
                G.upgrades[0]==1&&Visit.push>.97f&&Visit.stage==V::Handover,TEXT("paid"));
            ShopShot(TEXT("Take"));
        }
        if(N==823)ShopRequire(Visit.stage==V::Explore&&Store.Hands&&!Store.Hands->IsVisible()&&
            P.gold==15&&Visit.canRest(),TEXT("withdraw"));
        if(N==915)ShopRequire(Visit.atBed()&&Visit.stage==V::Recline&&Visit.resting()&&
            Visit.canRest()&&!Visit.rested,TEXT("bed"));
        if(N==940)ShopShot(TEXT("Recline"));
        if(N==966)ShopRequire(Visit.stage==V::Wake&&Visit.resting(),TEXT("morning_skip"));
        if(N==1032)ShopShot(TEXT("Wake"));
        if(N==1065)ShopRequire(Visit.stage==V::Explore&&Visit.rested&&!Visit.canRest()&&
            Sand::dot(Visit.direction(),(V::Door-Visit.eye()).unit())>.999f,TEXT("rested"));
        if(N==1110)ShopRequire(Visit.atDoor()&&Visit.rested&&!Visit.canRest()&&P.gold==15,TEXT("door"));
    }else if(N==268){
        ShopRequire(Visit.shopping()&&Visit.display==Sand::Armorer::Helmet&&Store.Goods[Sand::Armorer::Helmet]&&
            Store.Goods[Sand::Armorer::Helmet]->IsVisible()&&P.gold==123,TEXT("helm_shelf"));
        ShopShot(TEXT("Helms"));
    }else if(N==333){
        ShopRequire(Visit.stage==V::Explore&&!Visit.sold&&!Visit.canRest()&&P.gold==123,TEXT("cancel"));
        ShopShot(TEXT("Leave"));
    }else if(N==405){
        // The second visit looks at the door from across the room.
        ShopShot(TEXT("Door"));
    }else if(N==487){
        ShopRequire(Visit.atDoor()&&!Visit.sold&&!Visit.rested&&!Visit.canRest(),TEXT("free_exit"));
    }
}
#endif
