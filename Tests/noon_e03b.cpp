// Compile the actual scene against a recording adapter without an engine install.
#include "../Source/BBAEBIUS/ArmorerGoods.h"
#include "../Source/BBAEBIUS/ArmorerRoom.h"
#include "../Source/BBAEBIUS/ArmoryVisit.h"
#include <cassert>
#include <cstdio>
#include <vector>
struct FVector {
    double x=0,y=0,z=0;
    FVector(double a=0,double b=0,double c=0):x(a),y(b),z(c){}
    FVector operator+(FVector v)const{return {x+v.x,y+v.y,z+v.z};}
    FVector operator-(FVector v)const{return {x-v.x,y-v.y,z-v.z};}
    FVector operator*(double t)const{return {x*t,y*t,z*t};}
    FVector Rotation()const{return *this;}
};
FVector WorldPoint(Sand::V v){return FVector(v.x,v.y,v.z)*100;}
struct FVector2D{static const FVector2D ZeroVector;};
const FVector2D FVector2D::ZeroVector{};
struct FVector4{FVector4(double=0,double=0,double=0,double=0){}};
struct FColor{FColor(int=0,int=0,int=0){}};
struct FLinearColor{
    float A=0;
    FLinearColor(float=0,float=0,float=0){}
    static FLinearColor FromSRGBColor(FColor){return {};}
    FLinearColor operator*(float){return {};}
    FColor ToFColor(bool){return {};}
};
template<class T>struct TArray:std::vector<T>{
    void Empty(){this->clear();}
    void SetNumUninitialized(int n){this->resize(n);}
};
struct FProcMeshTangent{};
struct USceneComponent{
    FVector p;bool shown=false;
    void RegisterComponent(){}
    void SetWorldLocation(FVector){}
    void SetRelativeLocation(FVector v){p=v;}
    void SetVisibility(bool b,bool){shown=b;}
    void SetupAttachment(USceneComponent*){}
    virtual ~USceneComponent()=default;
};
struct UProceduralMeshComponent:USceneComponent{
    int count=0;
    template<class... A>void UpdateMeshSection(int,const TArray<FVector>& v,const A&...){assert(int(v.size())==count);}
};
enum class ELightUnits{Lumens};
struct UPointLightComponent:USceneComponent{
    void SetIntensityUnits(ELightUnits){}
    void SetLightColor(FLinearColor){}
    void SetIntensity(float){}
    void SetAttenuationRadius(float){}
    void SetSourceRadius(float){}
    void SetCastShadows(bool){}
};
struct AActor{
    USceneComponent* root=nullptr;
    std::vector<USceneComponent*> owned;
    void SetRootComponent(USceneComponent* r){root=r;}
    USceneComponent* GetRootComponent(){return root;}
    void Destroy(){for(auto* p:owned)delete p;owned.clear();}
} actor;
struct UWorld{template<class T>T* SpawnActor(){return &actor;}};
template<class T>T* NewObject(AActor* a){auto* t=new T;a->owned.push_back(t);return t;}
auto* ForumPiece(USceneComponent*,Sand::Mesh& m){
    auto* p=NewObject<UProceduralMeshComponent>(&actor);p->count=m.size;return p;
}
struct AArenaView{
    struct {
        float AutoExposureBias,VignetteIntensity,DepthOfFieldFocalDistance,DepthOfFieldFstop;
        FVector4 ColorSaturation;
    } PostProcessSettings;
    FVector2D GateOffset;
    AArenaView* GetCameraComponent(){return this;}
    void SetFieldOfView(float f){assert(f>0&&f<180);}
    void SetActorLocationAndRotation(FVector,FVector){}
};
namespace FMath{
float Sin(float a){return sinf(a);}float Cos(float a){return cosf(a);}
float Lerp(float a,float b,float t){return a+(b-a)*t;}
float Clamp(float a,float b,float c){return Sand::cap(a,b,c);}
float DegreesToRadians(float x){return Sand::Tau*x/360;}
float RadiansToDegrees(float x){return x*360/Sand::Tau;}
float Atan(float x){return atanf(x);}float Tan(float x){return tanf(x);}
}
#include "../Source/BBAEBIUS/ArmoryScene.inl"
int main(){
    UWorld world;AArenaView view;FArmoryScene scene;Sand::Shop::Visit v;
    static_assert(sizeof(scene.Goods)/sizeof(scene.Goods[0])==Sand::Armorer::Count);
    v.reach=1;
    for(int id:{0,1,2,4,5}){
        v.display=id;v.stage=Sand::Shop::Visit::Handover;v.push=1;v.sold=true;
        Sand::Mesh m;Sand::Shop::product(m,id);
        for(int frame=0;frame<=60;++frame){
            v.lift=frame/60.f;
            scene.Frame(&world,&view,v,1.7778f);
            assert(!scene.Goods[3]&&scene.Goods[id]->count==m.size);
            for(int i=0;i<Sand::Armorer::Count;++i)
                if(scene.Goods[i])assert(scene.Goods[i]->shown==(i==id&&frame<60));
            FVector t=scene.Tray->p+scene.Goods[id]->p;
            for(int i=0;i<m.size;i++){
                FVector q=t+WorldPoint(m.data[i].p);
                assert(q.x < -105 || q.z>=105.49);
                assert(fabs(q.y)<68);
            }
        }
    }
    v.display=99;scene.Frame(&world,&view,v,1.6f);
    for(auto* p:scene.Goods)assert(!p||!p->shown);
    scene.Close();assert(!scene.Room&&actor.owned.empty());
    puts("5 real meshes, 305 handover frames, visibility, invalid ID, teardown OK");
}
