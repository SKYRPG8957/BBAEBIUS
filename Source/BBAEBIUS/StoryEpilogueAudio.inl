#include "StoryEpilogue.h"

// One producer on the game thread. Use the existing 48 kHz stereo wave.
// Optional voice takes stay in the approved deployment, outside source control.
struct FStoryEpilogueAudio {
    using Story=Sand::StoryEpilogue;
    TArray<int16> Death,Plea;
    int Cursor=0;
    unsigned Bout=0;
    bool Silent=false;

    static bool Read(TArray<int16>& Target,const FString& Path,int Limit){
        Target.Reset();
        TArray<uint8> Bytes;
        if(!FFileHelper::LoadFileToArray(Bytes,*Path)||Bytes.Num()<2||
           Bytes.Num()%2||Bytes.Num()>2*Limit)return false;
        const uint8* Data=Bytes.GetData();
        if(Bytes.Num()>=4&&Data[0]=='R'&&Data[1]=='I'&&Data[2]=='F'&&Data[3]=='F')return false;
        Target.SetNumUninitialized(Bytes.Num()/2);
        FMemory::Memcpy(Target.GetData(),Data,Bytes.Num());
        return true;
    }
    // Call once before play. No disk access on the audio render path.
    int Load(const FString& Folder){
        const bool A=Read(Death,FPaths::Combine(Folder,TEXT("Death.pcm")),314400);
        const bool B=Read(Plea,FPaths::Combine(Folder,TEXT("Plea.pcm")),187680);
        return int(A)+int(B);
    }
    void Stop(USoundWaveProcedural* Wave){
        if(Bout&&Wave)Wave->ResetAudio();
        Bout=0;Cursor=0;Silent=false;
    }
    // True owns this buffer. False returns the wave to the arena mixer.
    bool Pump(USoundWaveProcedural* Wave,const Story& Film,bool Paused,bool Muted,Sand::SceneVoices& Bus){
        if(!Film.active()){Stop(Wave);return false;}
        if(!Wave)return true;
        const bool Quiet=Muted||Paused;
        const int Now=int(Film.time*Story::Rate);
        const bool Flush=Bout!=Film.bout||Silent!=Quiet;
        if(Flush){
            Wave->ResetAudio();
            Bout=Film.bout;Silent=Quiet;Cursor=Now;
        }
        // ResetAudio may not have been consumed yet on the audio thread.
        // Refill from the absolute film clock, never from the start of a line.
        constexpr int Target=6144;
        const int Queued=Flush?0:Wave->GetAvailableAudioByteCount()/4;
        if(!Quiet&&Cursor<Now-Target)Cursor=Now;
        const auto& Source=Film.won?Plea:Death;
        Story::Voice Line{Source.GetData(),Source.Num()};
        for(int Remaining=Target-Queued;Remaining>0;Remaining-=512){
            int16 Samples[1024];
            const int Count=Remaining>512?512:Remaining;
            Film.render(Samples,Count,Cursor,Line,Muted,Paused);
            if(!Paused){
                Bus.finale(Film.won,double(Cursor)/Story::Rate);
                // Share one score and voice clock. SceneVoices::mix also
                // advances while muted, with speech on top of the strings.
                Bus.mix(Samples,Count,Muted);
            }
            Wave->QueueAudio(reinterpret_cast<const uint8*>(Samples),Count*4);
            if(!Paused)Cursor+=Count;
        }
        return true;
    }
};
