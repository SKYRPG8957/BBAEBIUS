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

// One contact episode per walker and free board. Move the previous
// foot sample into the current mass frame before querying the real hull.
// Geometry is in metres, impulses are in kg m/s. No animation writes.
struct FShieldStride {
    using V=Sand::V;
    using Frame=Sand::GearStress::Frame;
    static constexpr int Sites=7; // heel, toe, ankle, three shin stations, knee
    struct Pose {
        V p[2*Sites]{};
        unsigned mask=0;
        static bool allowed(const Sand::Fighter& f,int side){
            return f.hp>0&&!f.headLost&&!f.mounted&&!f.bothLegsLost&&(side||!f.legLost)&&
                !(f.ankle&&int(f.rightFoot)==side);
        }
        void add(const Sand::Fighter& f,int side,V heel,V toe,V ankle,V knee){
            if(!allowed(f,side)||!finite(heel)||!finite(toe))return;
            const int k=side*Sites;
            p[k]=heel;p[k+1]=toe;mask|=3u<<k;
            const float shin=(knee-ankle).len();
            if(!(shin>.2f&&shin<.6f))return;
            for(int i=0;i<5;++i){
                p[k+2+i]=mix(ankle,knee,i*.25f);
                mask|=1u<<(k+2+i);
            }
        }
    };
    struct Board {
        Frame massFrame{};
        V inertia{};
        float mass=0;
        bool valid()const{
            return mass>.10f&&mass<24&&massFrame.valid()&&finite(massFrame.origin)&&
                inertia.x>.00001f&&inertia.y>.00001f&&inertia.z>.00001f&&finite(inertia);
        }
        float inverse(V point,V dir)const{
            const auto r=massFrame.vector(cross(point-massFrame.origin,dir));
            return 1/mass+r.x*r.x/inertia.x+r.y*r.y/inertia.y+r.z*r.z/inertia.z;
        }
    };
    struct Surface { float gap=-1;V point{}; };
    struct Hit { int site=-1;float time=2;V point{},impulse{}; };
    Frame before{};
    bool ready=false,latched=false;
    float clear=0,age=0;
    int side=-1;
    static bool finite(V p){return FShieldLanding::finite(p);}
    static float radius(int i){
        constexpr float size[Sites]={.050f,.054f,.065f,.067f,.069f,.073f,.084f};
        return size[i%Sites];
    }
    static V place(const Frame& b,V p){return b.origin+b.x*p.x+b.y*p.y+b.z*p.z;}
    bool repeated(int landingSite)const{
        return latched&&age<.12f&&landingSite>=2&&landingSite%2==side;
    }
    // Resolve at the measured surface normal. Friction carries only the
    // supported tangential share. A still or receding boot supplies no work.
    static V transfer(const Board& board,V sample,V v,V point,V surface,int station){
        if(!finite(surface)||!finite(point))return {};
        const V n=(point-sample).unit(),relative=v-surface;
        const float toward=dot(relative,n),closing=fminf(toward,dot(v,n));
        if(!(closing>.08f))return {};
        const V slip=relative-n*toward;
        V drive=n*closing+slip*fminf(1,.64f*closing/fmaxf(.0001f,slip.len()));
        drive.z=0;
        if(!(drive.len()>.10f))return {};
        const V dir=drive.unit();
        const float speed=fminf(fminf(dot(v,dir),dot(relative,dir)),fminf(4.8f,drive.len()));
        if(!(speed>.10f))return {};
        const float kg=station<2?2.6f:station==6?5.f:3.2f;
        const float inv=1/kg+board.inverse(point,dir);
        return dir*fminf(board.mass*1.75f,1.16f*speed/inv);
    }
    template<class Query,class Speed>
    Hit step(const Pose& old,const Pose& now,const Board& board,float dt,Query&& query,Speed&& velocity){
        Hit hit;
        if(!(dt>=.0001f&&dt<=.10f)||!board.valid()||!now.mask){*this={};return hit;}
        const Frame past=before;
        before=board.massFrame;
        if(!ready||(before.origin-past.origin).len()>.7f||dot(before.x,past.x)<0||
           dot(before.y,past.y)<0||dot(before.z,past.z)<0){
            ready=true;latched=false;clear=0;age=0;side=-1;return hit;
        }
        age+=dt;
        bool close=false;
        for(int i=0;i<2*Sites;++i){
            if(!(now.mask&(1u<<i)))continue;
            const V to=now.p[i];
            if((to-before.origin).len()>1.45f)continue;
            const float size=radius(i);
            if(latched){
                const auto nearest=query(to);
                if(nearest.gap>=0&&nearest.gap<size+.015f){close=true;break;}
                continue;
            }
            if(!(old.mask&(1u<<i)))continue;
            const V delta=to-old.p[i];
            const float length=delta.len();
            if(!(length>.10f*dt&&length<.65f&&length<=dt*16.f))continue;
            const V from=place(before,past.point(old.p[i]));
            const float span=(to-from).len();
            if(!(span>.00001f&&span<.84f))continue;
            const int count=int(ceilf(span/(size*.60f)));
            for(int j=0;j<=count;++j){
                float t=float(j)/count;
                if(t-1.f/count>=hit.time)break;
                Surface s=query(mix(from,to,t));
                if(!(s.gap>=0&&s.gap<=size))continue;
                // Refine entry on the outside of the convex body. A zero
                // distance for a point born inside gives no valid normal.
                if(j){
                    float lo=float(j-1)/count;
                    for(int m=0;m<5;++m){
                        const float h=(lo+t)*.5f;
                        const auto at=query(mix(from,to,h));
                        if(at.gap>=0&&at.gap<=size){t=h;s=at;}else lo=h;
                    }
                }
                if(t>=hit.time||!(s.gap>.00001f)||!finite(s.point))break;
                const V impulse=transfer(board,mix(from,to,t),delta*(1/dt),s.point,velocity(s.point),i%Sites);
                if(impulse.len()>.0001f)hit={i,t,s.point,impulse};
                break;
            }
        }
        if(hit.site>=0){
            latched=true;side=hit.site/Sites;age=clear=0;
        }else if(latched){
            clear=close?0.f:clear+dt;
            if(clear>=.055f)latched=false;
        }
        return hit;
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
    // Up to ten fighters with at most three released sections each.
    static constexpr int Capacity=30;
    UProceduralMeshComponent* Pieces[Capacity]{};
    FShieldStride::Board Boards[Capacity]{};
    int Count=0;
    static Sand::V Metric(FVector p){return {float(p.X*.01),float(p.Y*.01),float(p.Z*.01)};}
    void Add(const FShieldBody& Body,UProceduralMeshComponent* Item){
        if(!Body.Released||!Item||!Item->IsRegistered()||Item->GetAttachParent()||!Item->IsVisible()||
           !Item->IsSimulatingPhysics()||Item->GetCollisionEnabled()==ECollisionEnabled::NoCollision||Count>=Capacity)return;
        for(int I=0;I<Count;++I)if(Pieces[I]==Item)return;
        Pieces[Count]=Item;
        if(const auto* Instance=Item->GetBodyInstance()){
            const auto Frame=Instance->GetMassSpaceToWorldSpace();
            auto Axis=[&](EAxis::Type Id){return Metric(Frame.GetUnitAxis(Id)*100.);};
            auto& Board=Boards[Count];
            Board.massFrame={Metric(Frame.GetLocation()),Axis(EAxis::X),Axis(EAxis::Y),Axis(EAxis::Z)};
            Board.inertia=Metric(Instance->GetBodyInertiaTensor()*.01);
            Board.mass=Item->GetMass();
        }
        ++Count;
    }
};
struct FGearFeet {
    struct FProbe {
        FVector Previous=FVector::ZeroVector;
        float Radius=0;
        bool Valid=false;
    } Feet[2][2]{};
    struct FTrack {
        TWeakObjectPtr<UProceduralMeshComponent> Item;
        FShieldStride Contact;
        bool Seen=false;
    };
    TArray<FTrack> Tracks;
    FShieldStride::Pose Previous;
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
            // A trip can switch from walking to falling during a single
            // shin contact. Do not apply the same kick a second time.
            if(Tracks.ContainsByPredicate([&](const FTrack& Record){
                return Record.Item.Get()==ShieldBody&&Record.Contact.repeated(Touch.site);
            }))continue;
            ShieldBody->WakeAllRigidBodies();
            ShieldBody->AddImpulseAtLocation(WorldPoint(Touch.impulse),WorldPoint(Touch.point));
#if !UE_BUILD_SHIPPING
            UE_LOG(LogTemp,Display,TEXT("SHIELD_LANDING drop=%d site=%d impulse=%.3f"),
                Landing.serial,Touch.site,Touch.impulse.len());
#endif
        }
        Landing.last=Now;
    }
