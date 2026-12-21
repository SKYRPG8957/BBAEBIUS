#include "../Source/BBAEBIUS/DirectionLive.h"
#include "../Source/BBAEBIUS/PrivateWire.h"
#include "../Source/BBAEBIUS/PrivateSession.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <limits>

using namespace Sand;
namespace {
using L=BladeLine;
using M=AttackMotion;
using D=DirectionInput;
using Custom::Input;
namespace Wire=Custom::Wire;

// Screen-space mouse *travel*, independently of the implementation's
// chamber mapping. X is right, Y is up. Solo targets are hints only.
struct Stroke {int x,y;L cut;int aim;};
constexpr Stroke strokes[]={
    {-1, 0,L::FromRight,Arm}, { 1, 0,L::FromLeft,Arm},
    { 0,-1,L::High,Head},     { 0, 1,L::Lift,Chest},
    { 1,-1,L::ChopLeft,Chest},{-1,-1,L::ChopRight,Chest},
    { 1, 1,L::RiseLeft,Chest},{-1, 1,L::RiseRight,Chest}
};
struct View {bool first,middle;};
constexpr View views[]={{true,false},{false,false},{false,true}};

void jitter(float dt,View view){
    D motion;
    auto drag=[&](float dx,float dy){return motion.drag(dt,dx,dy,view.first,view.middle,true);};
    // A simultaneous wheel + attack must use the 8-count gesture threshold,
    // not the old preselection threshold of a previously held wheel.
    assert(drag(7,0).line==L::Free);
    assert(drag(1,0).line==L::FromLeft);
    motion.reset();
    assert(drag(0,-7).line==L::Free);
    assert(drag(0,-1).line==L::High);
    motion.reset();
    for(int i=0;i<20;++i){
        auto v=drag(i%2?.8f:-.8f,i%2?-.5f:.5f);
        assert(v.capture&&v.show&&v.line==L::Free);
    }
    assert(drag(-70,0).line==L::FromRight);
    assert(drag(42,0).line==L::FromRight); // through the centre
    assert(drag(2,-1).line==L::FromRight);
    assert(drag(18,1).line==L::FromLeft);
    assert(drag(0,.45f).line==L::FromLeft);
    motion.reset();
    assert(drag(0,0).line==L::Free);
    assert(drag(0,-40).line==L::High);
    auto bad=drag(std::numeric_limits<float>::infinity(),1);
    assert(!bad.capture&&bad.line==L::Free&&drag(0,0).line==L::Free);
    // Selecting the initial shoulder with an earlier wheel hold is still
    // possible without confusing its hint with the later attack travel.
    if(view.middle){
        motion.reset();
        auto hover=motion.drag(dt,25,0,false,true,false);
        assert(hover.capture&&hover.line==L::FromRight);
        assert(drag(0,0).line==L::FromRight);
        assert(drag(0,-22).line==L::High);
    }
}

void setup(Game& g,View view){
    g.playerView=g.field=true;g.restart();
    g.firstView=view.first;g.scriptedOpponent=true;
    g.yaw=.73f;g.a.face=dir(g.yaw);g.b.face=g.a.face*(-1);
    g.a.p={};g.b.p=g.a.face*1.55f;g.think=100;
}

void cancel(float dt,View view){
    Game g;setup(g,view);
    DirectionLive live;
    int keys=Light|(view.middle?Focus:0);
    assert(live.input(g,keys,dt,30,-30,true));
    g.tick(dt,keys);
    assert(g.a.held&&g.a.cut==L::ChopLeft);
    keys=Dodge;
    live.input(g,keys,dt,0,0,true);g.tick(dt,keys);
    assert(g.a.dodge>0&&!g.a.held&&!g.a.swingSerial);
    keys=0;
    assert(!live.input(g,keys,dt,0,0,false));
    assert(!g.traceMelee&&g.requestedCut==L::Free&&!live.cursor.show);
    g.tick(dt,0);
    assert(!g.a.swingSerial&&!g.a.charging);
}

void travel(const Stroke& s,V before,V after,V right){
    assert(std::fabs(before.len()-1)<.001f&&std::fabs(after.len()-1)<.001f);
    const float dx=dot(after-before,right),dy=after.z-before.z;
    if(s.x)assert(dx*s.x>.34f);
    else assert(std::fabs(dx)<.12f);
    if(s.y)assert(dy*s.y>.34f);
    else assert(std::fabs(dy)<.24f);
    if(s.x&&s.y)assert(std::fabs(dx/dy)>.55f&&std::fabs(dx/dy)<1.65f);
}

// Use Game::tick's own substeps. Take actual poses on opposite sides of
// the contact, never set swing, cut, force or phase directly.
L solo(const Stroke& s,int hz,View view,bool mace){
    Game g;setup(g,view);
    g.a.weapon=int(mace);g.equipGear(g.a,1);
    DirectionLive live;
    const float dt=1.f/hz;
    const int samples=hz/5;
    const float delta=36.f/(samples*std::hypot(float(s.x),float(s.y)));
    for(int n=0;n<samples;++n){
        int keys=Light|Aim|TurnRight|(view.middle?Focus:0);
        assert(live.input(g,keys,dt,s.x*delta,s.y*delta,true));
        assert(keys==Light&&g.traceMelee&&!live.cursor.recenter);
        g.tick(dt,keys);
        assert(g.a.held==Light&&!g.a.swing&&g.firstView==view.first);
    }
    const L captured=live.cursor.line;
    assert(captured==s.cut&&g.a.cut==s.cut&&g.a.target==s.aim);
    assert(live.display(g.a)==s.cut);
    const auto prep=M::pose(g.a,0);
    assert(prep.line!=M::Line::None&&prep.clip>=0&&prep.weight>0);
    int keys=0;
    assert(live.input(g,keys,dt,0,0,true));
    g.tick(dt,keys);
    assert(g.a.cut==s.cut&&g.a.swingSerial==1&&g.a.edgeDriven);
    assert(g.a.move==(mace?Swing:Slash)&&g.a.swing>M::ContactAt);
    V before{},after{};
    const V right=g.a.face.right();
    int window=0;
    for(int n=0;n<hz&&g.a.swing>0;++n){
        const auto pose=M::pose(g.a,0);
        assert(pose.clip==prep.clip&&pose.line==prep.line&&g.a.cut==s.cut);
        if(g.a.swing>=M::ContactAt+.05f)before=pose.axis;
        if(g.a.swing<=M::ContactAt-.05f&&after.len()<.5f)after=pose.axis;
        const float previous=g.a.swing;
        int freeKeys=0;
        live.input(g,freeKeys,dt,-s.x*8,-s.y*8,true);
        g.tick(dt,freeKeys);
        window+=pose.window(previous,g.a.swing).valid();
    }
    assert(window>0&&!g.a.swing&&g.a.edgeClosed&&g.a.swingSerial==1);
    // Without a skeletal sweep a solo hint must never force a body hit.
    assert(!g.b.touchSerial&&g.b.hp==g.b.maxHp);
    travel(s,before,after,right);
    return captured;
}

Input wire(L cut,int keys,bool first,unsigned round,bool cancel=false){
    Input in{};in.keys=keys;in.line=cut;in.firstPerson=first;in.cancel=cancel;
    Wire::Byte bytes[Wire::InputBytes]{};
    Wire::writeInput(bytes,in,round);
    Input decoded;
    assert(Wire::u32(bytes)==round&&Wire::readInput(bytes,sizeof bytes,decoded));
    assert(decoded.line==cut&&decoded.keys==(cancel?0:keys)&&decoded.firstPerson==first);
    assert(decoded.cancel==cancel);
    bytes[12]=Wire::Byte(int(L::Last)+1);
    assert(!Wire::readInput(bytes,sizeof bytes,in));
    return decoded;
}

// The attack and release may both be buffered before the host advances a
// single tick. No snapshot of a held attack can have reached this guest.
void fastRelease(const Stroke& s,float dt,View view){
    using namespace Custom;
    Session server,guest;
    constexpr unsigned code=520731;
    server.host(code);
    assert(server.attach(0));
    guest.join(code);
    auto route=[](Session& from,Session& to){
        auto& stream=from.links[0].tx;
        if(!stream.size())return;
        assert(to.receive(0,stream.data(),stream.size())==Fault::None);
        stream.pop(stream.size());
    };
    route(guest,server);server.advance(0,{});route(server,guest);
    assert(guest.command(Action::Ready,1)==Error::Ok);
    route(guest,server);
    assert(server.command(Action::Start)==Error::Ok);
    for(int n=0;n<30;++n){
        server.advance(.1f,{});route(server,guest);
    }
    assert(guest.fighting()&&guest.local==1&&!guest.battle.fighters[1].held);
    D mouse;
    auto send=[&](int keys,float dx,float dy){
        const bool preparing=guest.battle.fighters[1].held||(keys&Light);
        const auto hint=mouse.drag(dt,dx,dy,view.first,view.middle,preparing);
        // Match PrivateCast::Controls. Idle cursor hints are not attack
        // requests. On release the host retains its last committed line.
        Input in{};in.keys=keys|(view.middle?Focus:0);
        in.firstPerson=view.first;in.yaw=.5f*Tau;
        in.line=preparing?hint.line:L::Free;
        guest.advance(dt,in);
        return hint;
    };
    const auto down=send(Light,30.f*s.x,30.f*s.y);
    const auto up=send(0,0,0);
    assert(down.capture&&down.line==s.cut&&up.line==s.cut&&!up.recenter);
    assert(guest.links[0].tx.size()==2*(Wire::Header+Wire::InputBytes));
    const auto idle=send(0,0,0);
    assert(idle.line==L::Free&&!idle.recenter);
    route(guest,server);
    server.advance(2.f*Session::Step,{});
    const auto& fighter=server.battle.fighters[1];
    assert(fighter.swingSerial==1&&fighter.swing>0&&!fighter.held);
    assert(fighter.cut==s.cut&&fighter.target==s.aim);
}

void host(const Stroke& s,L captured,bool first,bool cancel){
    using namespace Custom;
    Room room;room.open();int second=-1;
    assert(room.join(second)==Error::Ok&&second==1);
    // The head-sweep assertion below measures a helmet, unlike Minwoo's bare head.
    assert(room.apply(second,Action::Character,0)==Error::Ok);
    assert(room.apply(1,Action::Ready,1)==Error::Ok&&room.apply(0,Action::Start)==Error::Ok);
    room.tick(3);
    Battle battle;battle.start(room);
    auto& player=battle.fighters[0];auto& rival=battle.fighters[1];
    player.p={};rival.p={1.51f,0,0};
    Input inputs[MaxPlayers]{};
    inputs[1].yaw=.5f*Tau;
    const auto step=[&](const Input& in,int ticks){
        inputs[0]=in;
        while(ticks-->0)battle.step(room,inputs,1.f/60);
    };
    step(wire(captured,Light,first,room.round),12);
    assert(player.held==Light&&player.cut==s.cut&&player.target==s.aim);
    step(wire(L::Free,cancel?Light:0,first,room.round,cancel),1);
    if(!cancel)assert(player.swing&&player.swingSerial==1&&player.cut==s.cut);
    // Loss of focus after commitment must not rewind an already released swing.
    if(!cancel)step(wire(L::Free,0,first,room.round,true),1);
    step({},70);
    assert(!player.held&&!player.charging&&!player.swing);
    if(cancel){
        assert(!player.swingSerial&&!rival.touchSerial&&rival.hp==rival.maxHp);
        return;
    }
    assert(rival.touchSerial==1&&rival.hp==rival.maxHp&&battle.lastHitBy[1]==0);
    const auto& touch=rival.touch(1);
    assert(touch.zone==s.aim&&!touch.measured.valid());
    assert(!touch.depth&&!touch.guarded&&touch.protection==1&&rival.armorWear(s.aim,touch.right)>0);
    if(s.cut==L::High)assert(touch.zone==Head&&rival.armorWear(Head)>0);
    if(s.aim==Arm)assert(touch.right==(s.x>0)&&rival.armorWear(Arm,touch.right)>0);
}
}

int main(){
    int solos=0,hosts=0,fast=0;
    for(int hz:{30,60,90,120,144,240})for(auto view:views){
        jitter(1.f/hz,view);cancel(1.f/hz,view);
        for(const auto& stroke:strokes){
            fastRelease(stroke,1.f/hz,view);++fast;
            const auto chosen=solo(stroke,hz,view,false);
            solo(stroke,hz,view,true);solos+=2;
            host(stroke,chosen,view.first,false);
            host(stroke,chosen,view.first,true);hosts+=2;
        }
    }
    std::printf("8 drags from 30 to 240 Hz, %d sword/mace arcs, %d host strikes or cancellations, "
                "%d quick releases and 7/8-count thresholds passed\n",solos,hosts,fast);
}
