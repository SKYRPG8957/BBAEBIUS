#pragma once
#include "WoundPaint.h"

namespace Sand {

// Inputs are the recorded contact, never the aimed zone. Work in the struck
// bone's frame in metres. These are visual curves and never write Fighter data.
struct SkinRelief {
    enum Result { Applied=1, Rejected, Preparing, Covered, Missed, NoGPU, Distant, Retired };
    struct Weights { float press=0,swell=0; };
    struct Corner { V bary,uv; };
    struct History {
        unsigned serial=0;
        int bone=-1;
        V point{},normal{};
        float start=0;
    };

    V origin{},n{},along{},across{};
    float width=0,length=0,load=0,tilt=0,swelling=0;
    bool point=false;

    static bool present(const Fighter& f,const WoundMark& m){
        return f.hp>0&&f.trauma.ending==Condition::Active&&!f.headLost&&
               Game::fallPartPresent(f,m.zone,m.right,m.foot);
    }
    static bool request(const Fighter& source,const Fighter& victim,const WoundMark& m){
        if(!m.serial||m.bone<1||m.foot||(m.zone!=Arm&&m.zone!=Leg)||
           m.layer==WoundLayer::Leather||m.layer==WoundLayer::Plate||
           !(m.severity>0&&m.severity<=1&&m.depth>0&&m.depth<=1&&m.swelling>=0&&
             m.swelling<=1&&m.incidence>0&&m.incidence<=1)||
           !std::isfinite(m.point.len())||!std::isfinite(m.tangent.len())||
           !std::isfinite(m.relative.len())||!(m.normal.len()>.96f&&m.normal.len()<1.04f)||
           !(dot(m.normal,m.relative)<0)||!present(victim,m)||source.gear.weaponBroken)return false;
        const auto& h=victim.touch(m.serial);
        const auto& contact=h.measured;
        if(h.serial!=m.serial||h.zone!=m.zone||h.action!=m.action||h.right!=m.right||
           h.foot!=m.foot||h.detached||h.guarded||h.parried||!contact.valid()||
           contact.shield||contact.bone!=m.bone||contact.zone!=m.zone||
           contact.right!=m.right||contact.foot!=m.foot)return false;
        const auto primary=WeaponRemnant::profile(source.school,source.weapon!=0).kind;
        const bool mace=primary==WeaponRemnant::Kind::Mace&&
                        (m.action==Swing||m.action==Smash)&&m.kind==WoundKind::Bruise;
        const bool spear=(primary==WeaponRemnant::Kind::Spear||primary==WeaponRemnant::Kind::Trident)&&
                         m.action==Thrust&&m.kind==WoundKind::Puncture;
        return mace||spear;
    }
    static Weights weights(float age,bool visible){
        if(!visible||!std::isfinite(age)||age<0)return {};
        const float a=cap((age-.048f)/.56f);
        const float w=a*a*(3-2*a);
        return {1-w,w};
    }
    static bool nearby(float distance,bool wasNear){
        return distance>=0&&distance<=(wasNear?6.5f:5.5f);
    }
    static int choose(const History& a,const History& b,const WoundMark& m){
        const History* slot[]={&a,&b};
        int oldest=a.start<=b.start?0:1;
        float best=.045f;
        int similar=-1;
        for(int i=0;i<2;++i){
            const auto& old=*slot[i];
            if(!old.serial){oldest=i;continue;}
            if(old.serial==m.serial)return -1;
            const float d=(old.point-m.point).len();
            if(old.bone==m.bone&&dot(old.normal,m.normal)>.5f&&d<best){
                best=d;
                similar=i;
            }
        }
        return similar>=0?similar:oldest;
    }

