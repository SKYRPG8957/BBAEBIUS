#include "ShieldHull.h"
#include "Scutum.h"

// The loose shield bears on the grip, rear braces and individual rim
// corners as it rolls. Add only real mesh vertices, once per loadout.
struct FShieldSupport {
    static bool Rails(Sand::School Kit){
        return Kit==Sand::School::Murmillo||Kit==Sand::School::Secutor;
    }
    // A smaller static vertex error did not produce stable rolling contacts
    // on tower shields. Keep their tested rail hull and solver as a pair.
    static void Released(Sand::ShieldHull& Hull,const Sand::Mesh& Model,Sand::School Kit,bool Distant){
        Hull.fit(Model);
        if(!Rails(Kit))Complete(Hull,Model,Kit,Distant);
    }
    // Also used in isolation to compare candidate hulls in CPU geometry tests.
    static void Complete(Sand::ShieldHull& Hull,const Sand::Mesh& Mesh,Sand::School Kit,bool Distant){
        using namespace Sand;
        const bool Tower=Rails(Kit);
        for(float Side:{-1.f,1.f}){
            // Steep slopes either side of the transverse grip.
            for(float Z:{-4.f,-8.f})Hull.addExtreme(Mesh,{0,Side,Z});
            if(!Tower)continue;
            // Long rails change supporting corner near the transverse axis.
            constexpr float HalfSector=Tau/(2*ShieldHull::Sectors);
            for(float X:{-HalfSector,0.f,HalfSector})
                for(float Z:{1.5f,1.6f,2.f,2.5f})Hull.addExtreme(Mesh,{X,Side,Z});
            for(float X:{-.30f,.30f})Hull.addExtreme(Mesh,{X,Side,2.5f});
        }
        if(!Tower&&!Distant){
            // The folded round rim uses 96 rays. The base hull samples 64.
            for(int I=0;I<Shieldwork::Sectors;++I)if((I*ShieldHull::Sectors)%Shieldwork::Sectors)
                for(float Z:{-.11f,.11f})Hull.addExtreme(Mesh,Shieldwork::ray(I)+Up*Z);
        }
    }
    template<class TBody,class TOptions>
    static void Settle(TBody& Body,const TOptions& Default){
        // A high angular speed at a thin edge needs more contact iterations
        // than a flat box. Keep global settings and any higher overrides.
        auto Count=[](int World,int Local,int Minimum){
            int Value=World>Local?World:Local;
            return static_cast<unsigned char>(Value>Minimum?Value:Minimum);
        };
        if(Default.PositionIterations>255||Default.VelocityIterations>255||Default.ProjectionIterations>255)return;
        Body.SetPositionSolverIterationCount(Count(Default.PositionIterations,Body.GetPositionSolverIterationCount(),12));
        Body.SetVelocitySolverIterationCount(Count(Default.VelocityIterations,Body.GetVelocitySolverIterationCount(),4));
        Body.SetProjectionSolverIterationCount(Count(Default.ProjectionIterations,Body.GetProjectionSolverIterationCount(),0));
        Body.SetOverrideIterationCounts(true);
    }
};

