#pragma once
#include "CoreMinimal.h"
#include "HAL/PlatformProcess.h"

// A local game process owns one direct-UDP helper. Both the invite and the
// response are secrets. Do not send them to the UE console, ini, argv or log.
class FDirectRoom final {
    FProcHandle Child;
    void* Output=nullptr;
    void* Input=nullptr;
    FString Pending;
    bool Send(const FString& Message);
    bool Start(const FString& Request,bool Local);
public:
    FDirectRoom()=default;
    ~FDirectRoom();
    FDirectRoom(const FDirectRoom&)=delete;
    FDirectRoom& operator=(const FDirectRoom&)=delete;
    static FString Compact(const FString& Source);
    bool Host(int Port,uint32 Pin,bool Local=false);
    bool Join(const FString& Code,bool Local=false);
    bool Read(FString& Message);
};
