// Deterministic stand-ins for the UE surfaces used by the production adapter.
// Weapon geometry, UV transfer, async lifetime and release ownership below
// run through the real WeaponBreakView.inl. Chaos itself needs an engine run.
#include "../Source/BBAEBIUS/ShieldFracture.h"
#include "../Source/BBAEBIUS/GladiatorGear.h"
#include <cassert>
#include <cstdio>
#include <functional>
#include <memory>
#include <thread>

namespace {
const auto Main=std::this_thread::get_id();
void onGameThread(){assert(std::this_thread::get_id()==Main);}
std::vector<std::function<void()>> Queue;
enum class ENamedThreads { AnyBackgroundThreadNormalTask };
void AsyncTask(ENamedThreads,std::function<void()> fn){onGameThread();Queue.push_back(std::move(fn));}
void complete(size_t index=0){
    assert(index<Queue.size());
    auto fn=std::move(Queue[index]);Queue.erase(Queue.begin()+index);
    std::thread worker(std::move(fn));worker.join();
}
enum class ESPMode { ThreadSafe };
template<class T,ESPMode>using TSharedPtr=std::shared_ptr<T>;
template<class T,ESPMode>auto MakeShared(){return std::make_shared<T>();}
template<class T>struct TWeakObjectPtr {
    T* p=nullptr;
    T* Get()const{onGameThread();return p&&p->Alive?p:nullptr;}
    void Reset(){p=nullptr;}
    void operator=(T* v){p=v;}
};
template<class T>struct TArray:std::vector<T> {
    void Reserve(int n){this->reserve(n);}
    void Add(T v){this->push_back(v);}
    int Num()const{return int(this->size());}
    T& AddDefaulted_GetRef(){return this->emplace_back();}
};
struct FVector {
    double X=0,Y=0,Z=0;
    FVector operator+(FVector b)const{return {X+b.X,Y+b.Y,Z+b.Z};}
    FVector operator-(FVector b)const{return {X-b.X,Y-b.Y,Z-b.Z};}
    FVector operator*(double s)const{return {X*s,Y*s,Z*s};}
    FVector operator/(double s)const{return *this*(1/s);}
    bool IsNearlyZero()const{return SizeSquared()<.000001;}
    FVector operator^(FVector b)const{return {Y*b.Z-Z*b.Y,Z*b.X-X*b.Z,X*b.Y-Y*b.X};}
    double operator|(FVector b)const{return X*b.X+Y*b.Y+Z*b.Z;}
    double SizeSquared()const{return *this|*this;}
    FVector GetSafeNormal()const{return *this*(1./fmax(.00001,sqrt(SizeSquared())));}
    FVector GetClampedToMaxSize(double m)const{return SizeSquared()>m*m?GetSafeNormal()*m:*this;}
    static const FVector UpVector,ForwardVector,RightVector,OneVector,ZeroVector;
};
const FVector FVector::UpVector{0,0,1},FVector::ForwardVector{1,0,0},FVector::RightVector{0,1,0};
const FVector FVector::OneVector{1,1,1},FVector::ZeroVector{};
FVector WorldPoint(Sand::V v){return {100.*v.x,100.*v.y,100.*v.z};}
enum class EAxis { X,Y,Z };
struct FTransform {
    FVector p{};
    static const FTransform Identity;
    void SetScale3D(FVector s){assert(s.Z==1);}
    void SetLocation(FVector v){p=v;}
    void AddToTranslation(FVector v){p=p+v;}
    bool ContainsNaN()const{return !std::isfinite(p.SizeSquared());}
    FVector GetScale3D()const{return FVector::OneVector;}
    FVector GetLocation()const{return p;}
    FVector GetUnitAxis(EAxis axis)const{
        return TransformVectorNoScale(axis==EAxis::X?FVector::ForwardVector:
                                      axis==EAxis::Y?FVector::RightVector:FVector::UpVector);
    }
    FVector TransformVectorNoScale(FVector v)const{return {v.Z,-v.Y,v.X};}
    FVector TransformPosition(FVector v)const{return p+TransformVectorNoScale(v);}
};
const FTransform FTransform::Identity{};
struct FMath {
    static double Abs(double x){return fabs(x);}
    static double Min(double x,double y){return fmin(x,y);}
};
struct FColor {
    unsigned r=0,g=0,b=0;
    FColor()=default;
    FColor(unsigned x,unsigned y,unsigned z):r(x),g(y),b(z){}
};
struct FLinearColor {
    FColor color;float A=0;
    static FLinearColor FromSRGBColor(FColor c){return {c,0};}
    FColor ToFColor(bool)const{return color;}
};
struct FVector2D {
    double X=0,Y=0;
    FVector2D(double x=0,double y=0):X(x),Y(y){}
    FVector2D operator+(FVector2D b)const{return {X+b.X,Y+b.Y};}
    FVector2D operator-(FVector2D b)const{return {X-b.X,Y-b.Y};}
    FVector2D operator*(double t)const{return {X*t,Y*t};}
};
struct FProcMeshTangent {
    FVector TangentX;bool bFlipTangentY=false;
    FProcMeshTangent(FVector x={},bool flip=false):TangentX(x),bFlipTangentY(flip){}
};
struct FProcMeshVertex {
    FVector Position,Normal;
    FVector2D UV0;
    FProcMeshTangent Tangent;
    FColor Color;
};
struct FProcMeshSection {
    TArray<FProcMeshVertex> ProcVertexBuffer;
    TArray<unsigned> ProcIndexBuffer;
    struct Bounds { void operator+=(FVector p){assert(std::isfinite(p.SizeSquared()));} } SectionLocalBox;
    bool bEnableCollision=false,bSectionVisible=true;
};
using FName=int;
constexpr int NAME_None=0;
enum class FAttachmentTransformRules { KeepRelativeTransform };
enum class ECollisionEnabled { NoCollision,QueryAndPhysics };
enum class ETeleportType { TeleportPhysics };
enum class FDetachmentTransformRules { KeepWorldTransform };
enum ECollision { ECC_PhysicsBody,ECC_WorldStatic,ECR_Block,ECR_Ignore };
struct UPhysicalMaterial { float Friction=0,Restitution=0; };
struct USceneComponent { bool Alive=true; };
struct World { float GetDeltaSeconds()const{return .05f;} };
struct Actor;
struct UProceduralMeshComponent:USceneComponent {
    Actor* Owner=nullptr;
    USceneComponent* Parent=nullptr;
    FTransform Pose{},Mount{};
    FProcMeshSection Section;
    FVector Linear{},Angular{};
    FName Socket=0;
    bool Visible=true,Physics=false,Awake=false,Registered=false;
    int Material=0;
    bool bUseComplexAsSimpleCollision=true,bUseAsyncCooking=true,CCD=false;
    int channels=0;
    UPhysicalMaterial Surface;
    TArray<TArray<FVector>> Hull;
    void SetCollisionConvexMeshes(const TArray<TArray<FVector>>& hull){Hull=hull;}
    void SetCollisionObjectType(ECollision c){assert(c==ECC_PhysicsBody);}
    void SetCollisionResponseToAllChannels(ECollision c){assert(c==ECR_Ignore);channels=0;}
    void SetCollisionResponseToChannel(ECollision a,ECollision b){
        assert(a==ECC_WorldStatic&&b==ECR_Block);++channels;
    }
    void SetPhysMaterialOverride(UPhysicalMaterial* p){assert(p->Friction>0&&p->Restitution>0);}
    void SetUseCCD(bool value){CCD=value;}
    void SetMaxDepenetrationVelocity(int,float value){assert(value>0);}
    FProcMeshSection* GetProcMeshSection(int){return &Section;}
    float Mass=0;
    Actor* GetOwner(){onGameThread();return Owner;}
    World* GetWorld(){static World instance;return &instance;}
    void SetVisibility(bool v){onGameThread();Visible=v;}
    bool IsVisible()const{return Visible;}
    void SetCollisionEnabled(ECollisionEnabled){assert(!Physics);}
    void SetGenerateOverlapEvents(bool value){assert(!value);}
    void SetSimulatePhysics(bool value){Physics=Awake=value;}
    bool IsSimulatingPhysics()const{return Physics;}
    bool IsAnyRigidBodyAwake()const{return Awake;}
    void PutAllRigidBodiesToSleep(){Awake=false;}
    void DestroyComponent(){onGameThread();assert(!Physics);Alive=false;Registered=false;}
    USceneComponent* GetAttachParent()const{return Parent;}
    FName GetAttachSocketName()const{return Socket;}
    const FTransform& GetComponentTransform()const{return Pose;}
    FTransform GetRelativeTransform()const{return Mount;}
    void SetWorldTransform(FTransform v,bool=false,void* =nullptr,ETeleportType=ETeleportType::TeleportPhysics){Pose=v;}
    void SetRelativeLocation(FVector v){Mount.p=v;}
    void SetRelativeTransform(FTransform v){Mount=v;}
    void DetachFromComponent(FDetachmentTransformRules){Parent=nullptr;Socket=0;}
    void SetupAttachment(USceneComponent* p){Parent=p;}
    void AttachToComponent(USceneComponent* p,FAttachmentTransformRules,FName s){Parent=p;Socket=s;}
    int GetMaterial(int)const{return Material;}
    void SetMaterial(int,int value){Material=value;}
    void SetProcMeshSection(int,const FProcMeshSection& s){onGameThread();Section=s;}
    void SetMeshSectionVisible(int,bool v){Section.bSectionVisible=v;}
    void RegisterComponent(){onGameThread();assert(!Visible);Registered=true;}
    void SetMassOverrideInKg(int,float mass){Mass=mass;}
    void SetLinearDamping(float x){assert(x>0);}
    void SetAngularDamping(float x){assert(x>0);}
    void SetPhysicsLinearVelocity(FVector v){Linear=v;}
    void SetPhysicsAngularVelocityInDegrees(FVector v){Angular=v;}
    FVector GetPhysicsLinearVelocity()const{return Linear;}
    FVector GetPhysicsLinearVelocityAtPoint(FVector point)const{return Linear+((Angular*.0174533)^(point-Pose.p));}
    FVector GetPhysicsAngularVelocityInDegrees()const{return Angular;}
};
using Item=UProceduralMeshComponent;
struct Actor {
    std::vector<std::unique_ptr<Item>> Items;
    int visible()const{
        int n=0;
        for(auto& p:Items)n+=p->Registered&&p->Visible&&p->Section.bSectionVisible;
        return n;
    }
    int bodies()const{int n=0;for(auto& p:Items)n+=p->Physics;return n;}
};
template<class T>T* NewObject(Actor* owner){
    onGameThread();
    auto* part=owner->Items.emplace_back(std::make_unique<T>()).get();part->Owner=owner;
    return part;
}
template<class T>T* NewObject(Item* item){onGameThread();return &item->Surface;}
struct FShieldBody {
    bool Tracking=false,Released=false;
    FVector Carry{};
    FTransform LastHeld{};
    TArray<FVector> Hull;
    int Launches=0;
    void Drop(Item* item,const Sand::Fighter& fighter,const Sand::Relic&){
        onGameThread();
        if(Released||!item->IsVisible()||Hull.Num()<4)return;
        Released=true;++Launches;
        item->Parent=nullptr;item->Socket=0;
        if(Tracking)item->Pose=LastHeld;
        double low=1.e8;
        for(auto p:Hull)low=fmin(low,item->Pose.TransformPosition(p).Z);
        item->Pose.p.Z+=fmax(0,100*fighter.p.z+.42-low);
        item->SetSimulatePhysics(true);
    }
};
struct FLooseGuards {
    std::vector<Item*> Items;
    void Add(const FShieldBody& body,Item* p){
        if(body.Released&&p&&p->Physics&&Items.size()<10)Items.push_back(p);
    }
};
} // namespace
#define UE_LOG(...) ((void)0)
#define BBAEBIUS_SHIELD_VIEW_TEST
#include "../Source/BBAEBIUS/ShieldBreakView.inl"
#undef BBAEBIUS_SHIELD_VIEW_TEST
#define BBAEBIUS_WEAPON_VIEW_TEST
#include "../Source/BBAEBIUS/WeaponBreakView.inl"
#undef BBAEBIUS_WEAPON_VIEW_TEST
#undef UE_LOG

