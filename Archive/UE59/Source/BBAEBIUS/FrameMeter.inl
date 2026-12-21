#include "FrameHistory.h"
#include "Application/SlateApplicationBase.h"
#include "Rendering/SlateRenderer.h"
#include "Engine/GameViewportClient.h"
#include "RenderingThread.h"
#include "Containers/Queue.h"

// A sample ends when the game's back buffer is ready for presentation.
// This is an engine-side metric. No claim is made about monitor scanout.
struct FFrameMeter {
    using Kind=Sand::InputKind;
    using Source=Sand::FrameSource;
    struct FMark {
        uint64 Serial[int(Kind::Count)]={};
        double Ready=0;
        uint32 Generation=0;
    };
    struct FExchange {
        FMark Render;
        TQueue<FMark,EQueueMode::Spsc> Received;
    };
    TSharedRef<FExchange,ESPMode::ThreadSafe> Pipe=MakeShared<FExchange,ESPMode::ThreadSafe>();
    FDelegateHandle Handle;
    Sand::FrameHistory<> History;
    Sand::TimingStats Frames,Inputs[5];
    Source Mode=Source::Player;
    int LastLevel=-1,LastPhase=-1;
    uint32 Generation=1;
    bool Suspended=true;
    double LastReady=0,LastPoll=0;

    void Watch(UWorld* World){
        if(Handle.IsValid()||!World||!FSlateApplicationBase::IsInitialized())return;
        auto* Client=World->GetGameViewport();
        if(!Client)return;
        auto Window=Client->GetWindow();
        auto* Renderer=FSlateApplicationBase::Get().GetRenderer();
        if(!Window.IsValid()||!Renderer)return;
        Handle=Renderer->OnBackBufferReadyToPresent().AddLambda(
            [Channel=Pipe,Id=Window.Get()](SWindow& Current,ISlateViewportProvider&){
                if(Id!=&Current||!Channel->Render.Generation)return;
                Channel->Render.Ready=FPlatformTime::Seconds()*1000.;
                Channel->Received.Enqueue(Channel->Render);
                Channel->Render=FMark{};
            });
    }
    void Stop(){
        if(Handle.IsValid()&&FSlateApplicationBase::IsInitialized()){
            if(auto* Renderer=FSlateApplicationBase::Get().GetRenderer())
                Renderer->OnBackBufferReadyToPresent().Remove(Handle);
        }
        Handle.Reset();
    }
    void Pump(UWorld* World,const Sand::Game& Game,bool Scripted,bool Disabled,bool Report){
        if(!Handle.IsValid())Watch(World);
        Source Next=Scripted?Source::Scripted:Source::Player;
        if(LastLevel!=Game.level||LastPhase!=Game.phase||Suspended!=Disabled||Mode!=Next){
            ++Generation;
            History.reset();History.pause(Disabled);Frames={};
            for(auto& Stats:Inputs)Stats={};
            Suspended=Disabled;Mode=Next;LastLevel=Game.level;LastPhase=Game.phase;
            LastReady=LastPoll=0;
        }
        FMark Receipt;
        while(Pipe->Received.Dequeue(Receipt)){
            if(Suspended||Generation!=Receipt.Generation||Receipt.Ready<=LastReady)continue;
            if(LastReady>0)History.frame(Mode,Receipt.Ready-LastReady);
            LastReady=Receipt.Ready;
            for(auto Sample:Receipt.Serial)if(Sample)History.presented(Sample,Receipt.Ready);
        }
        if(!Report||Suspended||LastReady<=LastPoll+300)return;
        Frames=History.frames(Mode);
        for(int K=0;K<int(Kind::Count);++K)Inputs[K]=History.inputs(Mode,Kind(K));
        LastPoll=LastReady;
#if !UE_BUILD_SHIPPING
        if(Scripted)UE_LOG(LogTemp,Display,TEXT("BUFFER_READY samples=%d p95_ms=%.2f low=%.1f hitches=%d input_samples=%d"),
            int(Frames.count),Frames.p95,Frames.lowFps,int(Frames.hitches),int(Inputs[0].count+Inputs[1].count+
            Inputs[2].count+Inputs[3].count+Inputs[4].count));
#endif
    }
    void Mark(double Stamp,int Buttons,int PriorButtons,const Sand::Game& After,
              Sand::V Before,bool Focus,int Zone,float Yaw,float Elevation,int Parries,bool Mouse){
        if(!Handle.IsValid()||Suspended||After.phase!=LastPhase||After.level!=LastLevel)return;
        FMark Submission;
        Submission.Generation=Generation;
        auto Add=[&](Kind Type){
            Submission.Serial[int(Type)]=History.press(Mode,Type,Stamp);
        };
        const int Pressed=Buttons&~PriorButtons;
        if((Pressed&(Sand::Forward|Sand::Back|Sand::Left|Sand::Right))&&
            (After.a.p-Before).len()>.00001f)Add(Kind::Move);
        if(Mouse&&(Yaw!=After.yaw||Elevation!=After.elevation))Add(Kind::Mouse);
        if((Pressed&Sand::Focus)&&Focus!=After.focused)Add(Kind::Focus);
        if((Pressed&Sand::Aim)&&Zone!=After.a.target)Add(Kind::Aim);
        if((Pressed&Sand::Guard)&&Parries<After.parries)Add(Kind::Parry);
        ENQUEUE_RENDER_COMMAND(ArenaRecordInput)(
            [Channel=Pipe,Submission](FRHICommandListImmediate&){
                Channel->Render=Submission;
            });
    }
};