    // Signed distance along the back-traced entry line. Test both windings,
    // including seam triangles. A negative offset is inside the hit capsule.
    static bool cast(V a,V b,V c,V from,V ray,float& distance,V& face){
        const V x=b-a,y=c-a;
        const V area=cross(x,y);
        const float det=dot(area,ray);
        if(fabsf(det)<1.e-11f)return false;
        const float d=dot(area,a-from)/det;
        if(!(d>=-.068f&&d<=.105f))return false;
        const V q=from+ray*d-a;
        const float u=dot(cross(q,y),ray)/det;
        const float v=dot(cross(x,q),ray)/det;
        if(!(u>=-.0001f&&v>=-.0001f&&u+v<=1.0001f))return false;
        distance=d;
        face=area*((det>0?1.f:-1.f)/area.len());
        return true;
    }
    bool begin(const WoundMark& m,V surface,V outward){
        if(!std::isfinite(surface.len())||!(outward.len()>.95f&&outward.len()<1.05f)||
           dot(outward,m.normal)<.35f||!(dot(outward,m.relative)<0))return false;
        origin=surface;
        n=outward.unit();
        V axis=m.relative-n*dot(n,m.relative);
        if(axis.len()<.001f)axis=m.tangent-n*dot(n,m.tangent);
        if(axis.len()<.001f)axis=cross(n,fabsf(n.z)>.9f?V{1,0,0}:Up);
        along=axis.unit();
        across=cross(n,along).unit();
        tilt=1-cap(-dot(n,m.relative.unit()));
        load=cap((.62f*m.severity+.38f*m.depth)*(1-.58f*tilt));
        swelling=cap(m.swelling);
        point=m.kind==WoundKind::Puncture;
        length=point?.016f+.009f*load+.017f*tilt:.034f+.020f*load+.006f*tilt;
        width=point?.007f+.005f*load:.027f+.016f*load;
        return load>.01f;
    }
    V project(V local)const{
        const V p=local-origin;
        return {dot(p,along)/length,dot(p,across)/width,dot(p,n)/(point?.018f:.032f)};
    }
    // Axial compression, peripheral displacement and contact-side bias.
    // Heights vanish smoothly on the edge and fall off through the limb.
    float height(V uv,bool late)const{
        const float r=uv.x*uv.x+uv.y*uv.y;
        if(!(r<1&&fabsf(uv.z)<1))return 0;
        const float taper=sq(1-r)*sq(1-uv.z*uv.z);
        const float shift=1+tilt*uv.x*.86f;
        if(point){
            const float core=1/(1+8*r);
            const float lip=r*(.0038f+.0032f*load)*shift;
            return taper*(lip-(.0016f+.0039f*load)*(late?.73f:1.f)*core);
        }
        const float centre=1/(1+3*r);
        const float push=(.0012f+.0046f*load)*centre;
        const float rim=(.0036f+.0046f*load)*r*shift;
        return taper*(late?(.0005f+.0026f*swelling)*shift+rim*.54f:rim-push);
    }
    V normalDelta(V uv,bool late)const{
        const V x={.00035f/length,0,0},y={0,.00035f/width,0};
        const float dx=(height(uv+x,late)-height(uv-x,late))/.0007f;
        const float dy=(height(uv+y,late)-height(uv-y,late))/.0007f;
        return (n-along*dx-across*dy).unit()-n;
    }
    Tint pigment(V uv,float swell)const{
        const float r=uv.x*uv.x+uv.y*uv.y;
        if(point)return r<.066f?0x2a070c:r<.30f?0x690d1a:
            uv.x*tilt>.16f?0xc52e30:0x86221f;
        const float deep=cap(swell*.75f+load*.35f-r*.65f);
        if(deep>.63f)return 0x472139;
        return deep>.39f?0x743845:deep>.17f?0x9c4a48:0xaf604d;
    }

    // Clip colour to the *same source triangles* as the deltas. Each output
    // is a barycentric attachment, never a floating tangent-plane quad.
    static constexpr int Limit=16;
    static int clip(V a,V b,V c,Corner (&out)[Limit]){
        constexpr float k=.70710678f;
        constexpr V planes[]={{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},
            {k,k,0},{-k,k,0},{k,-k,0},{-k,-k,0},{0,0,1},{0,0,-1}};
        // Most high-density skin faces are either fully inside or fully
        // outside the footprint. Clip only faces which touch a boundary.
        auto outside=[](float x,float y,float z,float limit){
            return (x>limit&&y>limit&&z>limit)||(x< -limit&&y< -limit&&z< -limit);
        };
        if(outside(a.x,b.x,c.x,.85f)||outside(a.y,b.y,c.y,.85f)||
           outside(a.z,b.z,c.z,.78f))return 0;
        auto inside=[](V v){
            const float x=fabsf(v.x),y=fabsf(v.y);
            return x<=.85f&&y<=.85f&&fabsf(v.z)<=.78f&&
                   x*.70710678f+y*.70710678f<=.85f;
        };
        Corner scratch[Limit];
        out[0]={{1,0,0},a};out[1]={{0,1,0},b};out[2]={{0,0,1},c};
        if(inside(a)&&inside(b)&&inside(c))return 3;
        int count=3;
        for(const auto axis:planes){
            const float bound=axis.z==0?.85f:.78f;
            int nout=0;
            Corner prev=out[count-1];
            float before=bound-dot(axis,prev.uv);
            for(int i=0;i<count;++i){
                const Corner cur=out[i];
                const float here=bound-dot(axis,cur.uv);
                if((before<0)!=(here<0)){
                    const float t=before/(before-here);
                    if(nout>=Limit)return 0;
                    scratch[nout++]={mix(prev.bary,cur.bary,t),mix(prev.uv,cur.uv,t)};
                }
                if(here>=0){
                    if(nout>=Limit)return 0;
                    scratch[nout++]=cur;
                }
                prev=cur;before=here;
            }
            if(nout<3)return 0;
            count=nout;
            for(int i=0;i<count;++i)out[i]=scratch[i];
        }
        return count;
    }
};
} // namespace Sand

#if defined(WITH_ENGINE) && WITH_ENGINE
#include "Components/ExternalMorphSet.h"
#include "Animation/MorphTarget.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "Rendering/SkeletalMeshLODRenderData.h"
#include "Rendering/SkinWeightVertexBuffer.h"
#include "RenderingThread.h"
#include "RenderResource.h"
#include "RHI.h"
#include "HAL/IConsoleManager.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"

