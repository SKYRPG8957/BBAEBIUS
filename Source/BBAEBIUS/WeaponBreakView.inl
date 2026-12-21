#pragma once
#include "WeaponFracture.h"
#include <atomic>
#ifndef BBAEBIUS_WEAPON_VIEW_TEST
#include "Async/Async.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#endif
namespace Sand {
#include "GearStress.h"
}

// One view per right-hand weapon. Shield, net, sling and the gameplay attack
// latch have their own owners. Only the immutable geometry crosses threads.
struct FWeaponBreakView {
private:
    using Item=UProceduralMeshComponent;
    using G=Sand::GearStress;
    using Split=Sand::WeaponFracture;
    template<class T>using Shared=TSharedPtr<T,ESPMode::ThreadSafe>;
    struct FInput {
        Sand::Mesh Mesh;
        TArray<FProcMeshVertex> Source;
    };
    struct FSurface {
        FProcMeshSection Section;
        TArray<TArray<FVector>> Shapes;
        FVector Center=FVector::ZeroVector;
        float Mass=0;
        void Build(const Split::Piece& Piece,const FInput& Input){
            Center=WorldPoint(Piece.center);Mass=Piece.mass;
            for(int I=0;I<Piece.groups;++I){
                auto& Points=Shapes.AddDefaulted_GetRef();
                for(const auto P:Piece.hull[I].points)Points.Add(WorldPoint(P)-Center);
            }
            Section.bEnableCollision=false;
            Section.bSectionVisible=true;
            Section.ProcVertexBuffer.Reserve(Piece.mesh.size);
            Section.ProcIndexBuffer.Reserve(Piece.mesh.size);
            for(int I=0;I<Piece.mesh.size;++I){
                auto& Out=Section.ProcVertexBuffer.AddDefaulted_GetRef();
                const auto Ref=Piece.source[I];
                const auto& V=Piece.mesh.data[I];
                const FVector P=WorldPoint(V.p);
                if(Ref.a>=0){
                    const auto& A=Input.Source[Ref.a];
                    Out=A;
                    if(Ref.a!=Ref.b){
                        const auto& B=Input.Source[Ref.b];
                        Out.UV0=A.UV0+(B.UV0-A.UV0)*double(Ref.t);
                        Out.Normal=WorldPoint(V.n)*.01;
                        const FVector X=A.Tangent.TangentX+
                            (B.Tangent.TangentX-A.Tangent.TangentX)*double(Ref.t);
                        Out.Tangent=FProcMeshTangent((X-Out.Normal*(X|Out.Normal)).GetSafeNormal(),
                                                    A.Tangent.bFlipTangentY);
                    }
                }else{
                    const unsigned C=V.color;
                    auto Linear=FLinearColor::FromSRGBColor(FColor(C>>16,(C>>8)&255,C&255));
                    Linear.A=C==Sand::Iron||C==Sand::Steel||C==Sand::Silver||C==Sand::Gilt?.79f:.03f;
                    Out.Color=Linear.ToFColor(false);
                    Out.Normal=WorldPoint(V.n)*.01;
                    Out.UV0=FVector2D(P.X/19.+.5,P.Y/19.+.5);
                    const FVector X=FVector::ForwardVector;
                    Out.Tangent=FProcMeshTangent((X-Out.Normal*(X|Out.Normal)).GetSafeNormal(),Out.Normal.Z<0);
                }
                Out.Position=P-Center;
                Section.SectionLocalBox+=Out.Position;
                Section.ProcIndexBuffer.Add(I%3==0?I:I%3==1?I+1:I-1);
            }
        }
    };
    struct FModel {
        FSurface Grip,Tip;
        std::atomic<bool> Ready{false};
        bool Valid=false;
    };
    Shared<FModel> Model;
    TWeakObjectPtr<Item> Source,Grip,Tip;
    TWeakObjectPtr<USceneComponent> Hand;
    Sand::School Kit=Sand::School::Open;
    FTransform Last=FTransform::Identity,Impact=FTransform::Identity;
    FVector Carry=FVector::ZeroVector,Travel=FVector::ZeroVector,Normal=FVector::ZeroVector;
    FVector EventCarry=FVector::ZeroVector;
    float Energy=0,Quiet[2]{},TipCm=0;
    unsigned Bout=0,WeaponId=0,Serial=0,RetiredBout=0,RetiredId=0;
    bool Tracking=false,Active=false,Launched=false,Released=false,Failed=false;

