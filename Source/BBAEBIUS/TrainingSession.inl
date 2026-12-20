#include "TrainingPell.inl"
// The arena remains live during the lesson. Only the practice Game is
// disposable. Returning restores the selected campaign, wallet and camera.
struct FTrainingSession {
    using Lesson=Sand::Training::Lesson;
    Sand::Training Course;
    FTrainingPell Post;
    TUniquePtr<Sand::Game> Original;
    FFieldCamera View;
    static constexpr Folio::Area Button{236,634,169,50};
    bool Hover=false,BeforeStory=false;
    int LastMiss=0;
    float Hint=0;
    bool Complete()const{return Course.active&&Course.step==Lesson::Complete;}
#if !UE_BUILD_SHIPPING
    bool ReviewingRack=FParse::Param(FCommandLine::Get(),TEXT("ArenaRackTest"));
    bool Reviewing=ReviewingRack||FParse::Param(FCommandLine::Get(),TEXT("ArenaPracticeTest"));
    static constexpr int PerFamily=Sand::Armorer::Forms,RackTotal=PerFamily*3;
    int RackSeen=0,Strikes=0,Passes=0,Backs=0;
    void TryLoan(const Sand::Game& G,int& Keys,float& X){
        const auto& A=G.a;
        const float Time=Course.elapsed;
        if(!Course.atRack()){
            if(Time>.60f)Keys=Sand::One;
            return;
        }
        if(Recorded!=RackSeen&&Time>.34f){
            Recorded=RackSeen;
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/
                FString::Printf(TEXT("MP56-Rack-%02d.png"),Recorded),false,false);
        }
        const bool Pole=Course.loan==Sand::Armorer::Spear;
        const bool Mace=Course.loan==Sand::Armorer::Mace;
        if(Mace&&Time>=.55f&&Time<.64f)Keys=Sand::PassGrip;
        const float T=Time-(Mace?1.34f:.74f);
        if(T>=0&&T<.35f){
            Keys=Pole?Sand::Heavy:Sand::Light;
            if(!G.firstView)Keys|=Sand::Focus;
            if(!Pole)X=-6;
        }else if(T>=.35f&&T<2.35f&&!Pole){
            if(!G.firstView)Keys=Sand::Focus;
            if(A.swingSerial==1&&A.swing<=.37f&&A.swing>.28f)X=30;
        }
        if(T<(Pole?1.6f:Mace?2.92f:2.32f))return;
        if(A.swingSerial==(Pole?1u:2u)&&G.b.touchSerial&&G.b.touch(G.b.touchSerial).straw)++Strikes;
        if(!Pole&&A.swingSerial==2)++Backs;
        if(Mace&&!A.leftGrip&&A.passFromLeft&&!A.passing)++Passes;
        UE_LOG(LogTemp,Display,TEXT("RACK item=%d form=%d hits=%d swings=%u left=%d caught=%d"),
            Course.loan,Course.form,G.hits,A.swingSerial,int(A.leftGrip),int(A.passFromLeft));
        ++RackSeen;
        Keys=RackSeen<PerFamily?Sand::One:RackSeen<2*PerFamily?Sand::Two:RackSeen<RackTotal?Sand::Three:0;
    }
    int Frame=0,Recorded=-1,CompletedFor=0,Seen=0;
    bool Confirmed=false;
    void Drive(const Sand::Game& G,int& Keys,float& X,float& Y){
        Keys=0;X=Y=0;
        if(ReviewingRack){TryLoan(G,Keys,X);return;}
        const auto Step=Course.step;
        const float T=Course.elapsed;
        if(Recorded!=int(Step)&&T>.37f){
            Recorded=int(Step);++Seen;
            UE_LOG(LogTemp,Display,TEXT("PRACTICE lesson=%d misses=%d"),Recorded,Course.misses);
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/
                FString::Printf(TEXT("MP53-Practice-%02d.png"),Recorded),false,false);
        }
        if(Course.success>0||T<.45f)return;
        if(Step==Lesson::Walk){Keys=Sand::Forward;return;}
        if(Step>=Lesson::Right&&Step<=Lesson::Reverse){
            if(T<.84f&&T>.13f){
                const auto Start=Sand::DirectionInput::startAxis(Sand::Training::desired(Step));
                X=-5*Start.x;Y=-5*Start.y;Keys=Sand::Light;
            }
        }else if(Step==Lesson::Block)Keys=Sand::Guard;
        else if(Step==Lesson::Escape&&G.b.swing>.44f&&G.b.swing<=.555f)Keys=Sand::Left|Sand::Dodge;
        else if(Step==Lesson::Spar&&T<.72f){
            Keys=Sand::Light;
            if(Course.misses%4==0)X=-6;
            if(Course.misses%4==1)X=6;
            if(Course.misses%4==2)Y=-6;
        }
    }
    bool TestExit(const Sand::Game& G){
        ++Frame;
        if(Frame==10)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("MP53-Training-Title.png"),false,false);
        if(ReviewingRack&&RackSeen==RackTotal)return true;
        if(Complete()){
            if(!CompletedFor)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("MP53-Practice-Final.png"),false,false);
            return ++CompletedFor>=35;
        }
        if(Frame>2420){
            UE_LOG(LogTemp,Error,TEXT("PRACTICE timeout step=%d misses=%d elapsed=%.3f hits=%d swing=%f held=%d"),int(Course.step),Course.misses,Course.elapsed,G.hits,G.a.swing,G.a.held);
            FPlatformMisc::RequestExitWithStatus(false,4);
        }
        return false;
    }
