// Development-only round-trip through real title, input and save code.
// Separate process launches use the same numbered scratch directory. These
// tests cannot load or overwrite the user's save files.
int JournalPass=0,JournalFrame=0,JournalStep=0,JournalWait=0;
FKey JournalKey;
bool JournalFilm=false,JournalGate=false,JournalSupplies=false;
int JournalBalance=0;
void ConfigureJournalTest(){
    int32 Instance=0;
    if(!FParse::Value(FCommandLine::Get(),TEXT("ArenaJournalTest="),Instance)||Instance<1)return;
    JournalSupplies=FParse::Param(FCommandLine::Get(),TEXT("JournalSupplies"));
    JournalPass=FParse::Param(FCommandLine::Get(),TEXT("JournalRead"))?2:1;
    Journal.Directory=FPaths::ProjectSavedDir()/TEXT("Tests")/FString::Printf(TEXT("Journal%d"),Instance);
    IFileManager::Get().MakeDirectory(*Journal.Directory,true);
}
void CheckJournal(APlayerController* PC){
    if(!JournalPass||JournalStep<0)return;
    auto Key=[&](const FKey& Which,bool Down){
        PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
            Which,Down?IE_Pressed:IE_Released,Down?1.f:0.f,false,FPlatformTime::Cycles64()));
    };
    auto Press=[&](const FKey& Which){Key(Which,true);JournalKey=Which;};
    auto Capture=[&](const TCHAR* Label){
        FScreenshotRequest::RequestScreenshot(Journal.Directory/(FString(Label)+TEXT(".png")),false,false);
    };
    auto End=[&](bool Result){
        UE_LOG(LogTemp,Display,TEXT("ARENA_JOURNAL pass=%d ok=%d step=%d frame=%d title=%d training=%d film=%d gate=%d auto=%d manual=%d gold=%d actor=%.3f paused=%d"),
            JournalPass,int(Result),JournalStep,JournalFrame,int(Title),int(Practice.Course.active),
            int(JournalFilm),int(JournalGate),int(Journal.Has(1)),int(Journal.Has(0)),Duel.purse.gold,Duel.a.hp,int(Paused));
        JournalStep=-1;FPlatformMisc::RequestExit(false);
    };
    ++JournalFrame;
    if(JournalKey.IsValid()){Key(JournalKey,false);JournalKey=FKey();}
    if(JournalFrame>1100){End(false);return;}
    ++JournalWait;
    auto Next=[&](){++JournalStep;JournalWait=0;};
    if(JournalPass==1){
        switch(JournalStep){
        case 0:if(JournalWait>=95&&Title){Capture(TEXT("Title"));Next();}break;
        case 1:if(JournalWait>=6){Press(EKeys::Enter);Next();}break;
        case 2:if(StartMenu.open&&JournalWait>=12){Capture(TEXT("Modes"));Next();}break;
        case 3:if(JournalWait>=6){Press(EKeys::Enter);Next();}break;
        case 4:
            if(StartMenu.choosing){
                if(JournalWait==12&&StartMenu.selected==1)Capture(TEXT("Difficulty"));
                if(JournalWait==20)Press(EKeys::Down);
                if(JournalWait==30&&StartMenu.selected==2)Press(EKeys::Enter);
                break;
            }
            if(Practice.BeforeStory&&Practice.Course.active&&!Title&&JournalWait>=60){
            Capture(TEXT("Lesson"));Next();
        }break;
        case 5:if(JournalWait>=12){Press(EKeys::SpaceBar);Next();}break;
        case 6:
            if(Story.stage==Sand::Prologue::Stage::Playing&&Story.age>.55f){
                JournalFilm=true;Press(EKeys::SpaceBar);Next();
            }break;
        case 7:
            if(!Story.active()&&Arrival.active()){
                JournalGate=true;
                if(JournalWait%17==0)Press(EKeys::SpaceBar);
            }
            if(JournalGate&&Recordable()&&Journal.Has(1)){
                Duel.a.hp=79.f;Duel.purse.gold=173;Press(EKeys::F9);Next();
            }break;
        case 8:if(Journal.Has(0)&&JournalWait>=18){
            Capture(TEXT("Saved"));Next();
        }break;
        case 9:if(JournalWait>=9){
            if(JournalSupplies){
                // Only the rehearsal victory is staged. Enter the actual
                // shop, browse, pay and let the game write its auto slot.
                Duel.b.finish(Sand::Condition::Incapacitated);JournalStep=12;JournalWait=0;
            }else{Press(EKeys::Escape);Next();}
        }break;
        case 12:
            if(ChoosingTrial()){if(JournalWait%6==0)Press(EKeys::Three);break;}
            if(InArmory()&&Visit.bout==Duel.boutId){
                if(!Visit.atCounter()){Press(EKeys::W);break;}
                JournalBalance=Duel.purse.gold;Press(EKeys::E);Next();
            }break;
        case 13:
            if(Visit.shopping()&&JournalWait%5==0){
                if(!Visit.supplies)Press(EKeys::Tab);
                else{Press(EKeys::Three);Next();}
            }break;
        case 14:
            if(JournalWait>=5&&Visit.supply==Sand::BoutSupplies::Wrap){Press(EKeys::E);Next();}
            break;
        case 15:if(JournalWait>=12){
            Capture(TEXT("Packed"));
            End(Duel.packed.mask==4&&Duel.purse.gold==JournalBalance-65&&Journal.Latest()==1&&
                Journal.Entry[1].room&&Journal.Entry[1].gold==Duel.purse.gold&&!Visit.sold);
        }break;
        case 10:if(Paused&&JournalWait>=10){Capture(TEXT("Pause"));Next();}break;
        case 11:if(JournalWait>=10)End(JournalFilm&&JournalGate&&Journal.Entry[0].gold==173&&
            Journal.Entry[1].gold!=173&&Journal.Entry[0].difficulty==Sand::StoryDifficulty::Hard&&
            Journal.Entry[1].difficulty==Sand::StoryDifficulty::Hard&&Journal.Latest()==0&&!Practice.Course.active);break;
        }
    }else switch(JournalStep){
        case 0:if(Title&&CanContinue&&Journal.Has(0)&&Journal.Has(1)&&JournalWait>=93){
            Capture(TEXT("Continue"));Next();
        }break;
        case 1:if(JournalWait>=6){Press(EKeys::Down);Next();}break;
        case 2:if(JournalWait>=5){Press(EKeys::Enter);Next();}break;
        case 3:if(StartMenu.loading&&JournalWait>=12){Capture(TEXT("Slots"));Next();}break;
        case 4:if(JournalWait>=6){Press(EKeys::Enter);Next();}break;
        case 5:if(!Title&&JournalWait>=12){
            Capture(TEXT("Resumed"));Next();
        }break;
        case 6:if(JournalSupplies){
            if(JournalWait<12)break;
            if(!InArmory()||!Visit.shopping()||!Visit.supplies||Visit.supply!=Sand::BoutSupplies::Wrap||
               Duel.packed.mask!=4||Visit.sold||Duel.purse.gold!=Journal.Entry[1].gold){End(false);break;}
            JournalBalance=Duel.purse.gold;Press(EKeys::E);Next();break;
        }
        if(JournalWait>=12)End(!Title&&!Story.active()&&!Arrival.active()&&!Practice.Course.active&&
            !Paused&&Duel.difficulty==Sand::StoryDifficulty::Hard&&Duel.a.hp<=79.01f&&Duel.a.hp>0&&Duel.purse.gold==173&&Duel.roundTime>.1f);break;
        case 7:if(JournalWait>=8)End(Duel.packed.mask==4&&Visit.denial>0&&Duel.purse.gold==JournalBalance&&
            !Visit.sold&&!Paused&&Duel.difficulty==Sand::StoryDifficulty::Hard);break;
    }
}