    // Local centimetres. The grip, future stump and bevel stay rigid. A
    // supported quadratic curve has zero displacement and slope at its root.
    // Work from the unmodified source each time, never from a bent previous
    // frame. Only two render updates are needed per significant lateral hit.
    Shared<FProcMeshSection> Straight;
    Shared<FSurface> CurvedTip;
    FVector Bend=FVector::ZeroVector,Shown=FVector::ZeroVector;
    float RootCm=0,BendPeak=0,Spring=0;
    unsigned BendId=0;
    bool Blade=false;
    FVector Warp(FVector P,FVector Span,FVector& Slope)const{
        const double Length=TipCm-RootCm;
        if(P.Z<=RootCm||Length<1.){Slope=FVector::ZeroVector;return P;}
        const double U=(P.Z-RootCm)/Length;
        // A decorative tip may project slightly beyond the contact capsule.
        // Continue the tangent there rather than pinching the final cap.
        const double W=U<=1.?U*U:2.*U-1.;
        Slope=Span*((U<1.?U:1.)*2./Length);
        return P+Span*W;
    }
    float Deform(FProcMeshSection& Output,FVector Pivot,FVector Span)const{
        double Peak=0;
        for(auto& V:Output.ProcVertexBuffer){
            const auto P=V.Position+Pivot;
            if(P.Z<=RootCm)continue;
            FVector D;
            const auto Q=Warp(P,Span,D);
            V.Position=Q-Pivot;
            Output.SectionLocalBox+=V.Position;
            const auto Diff=Q-P;
            if(Diff.SizeSquared()>Peak)Peak=Diff.SizeSquared();
            // Apply inverse-transpose to normals and forward derivative to
            // tangents. The original UVs, colours, winding and seam splits
            // all remain in their original source slots.
            const FVector N=(V.Normal-FVector::UpVector*(V.Normal|D)).GetSafeNormal();
            FVector T=V.Tangent.TangentX+D*V.Tangent.TangentX.Z;
            T=T-N*(T|N);
            if(T.SizeSquared()<1.e-8)
                T=(FMath::Abs(N.Z)>.9?FVector::ForwardVector:FVector::UpVector)^N;
            V.Normal=N;V.Tangent=FProcMeshTangent(T.GetSafeNormal(),V.Tangent.bFlipTangentY);
        }
        return sqrtf(float(Peak));
    }
    void ShowBend(Item* Original,FVector Span){
        if(!Straight)return;
        auto Section=*Straight;
        Shown=Span;
        BendPeak=Deform(Section,FVector::ZeroVector,Span);
        Original->SetProcMeshSection(0,Section);
    }
    bool Flex(Item* Original,unsigned ContactId,const G::Result& Hit,Sand::V BladeVelocity,Sand::V WorldNormal){
        if(!(Hit.sideLoad>.08f&&Hit.sideLoad<=1&&Hit.energy>0)||WorldNormal.len()<.001f||
           Original->IsSimulatingPhysics()||!Original->IsVisible())return false;
        const auto& Pose=Original->GetComponentTransform();
        if(Pose.ContainsNaN()||Pose.GetScale3D().IsNearlyZero())return false;
        auto Reaction=WorldPoint(WorldNormal).GetSafeNormal();
        if((Reaction|WorldPoint(BladeVelocity))>0)Reaction=Reaction*(-1.);
        const double X=Reaction|Pose.GetUnitAxis(EAxis::X);
        const double Y=Reaction|Pose.GetUnitAxis(EAxis::Y);
        const FVector Side{X,Blade?0.:Y,0.};
        if(Side.SizeSquared()<.08)return false;
        if(!Straight){
            const auto* Section=Original->GetProcMeshSection(0);
            if(!Section||!Section->bSectionVisible||Section->ProcVertexBuffer.Num()<3)return false;
            Straight=MakeShared<FProcMeshSection,ESPMode::ThreadSafe>();
            *Straight=*Section;
        }
        BendId=ContactId;
        // The permanent set remains below the active collision radius. The
        // brief elastic peak is confined to an already consumed attack.
        const double Limit=Blade?2.45:1.35;
        const double Strength=Hit.sideLoad*Hit.sideLoad;
        const auto Direction=Side.GetSafeNormal();
        Bend=(Bend+Direction*(Limit*.76*Strength)).GetClampedToMaxSize(Limit);
        const auto Peak=(Bend+Direction*(Limit*.49*Hit.sideLoad)).GetClampedToMaxSize(Limit*1.24);
        ShowBend(Original,Peak);
        Spring=.082f;
        return true;
    }
    const FSurface& TipModel()const{return CurvedTip?*CurvedTip:Model->Tip;}
    void PreserveTip(){
        if(!Straight||Shown.IsNearlyZero()||CurvedTip)return;
        CurvedTip=MakeShared<FSurface,ESPMode::ThreadSafe>();
        *CurvedTip=Model->Tip;
        auto& TipSurface=*CurvedTip;
        Deform(TipSurface.Section,TipSurface.Center,Shown);
        for(auto& Hull:TipSurface.Shapes)for(auto& P:Hull){
            FVector D;
            P=Warp(TipSurface.Center+P,Shown,D)-TipSurface.Center;
        }
    }