#if !UE_BUILD_SHIPPING
    // Diagnostic only. Read the evaluated joints even when a fall has
    // already disabled planting, without changing the landing solver.
    static void Inspect(const Sand::Fighter& F,const FLooseGuards& Free,USkeletalMeshComponent* Skin){
        static const bool Enabled=FParse::Param(FCommandLine::Get(),TEXT("ArenaShieldStrideProbe"));
        if(!Enabled||!Skin||!Free.Count)return;
        for(int I=0;I<2;++I){
            if(!FShieldStride::Pose::allowed(F,I))continue;
            const FName Calf=I?TEXT("calf_r"):TEXT("calf_l");
            const FName Ankle=I?TEXT("foot_r"):TEXT("foot_l");
            if(Skin->GetBoneIndex(Calf)==INDEX_NONE||Skin->GetBoneIndex(Ankle)==INDEX_NONE||
               Skin->IsBoneHiddenByName(Calf)||Skin->IsBoneHiddenByName(Ankle))continue;
            const auto A=Skin->GetSocketLocation(Ankle),B=Skin->GetSocketLocation(Calf);
            for(int K=0;K<Free.Count;++K){
                auto* Item=Free.Pieces[K];
                if(FVector::DistSquared(Item->GetComponentLocation(),A)>145*145)continue;
                float Gap=1.e6f;int Sample=-1;bool Inside=false;
                for(int J=0;J<5;++J){
                    FVector Contact;
                    const float D=Item->GetClosestPointOnCollision(FMath::Lerp(A,B,J*.25),Contact);
                    if(D<0)continue;
                    const float Margin=D-100*FShieldStride::radius(J+2);
                    if(Margin<Gap){Gap=Margin;Sample=J;}
                    Inside|=D<=.001f;
                }
                if(Sample>=0&&Gap<4.f)UE_LOG(LogTemp,Display,
                    TEXT("SHIELD_STRIDE_NEAR skin=%u item=%u side=%d station=%d gap_mm=%.2f inside=%d fall=%d"),
                    Skin->GetUniqueID(),Item->GetUniqueID(),I,Sample,Gap*10,int(Inside),int(F.trauma.falling()));
            }
        }
    }
