#pragma once
#include "ShieldFracture.h"
#include <atomic>
#ifndef BBAEBIUS_SHIELD_VIEW_TEST
#include "Async/Async.h"
#endif

// Include after ShieldBody.inl. Only the value snapshots and section buffers
// cross threads. A completed job cannot call back into a recycled performer.
struct FShieldBreakView {
private:
    using G=Sand::GearStress;
    using Shape=Sand::ShieldFracture;
    using Item=UProceduralMeshComponent;
    template<class T>using Shared=TSharedPtr<T,ESPMode::ThreadSafe>;
    struct FRest { Sand::Mesh Mesh; };
    struct FSurface {
        FProcMeshSection Section;
        TArray<FVector> Hull;
        FVector Center=FVector::ZeroVector,Offset=FVector::ZeroVector;
        FVector Scatter=FVector::ZeroVector,Spin=FVector::ZeroVector;
        float Share=0;
    };
    struct FBuild {
        std::atomic<bool> Cancelled{false},Ready{false};
        unsigned Serial=0;
        int Count=0;
        FSurface Surface[3];

        // Same material keys and projection as ForgePart. Position is relative
        // to the piece's new pivot, UVs remain in the original local frame.
        static void Prepare(FSurface& Out,const Sand::Mesh& Mesh){
            auto& Section=Out.Section;
            Section.bEnableCollision=false;
            Section.bSectionVisible=true;
            Section.ProcVertexBuffer.Reserve(Mesh.size);
            Section.ProcIndexBuffer.Reserve(Mesh.size);
            for(int I=0;I<Mesh.size;++I){
                const auto& V=Mesh.data[I];
                const FVector P=WorldPoint(V.p),N=WorldPoint(V.n)*.01;
                const FVector Axis=FMath::Abs(N.Z)>.71?FVector::UpVector:
                    FMath::Abs(N.Y)>.71?FVector::RightVector:FVector::ForwardVector;
                const FVector X=Axis.Z==1?FVector::ForwardVector:(FVector::UpVector^Axis);
                const FVector Y=Axis^X;
                const unsigned C=V.color;
                auto Linear=FLinearColor::FromSRGBColor(FColor(C>>16,(C>>8)&255,C&255));
                Linear.A=C==Sand::Leather||C==Sand::Wine?.05f:C==Sand::Dark?.42f:
                    (C==Sand::Gilt||C==Sand::Steel||C==Sand::Brass||C==Sand::Iron||C==Sand::Edge||
                     C==Sand::Gold||C==Sand::Silver||C==0x4c6657||C==0xdca14b||C==0xd9a65c||
                     C==0x556274||C==0x9d6737)?.79f:.03f;
                auto& Vertex=Section.ProcVertexBuffer.AddDefaulted_GetRef();
                Vertex.Position=P-Out.Center;Vertex.Normal=N;
                Vertex.UV0=FVector2D((P|X)/69.+.3,(P|Y)/69.+.2);
                Vertex.Tangent=FProcMeshTangent((X-N*(X|N)).GetSafeNormal(),(N|Axis)<0);
                Vertex.Color=Linear.ToFColor(false);
                Section.ProcIndexBuffer.Add(I%3==0?I:I%3==1?I+1:I-1);
                Section.SectionLocalBox+=Vertex.Position;
            }
        }

