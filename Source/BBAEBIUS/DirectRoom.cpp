#include "DirectRoom.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"

FString FDirectRoom::Compact(const FString& Source){
    if(Source.Len()>90)return {};
    FString Out;
    for(TCHAR C:Source){
        if(C==TEXT(' ')||C==TEXT('-'))continue;
        if(C>='a'&&C<='z')C=TCHAR(C-'a'+'A');
        if(!((C>='A'&&C<='Z')||(C>='0'&&C<='9')))return {};
        Out.AppendChar(C);
    }
    return Out;
}
bool FDirectRoom::Send(const FString& Message){
    if(!Input||Message.Len()>100)return false;
    const FString Line=Message+TEXT("\n");
    FTCHARToUTF8 Raw(*Line);
    int32 Size=0;
    return FPlatformProcess::WritePipe(Input,reinterpret_cast<const uint8*>(Raw.Get()),Raw.Length(),&Size)&&Size==Raw.Length();
}
bool FDirectRoom::Start(const FString& Request,bool Local){
    if(Child.IsValid()||Input||Output)return false;
    FString Path=FPaths::Combine(FPlatformProcess::BaseDir(),TEXT("RoomLink.exe"));
#if WITH_EDITOR
    Path=FPaths::Combine(FPaths::ProjectDir(),TEXT("Binaries/Win64/RoomLink.exe"));
#endif
    Path=FPaths::ConvertRelativePathToFull(Path);
    if(!IFileManager::Get().FileExists(*Path))return false;
#if UE_BUILD_SHIPPING
    if(Local)return false;
#endif
    void* ChildIn=nullptr;
    void* ChildOut=nullptr;
    const bool Both=FPlatformProcess::CreatePipe(Output,ChildOut)&&
                    FPlatformProcess::CreatePipe(ChildIn,Input,true);
    if(Both){
        Child=FPlatformProcess::CreateProc(*Path,Local?TEXT("--local-test"):TEXT(""),
            false,true,true,nullptr,0,nullptr,ChildOut,ChildIn,ChildOut);
    }
    // Do not keep a writable copy of the child's stdout or a readable copy
    // of its stdin in the parent. EOF also closes a room on abnormal exit.
    FPlatformProcess::ClosePipe(ChildIn,ChildOut);
    return Child.IsValid()&&Send(Request);
}
bool FDirectRoom::Host(int Port,uint32 Pin,bool Local){
    return Port>=1024&&Port<=65535&&Pin>=100000&&Pin<=999999&&
        Start(FString::Printf(TEXT("HOST %d %06u"),Port,Pin),Local);
}
bool FDirectRoom::Join(const FString& Code,bool Local){
    const FString Key=Compact(Code);
    const bool Valid=Local?(Key.Len()==40&&Key.StartsWith(TEXT("BB3"))):
        (Key.Len()==6&&Key.IsNumeric()&&Key[0]!='0');
    return Valid&&Start(TEXT("JOIN ")+Key,Local);
}
bool FDirectRoom::Read(FString& Message){
    if(!Child.IsValid()||!Output)return false;
    Pending+=FPlatformProcess::ReadPipe(Output);
    if(Pending.Len()>2048){Message=TEXT("CLOSED");Pending.Reset();return true;}
    int32 At=0;
    while(Pending.FindChar('\n',At)){
        Message=Pending.Left(At).TrimStartAndEnd();
        Pending.RightChopInline(At+1);
        if(!Message.IsEmpty())return true;
    }
    if(!FPlatformProcess::IsProcRunning(Child)){
        // The guest may have sent its final reason between ReadPipe and exit.
        Pending+=FPlatformProcess::ReadPipe(Output);
        Message=Pending.TrimStartAndEnd();
        if(Message.IsEmpty())Message=TEXT("CLOSED");
        Pending.Reset();
        return true;
    }
    return false;
}
FDirectRoom::~FDirectRoom(){
    if(Child.IsValid()){
        if(FPlatformProcess::IsProcRunning(Child))Send(TEXT("CLOSE"));
        FPlatformProcess::CloseProc(Child);
    }
    FPlatformProcess::ClosePipe(Output,Input);
}