struct FSkinImpact {
    using Relief=Sand::SkinRelief;
    using V=Sand::V;
    using MarkType=Sand::WoundMark;
    struct FInfo {
        unsigned Serial=0;
        int32 Bone=-1,Code=0,Vertices=0,Faces=0,Active=0,Painted=0;
        float Age=0,Press=0,Swell=0,MinMM=0,MaxMM=0;
    } Info[2];
    FSkinImpact()=default;
    FSkinImpact(const FSkinImpact&)=delete;
    FSkinImpact& operator=(const FSkinImpact&)=delete;
    ~FSkinImpact(){Reset();}

private:
    static V Metres(FVector P){return {float(P.X*.01),float(P.Y*.01),float(P.Z*.01)};}
    static bool Supported(USkeletalMeshComponent* Skin){
        static const auto* Mode=IConsoleManager::Get().FindConsoleVariable(TEXT("r.MorphTarget.Mode"));
        return IsValid(Skin)&&Skin->IsRegistered()&&Skin->IsVisible()&&Skin->GetWorld()&&
            Skin->GetWorld()->GetFeatureLevel()>=ERHIFeatureLevel::SM5&&Mode&&Mode->GetInt()!=0&&
            !Skin->GetCPUSkinningEnabled()&&!Skin->GetMeshDeformerInstanceForLOD(0);
    }
    static float Distance(USkeletalMeshComponent* Skin){
        const auto* PC=Skin->GetWorld()->GetFirstPlayerController();
        if(!PC||!PC->PlayerCameraManager)return 1.e6f;
        return float(FVector::Distance(PC->PlayerCameraManager->GetCameraLocation(),
            Skin->GetComponentLocation())*.01);
    }
    // No forced LOD, readback, animation refresh or rendering flush. Do not
    // retain any pointer into a streamed mesh between frames.
public:
    // Read-only LOD view shared with the swept spray receiver.
    struct FView {
        USkeletalMesh* Model=nullptr;
        const FSkeletalMeshLODRenderData* LOD=nullptr;
        const FSkinWeightVertexBuffer* Weights=nullptr;
        TArray<FMatrix44f> Ref;
        FTransform Component=FTransform::Identity;
        bool Open(USkeletalMeshComponent* Skin,bool Pose){
            Model=Skin->GetSkeletalMeshAsset();
            if(!IsValid(Model)||Model->HasPendingInitOrStreaming()||Skin->GetPredictedLODLevel()!=0)return false;
            const auto* Data=Model->GetResourceForRendering();
            if(!Data||Data->LODRenderData.Num()==0||Data->PendingFirstLODIdx!=0)return false;
            LOD=&Data->LODRenderData[0];
            const auto& Positions=LOD->StaticVertexBuffers.PositionVertexBuffer;
            Weights=Skin->GetSkinWeightBuffer(0);
            const auto* Index=LOD->MultiSizeIndexContainer.GetIndexBuffer();
            if(!Positions.GetAllowCPUAccess()||!Positions.GetVertexData()||!Weights||
               !Weights->GetNeedsCPUAccess()||!Weights->GetDataVertexBuffer()->GetWeightData()||
               Weights->GetNumVertices()!=Positions.GetNumVertices()||!Index||!Index->GetNeedsCPUAccess()||
               Index->Num()<3||!LOD->GetNumVertices())return false;
            if(!Pose)return true;
            Component=Skin->GetComponentTransform();
            Skin->GetCurrentRefToLocalMatrices(Ref,0);
            return Ref.Num()==Model->GetRefSkeleton().GetNum();
        }
        FVector3f Bind(uint32 I)const{
            return LOD->StaticVertexBuffers.PositionVertexBuffer.VertexPosition(I);
        }
        bool Matrix(int32 Section,uint32 Vertex,FMatrix44f& Out,int32 Bone=-1,float* Influence=nullptr)const{
            if(!LOD->RenderSections.IsValidIndex(Section)||Vertex>=LOD->GetNumVertices())return false;
            const auto& Part=LOD->RenderSections[Section];
            if(Vertex<Part.BaseVertexIndex||Vertex-Part.BaseVertexIndex>=Part.NumVertices)return false;
            const auto* Buffer=Weights->GetDataVertexBuffer();
            uint32 Start=0,Count=0;
            Weights->GetVertexInfluenceOffsetCount(Vertex,Start,Count);
            Out=FMatrix44f::Identity*0.f;
            uint32 Sum=0;
            for(uint32 K=0;K<Count;++K){
                const uint32 W=Buffer->GetBoneWeight(Start,Count,K);
                if(!W)continue;
                const int32 Id=int32(Buffer->GetBoneIndex(Start,Count,K));
                if(!Part.BoneMap.IsValidIndex(Id))return false;
                const int32 Joint=Part.BoneMap[Id];
                if(!Ref.IsValidIndex(Joint))return false;
                const float Weight=float(W)/65535.f;
                Out+=Ref[Joint]*Weight;
                if(Influence&&Joint==Bone)*Influence+=Weight;
                Sum+=W;
            }
            return Sum>64000&&Sum<67000;
        }
        FVector World(const FMatrix44f& Skinning,FVector3f Rest)const{
            return Component.TransformPosition(FVector(FVector3f(Skinning.TransformPosition(Rest))));
        }
    };