namespace {
using namespace Sand;
using G=GearStress;
struct Fixture {
    Actor Owner;
    USceneComponent Hand;
    Item* Sword=NewObject<Item>(&Owner);
    FWeaponBreakView View;
    G Attacker,Defender;
    Fighter Player;
    G::Input Hit;
    G::Result Event;
    WeaponFracture::Pieces Ref;
    bool HasWeapon=false;
    Fixture(School kit,bool mace=false){
        assert(Queue.empty());
        Player.school=kit;Player.p.z=.92f;
        Attacker.equip(3,0,11,12);Defender.equip(3,1,21,22);
        Mesh m;primaryGear(m,kit,mace);
        Sword->Registered=true;Sword->Material=17;Sword->Parent=&Hand;Sword->Socket=1;
        Sword->Pose.p={53,-66,166};
        for(int i=0;i<m.size;++i){
            const auto& v=m.data[i];
            auto& original=Sword->Section.ProcVertexBuffer.AddDefaulted_GetRef();
            original.Position=WorldPoint(v.p);
            original.Normal=WorldPoint(v.n)*.01;
            original.Color=FColor(v.color>>16,(v.color>>8)&255,v.color&255);
            original.UV0={.03*i,.07*(i%37)};
            original.Tangent=FProcMeshTangent(FVector::ForwardVector,true);
        }
        HasWeapon=WeaponFracture::split(m,kit,mace,Ref);
        View.Capture(m,Sword,kit,mace);
        m.size=0;step();
        Hit.weapon=G::weaponFor(kit,mace);Hit.bout=3;Hit.owner=0;Hit.victim=1;
        Hit.weaponId=11;Hit.shieldId=22;Hit.touch.time=.61f;Hit.touch.shield=true;
        Hit.touch.relative=Up*(-17.f);Hit.touch.normal=Up;Hit.touch.point={.34f,0,.093f};
        Hit.cutAxis={0,1,0};
        const auto p=WeaponRemnant::profile(kit,mace);
        Hit.hand=Hit.touch.point+V{-.91f*p.original,0,.026f};
        Hit.tip=Hit.hand+V{p.original,0,0};
    }
    void step(bool lost=false){View.Step(Attacker,Player,lost);}
    void fracture(){
        assert(HasWeapon);
        while(!Attacker.weaponBroken){
            if(Defender.shieldBroken)Defender.equip(3,1,21,++Hit.shieldId);
            ++Hit.swing;assert(Hit.swing<12);
            Event=Attacker.strike(Defender,Hit);
            assert(Event.accepted);
        }
        assert(Event.weaponBroke);
    }
    void notify(){
        assert(!View.Contact(3,77,Hit.swing,Event));
        assert(!View.Contact(2,11,Hit.swing,Event));
        assert(View.Contact(3,11,Hit.swing,Event,{7,0,-10},Up));
        assert(!View.Contact(3,11,Hit.swing+1,Event));
    }
    void checkUV(Item& item,const WeaponFracture::Piece& ref){
        const auto& section=item.Section;
        assert(item.Material==17&&int(ref.source.size())==section.ProcVertexBuffer.Num());
        int interpolated=0;
        for(int i=0;i<section.ProcVertexBuffer.Num();++i){
            const auto& vertex=section.ProcVertexBuffer[i];
            const auto link=ref.source[i];
            assert((vertex.Position+WorldPoint(ref.center)-WorldPoint(ref.mesh.data[i].p)).SizeSquared()<1.e-9);
            if(link.a<0)continue;
            const auto& a=Sword->Section.ProcVertexBuffer[link.a];
            const auto& b=Sword->Section.ProcVertexBuffer[link.b];
            const auto uv=a.UV0+(b.UV0-a.UV0)*double(link.t);
            assert(fabs(vertex.UV0.X-uv.X)<1.e-9&&fabs(vertex.UV0.Y-uv.Y)<1.e-9);
            assert(vertex.Color.r==a.Color.r&&vertex.Color.g==a.Color.g&&vertex.Color.b==a.Color.b);
            interpolated+=int(link.a!=link.b);
        }
        assert(interpolated>0);
    }
};
void active(School kit,bool mace=false){
    Fixture f(kit,mace);
    f.fracture();f.notify();
    const auto impact=f.Sword->Pose;
    f.step();assert(f.View.OwnsRelease()&&f.Owner.visible()==1&&f.Owner.bodies()==0);
    complete();
    f.Sword->Pose.p.X+=211;
    f.Player.severed=true; // A lost left arm never drops the right-hand grip.
    f.step();
    assert(f.Owner.Items.size()==3&&f.Owner.visible()==2&&f.Owner.bodies()==1);
    auto& grip=*f.Owner.Items[1];auto& tip=*f.Owner.Items[2];
    assert(!f.Sword->Section.bSectionVisible&&f.Sword->Visible&&f.Sword->Parent==&f.Hand);
    assert(grip.Parent==f.Sword&&!grip.Physics&&tip.Physics&&!tip.Parent);
    assert((grip.Mount.p-WorldPoint(f.Ref.held.center)).SizeSquared()<.00001f);
    assert((impact.TransformPosition(WorldPoint(f.Ref.free.center))-tip.Pose.p).SizeSquared()<.00001);
    assert(tip.Linear.X>0&&tip.Linear.Z>0&&tip.Angular.SizeSquared()>1);
    assert(tip.CCD&&tip.channels==1&&tip.Hull.Num()==f.Ref.free.groups);
    f.checkUV(grip,f.Ref.held);f.checkUV(tip,f.Ref.free);
    f.Player.hp=0;f.step(true);
    assert(!grip.Parent&&grip.Physics&&grip.Hull.Num()==f.Ref.held.groups);
    assert(f.Owner.bodies()==2&&f.Owner.visible()==2&&f.View.OwnsRelease());
    assert(fabs(grip.Mass+tip.Mass-WeaponRemnant::profile(kit,mace).mass)<.0001);
    for(auto* piece:{&tip,&grip}){
        double low=1.e8;
        for(auto& hull:piece->Hull)for(auto p:hull)low=fmin(low,piece->Pose.TransformPosition(p).Z);
        piece->Pose.p.Z+=f.Player.p.z*100.+.42-low;
        piece->Angular=piece->Linear=FVector::ZeroVector;
    }
    for(int i=0;i<11;++i){f.Sword->SetVisibility(true);f.step(true);}
    assert(!grip.Awake&&!tip.Awake&&f.Owner.Items.size()==3&&f.Owner.visible()==2);
    assert(!f.View.Contact(3,11,99,f.Event));
    f.View.Reset();f.step();
    assert(!f.View.OwnsRelease()&&f.Owner.visible()==1&&!f.Owner.bodies()&&f.Sword->Section.bSectionVisible);
    std::printf("weapon view kit=%d club=%d preserved UV and both releases\n",int(kit),mace);
}
void bothHands(){
    Fixture f(School::Open);
    USceneComponent otherHand;
    auto* shield=NewObject<Item>(&f.Owner);
    shield->Registered=true;shield->Parent=&otherHand;shield->Socket=7;
    shield->Pose.p={45,33,174};shield->Material=99;
    FShieldBreakView other;
    FShieldBody ground;
    Mesh board;secondaryGear(board,School::Open,-1);
    other.Capture(board,shield,School::Open);
    ground.Tracking=true;ground.LastHeld=shield->Pose;
    ShieldHull hull;hull.fit(board);
    for(auto p:hull.points)ground.Hull.Add(WorldPoint(p));
    f.fracture();f.notify();
    auto result=f.Event;
    result.local.point={.2f,.04f,.118f};result.shieldBroke=true;result.energy=135;
    f.Attacker.shieldBroken=true;
    assert(other.Contact(3,12,1,result,.004f));
    f.Player.severed=true;f.Player.hp=0;
    Relic loss;loss.active=true;
    auto tick=[&](){
        f.step(true);
        other.Step(ground,f.Player,loss,f.Attacker);
        ground.Drop(shield,f.Player,loss);
    };
    tick();assert(f.Owner.bodies()==1&&f.Owner.visible()==2);
    complete(1);complete();
    for(int i=0;i<5;++i)tick();
    assert(f.Owner.bodies()==5&&f.Owner.visible()==5&&!shield->Physics&&!f.Sword->Physics);
    FLooseGuards free;free.Add(ground,shield);other.Collect(free);
    assert(free.Items.size()==3);
    for(auto* part:free.Items)assert(part->Material==99);
    f.View.Reset();assert(f.Owner.bodies()==3);
    other.Reset(ground);assert(!f.Owner.bodies()&&f.Owner.visible()==2);
}
void bend(School kit,bool mace=false){
    Fixture f(kit,mace);
    const auto original=f.Sword->Section;
    const auto profile=WeaponRemnant::profile(kit,mace);
    const double root=100*profile.length+4.;
    const auto& source=original.ProcVertexBuffer;
    auto verify=[&](bool straight){
        const auto& displaced=f.Sword->Section.ProcVertexBuffer;
        assert(source.Num()==displaced.Num()&&source.Num()>0);
        double maxOffset=0;
        int fixed=0,bent=0;
        for(int i=0;i<source.Num();++i){
            const auto& before=source[i];
            const auto& after=displaced[i];
            assert(after.Position.Z==before.Position.Z&&after.Position.Y==before.Position.Y);
            assert(before.UV0.X==after.UV0.X&&before.UV0.Y==after.UV0.Y&&
                   before.Color.r==after.Color.r&&before.Color.g==after.Color.g&&before.Color.b==after.Color.b);
            const double dx=after.Position.X-before.Position.X;
            maxOffset=fmax(maxOffset,fabs(dx));
            if(before.Position.Z<=root||straight){
                assert(dx==0&&(before.Normal-after.Normal).SizeSquared()==0);
                ++fixed;
            }else{
                assert(dx>=0&&dx<3.5);
                if(before.Normal.SizeSquared()>.7){
                    assert(fabs(after.Normal.SizeSquared()-1.)<.001);
                    assert(fabs(after.Normal|after.Tangent.TangentX)<.001);
                }
                ++bent;
            }
        }
        assert(fixed>0&&f.Sword->Parent==&f.Hand);
        assert(straight?(bent==0&&maxOffset==0):(bent>0&&maxOffset>.15));
        assert(fabs(maxOffset-f.View.BendCm())<.001);
    };
    unsigned strikes=0;
    double prior=0;
    while(!f.Attacker.weaponBroken){
        if(f.Defender.shieldBroken)f.Defender.equip(3,1,21,++f.Hit.shieldId);
        f.Hit.swing=++strikes;
        assert(strikes<13);
        f.Event=f.Attacker.strike(f.Defender,f.Hit);
        assert(f.Event.accepted&&f.Event.sideLoad>.1f);
        if(!f.Event.weaponBroke){
            assert(!f.View.Contact(3,12,strikes,f.Event,{0,0,-12},Up));
            assert(!f.View.Contact(3,11,strikes,f.Event));
            assert(!f.View.Contact(3,11,strikes,f.Event,{-12,0,0},{1,0,0}));
        }
        assert(f.View.Contact(3,11,strikes,f.Event,{0,0,-12},Up));
        assert(!f.View.Contact(3,11,strikes,f.Event,{0,0,-12},Up));
        if(f.Event.weaponBroke)break;
        assert(!f.View.GripPart()&&!f.View.TipPart()&&!f.View.OwnsRelease());
        assert(f.Owner.visible()==1&&!f.Owner.bodies());
        const float high=f.View.BendCm();verify(false);
        f.step();f.step();f.step();verify(false);
        assert(f.View.BendCm()<=high&&f.View.BendCm()+.0001>=prior);
        prior=f.View.BendCm();
    }
    // The CPU split job is still waiting. It owns a copy of the straight
    // mesh, so publishing the bent section never races that worker.
    f.step();assert(f.Owner.visible()==1&&!f.Owner.bodies());
    complete();f.step();
    auto* end=f.View.TipPart();
    auto* held=f.View.GripPart();
    assert(end&&held&&end->Physics&&!held->Physics&&f.View.BendCm()==0);
    assert(f.Owner.visible()==2&&f.Owner.bodies()==1);
    f.checkUV(*held,f.Ref.held);
    const auto center=WorldPoint(f.Ref.free.center);
    double freeOffset=0,hullOffset=0;
    for(int i=0;i<f.Ref.free.mesh.size;++i){
        const auto p=WorldPoint(f.Ref.free.mesh.data[i].p);
        const auto now=end->Section.ProcVertexBuffer[i].Position+center;
        assert(fabs(now.Z-p.Z)<1.e-6&&fabs(now.Y-p.Y)<1.e-6);
        if(p.Z<=root)assert(fabs(now.X-p.X)<1.e-6);
        freeOffset=fmax(freeOffset,now.X-p.X);
    }
    for(int i=0;i<f.Ref.free.groups;++i){
        int j=0;
        for(auto p:f.Ref.free.hull[i].points){
            const auto before=WorldPoint(p);
            const auto now=end->Hull[i][j++]+center;
            assert(fabs(now.Z-before.Z)<1.e-6&&fabs(now.Y-before.Y)<1.e-6);
            hullOffset=fmax(hullOffset,now.X-before.X);
        }
        assert(j==end->Hull[i].Num());
    }
    assert(fabs(freeOffset-prior)<.001&&hullOffset>.1&&hullOffset<=freeOffset+.001);
    f.View.Reset();verify(true);
    assert(f.Owner.visible()==1&&!f.Owner.bodies()&&!f.View.TipPart()&&!f.View.GripPart());
    std::printf("flex kit=%d mace=%d hits=%u retained=%.3f cm hull=%.3f cm\n",
                int(kit),int(mace),strikes,freeOffset,hullOffset);
}
void redirect(){
    Fixture f(School::Open);complete();
    ++f.Hit.swing;
    auto event=f.Attacker.strike(f.Defender,f.Hit);
    assert(event.accepted&&!event.weaponBroke);
    assert(f.View.Contact(3,11,1,event,{0,0,12},Up)); // reversed reaction
    const auto before=f.View.BendCm();
    assert(before>.2f);
    f.step();f.step();
    const double after=f.View.BendCm();
    assert(after>0&&after<before);
    assert(!f.View.Contact(3,11,1,event,{0,0,-12},Up));
    assert(f.View.Contact(3,11,2,event,{0,0,-12},Up));
    f.step();f.step();
    assert(f.View.BendCm()<.0001f); // symmetric opposite contact
    f.Attacker.equip(3,0,42,12);f.step();
    assert(!f.View.BendCm()&&!f.View.OwnsRelease());
}

void transitions(){
    {
        Fixture f(School::Open);complete();f.fracture();
        f.Sword->Pose.p.Y+=20;
        assert(f.View.Contact(3,11,f.Hit.swing,f.Event));
        f.Sword->Pose.p.Y-=24;
        f.step();
        assert(f.Owner.bodies()==1&&f.Owner.Items.back()->Linear.Y>130);
    }
    {
        Fixture f(School::Open);f.fracture();f.notify();f.Player.hp=0;f.step(true);
        assert(f.View.OwnsRelease()&&f.Owner.bodies()==0);
        complete();f.step(true);assert(f.Owner.bodies()==2);
        f.Attacker.equip(3,0,91,12);f.step();
        assert(!f.View.OwnsRelease()&&f.Owner.visible()==1&&!f.Owner.bodies());
    }
    {
        Fixture f(School::Open);f.fracture();f.notify();f.step();
        f.View.Reset();complete();f.step();
        assert(!f.Owner.bodies()&&f.Owner.visible()==1);
    }
    {
        Fixture f(School::Hoplomachus);complete();f.fracture();f.step();
        // A refitted broken weapon has a stub but never replays its old tip.
        assert(f.View.OwnsRelease()&&f.Owner.visible()==1&&!f.Owner.bodies());
        assert(f.Owner.Items.back()->Parent==f.Sword);
        f.Attacker.equip(4,0,11,12);f.step();assert(f.Sword->Section.bSectionVisible);
    }
    {
        Fixture f(School::Slinger);assert(!f.HasWeapon&&Queue.empty());
        f.Attacker.weaponBroken=true;f.step();assert(!f.View.OwnsRelease());
    }
    {
        Fixture f(School::Open);f.Sword->Alive=false;f.step();
    }
    complete(); // Value-only worker outlives actor, no call into its owner.
}
} // namespace
int main(){
    active(Sand::School::Open);active(Sand::School::Open,true);
    active(Sand::School::Hoplomachus);active(Sand::School::Retiarius);
    active(Sand::School::Thraex);
    bothHands();transitions();
    bend(Sand::School::Open);bend(Sand::School::Open,true);bend(Sand::School::Thraex);
    bend(Sand::School::Hoplomachus);bend(Sand::School::Retiarius);redirect();
}