    static void Destroy(TWeakObjectPtr<Item>& Handle){
        if(auto* Part=Handle.Get()){
            Part->SetVisibility(false);
            if(Part->IsSimulatingPhysics())Part->SetSimulatePhysics(false);
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->DestroyComponent();
        }
        Handle.Reset();
    }
    static FTransform Centered(FTransform Pose,const FSurface& Surface){
        Pose.SetScale3D(FVector::OneVector);
        Pose.SetLocation(Pose.TransformPosition(Surface.Center));
        return Pose;
    }
    static Item* Make(Item* Original,const FSurface& Surface,FTransform Pose,bool Held){
        auto* Part=NewObject<Item>(Original->GetOwner());
        if(!Part)return nullptr;
        if(Held){
            Part->SetupAttachment(Original);
            Part->SetRelativeLocation(Surface.Center);
        }else Part->SetWorldTransform(Centered(Pose,Surface));
        Part->SetVisibility(false);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetGenerateOverlapEvents(false);
        Part->SetMaterial(0,Original->GetMaterial(0));
        Part->SetProcMeshSection(0,Surface.Section);
        Part->RegisterComponent();
        return Part;
    }
    static double Bottom(const FTransform& Pose,const FSurface& Surface){
        double Low=1.e8;
        for(const auto& Shape:Surface.Shapes)
            for(const auto& P:Shape)Low=FMath::Min(Low,Pose.TransformPosition(P).Z);
        return Low;
    }
    // Keep the old death drop's world-only collision. A loose blade must
    // never generate a second hit or displace a shield still in someone's hand.
    static void Drop(Item* Part,const FSurface& Surface,FTransform Pose,double Floor,
                     FVector Velocity,FVector Spin,bool Wood){
        Pose=Centered(Pose,Surface);
        const double Low=Bottom(Pose,Surface);
        if(Low<Floor+.42)Pose.AddToTranslation(FVector::UpVector*(Floor+.42-Low));
        if(Part->GetAttachParent())Part->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
        Part->SetWorldTransform(Pose,false,nullptr,ETeleportType::TeleportPhysics);
        Part->bUseComplexAsSimpleCollision=false;
        Part->bUseAsyncCooking=false;
        Part->SetCollisionConvexMeshes(Surface.Shapes);
        Part->SetCollisionObjectType(ECC_PhysicsBody);
        Part->SetCollisionResponseToAllChannels(ECR_Ignore);
        Part->SetCollisionResponseToChannel(ECC_WorldStatic,ECR_Block);
        auto* Material=NewObject<UPhysicalMaterial>(Part);
        Material->Friction=Wood?.61f:.48f;Material->Restitution=Wood?.12f:.21f;
        Part->SetPhysMaterialOverride(Material);
        Part->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        Part->SetUseCCD(true);
        Part->SetMassOverrideInKg(NAME_None,Surface.Mass);
        Part->SetMaxDepenetrationVelocity(NAME_None,95.f);
        Part->SetLinearDamping(.66f);
        Part->SetAngularDamping(2.1f);
        Part->SetVisibility(true);
        Part->SetSimulatePhysics(true);
        Part->SetPhysicsLinearVelocity(Velocity.GetClampedToMaxSize(1150));
        Part->SetPhysicsAngularVelocityInDegrees(Spin.GetClampedToMaxSize(990));
    }