    // A shared, incrementally built index of rest-space triangle blocks.
    // It stores no mesh copies or actor-specific coordinates in content.
private:
    struct FSpan {
        int32 Section=0;
        uint32 Begin=0,End=0;
        FBox3f Box=FBox3f(ForceInit);
    };
    struct FCache {
        TWeakObjectPtr<USkeletalMesh> Model;
        uint32 VertexCount=0,Cursor=0;
        int32 Section=0,Body=-1,Shorts=-1,Cloth=-1,Sash=-1;
        bool Ready=false,Failed=false;
        TArray<FSpan> Ranges;
        void Warm(USkeletalMeshComponent* Skin,const FView& View){
            const auto& LOD=*View.LOD;
            if(Model.Get()!=View.Model||VertexCount!=LOD.GetNumVertices()){
                *this=FCache{};
                Model=View.Model;VertexCount=LOD.GetNumVertices();
                Body=Skin->GetMaterialIndex(TEXT("Skin"));
                Shorts=Skin->GetMaterialIndex(TEXT("Shorts"));
                Cloth=Skin->GetMaterialIndex(TEXT("Weave"));
                Sash=Skin->GetMaterialIndex(TEXT("Sash"));
                if(Body==INDEX_NONE){Failed=true;return;}
            }
            if(Ready||Failed)return;
            const auto* Index=LOD.MultiSizeIndexContainer.GetIndexBuffer();
            int32 Remaining=192;
            for(;Section<LOD.RenderSections.Num();++Section){
                const auto& Part=LOD.RenderSections[Section];
                const int32 Material=Part.MaterialIndex;
                if(Part.bDisabled||(Material!=Body&&Material!=Shorts&&Material!=Cloth&&Material!=Sash))continue;
                if(Part.BaseIndex>uint32(Index->Num())||Part.NumTriangles>(uint32(Index->Num())-Part.BaseIndex)/3){
                    Failed=true;return;
                }
                while(Cursor<Part.NumTriangles){
                    if(--Remaining<0)return;
                    FSpan Span;
                    Span.Section=Section;
                    Span.Begin=Part.BaseIndex+3*Cursor;
                    Cursor=FMath::Min(Cursor+96u,Part.NumTriangles);
                    Span.End=Part.BaseIndex+3*Cursor;
                    for(uint32 J=Span.Begin;J<Span.End;++J){
                        const uint32 Vtx=Index->Get(J);
                        if(Vtx>=VertexCount){Failed=true;return;}
                        Span.Box+=View.Bind(Vtx);
                    }
                    Ranges.Add(Span);
                }
                Cursor=0;
            }
            Ready=Ranges.Num()>0;
        }
    } Cache[2];
    struct FNode {
        uint32 Id=0;
        int32 Section=0;
        V Local{},UV{},Live{};
        FVector3f Press=FVector3f::ZeroVector,Swell=FVector3f::ZeroVector;
        float Influence=0;
        int32 Compact=-1;
    };
    struct FFace {
        int32 Id[3]{};
        bool Reverse=false;
    };
    struct FColorFace {
        FFace Face;
        Relief::Corner Corner[3];
    };
    // The last shared reference can belong to the renderer. Destruction and
    // resource release must run together there, after pending draw commands.
    static void Dispose(FExternalMorphSet* Data){
        ENQUEUE_RENDER_COMMAND(ReleaseArenaSkinMorph)([Data](FRHICommandListImmediate&){
            Data->MorphBuffers.ReleaseResource();
            delete Data;
        });
    }
    struct FEntry {
        TWeakObjectPtr<USkeletalMeshComponent> Skin;
        TWeakObjectPtr<USkeletalMesh> Model;
        TSharedPtr<FExternalMorphSet> Set;
        TArray<FNode> Nodes;
        TMap<uint32,int32> Lookup;
        TArray<FColorFace> Triangles;
        Relief Shape;
        MarkType Mark;
        Relief::History History;
        Relief::Weights Blend;
        uint32 VertexCount=0;
        unsigned Bout=0;
        int32 ID=INDEX_NONE,Slot=-1,Body=-1;
        bool Shown=false;

        bool Bound(USkeletalMeshComponent* Owner)const{
            if(!Set||!Owner||!Owner->IsValidExternalMorphSetLODIndex(0))return false;
            const auto* Found=Owner->GetExternalMorphSets(0).Find(ID);
            return Found&&*Found==Set;
        }
        void Retire(){
            auto* Owner=Skin.Get();
            if(Bound(Owner)){
                Owner->RemoveExternalMorphSet(0,ID);
                if(Owner->IsValidExternalMorphSetLODIndex(0)){
                    Owner->GetExternalMorphWeights(0).UpdateNumActiveMorphTargets();
                    if(Owner->IsRegistered())Owner->MarkRenderDynamicDataDirty();
                }
            }
            *this=FEntry{};
        }
        bool SetWeights(USkeletalMeshComponent* Owner,Relief::Weights Next){
            if(!Bound(Owner))return false;
            auto& All=Owner->GetExternalMorphWeights(0);
            auto* Own=All.MorphSets.Find(ID);
            if(!Own||Own->Weights.Num()!=2)return false;
            Blend=Next;
            Shown=Next.press+Next.swell>.99f;
            if(Own->Weights[0]!=Next.press||Own->Weights[1]!=Next.swell){
                Own->Weights[0]=Next.press;Own->Weights[1]=Next.swell;
                All.UpdateNumActiveMorphTargets();
                Owner->MarkRenderDynamicDataDirty();
            }
            return true;
        }
        bool Register(USkeletalMeshComponent* Owner){
            ID=0x534b4900;
            while(Owner->HasExternalMorphSet(0,ID)&&ID<0x534b4910)++ID;
            if(ID>=0x534b4910)return false;
            Skin=Owner;
            BeginInitResource(&Set->MorphBuffers);
            Owner->AddExternalMorphSet(0,ID,Set);
            Owner->RefreshExternalMorphTargetWeights(false);
            return SetWeights(Owner,{1.f,0.f});
        }
    } Entries[2][2];

