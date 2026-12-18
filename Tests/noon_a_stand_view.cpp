// Exercise the view adapter with game-thread doubles. No engine, rendering
// or team mesh content is required for this ownership and transform check.
#include "../Source/BBAEBIUS/Terraces.h"
#include <cassert>
#include <cstdio>

struct FVector {
    double x=0,y=0,z=0;
    FVector()=default;
    FVector(double a,double b,double c):x(a),y(b),z(c){}
    static const FVector UpVector,RightVector;
    FVector operator*(double k)const{return {x*k,y*k,z*k};}
    FVector operator/(FVector k)const{return {x/k.x,y/k.y,z/k.z};}
    double GetMin()const{return std::fmin(x,std::fmin(y,z));}
    FVector GetSafeNormal()const{return *this*(1/std::sqrt(x*x+y*y+z*z));}
};
const FVector FVector::UpVector{0,0,1},FVector::RightVector{0,1,0};
static FVector WorldPoint(Sand::V p){return {100*p.x,100*p.y,100*p.z};}
struct FQuat {
    double angle=0;
    FQuat()=default;
    FQuat(FVector,double a):angle(a){}
    FQuat operator*(FQuat rhs)const{return {{},angle+rhs.angle};}
    FQuat GetNormalized()const{return *this;}
};
struct FBox {
    FVector extent{40,60,50};
    FVector GetCenter()const{return {1,2,3};}
    FVector GetSize()const{return extent;}
};
struct Asset {FBox box;FBox GetBoundingBox()const{return box;}};
struct Pose {Sand::V centre;double spin;};
enum class EComponentMobility { Movable };
enum class ECollisionEnabled { NoCollision };
struct UStaticMeshComponent {
    int* owner=nullptr;
    Asset* model=nullptr;
    bool visible=false,registered=false,colliding=true,overlaps=true,navigates=true;
    int material=0,moves=0;
    Pose pose{};
    void DestroyComponent(){owner=nullptr;visible=false;}
    int* GetOwner(){return owner;}
    void SetMobility(EComponentMobility){}
    void SetCollisionEnabled(ECollisionEnabled){colliding=false;}
    void SetGenerateOverlapEvents(bool b){overlaps=b;}
    void SetCanEverAffectNavigation(bool b){navigates=b;}
    void SetVisibility(bool b){visible=b;}
    void SetStaticMesh(Asset* a){model=a;}
    Asset* GetStaticMesh(){return model;}
    int GetNumMaterials(){return 1;}
    void SetMaterial(int,int m){material=m;}
    int GetMaterial(int){return material;}
    void SetWorldTransform(Pose p){pose=p;++moves;}
    bool IsRegistered()const{return registered;}
    void RegisterComponent(){assert(model&&moves);registered=true;}
};
template<class T>struct TWeakObjectPtr {
    T* value=nullptr;
    T* Get(){return value;}
    void operator=(T* p){value=p;}
};
int allocations=0;
template<class T>T* NewObject(int* owner){
    static T pool[8];
    assert(allocations<8);auto* p=&pool[allocations++];p->owner=owner;
    return p;
}
struct FRollingStones {
    struct FShape {
        FVector Scale,Center;
        FQuat Spin;
        Pose Transform(const Sand::Gravel::Rock& s)const{return {s.p,Spin.angle};}
    };
    UStaticMeshComponent* Batch[2]{};
};

#include "../Source/BBAEBIUS/CrowdStoneView.inl"

int main(){
    FCrowdStoneView view;
    Sand::Spectacle audience;
    FRollingStones gravel;
    int owner=12;
    Asset assets[2];
    UStaticMeshComponent prototypes[2];
    for(int i=0;i<2;++i){
        auto& source=prototypes[i];
        source.model=&assets[i];source.material=21+i;source.owner=&owner;
        gravel.Batch[i]=&source;
    }
    view.Update(audience,gravel);assert(!allocations&&!view.Rendered);
    auto& stones=audience.stones;
    assert(stones.prepare(Sand::dir(.7f)*114,60,0,.95f));
    view.Update(audience,gravel);
    assert(!allocations&&!view.Rendered);
    for(int n=0;n<24;n++)stones.advanceAct(1.f/60);
    view.Update(audience,gravel);
    auto* held=view.Slots[0].Part.Get();
    assert(view.Rendered==1&&held&&held->visible&&allocations==1);
    assert((held->pose.centre-stones.act.pose().centre).len()<.001f);
    const auto model=held->model;
    for(int n=0;n<33;n++){
        stones.advanceAct(1.f/60);view.Update(audience,gravel);
        assert(view.Rendered==1&&allocations==1&&held->model==model);
        assert((held->pose.centre-stones.act.pose().centre).len()<.001f);
    }
    const auto* shot=stones.release();
    assert(shot&&held->model==model&&(held->pose.centre-shot->hand).len()<.001f);
    view.Update(audience,gravel);
    auto* body=view.Slots[0].Part.Get();
    assert(view.Rendered==1&&body&&body==held&&body->visible&&body->registered);
    assert(!body->overlaps&&!body->colliding&&!body->navigates);
    assert(body->material==21+shot->model&&body->model==&assets[shot->model]);
    assert(std::abs(view.Slots[0].Shape.Scale.x-218*shot->rock.radius/40)<.00001);
    assert((body->pose.centre-shot->hand).len()<.001f);
    const double angle=body->pose.spin;
    for(int i=0;i<600;++i){
        stones.step(1.f/60,{},[](const auto&,Sand::V,float){});
        view.Update(audience,gravel);
        assert((body->pose.centre-shot->rock.p).len()<.001f);
    }
    assert(!shot->rock.awake&&std::abs(body->pose.spin-angle)>1);
    const int transforms=body->moves;
    view.Update(audience,gravel);assert(body->moves==transforms);
    stones.reset();view.Update(audience,gravel);assert(!body->visible&&!view.Rendered);
    assert(stones.cast(Sand::dir(.54f)*115,500,0));view.Update(audience,gravel);
    assert(body->visible&&allocations==1&&body->moves==transforms+1);
    auto*& source=gravel.Batch[stones.shots[0].model];
    source=nullptr;view.Update(audience,gravel);
    assert(!body->visible&&!view.Rendered&&allocations==1);
    for(const auto& p:prototypes)assert(!p.moves&&p.colliding&&p.overlaps&&p.navigates);
    std::puts("Stand view: shared assets, material, motion, sleep, reset and no gameplay collision passed");
}