        void Compute(const Shape& Damage,const FRest& Original,float Gap,const G::Result& Impact){
            if(Cancelled.load())return;
            if(!Impact.shieldBroke){
                Sand::Mesh Painted;
                if(Damage.rebuild(Original.Mesh,Painted,Gap)&&!Cancelled.load()){
                    Prepare(Surface[0],Painted);Count=1;
                }
                return;
            }
            Shape::Pieces Pieces;
            if(!Damage.split(Original.Mesh,Pieces,Gap)||Cancelled.load())return;
            Sand::V Mean{};
            for(int I=0;I<Pieces.count;++I){
                const auto& Part=Pieces.piece[I];
                Mean=Mean+Part.away*Part.share;
            }
            const float Force=Sand::cap(Impact.energy/175.f);
            for(int I=0;I<Pieces.count;++I){
                if(Cancelled.load())return;
                const auto& Part=Pieces.piece[I];
                auto& Out=Surface[I];
                Out.Center=WorldPoint(Part.center);
                Out.Share=Part.share;
                // Separate the two ragged convex hulls without translating
                // their shared centre or imparting extra net momentum.
                const auto Delta=Part.away-Mean;
                Out.Offset=WorldPoint(Delta*.018f);
                Out.Scatter=WorldPoint(Delta*(.64f+Force*1.36f));
                const auto Arm=Impact.local.point-Part.center;
                const auto Torque=Sand::cross(Arm,Impact.local.relative.unit());
                const auto Axis=(Torque+Part.away.right()*.08f).unit();
                Out.Spin=WorldPoint(Axis)*(.01*(74+Force*174)*(1.25-Part.share));
                for(auto P:Part.hull.points)Out.Hull.Add(WorldPoint(P)-Out.Center);
                Prepare(Out,Part.mesh);
            }
            Count=Pieces.count;
        }
    };

    Shared<FRest> Rest;
    Shared<FBuild> Pending;
    TWeakObjectPtr<Item> Source,Paint,Shards[3];
    TWeakObjectPtr<USceneComponent> Parent;
    FTransform Mount=FTransform::Identity;
    FName Socket=NAME_None;
    FShieldBody Body[3];
    Shape Damage;
    G::Result Latest{};
    Sand::School Kit=Sand::School::Open;
    unsigned Bout=0,ShieldId=0,Serial=0;
    unsigned ExpectedBout=0,ExpectedId=0,RetiredBout=0,RetiredId=0;
    int GuardStage=0;
    float Clearance=0,Quiet[3]{};
    double Floor=0;
    int Staged=0,Published=0;
    bool Claimed=false,ClearClaim=false,Missing=false;

    static void Remove(TWeakObjectPtr<Item>& Weak){
        if(auto* Part=Weak.Get()){
            Part->SetVisibility(false);
            if(Part->IsSimulatingPhysics())Part->SetSimulatePhysics(false);
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->DestroyComponent();
        }
        Weak.Reset();
    }
    void Cancel(){
        if(Pending)Pending->Cancelled.store(true);
        Pending=nullptr;
    }
    void Start(){
        Pending=MakeShared<FBuild,ESPMode::ThreadSafe>();
        Pending->Serial=Serial;
        AsyncTask(ENamedThreads::AnyBackgroundThreadNormalTask,
            [Work=Pending,Original=Rest,Snapshot=Damage,Gap=Clearance,Hit=Latest](){
                Work->Compute(Snapshot,*Original,Gap,Hit);
                Work->Ready.store(true,std::memory_order_release);
            });
    }
    void ClearOwner(FShieldBody& Ground){
        if(!ClearClaim)return;
        Ground.Tracking=Ground.Released=ClearClaim=false;
        Ground.Carry=FVector::ZeroVector;
    }
    void Remember(Item* Original){
        if(auto* Hand=Original->GetAttachParent()){
            Parent=Hand;Socket=Original->GetAttachSocketName();
            Mount=Original->GetRelativeTransform();
        }
    }
    static void Disable(Item* Original){
        Original->SetVisibility(false);
        if(Original->IsSimulatingPhysics())Original->SetSimulatePhysics(false);
        Original->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    }