    static bool GearInFront(const FPerformer& Actor,const FTransform& Joint,
                            V From,V Ray,float Surface){
        const FVector World=Joint.TransformPositionNoScale(WorldPoint(From));
        const FVector Axis=Joint.TransformVectorNoScale(WorldPoint(Ray));
        for(USceneComponent* Child:Actor.Skin->GetAttachChildren()){
            auto* Part=Cast<UProceduralMeshComponent>(Child);
            if(!IsValid(Part)||!Part->IsVisible()||!Part->IsRegistered()||
               Part==Actor.CastHead||Part==Actor.Sword||Part==Actor.Helm)continue;
            const auto& Bounds=Part->Bounds;
            if(FVector::DistSquared(World,Bounds.Origin)>FMath::Square(Bounds.SphereRadius+13.))continue;
            const auto& Pose=Part->GetComponentTransform();
            const V P=Metres(Pose.InverseTransformPosition(World));
            const V D=Metres(Pose.InverseTransformVector(Axis));
            for(int32 S=0;S<Part->GetNumSections();++S){
                const auto* Section=Part->GetProcMeshSection(S);
                if(!Section||!Section->bSectionVisible)continue;
                const auto& Vertices=Section->ProcVertexBuffer;
                const auto& Indices=Section->ProcIndexBuffer;
                for(int32 K=0;K+2<Indices.Num();K+=3){
                    const uint32 A=Indices[K],B=Indices[K+1],C=Indices[K+2];
                    if(A>=uint32(Vertices.Num())||B>=uint32(Vertices.Num())||C>=uint32(Vertices.Num()))continue;
                    V N;float Depth=0;
                    if(Relief::cast(Metres(Vertices[A].Position),Metres(Vertices[B].Position),
                        Metres(Vertices[C].Position),P,D,Depth,N)&&Depth>=Surface-.0003f)return true;
                }
            }
        }
        return false;
    }

