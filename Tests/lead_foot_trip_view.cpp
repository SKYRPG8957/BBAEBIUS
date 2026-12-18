#include "../Source/BBAEBIUS/FootTrip.h"
#define BBAEBIUS_IMPACT_ORIGIN_ONLY
#include "../Source/BBAEBIUS/Performer.inl"
#undef BBAEBIUS_IMPACT_ORIGIN_ONLY
#include <cassert>
#include <cstdio>

// Simulated engine boundary only. Compile the actual adapter and cut slots.
#define TEXT(x) x
#ifndef UE_BUILD_SHIPPING
#define UE_BUILD_SHIPPING 0
#endif
#define UE_LOG(Category,Verbosity,...) std::printf(__VA_ARGS__)
struct FVector {
    double X,Y,Z;
    FVector(double x=0,double y=0,double z=0):X(x),Y(y),Z(z){}
    FVector operator-(FVector p)const{return {X-p.X,Y-p.Y,Z-p.Z};}
    FVector operator+(FVector p)const{return {X+p.X,Y+p.Y,Z+p.Z};}
    FVector operator*(double k)const{return {X*k,Y*k,Z*k};}
};
static FVector WorldPoint(Sand::V p){return FVector(p.x,p.y,p.z)*100;}
struct FMath {
    static double Min(double a,double b){return fmin(a,b);}
    static double Max(double a,double b){return fmax(a,b);}
    static double Abs(double a){return fabs(a);}
};
enum class EAxis { X, Y, Z };
enum class ECollisionEnabled { NoCollision,PhysicsOnly };
struct FTransform {
    FVector p{0,0,7},axis[3]{{1,0,0},{0,0,-1},{0,1,0}};
    FVector GetLocation()const{return p;}
    FVector GetUnitAxis(EAxis a)const{return axis[int(a)];}
};
struct USceneComponent { virtual ~USceneComponent()=default; };
template<class T> T* Cast(USceneComponent* shape){return dynamic_cast<T*>(shape);}
struct UBoxComponent:USceneComponent {
    FTransform pose;
    unsigned id=37;
    FVector half{7,7,29},impulse,point;
    float mass=3.8f;
    int wakes=0,hits=0;
    bool physics=true,registered=true,attached=false,collision=true;
    auto GetComponentTransform()const{return pose;}
    auto GetScaledBoxExtent()const{return half;}
    auto GetUniqueID()const{return id;}
    auto GetMass()const{return mass;}
    bool IsRegistered()const{return registered;}
    bool IsSimulatingPhysics()const{return physics;}
    auto GetAttachParent()const{return attached?this:nullptr;}
    auto GetCollisionEnabled()const{return collision?ECollisionEnabled::PhysicsOnly:ECollisionEnabled::NoCollision;}
    void WakeAllRigidBodies(){++wakes;}
    void AddImpulseAtLocation(FVector i,FVector p){++hits;impulse=i;point=p;}
};
struct FPerformer {
    int Pieces=0;
    struct Rig {
        unsigned id=5;
        bool visible=true;
        FVector root;
        unsigned GetUniqueID()const{return id;}
        bool IsVisible()const{return visible;}
        FVector GetSocketLocation(const char*)const{return root+FVector(8.5,0,99);}
    } skin,*Skin=&skin;
    struct Animation {
        struct { bool Active=true; Sand::Footing::Balance Balance; } Ground;
        struct { bool Evaluated=true; FVector Heel[2],ToeBox[2];float Load[2]{.18f,.44f}; } GroundResult;
    } motion,*Pose=&motion;
    struct {
        struct { USceneComponent* shape=nullptr;auto Get()const{return shape;} } Loose;
    } Wounds[Sand::ImpactSite::Count]{};
    void place(Sand::V p){
        skin.root=WorldPoint(p);
        motion.Ground.Balance={};
        for(int i=0;i<2;++i){
            const auto base=skin.root+FVector(i?-18:12,i?11.7:-11.7);
            motion.GroundResult.Heel[i]=base+FVector(-1.9);
            motion.GroundResult.ToeBox[i]=base+FVector(13.05,0,3.9);
        }
    }
};
struct FTeamPerformers { FPerformer Member[9]; };
#include "../Source/BBAEBIUS/FootTripView.inl"

