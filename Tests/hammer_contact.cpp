#define BBAEBIUS_GRIP_TEST
#include "../Source/BBAEBIUS/Armory.inl"
#include "../Source/BBAEBIUS/ImpactCadence.h"
#include <cassert>
#include <cstdio>

using namespace Sand;
namespace {
using Check=ImpactCadence::BluntStop;
using Line=BladeLine;
using Frame=GearStress::Frame;
using Shape=FallingBlade::Frame;

void poll(){
    for(bool left:{false,true})for(auto line:DirectionInput::StrokeLines){
        Fighter f;f.face=dir(.32f);f.weapon=1;f.fittings.hand=2;
        f.leftGrip=left;f.rightArmLost=left;
        f.start(Swing,.6f,false,line);f.swing=.38f;
        const auto m=AttackMotion::pose(f,0);
        const auto hold=BladeMount::solve(f,m,true,Up*1.28f,{.25f,-.31f,1.28f});
        assert(hold.ready&&dot(hold.z,m.axis)>.999f);
        const auto start=DirectionInput::startAxis(line);
        const V direction=f.face.right()*(-start.x)-Up*start.y;
        assert(dot(cross(hold.z,hold.x),direction)>.95f);
    }
}
void release(){
    for(bool left:{false,true})for(int form:{0,1,2,3})
    for(int button:{int(Light),int(Heavy)})for(float hold:{.04f,.18f,.30f,.62f,.95f}){
        Fighter f;f.face=dir(.3f);f.weapon=1;f.fittings.hand=form;
        f.leftGrip=left;f.rightArmLost=left;f.held=button;f.charging=hold;
        const V off={-1,-1,0};
        auto sample=[&](){
            const auto move=AttackMotion::pose(f,0);
            const auto arm=PerformanceCue::actor(f,0,false,0);
            const V predicted=f.face*arm.maceAxis.x+f.face.right()*arm.maceAxis.y+Up*arm.maceAxis.z;
            assert(move.line!=AttackMotion::Line::None&&dot(move.axis,predicted)>.999f);
            auto h=BladeMount::solve(f,move,true,Up*1.28f,off);
            assert(h.ready);
            return h;
        };
        const auto before=sample();
        f.start(f.heldMove(),hold,false);
        const auto after=sample();
        assert(dot(before.z,after.z)>.999f);
        assert(dot(cross(before.z,before.x),cross(after.z,after.x))>.999f);
    }
}
void contact(int hz,bool hammer,bool left){
    Game g;
    g.playerView=g.traceMelee=g.field=true;g.restart();
    auto& f=g.a;auto& t=g.b;
    f.face={1,0,0};f.p={};t.p={1.22f,0,0};
    f.weapon=1;f.fittings.hand=hammer?2:0;
    f.leftGrip=left;f.rightArmLost=left;
    f.start(Swing,.7f,false,Line::FromRight);
    f.edgeDriven=true;f.swing=.375f;
    g.equipGear(f,1);
    Shape mace,body;
    FallingBlade::weapon(mace,School::Open,true,hammer);
    body.body[0].axis={{1.21f,0,.77f},{1.21f,0,1.51f},.182f};body.count=1;
    Contact h;h.zone=Chest;h.bone=2;h.time=.46f;h.velocity=6;h.closing=5;
    h.point={1.21f,.182f,1.18f};h.normal={0,1,0};h.relative={0,-5,0};
    const float dt=1.f/hz;
    Check stop;
    stop.begin(g,f,t,h,dt);assert(!stop.swing);
    assert(g.measuredHit(f,t,g.boutId,f.swingSerial,h));
    const float hp=t.hp;
    assert(hp>0&&hp<t.maxHp&&t.touchSerial==1);
    stop.begin(g,f,t,h,dt);assert(stop.active(g,f,t));
    float worst=10,raw=10;
    for(int i=0;i<hz*.35f;++i){
        const float time=i*dt;
        f.swing=.375f-time;
        Frame blade{{.47f+.029f*sinf(time*21),0,1.18f},{0,1,0},{0,0,1},{1,0,0}};
        const auto pivot=blade.origin;
        body.body[0].axis.b.y=.024f*sinf(time*14);
        raw=fminf(raw,Check::gap(blade,mace,body));
        stop.age=time;
        const V other={.34f,-.21f,1.23f};
        assert(stop.solve(f,other,blade,mace,body));
        assert(blade.valid()&&(blade.origin-pivot).len()<.00001f);
        worst=fminf(worst,Check::gap(blade,mace,body));
        assert(t.hp==hp&&t.touchSerial==1&&g.hits==1);
        assert(!g.measuredHit(f,t,g.boutId,f.swingSerial,h));
    }
    assert(worst>=.0019f&&raw<-.18f);
    ++f.swingSerial;assert(!stop.active(g,f,t));--f.swingSerial;
    ++g.b.slot;assert(!stop.active(g,f,t));--g.b.slot;
    f.gear.weaponBroken=true;assert(!stop.active(g,f,t));f.gear.weaponBroken=false;
    f.passing=true;assert(!stop.active(g,f,t));f.passing=false;
    h.shield=true;stop.begin(g,f,t,h,dt);assert(!stop.swing);
}
}
int main(){
    poll();release();
    for(auto hz:{24,30,60,90,120,240})for(bool hammer:{false,true})
        for(bool left:{false,true})contact(hz,hammer,left);
    puts("16 oriented hammer faces, 24 live-grip deflections. One hit, no overlap or loose handle.");
}