// A living character still has an animation-driven skeleton while falling.
// Transfer a bounded horizontal impulse to loose shields only, once per
// board and fall. Chaos keeps ownership of rotation and deck contact.
struct FShieldLanding {
    using Point=Sand::V;
    static constexpr int Sites=6;
    struct Pose { Point joint[Sites]{};unsigned mask=0; };
    struct Surface { float gap=-1;Point point{},velocity{}; };
    struct Hit { int site=-1;float t=2;Point point{},impulse{}; };
    Pose last{};
    unsigned touched[10]{};
    int serial=0,count=0;
    float age=-1;
    static bool active(const Sand::Fighter& f,float dt){
        return f.hp>0&&!f.mounted&&!f.headLost&&dt>=.0001f&&dt<=.1f&&
            f.trauma.falling()&&f.trauma.fallTime<=f.trauma.contact+.08f;
    }
    static unsigned mask(const Sand::Fighter& f){
        unsigned allowed=3; // pelvis and chest
        for(int i=0;i<2;++i){
            if(f.bothLegsLost||(!i&&f.legLost))continue;
            allowed|=1u<<(2+i);
            if(!f.ankle||int(f.rightFoot)!=i)allowed|=1u<<(4+i);
        }
        return allowed;
    }
    static bool finite(Point p){return std::isfinite(Sand::dot(p,p));}
    bool follow(const Sand::Fighter& f,const Pose& now,float dt){
        if(!active(f,dt)){*this={};return false;}
        if(serial==f.trauma.sequence&&age==f.trauma.fallTime)return false;
        if(serial!=f.trauma.sequence||age>f.trauma.fallTime||age<0){
            *this={};serial=f.trauma.sequence;age=f.trauma.fallTime;last=now;return false;
        }
        age=f.trauma.fallTime;
        return true;
    }
    template<class Query>
    Hit collide(unsigned id,const Pose& now,Point center,float mass,float dt,Query&& query){
        Hit earliest;
        if(!id||count>=10||!(mass>.5f&&mass<24.f&&dt>=.0001f&&dt<=.1f)||!finite(center))return earliest;
        for(int i=0;i<count;++i)if(touched[i]==id)return earliest;
        // Radii are the same as the impact rig. Mass is the effective
        // contribution of the approaching region, never the entire body.
        constexpr float radii[Sites]={.12f,.15f,.084f,.084f,.065f,.065f};
        constexpr float weight[Sites]={12,15,5,5,3.2f,3.2f};
        for(int i=0;i<Sites;++i)if(last.mask&now.mask&(1u<<i)){
            const auto start=last.joint[i],stop=now.joint[i],delta=stop-start;
            if(!finite(start)||!finite(stop)||(center-stop).len()>1.61f)continue;
            const float length=delta.len();
            if(length<.0001f||length>.75f||length>dt*18.f)continue;
            const auto velocity=delta*(1.f/dt);
            const int segments=int(ceilf(length/(radii[i]*.40f)));
            for(int j=0;j<=segments;++j){
                const float t=float(j)/segments;
                if(t>=earliest.t)break;
                const auto sample=start+delta*t;
                const Surface s=query(sample);
                if(!(s.gap>0&&s.gap<=radii[i])||!finite(s.point)||!finite(s.velocity))continue;
                const Point normal=(s.point-sample).unit(),relative=velocity-s.velocity;
                const float closing=Sand::dot(relative,normal);
                if(!(closing>.15f)||normal.z>.55f)continue;
                // Only the share of tangential momentum supported by the
                // existing shield material's friction can move a flat board.
                const Point shear=relative-normal*closing;
                Point drive=normal*closing+shear*fminf(1,.64f*closing/fmaxf(.0001f,shear.len()));
                drive.z=0;
                if(!(drive.len()>.12f&&Sand::dot(drive.unit(),relative)>.10f))continue;
                const float reduced=mass*weight[i]/(mass+weight[i]);
                earliest={i,t,s.point,drive.unit()*fminf(mass*1.75f,reduced*drive.len())};
                break;
            }
        }
        if(earliest.site>=0)touched[count++]=id;
        return earliest;
    }
};

#ifndef BBAEBIUS_SHIELD_SUPPORT_ONLY
#include "PhysicsEngine/BodyInstance.h"
#include "PhysicsSettingsCore.h"
#include "Components/SphereComponent.h"
#include "PhysicalMaterials/PhysicalMaterial.h"

// The combat model retains ownership of blocking and inventory. Once released,
// this mesh has one physical owner. Never overwrite Chaos with a centre-height
// animation, including when the fighter dies a few frames after losing an arm.
struct FShieldBody {
    FTransform LastHeld=FTransform::Identity;
    FVector Carry=FVector::ZeroVector;
    bool Tracking=false,Released=false;
    TArray<FVector> Hull;