    // Find the first exposed triangle by tracing from outside the measured
    // capsule. Only the local neighbourhood is skinned. The bone's influence
    // excludes nearby fingers or another limb in a crossed pose.
    static int32 Gather(const FCache& Ranges,const FView& View,const FPerformer& Actor,
                        const FTransform& Joint,FEntry& Item,TArray<FNode>& Points,TArray<FFace>& Faces){
        const auto& Mark=Item.Mark;
        const auto& LOD=*View.LOD;
        const auto* Index=LOD.MultiSizeIndexContainer.GetIndexBuffer();
        const FTransform Rest(View.Model->GetComposedRefPoseMatrix(Mark.bone));
        const FVector3f Centre(Rest.TransformPosition(WorldPoint(Mark.point)));
        const V Speed=Mark.relative.unit();
        const V Slide=Speed-Mark.normal*Sand::dot(Mark.normal,Speed);
        const V Ray=(Mark.normal-Slide*.58f).unit();
        V Normal{};
        float Surface=-1,Garment=-1;
        // Candidate IDs are sparse in the mesh, but neighbouring faces
        // usually share two corners. One bounded scratch allocation avoids
        // growing a map repeatedly during the impact.
        constexpr uint32 BinBits=14,BinCount=1u<<BinBits;
        static_assert(BinCount>10000,"The table must always have a free bucket.");
        TArray<int32> Bins;
        Bins.Init(INDEX_NONE,BinCount);
        Points.Reserve(4096);
        Faces.Reserve(8192);
        int32 Scanned=0;
        for(const auto& Span:Ranges.Ranges){
            if(Span.Box.ComputeSquaredDistanceToPoint(Centre)>13.f*13.f)continue;
            if(!LOD.RenderSections.IsValidIndex(Span.Section)||Span.End>uint32(Index->Num()))return Relief::Preparing;
            const auto& Part=LOD.RenderSections[Span.Section];
            if(!Actor.Skin->IsMaterialSectionShown(Part.MaterialIndex,0))continue;
            const bool Body=Part.MaterialIndex==Ranges.Body;
            for(uint32 I=Span.Begin;I<Span.End;I+=3){
                if(++Scanned>60000)return Relief::Preparing;
                const uint32 First=Index->Get(I);
                if(First>=Ranges.VertexCount)return Relief::Preparing;
                if(FVector3f::DistSquared(View.Bind(First),Centre)>15.f*15.f)continue;
                FFace Triangle;
                bool Valid=true;
                for(int32 J=0;J<3;++J){
                    const uint32 Id=Index->Get(I+J);
                    uint32 Bin=(Id*2654435761u)>>(32-BinBits);
                    while(Bins[Bin]!=INDEX_NONE&&Points[Bins[Bin]].Id!=Id)Bin=(Bin+1)&(BinCount-1);
                    if(Bins[Bin]!=INDEX_NONE){Triangle.Id[J]=Bins[Bin];continue;}
                    FMatrix44f Skinning;
                    FNode Node;Node.Id=Id;Node.Section=Span.Section;
                    if(!View.Matrix(Span.Section,Id,Skinning,Mark.bone,&Node.Influence)){Valid=false;break;}
                    const FVector World=View.World(Skinning,View.Bind(Id));
                    Node.Local=Metres(Joint.InverseTransformPositionNoScale(World));
                    if(!std::isfinite(Node.Local.len())){Valid=false;break;}
                    if(Points.Num()>=10000)return Relief::Preparing;
                    Triangle.Id[J]=Points.Add(Node);
                    Bins[Bin]=Triangle.Id[J];
                }
                if(!Valid)continue;
                const auto& A=Points[Triangle.Id[0]];
                const auto& B=Points[Triangle.Id[1]];
                const auto& C=Points[Triangle.Id[2]];
                if(Body){
                    if(A.Influence+B.Influence+C.Influence<.06f)continue;
                    Faces.Add(Triangle);
                }
                V N;float Depth=0;
                if(!Relief::cast(A.Local,B.Local,C.Local,Mark.point,Ray,Depth,N))continue;
                if(!Body){Garment=fmaxf(Garment,Depth);continue;}
                if(Depth>Surface&&Sand::dot(N,Mark.normal)>.35f&&Sand::dot(N,Speed)<0){
                    Surface=Depth;Normal=N;
                }
            }
        }
        if(Surface<-.068f)return Garment>=-.068f?Relief::Covered:Relief::Missed;
        if(Garment>=Surface-.0003f||GearInFront(Actor,Joint,Mark.point,Ray,Surface))return Relief::Covered;
        if(!Item.Shape.begin(Mark,Mark.point+Ray*Surface,Normal))return Relief::Missed;
        return Relief::Applied;
    }
    static int32 Prepare(const FCache& Ranges,const FView& View,const FPerformer& Actor,FEntry& Item,FInfo& Stats){
        const auto Joint=Actor.Skin->GetSocketTransform(Actor.Skin->GetBoneName(Item.Mark.bone));
        TArray<FNode> Points;
        TArray<FFace> Faces;
        const auto Result=Gather(Ranges,View,Actor,Joint,Item,Points,Faces);
        if(Result!=Relief::Applied)return Result;
        const auto& Shape=Item.Shape;
        FMorphTargetLODModel Early,Late;
        Early.NumBaseMeshVerts=Late.NumBaseMeshVerts=int32(Ranges.VertexCount);
        for(auto& Node:Points){
            Node.UV=Shape.project(Node.Local);
            if(View.LOD->RenderSections[Node.Section].MaterialIndex!=Ranges.Body)continue;
            const float Press=Shape.height(Node.UV,false),Swell=Shape.height(Node.UV,true);
            if(fabsf(Press)+fabsf(Swell)<.000016f)continue;
            FMatrix44f Skinning;
            if(!View.Matrix(Node.Section,Node.Id,Skinning)||fabsf(Skinning.Determinant())<.12f)continue;
            const FMatrix44f Undo=Skinning.InverseFast();
            const auto LocalVector=[&](V Value){
                const FVector World=Joint.TransformVectorNoScale(WorldPoint(Value));
                return FVector3f(Undo.TransformVector(FVector3f(View.Component.InverseTransformVector(World))));
            };
            // Positions are in cm before linear blend skinning. Tangents
            // are unit vectors in the same frame and must not be scaled.
            Node.Press=LocalVector(Shape.n*Press);
            Node.Swell=LocalVector(Shape.n*Swell);
            if(Node.Press.ContainsNaN()||Node.Swell.ContainsNaN()||
               Node.Press.SizeSquared()>1.5f||Node.Swell.SizeSquared()>1.5f)return Relief::Missed;
            const auto Add=[&](FMorphTargetLODModel& Model,bool Mature){
                FMorphTargetDelta Delta;
                Delta.SourceIdx=Node.Id;
                Delta.PositionDelta=Mature?Node.Swell:Node.Press;
                Delta.TangentZDelta=LocalVector(Shape.normalDelta(Node.UV,Mature)*.01f).GetClampedToMaxSize(.82f);
                Model.Vertices.Add(Delta);
                Model.SectionIndices.AddUnique(Node.Section);
            };
            Add(Early,false);Add(Late,true);
            Stats.MinMM=fminf(Stats.MinMM,Press*1000.f);
            Stats.MaxMM=fmaxf(Stats.MaxMM,Swell*1000.f);
            if(Early.Vertices.Num()>2400)return Relief::Preparing;
        }
        Stats.Vertices=Early.Vertices.Num();
        if(Stats.Vertices<3||Stats.MinMM>-.1f)return Relief::Missed;
        for(auto Face:Faces){
            auto& A=Points[Face.Id[0]];auto& B=Points[Face.Id[1]];auto& C=Points[Face.Id[2]];
            Relief::Corner Clip[Relief::Limit];
            const int32 Count=Relief::clip(A.UV,B.UV,C.UV,Clip);
            if(Count<3)continue;
            const auto Cross=Sand::cross(B.Local-A.Local,C.Local-A.Local);
            const float Facing=Sand::dot(Cross,Shape.n);
            if(fabsf(Facing)<1.e-10f||fabsf(Facing)<Cross.len()*.24f)continue;
            Face.Reverse=Facing<0;
            for(int32 J=0;J<3;++J){
                auto& Node=Points[Face.Id[J]];
                if(Node.Compact<0){Node.Compact=Item.Nodes.Add(Node);Item.Lookup.Add(Node.Id,Node.Compact);}
                Face.Id[J]=Node.Compact;
            }
            for(int32 J=1;J+1<Count;++J){
                if(Item.Triangles.Num()>=3072)return Relief::Preparing;
                Item.Triangles.Add(FColorFace{Face,{Clip[0],Clip[J],Clip[J+1]}});
            }
        }
        Stats.Faces=Item.Triangles.Num();
        if(!Stats.Faces)return Relief::Missed;
        for(auto* Model:{&Early,&Late}){
            Model->NumVertices=Model->Vertices.Num();
            Model->Vertices.Sort([](const FMorphTargetDelta& A,const FMorphTargetDelta& B){
                return A.SourceIdx<B.SourceIdx;
            });
        }
        Item.Model=View.Model;
        Item.Body=Ranges.Body;
        Item.VertexCount=Ranges.VertexCount;
        Item.Set=MakeShareable(new FExternalMorphSet(),&FSkinImpact::Dispose);
        Item.Set->Name=FName(TEXT("ArenaSkinImpact"));
        TArray<const FMorphTargetLODModel*> Targets{&Early,&Late};
        auto& Buffer=Item.Set->MorphBuffers;
        Buffer.InitMorphResourcesStreaming(GMaxRHIShaderPlatform,View.LOD->RenderSections,
            Targets,int32(Ranges.VertexCount),10.f);
        if(!Buffer.IsMorphCPUDataValid()||Buffer.GetNumMorphs()!=2||
           !Buffer.GetNumBatches(0)||!Buffer.GetNumBatches(1))return Relief::NoGPU;
        return Relief::Applied;
    }

