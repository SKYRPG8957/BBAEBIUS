#include "ArenaLocks.h"
#include "GroomAsset.h"
#include "GroomComponent.h"
#include "GroomInstance.h"
#include "GroomResources.h"
#include "HairStrandsDatas.h"
#include "Misc/Crc.h"
#include "RenderGraphBuilder.h"
#include "RenderGraphUtils.h"
#include "RenderingThread.h"

namespace
{
constexpr int32 ArenaStrandCount=2048,ArenaGuideNodes=16,ArenaPointCount=ArenaStrandCount*ArenaGuideNodes;
constexpr int32 ArenaGuideBytes=ArenaPointCount*sizeof(FPackedHairVertex);
struct ArenaGuideContact
{
    int16 X,Y,Z,Clearance;
};
static_assert(sizeof(ArenaGuideContact)==sizeof(FPackedHairVertex));
struct FGuideUpload
{
    TAtomic<bool> Sent{false};
    TAtomic<bool> Busy{false};
    TArray<FPackedHairVertex> Vertices;
};
}

struct FStrandMotion::FState
{
    TArray<FVector3f> Rest,Normal;
    TArray<float> Clearance,Lengths;
    TSharedRef<FGuideUpload,ESPMode::ThreadSafe> Upload=MakeShared<FGuideUpload,ESPMode::ThreadSafe>();
    FVector Head=FVector::ZeroVector,Velocity=FVector::ZeroVector;
    FVector3f Offset=FVector3f::ZeroVector,Speed=FVector3f::ZeroVector;
    FQuat Heading=FQuat::Identity;
    float LastTime=-1;
};

bool FStrandMotion::Init(UGroomAsset& Asset)
{
    auto* Data=Cast<UInletLockData>(Asset.GetAssetUserDataOfClass(UInletLockData::StaticClass()));
    const auto& Parts=Asset.GetHairGroupsPlatformData();
    if(!Data||Parts.Num()!=1||Data->Points.Num()!=ArenaGuideBytes||Data->SkinPlanes.Num()!=ArenaGuideBytes||
        Data->Checksum!=FCrc::MemCrc32(Data->Points.GetData(),ArenaGuideBytes)||
        Data->SkinChecksum!=FCrc::MemCrc32(Data->SkinPlanes.GetData(),ArenaGuideBytes,Data->Checksum))return false;
    const auto& Bulk=Parts[0].Guides.BulkData;
    if(Bulk.GetNumCurves()!=ArenaStrandCount||Bulk.GetNumPoints()!=ArenaPointCount||
        !Data->Center.Equals(Bulk.GetPositionOffset(),.001))return false;
    auto Motion=MakeShared<FState>();
    auto& Points=Motion->Upload->Vertices;
    Points.SetNumUninitialized(ArenaPointCount);
    FMemory::Memcpy(Points.GetData(),Data->Points.GetData(),ArenaGuideBytes);
    for(int i=0;i<ArenaPointCount;++i){
        ArenaGuideContact Plane;
        FMemory::Memcpy(&Plane,Data->SkinPlanes.GetData()+sizeof(ArenaGuideContact)*i,sizeof(ArenaGuideContact));
        FVector3f N=FVector3f(Plane.X,Plane.Y,Plane.Z)/32767.f;
        if(FMath::Abs(N.SizeSquared()-1.f)>.00025f||Plane.Clearance<0||Plane.Clearance>1300)return false;
        const auto& P=Points[i];
        FVector3f X(float(P.X),float(P.Y),float(P.Z));
        if(X.ContainsNaN())return false;
        Motion->Rest.Add(X);
        Motion->Normal.Add(N);
        Motion->Clearance.Add(Plane.Clearance*.001f);
        Motion->Lengths.Add(i%ArenaGuideNodes?(X-Motion->Rest[i-1]).Size():0);
    }
    State=MoveTemp(Motion);
    UE_LOG(LogTemp,Display,TEXT("Arena loaded %d hair guides, %d contact planes"),ArenaStrandCount,ArenaPointCount);
    return true;
}

bool FStrandMotion::Active() const
{
    return State&&State->Upload->Sent.Load();
}