    void Fit(const Sand::Mesh& Model,Sand::School Kit,int Variant,bool Distant){
        // Reuse only identical loadouts, including the cheaper far-crowd buckler.
        static TMap<int,TArray<FVector>> Shapes;
        const int Key=int(Kit)*64+(Variant+1)*2+int(Distant);
        if(auto* Existing=Shapes.Find(Key)){Hull=*Existing;return;}
        Sand::ShieldHull Support;
        FShieldSupport::Released(Support,Model,Kit,Distant);
        for(auto P:Support.points)Hull.Add(WorldPoint(P));
        if(Hull.Num()>=4)Shapes.Emplace(Key,Hull);
    }
    void Hold(UProceduralMeshComponent* Item){
        const FTransform Now=Item->GetComponentTransform();
        const double Dt=Item->GetWorld()->GetDeltaSeconds();
        if(Tracking&&Dt>.0001&&Dt<.12){
            FVector Motion=(Now.GetLocation()-LastHeld.GetLocation())/Dt;
            Carry=Motion.SizeSquared()<800.*800.?FMath::Lerp(Carry,Motion,.42):FVector::ZeroVector;
        }else Carry=FVector::ZeroVector;
        LastHeld=Now;Tracking=true;
    }
    void Drop(UProceduralMeshComponent* Item,const Sand::Fighter& F,const Sand::Relic& Event){
        if(Released||Hull.Num()<4||!Item->IsVisible())return;
        Released=true;
        const bool Heavy=FShieldSupport::Rails(F.school);
        auto Initial=Tracking?LastHeld:Item->GetComponentTransform();
        // The hand can be hidden this frame. Its zero scale is never inherited.
        Initial.SetScale3D(FVector::OneVector);
        const FVector Up=FVector::UpVector;
        const FVector Front=WorldPoint(F.face)*.01,Side=WorldPoint(F.face.right())*.01;
        double Z=1e8;
        for(FVector P:Hull)Z=FMath::Min(Z,Initial.TransformPosition(P).Z);
        const double Floor=F.p.z*100;
        if(Z<Floor+.42)Initial.AddToTranslation(Up*(Floor+.42-Z));
        Item->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
        Item->SetWorldTransform(Initial,false,nullptr,ETeleportType::TeleportPhysics);
        Item->bUseComplexAsSimpleCollision=false;
        Item->bUseAsyncCooking=false;
        Item->SetCollisionConvexMeshes({Hull});
        Item->SetGenerateOverlapEvents(false);
        Item->SetCollisionObjectType(ECC_PhysicsBody);
        Item->SetCollisionResponseToAllChannels(ECR_Ignore);
        for(auto Channel:{ECC_WorldStatic,ECC_Pawn,ECC_PhysicsBody})Item->SetCollisionResponseToChannel(Channel,ECR_Block);
        auto* Surface=NewObject<UPhysicalMaterial>(Item);
        Surface->Friction=.64f;Surface->Restitution=.16f;
        Item->SetPhysMaterialOverride(Surface);
        Item->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        Item->SetUseCCD(true);
        Item->SetMassOverrideInKg(NAME_None,Heavy?7.9f:4.35f);
        Item->SetMaxDepenetrationVelocity(NAME_None,100.f);
        Item->SetLinearDamping(.46f);Item->SetAngularDamping(1.55f);
        Item->SetSimulatePhysics(true);
        auto* Simulation=Item->GetBodyInstance(NAME_None,false);
        if(Simulation&&!Heavy)FShieldSupport::Settle(*Simulation,UPhysicsSettingsCore::Get()->SolverOptions);
        const FVector Push=Event.active?WorldPoint(Event.v):Front*43-Side*77+Up*25;
        Item->SetPhysicsLinearVelocity(Push+Carry.GetClampedToMaxSize(235)*.55+
            Initial.GetUnitAxis(EAxis::Z)*FMath::Min(86.,Push.Size()*.52));
        Item->SetPhysicsAngularVelocityInDegrees(Side*(Heavy?-180:-246)+Front*74+Up*65);
        UE_LOG(LogTemp,Display,TEXT("SHIELD_FREE convex=%d chaos=%d heavy=%d pos=%d vel=%d"),
            Hull.Num(),int(Item->IsSimulatingPhysics()),int(Heavy),
            Simulation?Simulation->GetPositionSolverIterationCount():-1,
            Simulation?Simulation->GetVelocitySolverIterationCount():-1);
    }
    // QA samples the rendered vertices, not the collider radius.
    static double Lowest(UProceduralMeshComponent* Item){
        const auto& World=Item->GetComponentTransform();
        const auto* Part=Item->GetProcMeshSection(0);
        double Low=1.e8;
        if(Part)for(auto& Vertex:Part->ProcVertexBuffer)
            Low=FMath::Min(Low,World.TransformPosition(Vertex.Position).Z);
        return Low;
    }
};