using namespace Sand;
struct Fixture {
    Game g;
    FFootTrips trips;
    FPerformer hero,rival;
    FTeamPerformers team;
    UBoxComponent arm;
    bool live=true,slide=false;
    const USceneComponent* hooked=nullptr;
    int releaseAt=100,calls=0;
    Fixture(){
        g.a.severed=true;
        hero.Pieces=1;
        hero.Wounds[Arm].Loose.shape=&arm;
        rival.skin.id=6;
        rival.motion.Ground.Active=false;
    }
    void cross(float pace=5.6f,bool opponent=false){
        auto& f=opponent?g.b:g.a;
        auto& walker=opponent?rival:hero;
        f.speed=pace;f.face={1,0,0};
        f.swing=.26f;f.edgeClosed=false;
        const float hp=f.hp,z=g.card.bridge()?DeckZ:0;
        bool tilted=false;
        for(int i=0;i<90;++i){
            f.p={-1.32f+i*pace/60.f,0,z};
            walker.place(f.p);
            g.roundTime+=1.f/60;
            auto step=[&]{
                if(!hooked){trips.Step(g,hero,rival,team,1.f/60,live,slide);return;}
                trips.Step(g,hero,rival,team,1.f/60,live,slide,[&](const USceneComponent* body){
                    ++calls;
                    return body==hooked&&i<releaseAt;
                });
            };
            step();
            const auto stepBefore=walker.motion.Ground.Balance.step;
            step();
            assert(walker.motion.Ground.Balance.step==stepBefore);
            tilted|=fabsf(stepBefore)>.001f;
        }
        assert(f.hp==hp&&!g.hits&&!g.contacts&&g.a.severed);
        assert(arm.hits==arm.wakes&&arm.hits<=1);
        if(!arm.hits){
            assert(f.swing>0&&!f.knock&&!f.stun&&!tilted);
            return;
        }
        assert(arm.impulse.X>0&&arm.impulse.X<=arm.mass*265.+.01&&fabs(arm.point.X)<15);
        assert(arm.point.Y<0&&fabs(arm.point.Z-100*z)<18);
        assert(f.edgeClosed&&!f.swing);
        assert(pace<4.f?(tilted&&f.stun>0&&!f.knock):(f.knock>0&&!tilted));
    }
};
int main(){
    Fixture a;
    const auto flat=a.trips.ReadBody(&a.arm);
    assert(flat.id==a.arm.id&&flat.mass==3.8f&&flat.bottom==0);
    assert(fabsf(flat.axis.a.y+.22f)<.0001f&&fabsf(flat.axis.b.y-.22f)<.0001f);
    a.cross();assert(a.arm.hits==1&&a.g.a.trauma.falling());
    a.live=false;a.trips.Step(a.g,a.hero,a.rival,a.team,1.f/60,false);
    assert(!a.trips.Tracking&&a.trips.Solver.last<0);
    Fixture b;b.cross(2.35f);assert(b.arm.hits==1);
    Fixture c;c.g.card.venue=Venue::Bridge;c.arm.pose.p.Z+=100*DeckZ;
    c.rival.motion.Ground.Active=true;c.slide=true;
    c.cross(5.6f,true);assert(c.arm.hits==1&&c.g.b.trauma.falling());
    Fixture d;d.g.a.severed=false;d.g.a.bothLegsLost=true;
    d.hero.Wounds[ImpactSite::RightLeg].Loose.shape=&d.arm;
    d.hero.Wounds[Arm].Loose.shape=nullptr;
    d.arm.mass=8.8f;d.arm.half={9,9,42};d.arm.pose.p.Z=9;
    d.rival.motion.Ground.Active=true;
    const auto leg=d.trips.ReadBody(&d.arm);
    assert(leg.bottom==0&&fabsf(leg.axis.b.y-.33f)<.0001f);
    d.g.a.severed=true;
    d.cross(5.6f,true);assert(d.arm.hits==1);
    for(int i=0;i<15;++i){
        Fixture w;USceneComponent other;
        switch(i){
            case 0:w.live=false;break;
            case 1:w.slide=true;break;
            case 2:w.arm.attached=true;break;
            case 3:w.arm.physics=false;break;
            case 4:w.arm.registered=false;break;
            case 5:w.arm.collision=false;break;
            case 6:w.hero.motion.Ground.Active=false;break;
            case 7:w.hero.motion.GroundResult.Evaluated=false;break;
            case 8:w.hero.skin.visible=false;break;
            case 9:w.hero.Wounds[Arm].Loose.shape=nullptr;break;
            case 10:w.hero.Wounds[Arm].Loose.shape=&other;break;
            case 11:w.arm.pose.p.Z+=17;break;
            case 12:w.arm.pose.p.Z-=6;break;
            case 13:w.hero.Pieces=0;break;
            case 14:w.g.card.venue=Venue::Bridge;break;
        }
        w.cross();assert(w.arm.hits==0);
    }
    Fixture held;held.hooked=&held.arm;held.cross();
    assert(held.arm.physics&&held.calls==90&&!held.arm.hits);
    Fixture released;released.hooked=&released.arm;released.releaseAt=8;released.cross();
    assert(released.calls==90&&!released.arm.hits);
    Fixture rested;rested.hooked=&rested.arm;rested.releaseAt=3;rested.cross();
    assert(rested.calls==90&&rested.arm.hits==1);
    Fixture own;own.hooked=&held.arm;own.cross();
    assert(own.calls==90&&own.arm.hits==1);
    std::puts("\nFootTripView: 6 impulses, 17 exclusions. Stand-in engine boundary.");
}
