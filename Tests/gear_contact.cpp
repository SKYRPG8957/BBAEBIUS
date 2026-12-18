#define BBAEBIUS_EDGE_TEST
#include "../Source/BBAEBIUS/EdgeRig.inl"
#undef BBAEBIUS_EDGE_TEST
#include <cassert>
#include <cstdio>
#include <initializer_list>

using namespace Sand;
namespace {
using G=GearStress;
using Pose=MeasuredStrike::Pose;
using Hit=StrikePath::Hit;
using Action=StrikePath::Action;
struct Pair {
    G a,b;
    Pair(){a.equip(7,1,11,12);b.equip(7,6,21,22);}
};
Action attack(){
    Action a;
    a.bout=7;a.owner=1;a.victim=6;a.swing=4;a.power=.5f;
    a.active=a.guarding=true;
    return a;
}
G::Frame shieldAt(float y,float angle){
    const float c=cosf(angle),s=sinf(angle);
    return {{.69f,y,1.2f},{c,0,s},{-s,0,c},{0,-1,0}};
}
G::Frame gripAt(float y,float roll){
    const float c=cosf(roll),s=sinf(roll);
    return {{0,y,1.2f},{0,c,s},{0,-s,c},{1,0,0}};
}
Pose pose(float remaining,float y,float target,float roll=0,float turn=0){
    Fighter f;f.face={1,0};f.start(Slash,.5f,false);f.swing=remaining;
    Pose p;
    p.weaponId=132;p.bodyId=992;p.shieldId=847;
    p.motion=AttackMotion::pose(f,0);p.remaining=remaining;
    p.grip=gripAt(y,roll);p.shield=shieldAt(target,turn);
    p.weapon=G::Weapon::Sword;p.guardKit=School::Open;
    p.frame.hand=p.grip.origin+Up*.07f;
    auto& r=p.frame.rig;
    r.blade={p.grip.origin+V{.115f,0,0},p.grip.origin+V{1.14f,0,0},.033f};
    const V centre{1.03f,target,1.2f};
    r.body[r.count++]={{centre,centre,.07f},-3,Arm,false,false,true};
    return p;
}
void live(int hz){
    const float dt=1.f/hz;
    MeasuredStrike edge;Pair pair;
    int hits=0;
    for(int k=0;k<hz/7;++k){
        const float t=k*dt;
        auto p=pose(.47f-t,-.85f+t*16,-.4f+t*2);
        Hit h;
        if(!edge.sample(attack(),k+1,p,dt,h))continue;
        ++hits;
        // Blade moves +16 m/s, shield +2 m/s. Debris inherits the world
        // velocity, while wear correctly keeps the relative 14 m/s.
        assert((edge.gearWorldVelocity-V{0,16,0}).len()<.001f);
        assert((edge.gearWorldNormal-V{0,-1,0}).len()<.001f);
        assert(!edge.takeGear(k,11,22).touch.valid());
        const auto i=edge.takeGear(k+1,11,22);
        assert((edge.gearWorldVelocity-h.bladeVelocity).len()<1.e-6f);
        assert((edge.gearWorldNormal-h.touch.normal).len()<1.e-6f);
        assert(i.owner==1&&i.victim==6&&i.bout==7&&i.swing==4);
        assert(i.weaponId==11&&i.shieldId==22&&i.weapon==G::Weapon::Sword);
        assert(!edge.takeGear(k+1,11,22).touch.valid());
        assert((i.touch.point-V{.34f,0,.07f}).len()<.0003f);
        assert((i.touch.relative-V{0,0,-14}).len()<.001f);
        assert((i.touch.normal-Up).len()<.0001f);
        assert((i.tip-i.hand-V{1.14f,0,0}).len()<.0001f);
        assert((i.cutAxis-V{0,1,0}).len()<.0001f);
        const auto r=pair.a.strike(pair.b,i);
        assert(r.accepted&&fabsf(pair.a.weaponWear-.56f)<.0001f);
        assert(!pair.a.strike(pair.b,i).accepted);
    }
    assert(hits==1);
    assert(!edge.gearWorldVelocity.len()&&!edge.gearWorldNormal.len());
    std::printf("C09a %d Hz moving guard, owner 1 to 6, blade %.3f shield %.3f\n",
        hz,pair.a.weaponWear,pair.b.shieldWear);
}
bool sweep(MeasuredStrike& edge,const Pose& p,const Pose& q,Hit& h,Action a=attack()){
    assert(!edge.sample(a,1,p,.10f,h));
    return edge.sample(a,2,q,.10f,h);
}
void rotation(){
    // C04 clips the start of this tick. The hit is at 35% of the original
    // tick, inside a 142-degree blade roll and 109-degree shield rotation.
    const Pose p=pose(.5f,-.593f,0,-1.24f,-.86f),q=pose(.4f,.807f,0,1.24f,1.04f);
    MeasuredStrike edge;Hit h;
    assert(sweep(edge,p,q,h));
    const float u=h.touch.time;
    assert(fabsf(u-.35f)<.0001f&&fabsf(h.seconds-u*.1f)<.00001f);
    const auto x=shieldAt(0,-.86f+1.9f*u),y=gripAt(-.593f+1.4f*u,-1.24f+2.48f*u);
    const auto i=edge.takeGear(2,11,22);
    assert((i.hand-x.point(y.origin)).len()<.0002f);
    assert((i.touch.point-x.point(h.touch.point)).len()<.0002f);
    assert((i.touch.relative-x.vector(h.touch.relative)).len()<.0002f);
    assert((edge.gearWorldVelocity-h.bladeVelocity).len()<1.e-6f);
    assert((edge.gearWorldNormal-h.touch.normal).len()<1.e-6f);
    assert((i.cutAxis-x.vector(y.y)).len()<.0002f);
    assert((i.hand-x.point(mix(p.frame.hand,q.frame.hand,u))).len()>.06f);
    Pair actual,end;
    const auto r=actual.a.strike(actual.b,i);
    // Vary only the cutting-plane roll, leaving timing and leverage unchanged.
    auto stale=G::measured(h,x,y.origin,y.origin+V{1.14f,0,0},q.grip.y,
                           q.weapon,q.guardKit,11,22);
    const auto wrong=end.a.strike(end.b,stale);
    assert(r.accepted&&r.sideLoad>.9f&&wrong.accepted&&wrong.sideLoad==0);
    std::printf("pose %.3f, measured side load %.3f, stale pose %.3f\n",u,r.sideLoad,wrong.sideLoad);
}
void curved(){
    auto turn=[](float remaining,float angle){
        Pose p=pose(remaining,0,0);
        const V hand{0,0,1.2f},d=dir(angle);
        p.frame.hand=hand;p.grip={hand+d*.075f,d.right(),Up,d};
        auto& rig=p.frame.rig;
        rig.blade={p.grip.origin+d*.115f,p.grip.origin+d*.45f,.033f};
        rig.extra[0]={rig.blade.b,p.grip.origin+d*1.14f,.033f};rig.extras=1;
        return p;
    };
    const auto p=turn(.50f,-.68f),q=turn(.40f,.68f);
    MeasuredStrike edge;Hit h;
    assert(sweep(edge,p,q,h)&&h.piece==1);
    const auto i=edge.takeGear(2,11,22);
    const V axis=dir(-.68f+1.36f*h.touch.time);
    assert((i.hand-p.shield.point(p.frame.hand+axis*.075f)).len()<.0001f);
    assert((i.tip-i.hand-p.shield.vector(axis*1.14f)).len()<.0001f);
    const V chord=mix(p.frame.rig.extra[0].b,q.frame.rig.extra[0].b,h.touch.time);
    assert((p.shield.point(chord)-i.tip).len()>.2f);
}
void invalid(){
    for(int test=0;test<10;++test){
        auto p=pose(.5f,-.593f,0),q=pose(.4f,.807f,0);
        if(test==0)q.grip=gripAt(.807f,3.1f);
        if(test==1)q.shield=shieldAt(0,3.1f);
        if(test==2)q.shield.y=q.shield.z;
        if(test==3)q.weapon=G::Weapon::Other;
        if(test==4)q.grip.origin.x+=.5f;
        if(test==5)q.shieldId++;
        if(test==6)q.weaponId++;
        if(test==7)q.bodyId++;
        MeasuredStrike edge;Hit h;
        // A suspect visual basis may suppress wear, never the valid guard.
        const bool found=sweep(edge,p,q,h);
        assert(found==(test<5||test>=8));
        if(test==8)edge.cut();
        if(test==9)edge.reset();
        assert(!edge.takeGear(2,11,22).touch.valid());
        assert(!edge.gearWorldVelocity.len()&&!edge.gearWorldNormal.len());
    }
    MeasuredStrike edge;Hit h;auto a=attack();a.parry=true;
    assert(sweep(edge,pose(.50f,-.593f,0),pose(.40f,.807f,0),h,a));
    const auto i=edge.takeGear(2,11,22,G::Material::Metal);
    assert(i.parry&&i.material==G::Material::Metal);
}
}
int main(){
    for(int hz:{30,60,120,144,240})live(hz);
    rotation();curved();invalid();
}
