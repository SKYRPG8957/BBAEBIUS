// Included inside FArenaRuntime for Development checks only. These clocks
// cover -ArenaVerify and -ArenaReel, never other scripted visits or play.
struct FReplayCheck {
    int LastFrame=-1,IdleTicks=0,Shots=0,FlushTicks=0;
    bool Finishing=false,Done=false;

    static int VerifyKeys(const Sand::Game& G){
        using namespace Sand;
        if(G.phase!=Fight){
            if(G.wait<=1.3f)return 0;
            // Champion and Reward share the same clock. Release Enter
            // between them, otherwise Game::update never gets a second tap.
            if(G.phase==Champion)return ContinueRun;
            if(G.phase==Reward)return G.prev&ContinueRun?0:One|ContinueRun;
            return G.phase==Defeat?Restart:0;
        }
        // The unguarded sixth bout exercises defeat and a real restart.
        if(G.level>5)return 0;
        int Keys=G.focused?0:Focus;
        if(G.a.target!=Head&&!(G.prev&Aim))Keys|=Aim;
        if((G.b.p-G.a.p).len()>1.7f)Keys|=Sand::Forward;
        if(G.level>=4&&G.b.swing>.38f&&G.b.swing<.54f&&G.distance()<2.5f)Keys|=Guard;
        else if(G.distance()<3.2f&&G.a.freeToAct()&&!G.a.cool&&(G.level<4||G.b.swing<=.38f))Keys|=Light;
        return Keys;
    }
    static int ReelKeys(const Sand::Game& G){
        using namespace Sand;
        if(G.phase!=Fight)return 0;
        int Keys=G.focused?0:Focus;
        if(G.distance()>1.65f)Keys|=Sand::Forward;
        if(G.distance()>4)return Keys;
        if(!G.parries&&G.roundTime<6.6f){
            if(G.b.swing<.49f&&G.b.swing>.35f)Keys|=Guard;
            return Keys;
        }
        if(G.a.target!=Head&&!(G.prev&Aim))Keys|=Aim;
        if(G.a.freeToAct()&&!G.a.cool)Keys|=Light;
        return Keys;
    }
    // Call on every HUD tick before title, pause and room early returns.
    const char* Watch(const Sand::Game& G,int Frame,bool Movie){
        if(Finishing)return ++FlushTicks>120?"pending_png":nullptr;
        IdleTicks=Frame==LastFrame?IdleTicks+1:0;
        LastFrame=Frame;
        if(IdleTicks>120)return "clock_frozen";
        if(Frame>=(Movie?986:14000))return "frame_budget";
        if(G.phase!=Sand::Fight&&G.wait>(Movie?3.f:2.f))return "phase_stall";
        if(Movie&&Frame>=46&&Shots!=Frame-45)return "capture_gap";
        return nullptr;
    }
    bool Next(int Index){
        if(Finishing||Done||Index!=Shots)return false;
        ++Shots;
        return true;
    }
    bool Complete(const Sand::Game& G,bool Movie,int Frame){
        using namespace Sand;
        if(Movie)Finishing=Shots==Frame-45&&G.phase==Reward&&G.wait>2.6f&&G.parries&&G.hits>0&&G.wins()==1;
        else Finishing=Shots==9&&G.level==1&&G.phase==Fight&&!G.wins()&&!G.hits&&!G.purse.gold;
        return Finishing;
    }
#if !defined(BBAEBIUS_REPLAY_NATIVE)
    const bool Full=FParse::Param(FCommandLine::Get(),TEXT("ArenaVerify"));
    struct FPendingImage { FString Path; FDateTime Before; };
    TArray<FPendingImage> Pending;
    void Fail(const char* Why,const Sand::Game& G,int Frame,bool Movie){
        if(Done)return;
        Done=true;
        UE_LOG(LogTemp,Error,TEXT("ARENA_REPLAY_FAIL mode=%s reason=%s frame=%d phase=%d wait=%.3f level=%d wins=%d prev=%d shots=%d pending=%d"),
            Movie?TEXT("Reel"):TEXT("Verify"),UTF8_TO_TCHAR(Why),Frame,G.phase,G.wait,G.level,G.wins(),G.prev,Shots,Pending.Num());
        FPlatformMisc::RequestExitWithStatus(false,7);
    }
    bool Request(const FString& File,int Index,const Sand::Game& G,int Frame,bool Movie){
        if(!Next(Index)){
            Fail("shot_sequence",G,Frame,Movie);
            return false;
        }
        Pending.Add(FPendingImage{File,IFileManager::Get().GetTimeStamp(*File)});
        FScreenshotRequest::RequestScreenshot(File,false,false);
        return true;
    }
    bool BeforeTick(const Sand::Game& G,int Frame,bool Movie){
        if(!Movie&&!Full)return false;
        if(Done)return true;
        if(const char* Why=Watch(G,Frame,Movie)){
            Fail(Why,G,Frame,Movie);
            return true;
        }
        auto& IO=IFileManager::Get();
        for(int I=Pending.Num()-1;I>=0;--I){
            const auto& Image=Pending[I];
            if(IO.FileSize(*Image.Path)>8192&&IO.GetTimeStamp(*Image.Path)!=Image.Before)
                Pending.RemoveAtSwap(I);
        }
        if(!Finishing)return false;
        if(Pending.Num())return true; // allow the last render to reach disk
        Done=true;
        if(Movie){
            UE_LOG(LogTemp,Display,TEXT("ARENA_CAPTURE_END frames=%d phase=%d parries=%d"),Shots,G.phase,G.parries);
        }else{
            UE_LOG(LogTemp,Display,TEXT("ARENA_VERIFY_END shots=%d frame=%d"),Shots,Frame);
        }
        FPlatformMisc::RequestExitWithStatus(false,0);
        return true;
    }
#endif
} Replay;