// Only free shields participate. The list belongs to this game frame and
// cannot keep a destroyed actor, a previous match or another world alive.
struct FLooseGuards {
    UProceduralMeshComponent* Pieces[10]{};
    int Count=0;
    void Add(const FShieldBody& Body,UProceduralMeshComponent* Item){
        if(Body.Released&&Item&&Item->IsSimulatingPhysics()&&Count<10)Pieces[Count++]=Item;
    }
};
struct FGearFeet {
    struct FProbe {
        FVector Previous=FVector::ZeroVector;
        float Radius=0;
        bool Valid=false;
    } Feet[2][2]{};
    float Recovery[2]{};
    int Pushes=0;
    FShieldLanding Landing;
    void Land(const Sand::Fighter& F,const FLooseGuards& Free,float Dt,USkeletalMeshComponent* Skin){
        using L=FShieldLanding;
        if(!Skin||!Free.Count||!L::active(F,Dt)){Landing={};return;}
        auto Point=[](FVector P){return Sand::V{float(P.X*.01),float(P.Y*.01),float(P.Z*.01)};};
        auto Socket=[&](FName Bone){return Point(Skin->GetSocketLocation(Bone));};
        L::Pose Now;
        Now.mask=L::mask(F);
        Now.joint[0]=Socket(TEXT("pelvis"));
        Now.joint[1]=Sand::mix(Socket(TEXT("spine_01")),Socket(TEXT("neck_01")),.5f);
        for(int I=0;I<2;++I){
            if(Now.mask&(1u<<(2+I)))Now.joint[2+I]=Socket(I?TEXT("calf_r"):TEXT("calf_l"));
            if(Now.mask&(1u<<(4+I)))Now.joint[4+I]=Sand::mix(Now.joint[2+I],
                Socket(I?TEXT("foot_r"):TEXT("foot_l")),.5f);
        }
        if(!Landing.follow(F,Now,Dt))return;
        for(int K=0;K<Free.Count;++K){
            auto* ShieldBody=Free.Pieces[K];
            if(!ShieldBody||!ShieldBody->IsSimulatingPhysics())continue;
            const auto Center=Point(ShieldBody->GetComponentLocation());
            if((Center-F.p).len()>2.8f)continue;
            const auto Touch=Landing.collide(ShieldBody->GetUniqueID(),Now,Center,ShieldBody->GetMass(),Dt,
                [&](Sand::V P){
                    FVector Surface=WorldPoint(P);
                    const float Gap=ShieldBody->GetClosestPointOnCollision(WorldPoint(P),Surface);
                    if(Gap<=0.f||Gap>15.f)return L::Surface{};
                    return L::Surface{Gap*.01f,Point(Surface),Point(ShieldBody->GetPhysicsLinearVelocityAtPoint(Surface))};
                });
            if(Touch.site<0)continue;
            ShieldBody->WakeAllRigidBodies();
            ShieldBody->AddImpulseAtLocation(WorldPoint(Touch.impulse),WorldPoint(Touch.point));
#if !UE_BUILD_SHIPPING
            UE_LOG(LogTemp,Display,TEXT("SHIELD_LANDING drop=%d site=%d impulse=%.3f"),
                Landing.serial,Touch.site,Touch.impulse.len());
#endif
        }
        Landing.last=Now;
    }
    // Use finite foot mass and the actual free hull. An infinite mass proxy
    // crossing the rim can launch a shield several metres from a walking step.
    static bool Nudge(UPrimitiveComponent* Body,const FProbe& Foot,FVector Goal,float Dt){
        FVector From=Foot.Previous,Delta=Goal-From;
        if(Dt<.0001f||Dt>.12f||Delta.SizeSquared()<.0025||Delta.SizeSquared()>65*65||
           FVector::DistSquared(Body->GetComponentLocation(),Goal)>145*145)return false;
        const int Count=FMath::Clamp(FMath::CeilToInt(Delta.Size()/(.72*Foot.Radius)),1,20);
        const FVector Heading=(Body->GetComponentLocation()-From).GetSafeNormal2D();
        for(int K=0;K<=Count;K++){
            FVector Test=From+Delta*(double(K)/Count),Point=Test;
            const float D=Body->GetClosestPointOnCollision(Test,Point);
            if(D<0||D>Foot.Radius+.4f)continue;
            if(D<=.001f)Point=Test;
            FVector Travel=Delta/Dt;
            FVector Relative=Travel-Body->GetPhysicsLinearVelocityAtPoint(Point);
            const double Closing=FMath::Min(480.,FVector::DotProduct(Heading,Relative));
            if(Closing<9)continue;
            const double Mass=FMath::Max(1.f,Body->GetMass());
            const double Eff=2.6*Mass/(2.6+Mass);
            FVector Kick=(Heading+FVector::UpVector*FMath::Clamp(Travel.Z*.0007,-.02,.16))*(Closing*Eff);
            Body->WakeAllRigidBodies();
            Body->AddImpulseAtLocation(Kick,Point);
            return true;
        }
        return false;
    }
    void Step(const Sand::Fighter& F,const FArenaGroundResult& Pose,const FLooseGuards& Free,float Dt,
              USkeletalMeshComponent* Skin=nullptr){
        Land(F,Free,Dt,Skin);
        for(int I=0;I<2;++I){
            Recovery[I]=FMath::Max(0.f,Recovery[I]-Dt);
            const bool Absent=F.hp<=0||F.mounted||F.bothLegsLost||(!I&&F.legLost)||
                (F.ankle&&int(F.rightFoot)==I)||!Pose.Evaluated;
            for(int J=0;J<2;++J){
                auto& Probe=Feet[I][J];
                if(Absent){Probe.Valid=false;continue;}
                const FVector Goal=J?Pose.ToeBox[I]:Pose.Heel[I]+FVector(0,0,4.75);
                if(Probe.Valid&&Recovery[I]<=0)for(int K=0;K<Free.Count;K++){
                    if(Nudge(Free.Pieces[K],Probe,Goal,Dt)){
                        Recovery[I]=.22f;++Pushes;
                        break;
                    }
                }
                Probe={Goal,J?5.4f:5.f,true};
            }
        }
    }
};
#endif // BBAEBIUS_SHIELD_SUPPORT_ONLY