    static int32 Owner(const Sand::Game& Game,const Sand::Fighter& Victim){
        return &Victim==&Game.a?0:&Victim==&Game.b?1:INDEX_NONE;
    }
    FCache* Find(USkeletalMesh* Model){
        for(auto& Index:Cache)if(Model&&Index.Model.Get()==Model)return &Index;
        return nullptr;
    }
    static bool Eligible(const Sand::Game& Game,const FPerformer& Actor,const Sand::Fighter& Victim,
                         const MarkType& Mark){
        if(Game.phase!=Sand::Fight||Game.card.teams()||Actor.Fallen||Actor.Extra||
           !Relief::present(Victim,Mark)||!IsValid(Actor.Skin)||!Actor.Skin->IsRegistered()||
           Mark.bone<1||Mark.bone>=Actor.Skin->GetNumBones())return false;
        return !Actor.Skin->IsBoneHiddenByName(Actor.Skin->GetBoneName(Mark.bone));
    }
    void Advance(const Sand::Game& Game,const FPerformer& Actor,const Sand::Fighter& Victim,int32 Side){
        auto& State=Info[Side];
        State.Active=0;State.Painted=0;
        auto* Skin=Actor.Skin;
        for(auto& Item:Entries[Side]){
            if(!Item.Set)continue;
            const bool Latest=State.Serial==Item.Mark.serial;
            const float Age=Game.time-Item.History.start;
            if(Item.Skin.Get()!=Skin||!Eligible(Game,Actor,Victim,Item.Mark)||
               Item.Model.Get()!=Skin->GetSkeletalMeshAsset()||Item.Slot!=Victim.slot||
               Item.Bout!=Game.boutId||!(Age>=0)||!Item.Bound(Skin)){
                Item.Retire();
                if(Latest){State.Code=Relief::Retired;State.Press=State.Swell=0;}
                continue;
            }
            FView View;
            const bool Visible=Supported(Skin)&&Relief::nearby(Distance(Skin),Item.Shown)&&
                View.Open(Skin,false)&&View.LOD->GetNumVertices()==Item.VertexCount&&
                Skin->IsMaterialSectionShown(Item.Body,0);
            if(!Item.SetWeights(Skin,Relief::weights(Age,Visible))){
                Item.Retire();
                if(Latest){State.Code=Relief::NoGPU;State.Press=State.Swell=0;}
                continue;
            }
            if(Item.Shown)++State.Active;
            if(Latest){
                State.Code=Visible?Relief::Applied:Relief::Distant;
                State.Age=Age;State.Press=Item.Blend.press;State.Swell=Item.Blend.swell;
            }
        }
    }

public:
    void Reset(){
        for(auto& Side:Entries)for(auto& Item:Side)Item.Retire();
        Info[0]=FInfo{};Info[1]=FInfo{};
        // Keep the immutable block index between rounds. No poses, marks,
        // render buffers or strong mesh references survive this reset.
    }
    void Strike(const Sand::Game& Game,const FPerformer& Actor,const Sand::Fighter& Victim,
                const MarkType& Raw){
        const int32 Side=Owner(Game,Victim);
        if(Side==INDEX_NONE)return;
        auto& Stats=Info[Side];
        const auto Mark=Raw.resolved(Victim);
        if(Stats.Serial==Mark.serial&&Mark.serial)return;
        Stats=FInfo{};
        Stats.Serial=Mark.serial;Stats.Bone=Mark.bone;
        const auto& Source=Side==0?Game.b:Game.a;
        if(!Relief::request(Source,Victim,Mark)||!Eligible(Game,Actor,Victim,Mark)){
            Stats.Code=Relief::Rejected;return;
        }
        auto* Skin=Actor.Skin;
        if(!Supported(Skin)){Stats.Code=Relief::Preparing;return;}
        if(!Relief::nearby(Distance(Skin),false)||Skin->GetPredictedLODLevel()!=0){
            Stats.Code=Relief::Distant;return;
        }
        const auto* Ranges=Find(Skin->GetSkeletalMeshAsset());
        FView View;
        if(!Ranges||!Ranges->Ready||!View.Open(Skin,true)||Ranges->VertexCount!=View.LOD->GetNumVertices()){
            Stats.Code=Relief::Preparing;return;
        }
        auto& Items=Entries[Side];
        const int32 Slot=Relief::choose(Items[0].History,Items[1].History,Mark);
        if(Slot<0){Stats.Code=Relief::Rejected;return;}
        FEntry Pending;
        Pending.Mark=Mark;Pending.Bout=Game.boutId;Pending.Slot=Victim.slot;
        Pending.History={Mark.serial,Mark.bone,Mark.point,Mark.normal,Game.time};
        Stats.Code=Prepare(*Ranges,View,Actor,Pending,Stats);
        if(Stats.Code!=Relief::Applied)return;
        if(!Pending.Register(Skin)){
            Pending.Retire();Stats.Code=Relief::NoGPU;return;
        }
        Items[Slot].Retire();
        Items[Slot]=MoveTemp(Pending);
    }
    void Step(const Sand::Game& Game,const FPerformer& Hero,const FPerformer& Rival){
        if(!Game.card.teams()){
            auto Warm=[&](const FPerformer& Actor,int32 Side){
                if(Actor.Extra||!Supported(Actor.Skin))return;
                auto* Model=Actor.Skin->GetSkeletalMeshAsset();
                if(Side==1&&IsValid(Hero.Skin)&&Model==Hero.Skin->GetSkeletalMeshAsset()&&Supported(Hero.Skin))return;
                auto* Found=Find(Model);
                if(Found&&(Found->Ready||Found->Failed))return;
                FView View;
                if(View.Open(Actor.Skin,false))(Found?*Found:Cache[Side]).Warm(Actor.Skin,View);
            };
            Warm(Hero,0);Warm(Rival,1);
        }
        Advance(Game,Hero,Game.a,0);
        Advance(Game,Rival,Game.b,1);
    }