#else
    static constexpr bool Reviewing=false;
#endif
    template<class T> void Start(T& R,int Held,bool StoryLesson=false){
        BeforeStory=StoryLesson;
        Original=MakeUnique<Sand::Game>(R.Duel);View=R.Director;
        R.RetireGear();R.Duel=Sand::Game{};
        Course.begin(R.Duel);
        R.Director=FFieldCamera{};
#if !UE_BUILD_SHIPPING
        if(Reviewing&&FParse::Param(FCommandLine::Get(),TEXT("PracticeEyes")))
            R.Director.First=R.Duel.firstView=true;
#endif
        R.Title=false;R.Paused=false;R.Help=false;R.Confirm=false;
        R.Transition=true;R.Entrance=R.ReturnFade=R.Intro=R.Slow=0;
        R.LastSlot=-1;R.BlockedButtons=Held;R.Blade.cancel();
        R.EdgeA={};R.EdgeB={};Hover=false;LastMiss=0;Hint=0;
    }
    template<class T> void End(T& R,int Held){
        if(!Original)return;
        Post.Close();R.RetireGear();R.SkinImpact.Reset();R.Cuirass.Reset();
        R.Duel=*Original;R.Director=View;R.Director.Fresh=true;
        R.Title=true;R.Transition=true;R.Paused=R.Help=R.Confirm=false;
        R.Entrance=R.Intro=R.ReturnFade=R.Slow=0;R.BlockedButtons=Held;
        R.LastSlot=-1;R.Blade.cancel();R.EdgeA={};R.EdgeB={};
        R.Footwork[0]=FGroundContact{};R.Footwork[1]=FGroundContact{};
#if !UE_BUILD_SHIPPING
        if(Reviewing){
            const bool Done=ReviewingRack?RackSeen==RackTotal&&Strikes==RackTotal&&Passes==PerFamily&&Backs==2*PerFamily:Complete()&&Seen==9&&Confirmed;
            const bool Passed=Done&&R.Duel.series==Original->series&&
                R.Duel.boutId==Original->boutId&&R.Duel.purse.gold==Original->purse.gold;
            if(ReviewingRack){
                UE_LOG(LogTemp,Display,TEXT("RACK_END pass=%d seen=%d targets=%d transfers=%d returns=%d"),
                    int(Passed),RackSeen,Strikes,Passes,Backs);
            }else UE_LOG(LogTemp,Display,TEXT("PRACTICE_END pass=%d lessons=%d contact=%d"),int(Passed),Seen,int(Confirmed));
            FPlatformMisc::RequestExitWithStatus(false,Passed?0:5);
        }
#endif
        Original.Reset();Course={};BeforeStory=false;
    }
    template<class T> void Before(T& R,float Dt,int& Keys,float& X,float& Y){
#if !UE_BUILD_SHIPPING
        if(Reviewing)Drive(R.Duel,Keys,X,Y);
#endif
        const auto Bout=R.Duel.boutId;
        if(BeforeStory)Keys&=~(Sand::One|Sand::Two|Sand::Three);
        Course.before(R.Duel,Keys,Dt);
        if(Bout!=R.Duel.boutId){
            R.Blade.cancel();R.EdgeA={};R.EdgeB={};R.Director.Fresh=true;
            R.Slow=0;R.LastSlot=-1;
        }
        if(!Course.atRack()&&Course.step!=Lesson::Walk&&!(Keys&(Sand::Light|Sand::Focus))&&!R.Duel.a.held)X=Y=0;
        if(Course.misses>LastMiss)Hint=1.12f;
        else Hint=Course.misses?FMath::Max(0.f,Hint-Dt):0.f;
        LastMiss=Course.misses;
    }
    void After(Sand::Game& G,float Dt){
        Course.after(G,Dt);
#if !UE_BUILD_SHIPPING
        if(Reviewing&&G.b.touchSerial&&G.b.touch(G.b.touchSerial).straw&&
            G.b.touch(G.b.touchSerial).measured.valid()&&G.b.touchSerial!=Post.Contact){
            UE_LOG(LogTemp,Display,TEXT("PRACTICE target lesson=%d bone=%d zone=%d"),int(Course.step),
                G.b.touch(G.b.touchSerial).measured.bone,G.b.lastZone);
        }
        if(Reviewing&&Course.step==Lesson::Spar&&!Confirmed&&Course.success>0){
            Confirmed=true;
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("MP53-Practice-Contact.png"),false,false);
            UE_LOG(LogTemp,Display,TEXT("PRACTICE measured_hit zone=%d hits=%d hp=%.1f"),G.b.lastZone,G.hits,G.b.hp);
        }
#endif
    }
};
