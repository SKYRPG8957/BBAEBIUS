#if !UE_BUILD_SHIPPING && PLATFORM_WINDOWS
#include "Engine/GameViewportClient.h"

// Optional lossless handoff to the local editorial recorder. The recorder
// creates a per-take GUID in this session. Only the offscreen viewport and
// its frame number leave the renderer. No disk path or executable is accepted.
struct FTakeFrames {
    FPlatformMemory::FSharedMemoryRegion* Mapping=nullptr;
    FDelegateHandle Handle;
    int32 X=0,Y=0,Ordinal=0;
    static constexpr int Slots=3;
    static constexpr SIZE_T Header=64;
    SIZE_T Bytes()const{return SIZE_T(X)*SIZE_T(Y)*sizeof(FColor);}
    void Stop(){
        if(Handle.IsValid()){
            UGameViewportClient::OnScreenshotCaptured().Remove(Handle);
            Handle.Reset();
        }
        if(Mapping)FPlatformMemory::UnmapNamedSharedMemoryRegion(Mapping);
        Mapping=nullptr;
    }
    ~FTakeFrames(){Stop();}
    bool Listen(const TCHAR* Cmd){
        FString Tag;
        if(!FParse::Value(Cmd,TEXT("ArenaFrames="),Tag))return true;
        FGuid Key;
        if(!FGuid::ParseExact(Tag,EGuidFormats::DigitsWithHyphensInBraces,Key)||!Key.IsValid()||
           !FParse::Value(Cmd,TEXT("ResX="),X)||!FParse::Value(Cmd,TEXT("ResY="),Y)||
           X<320||Y<200||X>4096||Y>4096)return false;
        const SIZE_T Size=Header+Slots*Bytes();
        Mapping=FPlatformMemory::MapNamedSharedMemoryRegion(Tag,false,
            FPlatformMemory::ESharedMemoryAccess::Read|FPlatformMemory::ESharedMemoryAccess::Write,Size);
        if(!Mapping||!Mapping->GetAddress()||Mapping->GetSize()<Size)return false;
        auto* Desk=static_cast<int32*>(Mapping->GetAddress());
        if(Desk[0]!=0x54414b45||Desk[1]!=X||Desk[2]!=Y||Desk[3]||Desk[4])return false;
        Handle=UGameViewportClient::OnScreenshotCaptured().AddRaw(this,&FTakeFrames::Capture);
        return true;
    }
    void Capture(int32 Width,int32 Height,const TArray<FColor>& Surface){
        if(!Mapping||Width!=X||Height!=Y||Surface.Num()!=X*Y){
            FPlatformMisc::RequestExitWithStatus(false,6);return;
        }
        auto* Desk=static_cast<int32*>(Mapping->GetAddress());
        const double Timeout=FPlatformTime::Seconds()+16.;
        while(FPlatformAtomics::AtomicRead(&Desk[4])<=Ordinal-Slots){
            if(FPlatformTime::Seconds()>Timeout){FPlatformMisc::RequestExitWithStatus(false,7);return;}
            FPlatformProcess::SleepNoStats(.001f);
        }
        auto* Target=static_cast<uint8*>(Mapping->GetAddress())+Header+(Ordinal%Slots)*Bytes();
        FMemory::Memcpy(Target,Surface.GetData(),Bytes());
        ++Ordinal;
        FPlatformAtomics::InterlockedExchange(&Desk[3],Ordinal);
    }
};
#endif
