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
    float watts=0;
    void SetIntensity(float w){watts=w;}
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
    UWorld world;AArenaView view;FArmoryScene room;Sand::Shop::Visit v;
    using State=Sand::Shop::Visit;
    auto draw=[&](State::Stage stage,float time){
        v.stage=stage;v.elapsed=time;room.Frame(&world,&view,v,1.7778f);
        float day=0;
        for(auto p:actor.owned)if(auto l=dynamic_cast<UPointLightComponent*>(p)){
            assert(l->watts>0&&l->watts<480);
            if(l!=room.Lamp[0]&&l!=room.Lamp[1])day+=l->watts;
        }
        return day;
    };
    const float noon=draw(State::Explore,0);
    const auto objects=actor.owned.size();
    float last=noon;
    for(int i=1;i<=60;i++){
        float now=draw(State::Recline,State::LieTime*i/60);
        assert(now<=last+.001f);last=now;
    }
    const float dark=draw(State::Night,.8f);
    assert(dark<noon*.18f&&dark>0);
    assert(room.Lamp[0]->watts<230&&view.PostProcessSettings.AutoExposureBias<0);
    for(int i=0;i<=60;i++){
        float now=draw(State::Dawn,State::DawnTime*i/60);
        assert(now>=last-.001f);last=now;
    }
    assert(fabsf(draw(State::Wake,.4f)-noon)<.001f);
    assert(actor.owned.size()==objects&&view.PostProcessSettings.AutoExposureBias>0);
    room.Close();assert(actor.owned.empty());
    printf("Ambient %.0f to %.0f to %.0f lumens, stable component count and cleanup OK\n",noon,dark,last);
}