    // This replaces the generic patch only if colour was actually emitted.
    // Skinning uses additive displacements from BOTH active contacts. The
    // tiny bias (0.08 mm) only resolves depth ties against the same facet.
    bool Paint(Sand::Mesh& Mesh,const Sand::Game& Game,const FPerformer& Actor,
               const Sand::Fighter& Victim,const MarkType& Mark){
        const int32 Side=Owner(Game,Victim);
        if(Side==INDEX_NONE||!Mark.serial)return false;
        auto& Items=Entries[Side];
        for(int32 K=0;K<2;++K){
            auto& Item=Items[K];
            auto* Skin=Actor.Skin;
            if(!Item.Shown||Item.Mark.serial!=Mark.serial||Mark.bone!=Item.Mark.bone||
               Item.Bout!=Game.boutId||Item.Slot!=Victim.slot||Item.Skin.Get()!=Skin||
               !Eligible(Game,Actor,Victim,Mark)||!Item.Bound(Skin))continue;
            FView View;
            if(!View.Open(Skin,true)||Item.Model.Get()!=View.Model||Item.VertexCount!=View.LOD->GetNumVertices())
                return false;
            const auto& Other=Items[1-K];
            for(auto& Node:Item.Nodes){
                FMatrix44f Skinning;
                if(!View.Matrix(Node.Section,Node.Id,Skinning))return false;
                FVector3f Rest=View.Bind(Node.Id)+Node.Press*Item.Blend.press+Node.Swell*Item.Blend.swell;
                if(Other.Shown&&Other.Skin.Get()==Skin){
                    if(const auto* Id=Other.Lookup.Find(Node.Id)){
                        const auto& Sibling=Other.Nodes[*Id];
                        Rest+=Sibling.Press*Other.Blend.press+Sibling.Swell*Other.Blend.swell;
                    }
                }
                Node.Live=Metres(View.World(Skinning,Rest));
                if(!std::isfinite(Node.Live.len()))return false;
            }
            const int32 Start=Mesh.size;
            for(const auto& Triangle:Item.Triangles){
                const auto& Face=Triangle.Face;
                const auto A=Item.Nodes[Face.Id[0]].Live,B=Item.Nodes[Face.Id[1]].Live,C=Item.Nodes[Face.Id[2]].Live;
                const auto Cross=Sand::cross(B-A,C-A);
                const float Area=Cross.len();
                if(Area<1.e-10f)continue;
                const auto N=Cross*((Face.Reverse?-1.f:1.f)/Area);
                for(int32 J=0;J<3;++J){
                    const auto& Corner=Triangle.Corner[Face.Reverse?2-J:J];
                    const V P=A*Corner.bary.x+B*Corner.bary.y+C*Corner.bary.z;
                    Mesh.put(P+N*.00008f,N,Item.Shape.pigment(Corner.uv,Item.Blend.swell));
                }
            }
            if(Mesh.size==Start)return false;
            if(Info[Side].Serial==Mark.serial)Info[Side].Painted=(Mesh.size-Start)/3;
            return true;
        }
        return false;
    }
};
#endif