    // Use the one existing D04 body while the worker and render buffers are
    // pending. The ordinary severance/death paths see the same Released bit.
    void Claim(FShieldBody& Ground,Item* Original,const Sand::Fighter& F,const Sand::Relic& Drop){
        Claimed=true;Floor=F.p.z*100.;
        if(!Ground.Released){
            auto Kick=Drop;
            if(!Kick.active){
                const auto& Pose=Ground.Tracking?Ground.LastHeld:Original->GetComponentTransform();
                const double Speed=.82+Sand::cap(Latest.energy/175.f)*1.65;
                const FVector Velocity=Pose.TransformVectorNoScale(
                    WorldPoint(Latest.local.relative.unit())*(.01*Speed))+FVector::UpVector*.35;
                Kick.active=true;
                Kick.v={float(Velocity.X),float(Velocity.Y),float(Velocity.Z)};
            }
            Ground.Drop(Original,F,Kick);
            Ground.Released=true;
        }
    }
    static Item* Stage(Item* Original,const FSurface& Surface,bool Attached){
        auto* Part=NewObject<Item>(Original->GetOwner());
        if(!Part)return nullptr;
        if(Attached)Part->SetupAttachment(Original);
        else Part->SetWorldTransform(Original->GetComponentTransform());
        Part->SetVisibility(false);
        Part->SetGenerateOverlapEvents(false);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetMaterial(0,Original->GetMaterial(0));
        Part->SetProcMeshSection(0,Surface.Section);
        Part->RegisterComponent();
        return Part;
    }
    void PaintFace(Item* Original,const FSurface& Surface){
        if(auto* Next=Stage(Original,Surface,true)){
            Remove(Paint);
            Original->SetMeshSectionVisible(0,false);
            Paint=Next;
            Next->SetVisibility(Original->IsVisible());
        }
    }
    bool Publish(Item* Original,const Sand::Fighter& F,const FShieldBody& Ground){
        if(Staged<2||Staged!=Pending->Count)return false;
        FTransform Start[3];
        FVector Velocity[3],Spin[3];
        const bool Flying=Original->IsSimulatingPhysics();
        auto Pose=Flying||!Ground.Tracking?Original->GetComponentTransform():Ground.LastHeld;
        Pose.SetScale3D(FVector::OneVector);
        for(int I=0;I<Staged;++I){
            const auto& Surface=Pending->Surface[I];
            if(!Shards[I].Get()||Surface.Hull.Num()<4)return false;
            const FVector Center=Pose.TransformPosition(Surface.Center);
            Start[I]=Pose;
            Start[I].SetLocation(Center+Pose.TransformVectorNoScale(Surface.Offset));
            Velocity[I]=(Flying?Original->GetPhysicsLinearVelocityAtPoint(Center):
                           Ground.Carry.GetClampedToMaxSize(235))+Pose.TransformVectorNoScale(Surface.Scatter);
            Spin[I]=(Flying?Original->GetPhysicsAngularVelocityInDegrees():FVector::ZeroVector)+
                    Pose.TransformVectorNoScale(Surface.Spin);
        }
        // All sections exist before the handoff. Retire the single visible
        // mesh and its collision before enabling any of the split pieces.
        Disable(Original);
        Original->SetMeshSectionVisible(0,false);
        Remove(Paint);
        const bool Heavy=Kit==Sand::School::Murmillo||Kit==Sand::School::Secutor;
        for(int I=0;I<Staged;++I){
            auto* Part=Shards[I].Get();
            const auto& Surface=Pending->Surface[I];
            Body[I].Hull=Surface.Hull;
            Body[I].Tracking=true;
            Body[I].LastHeld=Start[I];
            Part->SetWorldTransform(Start[I]);
            Part->SetVisibility(true);
            Body[I].Drop(Part,F,{});
            Part->SetMassOverrideInKg(NAME_None,(Heavy?7.9f:4.35f)*Surface.Share);
            Part->SetLinearDamping(.59f);
            Part->SetAngularDamping(2.20f);
            Part->SetPhysicsLinearVelocity(Velocity[I].GetClampedToMaxSize(890));
            Part->SetPhysicsAngularVelocityInDegrees(Spin[I].GetClampedToMaxSize(720));
        }
        Published=Staged;
        return true;
    }
    void Settle(float Dt){
        for(int I=0;I<Published;++I){
            auto* Part=Shards[I].Get();
            if(!Part||!Part->IsSimulatingPhysics()||!Part->IsAnyRigidBodyAwake()||
               Part->GetPhysicsLinearVelocity().SizeSquared()>9||
               Part->GetPhysicsAngularVelocityInDegrees().SizeSquared()>64){
                Quiet[I]=0;continue;
            }
            Quiet[I]+=Sand::cap(Dt,0,.1f);
            if(Quiet[I]<.36f)continue;
            Quiet[I]=0;
            double Lowest=1.e8;
            const auto& T=Part->GetComponentTransform();
            for(const auto& P:Body[I].Hull)Lowest=FMath::Min(Lowest,T.TransformPosition(P).Z);
            // No pose overwrite. D04's ordinary foot contact may wake it again.
            if(Lowest>=Floor-.6&&Lowest<Floor+1.8)Part->PutAllRigidBodiesToSleep();
        }
    }
    void AbortStage(){
        for(auto& Part:Shards)Remove(Part);
        Staged=0;Pending=nullptr;
        UE_LOG(LogTemp,Warning,TEXT("SHIELD_SPLIT skipped, retaining existing physical shield"));
    }

public:
    // Capture the painted mesh once, after the ally tint and before M is reused.
    void Capture(const Sand::Mesh& M,Item* Original,Sand::School School){
        Reset();
        Source=Original;Parent.Reset();Rest=nullptr;Kit=School;
        RetiredBout=RetiredId=0;
        if(!Original||!Sand::usesShield(Kit)||!M.data||M.size<3||M.size%3)return;
        Remember(Original);
        Rest=MakeShared<FRest,ESPMode::ThreadSafe>();
        for(int I=0;I<M.size;++I){
            const auto& V=M.data[I];
            Rest->Mesh.put(V.p,V.n,V.color);
        }
    }
    bool Contact(unsigned Round,unsigned Identity,unsigned ContactId,const G::Result& Result,
                 float ClearanceM=0){
        if(!Rest||!Source.Get()||!Identity||!ContactId||!Result.accepted||
           (ExpectedId&&(ExpectedId!=Identity||ExpectedBout!=Round))||
           (Missing&&!Result.shieldBroke)||(ShieldId&&(ShieldId!=Identity||Bout!=Round)))return false;
        Damage.equip(Round,Identity,Kit);
        if(!Damage.record(Round,Identity,ContactId,Result))return false;
        Bout=Round;ShieldId=Identity;Serial=ContactId;Latest=Result;Clearance=ClearanceM;
        RetiredBout=RetiredId=0;
        // Accumulate normal strikes while one section is in flight. A fracture
        // supersedes that work immediately, without waiting or publishing it.
        if(Result.shieldBroke)Cancel();
        if(!Pending)Start();
        return true;
    }
    void Step(FShieldBody& Ground,const Sand::Fighter& F,const Sand::Relic& Drop,const G& Gear,
              bool Posture=false){
        ClearOwner(Ground);
        auto* Original=Source.Get();
        if(!Original||!Original->GetOwner()||!Original->GetWorld()){
            if(Rest){Reset(Ground);Rest=nullptr;}
            return;
        }
        if(!Rest)return;
        if(ShieldId&&(Gear.bout!=Bout||Gear.shieldId!=ShieldId||F.school!=Kit||
           ((Latest.shieldBroke||Missing)&&!Gear.shieldBroken)))Reset(Ground);
        const bool Same=ExpectedBout==Gear.bout&&ExpectedId==Gear.shieldId;
        ExpectedBout=Gear.bout;ExpectedId=Gear.shieldId;
        if(F.school!=Kit||!Gear.shieldId)return;
        if(!Claimed&&!Missing)Remember(Original);
        if(!Gear.shieldBroken||RetiredBout!=Gear.bout||RetiredId!=Gear.shieldId)
            RetiredBout=RetiredId=0;
        // The host's posture model has no blade sweep. Show its two fatigue
        // thresholds and the final split through the same staged hand-off.
        // A late observer starts at the current stage, never relaunching it.
        const int Level=Gear.shieldBroken?3:Gear.shieldWear>=.70f?2:Gear.shieldWear>=.35f?1:0;
        if(Posture&&Same&&Level>GuardStage&&!Latest.shieldBroke&&!RetiredId&&!Missing){
            const auto& Touch=F.touch(F.touchSerial);
            // Snapshots carry one touch. A later wound in the same sample
            // can replace the guard. Keep the irreversible state transition
            // but never credit the wound with a measured block.
            const bool Guarded=F.touchSerial&&Touch.serial==F.touchSerial&&Touch.guarded&&!Touch.parried;
            const int Sector=Guarded?Sand::Fighter::armorIndex(Touch.zone,Touch.right):1;
            Damage.equip(Gear.bout,Gear.shieldId,Kit);
            if(Damage.stance(Gear.bout,Gear.shieldId,Serial+1,Sector,Gear.shieldWear,Gear.shieldBroken,Latest)){
                Bout=Gear.bout;ShieldId=Gear.shieldId;++Serial;Clearance=0;
                if(Gear.shieldBroken)Cancel();
                if(!Pending)Start();
            }
        }
        GuardStage=Level;
        // A newly fitted rig may inherit broken gear without its old impact.
        // Do not invent a second launch or allow a visible new shield.
        if(Gear.shieldBroken&&!Latest.shieldBroke&&!RetiredId){
            if(!Missing){
                Cancel();Remove(Paint);
                ShieldId=Gear.shieldId;Bout=Gear.bout;
                Original->SetMeshSectionVisible(0,false);
                Disable(Original);Ground.Released=Missing=true;
            }
            if(Original->IsVisible())Original->SetVisibility(false);
            return;
        }
        if(Missing&&Latest.shieldBroke){
            Missing=Ground.Released=false;
            Original->SetMeshSectionVisible(0,true);Original->SetVisibility(true);
        }
        if(Published){
            if(Original->IsVisible())Original->SetVisibility(false);
            Settle(Original->GetWorld()->GetDeltaSeconds());
            return;
        }
        if(auto* Layer=Paint.Get())Layer->SetVisibility(Original->IsVisible());
        if(!ShieldId)return;
        if(Latest.shieldBroke&&!Claimed)Claim(Ground,Original,F,Drop);
        if(!Pending||!Pending->Ready.load(std::memory_order_acquire))return;
        if(Pending->Serial!=Serial){Pending=nullptr;Start();return;}
        if(!Pending->Count){AbortStage();return;}
        if(!Latest.shieldBroke){
            PaintFace(Original,Pending->Surface[0]);
            Pending=nullptr;return;
        }
        // One hidden section per game frame. Only the final frame transfers
        // the existing body and makes all prepared pieces visible together.
        auto* Next=Stage(Original,Pending->Surface[Staged],false);
        if(!Next){AbortStage();return;}
        Shards[Staged++]=Next;
        if(Staged==Pending->Count){
            if(!Publish(Original,F,Ground)){AbortStage();return;}
            Pending=nullptr;
        }
    }
    void Collect(FLooseGuards& Free)const{
        for(int I=0;I<Published;++I)if(auto* Part=Shards[I].Get())Free.Add(Body[I],Part);
    }
    int Count()const{return Published;}

    void Reset(){
        Cancel();
        Remove(Paint);
        for(int I=0;I<3;++I){
            Remove(Shards[I]);Body[I]=FShieldBody{};Quiet[I]=0;
        }
        if(auto* Original=Source.Get()){
            if(ShieldId)Original->SetMeshSectionVisible(0,true);
            if(Claimed||Missing){
                Disable(Original);
                if(auto* Hand=Parent.Get()){
                    if(Original->GetAttachParent()!=Hand)
                        Original->AttachToComponent(Hand,FAttachmentTransformRules::KeepRelativeTransform,Socket);
                    Original->SetRelativeTransform(Mount);
                    Original->SetVisibility(true);
                }
            }
        }
        if(ShieldId){RetiredBout=Bout;RetiredId=ShieldId;}
        ExpectedBout=ExpectedId=0;GuardStage=0;
        ClearClaim|=Claimed||Missing;Claimed=Missing=false;
        Staged=Published=0;Bout=ShieldId=Serial=0;
        Latest={};Damage=Shape{};
    }
    void Reset(FShieldBody& Ground){Reset();ClearOwner(Ground);}
};