void FStrandMotion::Pose(UGroomComponent& Hair,float Clock,float Dt,float Wet)
{
    if(!State||Dt<=0)return;
    auto& M=*State;
    const auto W=Hair.GetComponentTransform();
    const auto Q=W.GetRotation();
    FVector Head=W.TransformPosition(FVector(.5,0.,165.));
    const bool Reset=M.LastTime<0||M.LastTime>Clock||Clock-M.LastTime>.15f||(Head-M.Head).Size()>65;
    float Step=FMath::Clamp(Dt,.002f,.04f);
    FVector Speed=Reset?FVector::ZeroVector:((Head-M.Head)/Step).GetClampedToMaxSize(860.);
    FVector Accel=Reset?FVector::ZeroVector:((Speed-M.Velocity)/Step).GetClampedToMaxSize(4200.);
    FVector Turn=Reset?FVector::ZeroVector:(Q*M.Heading.Inverse()).ToRotationVector()/Step;
    M.Head=Head;M.Velocity=Speed;M.LastTime=Clock;M.Heading=Q;
    if(Reset)M.Offset=M.Speed=FVector3f::ZeroVector;
    FVector Breeze(-.31+.22*FMath::Sin(Clock*3.4),.14*FMath::Cos(Clock*2.2),-.07);
    FVector3f Target(Q.UnrotateVector(Breeze-Accel*.00026-Speed*.0011-FVector::CrossProduct(Turn,FVector::UpVector)*.19));
    // Damp fibre bundles sag and retain much less high-frequency flutter.
    const float Damp=FMath::Clamp(Wet,0.f,1.f);
    const FVector3f Gravity(Q.UnrotateVector(-FVector::UpVector));
    Target=Target*(1.f-.63f*Damp)+Gravity*(Damp*.74f);
    for(float Left=Step;Left>0;){
        float S=FMath::Min(Left,1.f/140);
        M.Speed+=((Target-M.Offset)*498.f-M.Speed*(26.f+15.f*Damp))*S;
        M.Offset=(M.Offset+M.Speed*S).GetClampedToMaxSize(1.65f);
        Left-=S;
    }
    auto Packet=M.Upload;
    if(Packet->Busy.Load())return;
    TRefCountPtr<FHairGroupInstance> Group(Hair.GetGroupInstance(0));
    if(!Group.GetReference())return;
    for(int i=0;i<ArenaPointCount;i+=ArenaGuideNodes){
        FVector3f Prev=M.Rest[i];
        float Phase=.032f*i+4.5f*Clock;
        FVector3f Drift=M.Offset+FVector3f(.078f*FMath::Sin(Phase),.059f*FMath::Cos(Phase),0)*(1.f-.81f*Damp);
        for(int j=1;j<ArenaGuideNodes;j++){
            int k=i+j;
            float U=float(j)/(ArenaGuideNodes-1);
            FVector3f Want=M.Rest[k]+Drift*(U*U);
            FVector3f X=Prev+(Want-Prev).GetSafeNormal()*M.Lengths[k];
            float Depth=FVector3f::DotProduct(X-M.Rest[k],M.Normal[k])+M.Clearance[k];
            if(Depth<0)X-=M.Normal[k]*Depth;
            auto& Vertex=Packet->Vertices[k];
            Vertex.X=FFloat16(X.X);Vertex.Y=FFloat16(X.Y);Vertex.Z=FFloat16(X.Z);
            Prev=X;
        }
    }
    Packet->Busy.Store(true);
    ENQUEUE_RENDER_COMMAND(ArenaHairMotion)([Group=MoveTemp(Group),Packet](FRHICommandListImmediate& Cmd){
        auto& G=Group->Guides;
        auto* Resource=G.DeformedResource;
        if(G.bIsDeformationEnable&&Resource&&Resource->bIsInitialized&&G.RestResource&&G.GetData().GetNumPoints()==ArenaPointCount){
            FRDGBuilder Graph(Cmd);
            auto& Buffer=Resource->GetDeformerBuffer(Graph);
            if(Buffer.Buffer){
                auto* Output=Graph.RegisterExternalBuffer(Buffer.Buffer);
                if(Output->Desc.GetSize()==ArenaGuideBytes){
                    auto* Input=CreateUploadBuffer(Graph,TEXT("Arena.HairMotion"),sizeof(FPackedHairVertex),ArenaPointCount,
                        Packet->Vertices.GetData(),ArenaGuideBytes,ERDGInitialDataFlags::None);
                    AddCopyBufferPass(Graph,Output,0,Input,0,ArenaGuideBytes);
                    if(!Packet->Sent.Exchange(true))UE_LOG(LogTemp,Display,TEXT("Arena groom updated %d positions"),ArenaPointCount);
                }
            }
            Graph.Execute();
        }
        Packet->Busy.Store(false);
    });
}
