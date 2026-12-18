#include "../Source/BBAEBIUS/ImpactCadence.h"
#include <cassert>
#include <cstdio>
#include <limits>
#include <initializer_list>

using namespace Sand;
namespace {
using Deflection=ImpactCadence::Deflection;
using Frame=GearStress::Frame;
constexpr V Front{1,0,0},Side{0,1,0};
struct Pose {
    int Current=4;
    float At=.2f;
    PerformanceCue Cue;
};
struct Block {
    Game game;
    ImpactCadence beat;
    ImpactRoute::Panels panels;
    Pose hero,rival;
    bool reverse;
    Fighter& a(){return reverse?game.b:game.a;}
    Fighter& b(){return reverse?game.a:game.b;}
    Deflection& impulse(){return beat.guards[reverse?1:0];}
    explicit Block(bool other=false):reverse(other){
        game.field=game.playerView=game.traceMelee=true;
        game.restart();
        a().school=b().school=School::Open;
        a().p={};b().p={2,0,0};a().face=Front;b().face=Front*(-1);
        a().swing=.37f;a().swingSerial=3;a().move=Slash;
        a().edgeClosed=a().edgeDriven=b().block=true;
    }
    void step(float dt,bool live=true){
        game.time+=dt;
        beat.step(game,dt,0,live,{},&hero,&rival,panels);
        game.contacts=0;
    }
    void hit(float dt,bool metal=true,bool parry=false,bool broken=false,float slide=0){
        auto& t=b().note(Arm,Slash,false,false,.85f);
        t.guarded=true;t.parried=parry;
        auto& c=t.measured;
        c.time=.31f;c.shield=true;c.normal=Front*(-1);c.point={.94f,.24f,1.30f};
        c.relative={10,slide,0};c.velocity=c.relative.len();c.closing=10;
        GearStress::Result panel;panel.accepted=true;panel.weaponBroke=broken;
        assert(panels.set(game,b(),metal?ImpactRoute::Surface::Metal:ImpactRoute::Surface::Wood,panel));
        if(parry){a().interrupt();a().stun=.84f;}
        game.contacts=reverse?1:2;
        step(dt);
    }
};
float gap(Frame blade,Frame shield,School kit,bool mace,School enemy){
    FallingBlade::Frame shape;
    FallingBlade::weapon(shape,kit,mace);
    float space=100;
    for(int k=0;k<=shape.extras;++k){
        const auto edge=Deflection::world(blade,shape.edge(k));
        for(int i=0;i<9;++i){
            const auto wall=Deflection::world(shield,FallingBlade::guard(enemy,i));
            space=fminf(space,sqrtf(closest(edge,wall).dist2)-edge.radius-wall.radius);
        }
    }
    return space;
}
void run(int hz,bool other,bool mace){
    Block scene(other);
    const float dt=1.f/hz;
    scene.hit(dt,true,other,false,-7);
    auto& r=scene.impulse();
    assert(r.serial&&!scene.beat.guards[other?0:1].serial);
    const auto hp=scene.b().hp,wear=scene.b().gear.shieldWear,swing=scene.a().swing;
    const Frame original{{.22f,.105f,1.20f},Side,Up,Front};
    const Frame board{{1.08f,0,1.30f},Up,Side,Front*(-1)};
    assert(gap(original,board,School::Open,mace,School::Open)<0);
    float tilt=0,tip=0;
    int corrected=0;
    for(int i=0;i<hz/3;++i){
        Frame blade=original,shield=board;
        const float t=i*dt;
        blade.origin.x-=cap((t-.06f)/.11f)*.74f;
        const V grip=blade.origin;
        const V otherHand=grip-Side*.22f;
        if(r.solve(scene.game,scene.a(),scene.b(),mace,otherHand,blade,shield)){
            ++corrected;
            assert(blade.valid()&&shield.valid());
            assert((blade.origin-grip).len()<.000001f&&(shield.origin-board.origin).len()<.000001f);
            assert(gap(blade,shield,School::Open,mace,School::Open)>.0008f);
            assert(closest({grip,grip+blade.z,0},{otherHand,otherHand,0}).dist2>sq(.075f));
            tilt=fmaxf(tilt,(board.z-shield.z).len());
            tip=fmaxf(tip,(original.z-blade.z).len());
        }else if(t<.14f)assert(false);
        if(t>.24f)assert((blade.z-original.z).len()<.00001f);
        scene.step(dt);
    }
    assert(corrected>2&&tilt>.01f&&tilt<.16f&&tip>.13f);
    assert(!r.serial&&scene.a().swing==swing&&scene.b().hp==hp&&scene.b().gear.shieldWear==wear);
    assert(scene.b().touchSerial==1&&scene.a().edgeClosed);
}
void interruptions(){
    constexpr float dt=1.f/60;
    for(int n=0;n<11;++n){
        Block s;s.hit(dt);assert(s.impulse().serial);
        switch(n){
        case 0:++s.a().swingSerial;break;
        case 1:s.b().gear.shieldBroken=true;break;
        case 2:s.a().gear.weaponBroken=true;break;
        case 3:s.b().severed=true;break;
        case 4:++s.b().slot;break;
        case 5:++s.a().gear.weaponId;break;
        case 6:s.a().mounted=true;break;
        case 7:s.a().interrupt();break;
        case 8:s.game.firstView=true;break;
        case 9:s.game.time=-1;break;
        default:break;
        }
        s.step(dt,n!=10);assert(!s.impulse().serial);
    }
    Block broken;broken.hit(dt,true,false,true);assert(!broken.impulse().serial);
    Block metal,wood,glance;
    metal.hit(dt);wood.hit(dt,false);glance.hit(dt,true,false,false,14);
    assert(metal.impulse().ring>wood.impulse().ring&&metal.impulse().bounce>wood.impulse().bounce);
    assert(glance.impulse().slide>metal.impulse().slide&&glance.impulse().bounce<metal.impulse().bounce);
    auto& r=wood.impulse();
    Frame blade,board;board.origin.x=std::numeric_limits<float>::quiet_NaN();
    assert(!r.solve(wood.game,wood.a(),wood.b(),false,{},blade,board));
}
}
int main(){
    for(int hz:{30,60,100,120,144})
        for(bool other:{false,true})for(bool mace:{false,true})run(hz,other,mace);
    interruptions();
    std::puts("Guard deflection: 20 rates/sides/weights, contact clearance, parry and release");
}
