// Deterministic stand-ins for the UE surfaces used by the production adapter.
// Geometry, async ownership, section preparation, staging and retirement below
// run through the real ShieldBreakView.inl. Chaos itself needs an engine run.
#include "../Source/BBAEBIUS/ShieldFracture.h"
#include "../Source/BBAEBIUS/GladiatorGear.h"
#include <atomic>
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
struct FTransform {
    FVector p{};
    static const FTransform Identity;
    void SetScale3D(FVector s){assert(s.Z==1);}
    void SetLocation(FVector v){p=v;}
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
struct FVector2D { double X=0,Y=0; FVector2D(double x=0,double y=0):X(x),Y(y){} };
struct FProcMeshTangent { FProcMeshTangent(FVector={},bool=false){} };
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
enum class ECollisionEnabled { NoCollision };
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
    float Mass=0;
    Actor* GetOwner(){onGameThread();return Owner;}
    World* GetWorld(){static World instance;return &instance;}
    void SetVisibility(bool v){
        onGameThread();
        if(v&&!Parent&&Section.ProcVertexBuffer.Num())assert(Pose.p.SizeSquared()>0);
        Visible=v;
    }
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
    void SetRelativeTransform(FTransform v){Mount=v;}
    void SetWorldTransform(FTransform v){Pose=v;}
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
#define UE_LOG(...) ((void)0)
#define BBAEBIUS_SHIELD_VIEW_TEST
#include "../Source/BBAEBIUS/ShieldBreakView.inl"
#undef BBAEBIUS_SHIELD_VIEW_TEST
#undef UE_LOG

using namespace Sand;
struct Fixture {
    USceneComponent Hand;
    Actor Owner;
    Item* Shield=NewObject<Item>(&Owner);
    FShieldBreakView View;
    FShieldBody Ground;
    GearStress Attacker,Guard;
    GearStress::Input Hit;
    Fighter Defender;
    Relic Drop;

