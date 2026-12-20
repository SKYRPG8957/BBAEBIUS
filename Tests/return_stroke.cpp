#include "../Source/BBAEBIUS/DirectionLive.h"
#include "../Source/BBAEBIUS/GripRelay.h"
#include <cassert>
#include <cstdio>
#include <limits>
using namespace Sand;
namespace {
using L=BladeLine;
using A=AttackMotion;
struct Rig {
    Game g;
    DirectionLive live;
    float dt;
    int focus;
    explicit Rig(int hz,bool eye=true,bool blunt=false):dt(1.f/hz),focus(eye?0:Focus){
        g.playerView=g.field=true;g.restart();
        g.firstView=eye;g.scriptedOpponent=true;
        g.yaw=-.37f;g.a.face=dir(g.yaw);g.b.face=g.a.face*(-1);
        g.a.p={};g.b.p=g.a.face*1.38f;g.think=100;
        g.a.weapon=blunt;g.equipGear(g.a,1);
    }
    void frame(float dx=0,float dy=0,int keys=0){
        keys|=focus;
        const auto before=A::pose(g.a,0);
        const auto serial=g.a.swingSerial;
        live.input(g,keys,dt,dx,dy,true);
        if(g.a.swingSerial!=serial){
            // No jump to the neutral guard at the reversal.
            assert(serial==1&&!g.a.weapon&&before.line!=A::Line::None);
            assert(dot(before.axis,A::pose(g.a,0).axis)>.999f);
        }
        g.tick(dt,keys);
    }
    void begin(L line=L::FromRight,int key=Light){
        const auto axis=DirectionInput::startAxis(line);
        for(int i=0;i<int(.30f/dt);++i)frame(i?0:-axis.x*36,i?0:-axis.y*36,key);
        frame();
        assert(g.a.swingSerial==1&&g.a.edgeDriven&&g.a.swing>.48f);
        if(key==Light)assert(g.a.cut==line);
    }
    void reach(float remaining){
        for(int i=0;i<300&&g.a.swing>remaining;++i)frame();
        assert(g.a.swing>0&&g.a.swing<=remaining);
    }
    void run(float span){for(int i=0;i<int(span/dt)+1;i++)frame();}
    void back(L from){
        const auto axis=DirectionInput::startAxis(from);
        const int n=1+int(.059f/dt);
        for(int i=0;i<n;i++)frame(29.f*axis.x/n,29.f*axis.y/n);
    }
    void impact(bool guard){
        auto& f=g.a;
        g.b.block=guard;
        Contact c;c.time=.51f;c.velocity=6;c.closing=5;c.zone=Chest;c.shield=guard;
        c.point={1,.1f,1.2f};c.normal={-1,0,0};c.relative={5,3,0};
        assert(g.measuredHit(f,g.b,g.boutId,f.swingSerial,c));
        assert(!g.measuredHit(f,g.b,g.boutId,f.swingSerial,c));
    }
};
void reverse(int hz,bool eye,bool mace,L line){
    Rig t(hz,eye,mace);auto& f=t.g.a;
    t.begin(line);
    const auto next=ReturnGesture::opposite(line);
    const auto breath=f.breath;
    t.reach(.368f);
    t.impact(false);
    t.back(line);
    assert(f.swingSerial==1&&f.cut==line&&t.g.b.touchSerial==1);
    bool passed=false;
    for(int i=0;i<hz*2&&f.swingSerial==1;++i){
        t.frame();
        if(f.passing){
            passed=true;
            assert(!f.swing&&!f.block&&!f.hasShield()&&!bodyAllows(f,Swing));
            assert(f.leftGrip==(f.passPhase>=Fighter::Catch));
        }
    }
    assert(f.swingSerial==2&&f.cut==next&&f.riposte);
    assert(f.edgeDriven&&!f.edgeClosed&&f.leftGrip==mace&&passed==mace);
    assert(f.breath<breath-9&&t.g.b.touchSerial==1);
    t.reach(.365f);
    t.impact(false);
    assert(t.g.b.touchSerial==2&&f.resolvedSwing==2);
    t.back(next);t.run(1.3f);
    assert(f.swingSerial==2&&!f.swing&&t.g.b.touchSerial==2&&!t.g.pendingAttack);
}
void sockets(){
    for(bool left:{false,true})for(auto line:DirectionInput::StrokeLines){
        Fighter f;f.weapon=1;f.leftGrip=left;f.face=dir(.68f);
        f.start(Swing,.52f,false,line);
        f.swing=.211f;f.edgeDriven=true;
        const auto exit=A::pose(f,0).axis;
        assert(!f.returnStroke(line,exit)&&!f.returnStroke(L::Free,exit));
        assert(f.returnStroke(DirectionInput::opposite(line),exit));
        auto old=GripRelay::read(f);
        assert(dot(old.axis,f.returnRay)>.999f);
        float sling=old.sling;
        for(int i=1;i<=201;++i){
            f.passPhase=i/201.f;
            f.leftGrip=left!=(f.passPhase>=Fighter::Catch);
            const auto v=GripRelay::read(f);
            assert(v.moving&&v.left==f.leftGrip&&v.meet<=1&&v.meet>=0);
            assert(fabsf(v.axis.len()-1)<.0001f&&dot(old.axis,v.axis)>.972f);
            assert(left?v.sling<=sling:v.sling>=sling);
            sling=v.sling;
            const V l=v.palm(true),r=v.palm(false);
            const auto grip=v.tool(l,r);
            assert(fabsf((l-r).len()-10.5f)<.001f);
            assert(cross(l-grip,v.axis).len()<.001f&&cross(r-grip,v.axis).len()<.001f);
            assert((grip-old.tool(old.palm(true),old.palm(false))).len()<1.5f);
            if(v.time>.39f&&v.time<.61f)assert(v.meet==1);
            old=v;
        }
        assert(sling==float(!left));
    }
    // Recording an opening miss on the opponent's history must precede
    // starting the return. A return with arbitrary axis is refused.
    Rig r(60);
    r.begin(L::ChopLeft);r.reach(.205f);
    r.g.scriptedOpponent=false;
    int keys=0;
    const auto axis=DirectionInput::startAxis(L::ChopLeft);
    r.live.input(r.g,keys,r.dt,30*axis.x,30*axis.y,true);
    assert(r.g.a.swingSerial==2&&r.g.practice.lastMove==Slash&&r.g.practice.repeats==1);
}
void noShortcut(int hz){
    for(int scenario=0;scenario<16;++scenario){
        Rig t(hz,false,scenario==9);
        auto& f=t.g.a;
        t.begin(L::FromRight,scenario==7?Heavy:Light);
        t.reach(.368f);
        switch(scenario){
            case 0:t.frame(-38,0);break; // same side
            case 1:t.frame(0,40);break;
            case 2:t.frame(9,0);break;
            case 3:t.impact(true);t.frame(38);break;
            case 4:f.breath=5;t.frame(38);break;
            case 5:t.focus=0;t.frame(38);break;
            case 6:f.gear.weaponBroken=true;t.frame(38);break;
            case 7:t.frame(38);break;
            case 8:t.reach(.045f);t.frame(38);break;
            case 9:f.severed=true;t.frame(38);break;
            case 10:t.frame(38);t.frame(0,0,Guard);break;
            case 11:t.frame(38);t.live.cancel();break;
            case 12:t.frame(38);f.receive(Thrust,Chest,.15f,.2f,false);break;
            case 13:t.frame(std::numeric_limits<float>::quiet_NaN());break;
            case 14:t.frame(38);t.g.b.slot=2;break;
            case 15:for(int k=0;k<int(.25f/t.dt);++k)t.frame(t.dt*110);break;
        }
        t.run(1.3f);
        assert(f.swingSerial==1&&!f.passing&&!f.leftGrip&&!f.swing);
    }
}
void snatch(int hz){
    for(int when=0;when<4;when++){
        Rig t(hz,true,true);auto& f=t.g.a;
        t.frame(0,0,PassGrip);
        assert(f.passing&&!f.leftGrip&&!f.canBlock());
        t.run(when==0?.10f:when==1?.33f:.68f);
        const bool caught=when!=0;
        const bool right=when!=3;
        assert(f.leftGrip==caught);
        for(int i=0;i<2;i++)assert(f.receive(Slash,Arm,1,1,false,right)>0);
        assert(f.touch(2).right==right&&f.touch(2).detached);
        assert(f.lostArm(right)&&!f.lostArm(!right)&&f.leftGrip==caught);
        assert(f.armed()==(caught&&right));
        assert(!f.passing&&!f.beginPass());
        assert(f.canBlock()==!caught);
        assert(f.receive(Slash,Arm,1,1,false,right)<0);
        assert(f.touchSerial==2&&f.hp>0);
        t.run(1.04f);
        t.frame(31,0,Light);t.frame();
        assert(f.swingSerial==unsigned(f.armed()));
        if(f.armed()){
            assert(f.leftGrip&&f.swing&&f.edgeDriven&&bodyAllows(f,Swing));
            t.reach(.375f);t.impact(false);
            assert(t.g.b.hp<t.g.b.maxHp);
            assert(f.receive(Slash,Arm,1,1,false,0)>0);
            assert(f.receive(Slash,Arm,1,1,false,0)>0);
            assert(f.severed&&f.rightArmLost&&!f.swing&&!f.armed());
            f.start(Smash,1,false);
            assert(!f.swing&&!f.canBlock()&&f.swingSerial==1);
        }
    }
    Rig t(hz,true,true);
    for(int k=1;k<=2;++k){
        t.frame(0,0,PassGrip);t.run(.72f);
        assert(t.g.a.leftGrip==bool(k%2)&&t.g.a.canBlock()==(k==2));
    }
    assert(!t.g.a.swingSerial&&!t.g.b.touchSerial);
}
}
int main(){
    sockets();
    for(int hz:{24,30,60,90,120,144,240}){
        for(bool eye:{false,true})for(bool mace:{false,true})
            for(auto line:DirectionInput::StrokeLines)reverse(hz,eye,mace,line);
        noShortcut(hz);
        snatch(hz);
    }
    puts("224 return strokes, 112 refusals, hand transfers, anchor continuity and side loss at 24-240 Hz passed.");
}