#endif
    void Step(const Sand::Fighter& F,const FArenaGroundResult& Pose,const FLooseGuards& Free,float Dt,
              USkeletalMeshComponent* Skin=nullptr){
#if !UE_BUILD_SHIPPING
        Inspect(F,Free,Skin);
#endif
        Land(F,Free,Dt,Skin);
        using Stride=FShieldStride;
        Stride::Pose Now;
        const bool Walking=Pose.Evaluated&&Dt>=.0001f&&Dt<=.10f&&!F.trauma.falling();
        for(int I=0;I<2;++I){
            auto& Foot=Feet[I];
            if(!Walking||!Stride::Pose::allowed(F,I)){
                Foot[0].Valid=Foot[1].Valid=false;
                continue;
            }
            Foot[0]={Pose.Heel[I]+FVector(0,0,4.75),5.f,true};
            Foot[1]={Pose.ToeBox[I],5.4f,true};
            if(!Free.Count)continue;
            Sand::V Knee{},Ankle{};
            if(Skin){
                const FName Calf=I?TEXT("calf_r"):TEXT("calf_l");
                const FName Sole=I?TEXT("foot_r"):TEXT("foot_l");
                if(Skin->GetBoneIndex(Calf)!=INDEX_NONE&&Skin->GetBoneIndex(Sole)!=INDEX_NONE&&
                   !Skin->IsBoneHiddenByName(Calf)&&!Skin->IsBoneHiddenByName(Sole)){
                    Knee=FLooseGuards::Metric(Skin->GetSocketLocation(Calf));
                    Ankle=FLooseGuards::Metric(Skin->GetSocketLocation(Sole));
                }
            }
            Now.add(F,I,FLooseGuards::Metric(Foot[0].Previous),FLooseGuards::Metric(Foot[1].Previous),Ankle,Knee);
        }
        if(!Now.mask){
            Previous={};
            if(!Free.Count||!FShieldLanding::active(F,Dt))Tracks.Reset();
            else for(auto& Record:Tracks){Record.Contact.age+=Dt;Record.Contact.ready=false;}
            return;
        }
        for(auto& Record:Tracks)Record.Seen=false;
        for(int I=0;I<Free.Count;++I){
            auto* Item=Free.Pieces[I];
            const auto& Board=Free.Boards[I];
            if(!Board.valid()||(Board.massFrame.origin-F.p).len()>2.8f)continue;
            auto* Record=Tracks.FindByPredicate([&](const FTrack& Entry){return Entry.Item.Get()==Item;});
            if(!Record){
                Record=&Tracks.AddDefaulted_GetRef();
                Record->Item=Item;
            }
            Record->Seen=true;
            const auto Hit=Record->Contact.step(Previous,Now,Board,Dt,[&](Sand::V P){
                FVector Point=WorldPoint(P);
                const float Gap=Item->GetClosestPointOnCollision(WorldPoint(P),Point);
                return Stride::Surface{Gap*.01f,FLooseGuards::Metric(Point)};
            },[&](Sand::V P){return FLooseGuards::Metric(Item->GetPhysicsLinearVelocityAtPoint(WorldPoint(P)));});
            if(Hit.site<0)continue;
            Item->WakeAllRigidBodies();
            Item->AddImpulseAtLocation(WorldPoint(Hit.impulse),WorldPoint(Hit.point));
            ++Pushes;
#if !UE_BUILD_SHIPPING
            UE_LOG(LogTemp,Display,TEXT("SHIELD_STRIDE item=%u foot=%d site=%d mass=%.3f impulse=%.3f"),
                Item->GetUniqueID(),Hit.site/Stride::Sites,Hit.site%Stride::Sites,Board.mass,Hit.impulse.len());
#endif
        }
        for(int I=Tracks.Num()-1;I>=0;--I)if(!Tracks[I].Seen)Tracks.RemoveAtSwap(I);
        Previous=Now;
    }
};
#endif // BBAEBIUS_SHIELD_SUPPORT_ONLY