    explicit Fixture(School kit=School::Open){
        assert(Queue.empty());
        Mesh m;secondaryGear(m,kit,-1);
        Defender.school=kit;Defender.p.z=.88f;
        Shield->Parent=&Hand;Shield->Socket=77;Shield->Material=17;
        Shield->Mount.p={1.3,4.4,-7.3};Shield->Pose.p={12,41,195};
        Shield->Registered=true;
        Ground.Tracking=true;Ground.LastHeld=Shield->Pose;
        ShieldHull shape;shape.fit(m);
        for(auto p:shape.points)Ground.Hull.Add(WorldPoint(p));
        View.Capture(m,Shield,kit);
        m.size=0; // Armory immediately reuses its scratch mesh.
        Attacker.equip(5,0,11,1);Guard.equip(5,1,21,12);
        Hit.bout=5;Hit.owner=0;Hit.victim=1;Hit.weaponId=11;Hit.shieldId=12;
        Hit.weapon=GearStress::Weapon::Mace;Hit.kit=kit;
        Hit.touch.time=.5f;Hit.touch.shield=true;Hit.touch.point={.2f,.04f,.11f};
        Hit.touch.normal=Up;Hit.touch.relative=Up*(-12.f);
        Hit.hand=Hit.touch.point+V{-.81f,0,.09f};Hit.tip=Hit.hand+V{.94f,0,0};
        step();
    }
    void step(){
        View.Step(Ground,Defender,Drop,Guard);
        if(Defender.hp<=0||Drop.active)Ground.Drop(Shield,Defender,Drop);
        if(Defender.hp<=0)assert(Ground.Released||!Shield->IsVisible());
    }
    void contact(){
        ++Hit.swing;
        auto result=Attacker.strike(Guard,Hit);
        assert(result.accepted&&View.Contact(5,12,Hit.swing,result,.004f));
        assert(!View.Contact(5,12,Hit.swing,result,.004f));
        assert(!View.Contact(5,13,Hit.swing+1,result,.004f));
        assert(!View.Contact(6,12,Hit.swing+1,result,.004f));
    }
    void fracture(){while(!Guard.shieldBroken)contact();}
    FLooseGuards loose(){
        FLooseGuards free;
        free.Add(Ground,Shield);View.Collect(free);
        return free;
    }
};

void lifecycle(School kit,int n){
    Fixture f(kit);
    f.contact();assert(Queue.size()==1);
    f.step();assert(f.Owner.visible()==1&&!f.Ground.Released);
    complete();f.step();
    assert(f.Owner.visible()==1&&!f.Shield->Section.bSectionVisible);
    auto* face=f.Owner.Items.back().get();
    assert(face->Parent==f.Shield&&face->Material==17&&face->Section.ProcVertexBuffer.Num()>10000);
    for(int i=0;i<6;++i)f.step();
    assert(face->Alive&&f.Owner.visible()==1);
    f.fracture();
    assert(Queue.size()==2);
    // The arm and life end while the last intact surface and fracture are pending.
    f.Drop.active=true;f.Defender.severed=true;f.Defender.hp=0;
    f.step();f.step();
    assert(f.Ground.Launches==1&&f.Owner.bodies()==1&&f.Owner.visible()==1);
    assert(f.loose().Items.size()==1);
    complete(1); // The fracture finishes before the cancelled old tint.
    for(int i=0;i<n-1;++i){
        const auto before=f.Owner.Items.size();
        f.step();
        assert(f.Owner.Items.size()==before+1&&f.Owner.bodies()==1);
        assert(f.Owner.visible()==1&&f.View.Count()==0&&f.loose().Items.size()==1);
    }
    complete();
    f.Shield->Pose.p={185,-127,220};
    f.Shield->Linear={72,-21,45};f.Shield->Angular={0,0,0};
    f.step();
    assert(f.View.Count()==n&&!f.Shield->Physics&&!f.Shield->Visible&&!face->Alive);
    assert(f.Ground.Launches==1&&f.Owner.bodies()==n&&f.Owner.visible()==n);
    auto free=f.loose();
    assert(int(free.Items.size())==n);
    double mass=0;
    FVector momentum{};
    for(auto* part:free.Items){
        assert(part->Alive&&part->Visible&&part->Material==17&&part->Mass>0);
        assert((part->Pose.p-f.Shield->Pose.p).SizeSquared()<80*80);
        const auto& surface=part->Section;
        assert(!surface.bEnableCollision&&surface.bSectionVisible);
        assert(surface.ProcVertexBuffer.size()==surface.ProcIndexBuffer.size());
        assert(surface.ProcIndexBuffer[0]==0&&surface.ProcIndexBuffer[1]==2&&surface.ProcIndexBuffer[2]==1);
        assert(part->Angular.SizeSquared()>1);
        mass+=part->Mass;momentum=momentum+part->Linear*part->Mass;
        double low=1.e8;
        for(const auto& v:surface.ProcVertexBuffer)
            low=fmin(low,part->Pose.TransformPosition(v.Position).Z);
        part->Pose.p.Z+=100*f.Defender.p.z+.42-low;
        part->Angular=part->Linear=FVector::ZeroVector;
    }
    const float total=kit==School::Murmillo?7.9f:4.35f;
    assert(fabs(mass-total)<.0001&&(momentum*(1/mass)-f.Shield->Linear).SizeSquared()<.0001);
    for(int i=0;i<12;++i){
        f.Shield->SetVisibility(true); // Arrival's visibility reset runs before Weapons.
        assert(f.Owner.visible()==n);
        f.step();assert(f.Ground.Launches==1&&f.Owner.bodies()==n&&f.Owner.visible()==n);
    }
    for(auto* part:free.Items)assert(!part->Awake);
    free.Items[0]->Awake=true;free.Items[0]->Linear={123,0,0};
    f.step();assert(free.Items[0]->Awake&&free.Items[0]->Linear.X==123);
    f.View.Reset(f.Ground);
    assert(!f.View.Count()&&f.Owner.visible()==1&&f.Owner.bodies()==0&&f.loose().Items.empty());
    assert(!f.Ground.Released&&!f.Ground.Tracking&&f.Shield->Parent==&f.Hand&&f.Shield->Socket==77);
    assert(f.Shield->Mount.p.Z==-7.3&&f.Shield->Section.bSectionVisible);
}

void transitions(){
    {
        Fixture f;
        ++f.Hit.swing;
        const auto first=f.Attacker.strike(f.Guard,f.Hit);
        assert(first.accepted&&!f.View.Contact(5,77,1,first,.004f));
        assert(!f.View.Contact(4,12,1,first,.004f)&&Queue.empty());
        // A refitted rig must not respawn the shield before a late impact.
        GearStress::Result last=first;
        while(!last.shieldBroke){
            ++f.Hit.swing;
            last=f.Attacker.strike(f.Guard,f.Hit);
        }
        f.step();f.step();
        assert(f.Ground.Released&&f.Ground.Launches==0&&!f.Owner.visible()&&!f.Owner.bodies());
        assert(!f.View.Contact(5,12,1,first,.004f));
        assert(f.View.Contact(5,12,f.Hit.swing,last,.004f));
        f.step();assert(f.Ground.Launches==1&&f.Owner.visible()==1&&f.Owner.bodies()==1);
        complete();f.step();f.step();
        f.View.Reset(f.Ground);f.step();
        assert(!f.Ground.Released&&f.Owner.visible()==1&&!f.Owner.bodies());
    }
    {
        Fixture f;
        f.contact();complete();f.step();
        f.Guard.equip(5,1,21,33);
        f.step();
        assert(f.Owner.visible()==1&&f.Shield->Section.bSectionVisible);
        assert(!f.View.Count()&&!f.Ground.Released);
    }
    {
        Fixture f;f.contact();f.contact();
        assert(Queue.size()==1);
        complete();f.step(); // Older paint must not overwrite newer wear.
        assert(f.Owner.Items.size()==1&&Queue.size()==1);
        f.View.Reset();complete();f.step();
        assert(f.Owner.Items.size()==1&&f.Owner.visible()==1);
    }
    {
        Fixture f;f.fracture();f.step();complete();complete();f.step();
        assert(f.Ground.Released&&f.Owner.bodies()==1&&f.Owner.Items.size()==2);
        f.Guard.equip(6,1,21,12);f.step();
        assert(!f.View.Count()&&!f.Ground.Released&&f.Owner.bodies()==0&&f.Owner.visible()==1);
    }
    {
        Fixture f;f.fracture();f.step();f.View.Reset();
        while(!Queue.empty())complete();
        f.step();
        assert(!f.Ground.Released&&f.Owner.bodies()==0&&f.Owner.visible()==1);
    }
    {
        Fixture f;f.contact();complete();f.step();f.Drop.active=true;f.step();f.step();
        assert(!f.View.Count()&&f.Owner.bodies()==1&&f.Ground.Launches==1&&f.Owner.visible()==1);
        assert(f.Owner.Items.back()->Parent==f.Shield);
    }
    {
        Fixture f;f.contact();
        f.Shield->Alive=false;
        f.step();complete();
        assert(f.Owner.Items.size()==1);
    }
    {
        Fixture f;f.contact();
        f.View=FShieldBreakView{};
    }
    complete(); // No game actor or view survives while the value-only task finishes.
    assert(Queue.empty());
}
} // namespace

int main(){
    lifecycle(Sand::School::Open,3);
    lifecycle(Sand::School::Murmillo,3);
    lifecycle(Sand::School::Thraex,2);
    transitions();
    std::puts("shield view: real CPU sections, handoff, collision ownership, reset and stale jobs OK");
}