    void Settle(Item* Part,const FSurface& Surface,float& Time,float Dt,double Floor){
        if(!Part||!Part->IsSimulatingPhysics()||!Part->IsAnyRigidBodyAwake()||
           Part->GetPhysicsLinearVelocity().SizeSquared()>9||
           Part->GetPhysicsAngularVelocityInDegrees().SizeSquared()>64){
            Time=0;return;
        }
        Time+=Sand::cap(Dt,0,.1f);
        if(Time<.36f)return;
        Time=0;
        const double Gap=Bottom(Part->GetComponentTransform(),Surface)-Floor;
        if(Gap>=-.6&&Gap<1.8)Part->PutAllRigidBodiesToSleep();
    }
    void Track(Item* Original,float Dt){
        const auto& Now=Original->GetComponentTransform();
        if(Now.ContainsNaN()||Now.GetScale3D().IsNearlyZero())return;
        if(Tracking&&Dt>.0001f&&Dt<.12f){
            const FVector Velocity=(Now.GetLocation()-Last.GetLocation())/Dt;
            Carry=Velocity.SizeSquared()<1000.*1000.?Velocity:FVector::ZeroVector;
        }else Carry=FVector::ZeroVector;
        Last=Now;Tracking=true;
    }
    void ThrowTip(Item* Original,double Floor,bool Wood){
        PreserveTip();
        auto* Part=Make(Original,TipModel(),Impact,false);
        if(!Part)return;
        Tip=Part;
        const auto Axis=Impact.GetUnitAxis(EAxis::Z);
        const FVector Incoming=Travel.SizeSquared()>1?Travel:EventCarry;
        const double Press=FMath::Min(0.,Incoming|Normal);
        const FVector Tangent=Incoming-Normal*Press;
        const double Force=Sand::cap(Energy/180.f);
        const FVector Velocity=Tangent*.42-Normal*(Press*.24)+Axis*(34+52*Force)+EventCarry*.18;
        const FVector Rotation=(Axis^Velocity)*1.5+Impact.GetUnitAxis(EAxis::X)*(61+Force*169)+Axis*72;
        Drop(Part,TipModel(),Impact,Floor,Velocity,Rotation,Wood);
        Launched=true;
    }

public:
    // Called after ForgePiece, before Armory reuses the scratch mesh for a
    // shield. Presplit on equip so a break never waits on geometry generation.
    void Capture(const Sand::Mesh& Mesh,Item* Original,Sand::School School,bool Mace){
        Reset();RetiredBout=RetiredId=0;
        Source=Original;Hand.Reset();Model=nullptr;Kit=School;
        if(!Original||!Sand::WeaponRemnant::profile(Kit,Mace).active()||
           !Mesh.data||Mesh.size<3||Mesh.size%3)return;
        const auto* Section=Original->GetProcMeshSection(0);
        if(!Section||Section->ProcVertexBuffer.Num()!=Mesh.size)return;
        Hand=Original->GetAttachParent();
        const auto Profile=Sand::WeaponRemnant::profile(Kit,Mace);
        TipCm=Profile.original*100.f;
        RootCm=Profile.length*100.f+4.f;
        Blade=!Profile.blunt;
        auto Input=MakeShared<FInput,ESPMode::ThreadSafe>();
        Input->Source=Section->ProcVertexBuffer;
        for(int I=0;I<Mesh.size;++I){
            const auto& V=Mesh.data[I];
            Input->Mesh.put(V.p,V.n,V.color);
        }
        Model=MakeShared<FModel,ESPMode::ThreadSafe>();
        AsyncTask(ENamedThreads::AnyBackgroundThreadNormalTask,[Input,Output=Model,School,Mace](){
            Split::Pieces Parts;
            if(Split::split(Input->Mesh,School,Mace,Parts)){
                Output->Grip.Build(Parts.held,*Input);
                Output->Tip.Build(Parts.free,*Input);
                Output->Valid=true;
            }
            Output->Ready.store(true,std::memory_order_release);
        });
    }
    // Use world-space C09a velocity in m/s and contact normal. The stored
    // GearStress contact is shield-local and cannot supply that world vector.
    bool Contact(unsigned Round,unsigned Identity,unsigned ContactId,const G::Result& Hit,
                 Sand::V BladeVelocity={},Sand::V WorldNormal={}){
        auto* Original=Source.Get();
        if(!Original||!Model||!Hand.Get()||Original->GetAttachParent()!=Hand.Get()||
           !ContactId||!Identity||Serial||Launched||Released||!Hit.accepted||
           (BendId&&ContactId<=BendId)||
           (WeaponId&&(Bout!=Round||WeaponId!=Identity))||
           !(Hit.energy>=0&&std::isfinite(Hit.energy)&&BladeVelocity.len()<1.e6f&&WorldNormal.len()<1.e6f))
            return false;
        if(!Hit.weaponBroke){
            if(!Flex(Original,ContactId,Hit,BladeVelocity,WorldNormal))return false;
            Bout=Round;WeaponId=Identity;
            return true;
        }
        Spring=0;
        const auto& Now=Original->GetComponentTransform();
        if(!Now.ContainsNaN()&&!Now.GetScale3D().IsNearlyZero())Impact=Now;
        else if(Tracking)Impact=Last;
        else return false;
        Bout=Round;WeaponId=Identity;Serial=ContactId;Energy=Hit.energy;
        RetiredId=RetiredBout=0;
        EventCarry=Carry;
        Travel=WorldPoint(BladeVelocity).GetClampedToMaxSize(2400);
        // A rotating wrist can launch a tip while the palm barely translates.
        // Sample the previous evaluated tip when no C09a velocity was available.
        if(Travel.SizeSquared()<=1&&Tracking&&Original->GetWorld()){
            const float Dt=Original->GetWorld()->GetDeltaSeconds();
            if(Dt>.0001f&&Dt<.12f){
                const auto TipPoint=FVector::UpVector*TipCm;
                const auto Speed=(Impact.TransformPosition(TipPoint)-Last.TransformPosition(TipPoint))/Dt;
                if(Speed.SizeSquared()<2400.*2400.)Travel=Speed;
            }
        }
        Normal=WorldPoint(WorldNormal).GetSafeNormal();
        if((Travel|Normal)>0)Normal=Normal*(-1);
        return true;
    }
    bool OwnsRelease()const{return Active;}
    // Game-thread observers only. References never survive Reset().
    Item* GripPart()const{return Grip.Get();}
    Item* TipPart()const{return Tip.Get();}
    // Section vertices of a fragment are local to its centre of mass.
    FVector SurfaceOrigin(bool TipSide)const{
        if(!Model||!Model->Ready.load(std::memory_order_acquire))return FVector::ZeroVector;
        return TipSide?Model->Tip.Center:Model->Grip.Center;
    }
    float BendCm()const{
        auto* Original=Source.Get();
        if(!Straight||!Original||!Original->IsVisible()||Grip.Get())return 0;
        const auto* Rendered=Original->GetProcMeshSection(0);
        return Rendered&&Rendered->bSectionVisible?BendPeak:0;
    }
    void Step(const G& Gear,const Sand::Fighter& F,bool LostHand){
        auto* Original=Source.Get();
        if(!Model)return;
        if(!Original||!Original->GetOwner()||!Original->GetWorld()||!Hand.Get()){
            Reset();Model=nullptr;return;
        }
        if(WeaponId&&(Gear.weaponId!=WeaponId||Gear.bout!=Bout||Kit!=F.edgeSchool()||
           ((Active||Serial)&&!Gear.weaponBroken)))Reset();
        if(!Gear.weaponId||F.edgeSchool()!=Kit||Original->GetAttachParent()!=Hand.Get())return;
        WeaponId=Gear.weaponId;Bout=Gear.bout;
        if(!Gear.weaponBroken||Bout!=RetiredBout||WeaponId!=RetiredId)RetiredBout=RetiredId=0;
        const float Dt=Original->GetWorld()->GetDeltaSeconds();
        if(!LostHand&&F.hp>0)Track(Original,Dt);
        if(!Gear.weaponBroken&&Spring>0&&!LostHand&&F.hp>0){
            Spring-=Sand::cap(Dt,0,.10f);
            if(Spring<=0)ShowBend(Original,Bend);
        }
        if(!Gear.weaponBroken||RetiredId||Failed)return;
        Active=true;
        if(!Model->Ready.load(std::memory_order_acquire))return;
        if(!Model->Valid){
            Failed=true;Active=false;
            UE_LOG(LogTemp,Warning,TEXT("WEAPON_BREAK invalid source, retaining original mesh"));
            return;
        }
        const double Floor=F.p.z*100.;
        const bool Wood=Kit==Sand::School::Hoplomachus||Kit==Sand::School::Retiarius;
        if(!Grip.Get()&&!Released){
            auto* Stub=Make(Original,Model->Grip,Last,true);
            if(!Stub)return;
            // Keep the visible hand component and socket as the C09a frame.
            // Only its full-length render section is superseded by the stub.
            Original->SetMeshSectionVisible(0,false);
            Grip=Stub;
        }
        if(Serial&&!Launched)ThrowTip(Original,Floor,Wood);
        if(auto* Stub=Grip.Get()){
            if(!Released&&(LostHand||F.hp<=0)){
                const auto Pose=Tracking?Last:Serial?Impact:Original->GetComponentTransform();
                Drop(Stub,Model->Grip,Pose,Floor,Carry*.66+Pose.GetUnitAxis(EAxis::X)*44,
                     Pose.GetUnitAxis(EAxis::Y)*220+FVector::UpVector*96,Wood);
                Released=true;
            }
            if(!Released)Stub->SetVisibility(Original->IsVisible());
        }
        if(Released&&Original->IsVisible())Original->SetVisibility(false);
        Settle(Tip.Get(),TipModel(),Quiet[0],Dt,Floor);
        if(Released)Settle(Grip.Get(),Model->Grip,Quiet[1],Dt,Floor);
    }
    void Reset(){
        Destroy(Tip);Destroy(Grip);
        if(auto* Original=Source.Get()){
            if(Straight)Original->SetProcMeshSection(0,*Straight);
            if(Active)Original->SetMeshSectionVisible(0,true);
            if(Released)Original->SetVisibility(true);
        }
        if(WeaponId&&(Serial||Active)){RetiredBout=Bout;RetiredId=WeaponId;}
        Straight=nullptr;CurvedTip=nullptr;
        Bend=Shown=FVector::ZeroVector;
        BendId=0;Spring=BendPeak=0;
        Bout=WeaponId=Serial=0;Energy=Quiet[0]=Quiet[1]=0;
        Active=Tracking=Released=Launched=Failed=false;
        Travel=Normal=Carry=EventCarry=FVector::ZeroVector;
        Last=Impact=FTransform::Identity;
    }
};
