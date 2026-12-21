#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/MemoryReader.h"

// Loaded once on the game thread. Worker proxies see immutable data only.
namespace {
struct FMinwooFrame {
    FVector3f Root;
    FQuat4f Local[18];
};
struct FRecordedBody {
    TArray<FMinwooFrame> Track[int32(ECapture::Count)];
    FRecordedBody(){
        TArray<uint8> Bytes;
        const FString File=FPaths::ProjectContentDir()/TEXT("Field/Movement.bin");
        if(!FFileHelper::LoadFileToArray(Bytes,*File)||Bytes.Num()<8){
            UE_LOG(LogTemp,Error,TEXT("Movement.bin missing. Rebuild with Scripts/Retarget.py"));
            return;
        }
        FMemoryReader Reader(Bytes);
        uint32 Magic=0;
        uint16 Count=0,Bones=0;
        Reader<<Magic<<Count<<Bones;
        if(Magic!=0x31434D42||Count!=int32(ECapture::Count)||Bones!=18){
            UE_LOG(LogTemp,Error,TEXT("Movement.bin version mismatch"));
            return;
        }
        int32 Total=0;
        for(int32 I=0;I<Count;I++){
            uint16 Length=0,Hertz=0;
            Reader<<Length<<Hertz;
            if(Reader.IsError()||Length<2||(Hertz!=60&&Hertz!=30)||
                    Reader.TotalSize()-Reader.Tell()<150*int32(Length)){
                UE_LOG(LogTemp,Error,TEXT("Invalid motion %d"),I);
                return;
            }
            Track[I].SetNumUninitialized(Length);
            for(FMinwooFrame& Frame:Track[I]){
                int16 Data[75];
                Reader.Serialize(Data,sizeof(Data));
                Frame.Root=FVector3f(Data[0],Data[1],Data[2])*.01f;
                for(int32 J=0;J<18;J++){
                    const int16* V=Data+3+4*J;
                    Frame.Local[J]=FQuat4f(float(V[0]),float(V[1]),float(V[2]),float(V[3])).GetNormalized();
                }
            }
            Total+=Length;
        }
        UE_LOG(LogTemp,Display,TEXT("MOTION BANK clips=%d frames=%d bytes=%d"),int32(Count),Total,Bytes.Num());
    }
    static const FRecordedBody* Get(){
        check(IsInGameThread());
        static const FRecordedBody Bank;
        return &Bank;
    }
    void Apply(FPoseContext& Pose,const FBodyMotion& M) const{
        if(Pose.Pose.GetNumBones()!=65||M.Strength<.001f)return;
        const auto& Keys=Track[int32(M.Clip)];
        if(Keys.Num()<2)return;
        const float U=FMath::Clamp(M.U,0.f,1.f)*(Keys.Num()-1);
        const int I=FMath::Min(FMath::FloorToInt(U),Keys.Num()-2);
        const FMinwooFrame& A=Keys[I];
        const FMinwooFrame& B=Keys[I+1];
        const float T=U-I;
        const bool Ground=M.Clip<=ECapture::BackB;
        const bool Gait=M.Clip>=ECapture::Limp&&M.Clip<=ECapture::Run;
        const bool Gesture=M.Clip>=ECapture::Protest;
        for(int32 N=1;N<=18;N++){
            bool R=N>=5&&N<=8,L=N>=12&&N<=15;
            bool Leg=(N>=9&&N<=11)||N>=16;
            float W=M.Strength;
            if(Ground){
                if(R)W=M.RightHand;
                if(L)W=M.LeftHand;
            }else if(Gait){
                if(R||L)W*=.24f;
                if(N==3||N==4)W*=.45f;
            }else if(Gesture){
                if(Leg||N==1)W*=.19f;
            }else{
                if(Leg||N==1)W*=.46f;
                if(L)W*=.23f;
            }
            if(W<=.001f)continue;
            FTransform& Local=Pose.Pose[FCompactPoseBoneIndex(N)];
            const FQuat4f Q=FQuat4f::Slerp(A.Local[N-1],B.Local[N-1],T);
            Local.SetRotation(FQuat::Slerp(Local.GetRotation(),FQuat(Q),double(W)).GetNormalized());
            if(N==1){
                FVector Target(FMath::Lerp(A.Root,B.Root,T));
                Target.Z+=M.Impact*5.f;
                Local.SetTranslation(FMath::Lerp(Local.GetTranslation(),Target,double(W)));
            }
        }
    }
};
}

