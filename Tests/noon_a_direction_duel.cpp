#include "../Source/BBAEBIUS/Duel.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

using namespace Sand;
using L=BladeLine;

static Game arena(){
    Game g;g.field=g.playerView=g.traceMelee=true;g.restart();
    g.a.p={};g.b.p={1.36f,0,0};g.think=20;g.b.block=false;
    return g;
}
static Contact touch(int zone=Arm,bool right=true){
    Contact c;c.time=.51f;c.velocity=5;c.closing=4;c.zone=zone;c.right=right;
    c.point={1,.1f,1.2f};c.normal={-1,0,0};c.relative={4,3,0};
    return c;
}
static void armed(Game& g,bool npc=false){
    Fighter& f=npc?g.b:g.a;
    f.start(Slash,.35f,npc,L::FromRight);
    f.swing=.39f;
    g.strike(f,npc?g.a:g.b,.02f);
    assert(f.edgeDriven&&!f.edgeClosed);
}

int main(){
    for(int hz:{30,60,120,240}){
        auto g=arena();
        const float dt=1.f/hz;
        g.tick(dt,Aim);assert(g.a.target==Chest);
        g.requestedCut=L::FromRight;g.tick(dt,Light);
        assert(g.a.held&&g.a.cut==L::FromRight);
        g.requestedCut=L::High;g.tick(dt,Light);assert(g.a.cut==L::High);
        g.requestedCut=L::Free;g.tick(dt,0);
        assert(g.a.cut==L::High&&g.a.edgeDriven&&g.a.swingSerial==1);
        g.requestedCut=L::LowLeft;
        const float hp=g.b.hp;
        while(g.a.swing>0){g.tick(dt,0);assert(g.a.cut==L::High);}
        assert(g.b.hp==hp&&g.a.edgeClosed&&!g.hits);
        while(g.a.cool>0)g.tick(dt,0);
        g.tick(dt,Heavy);g.tick(dt,0);
        assert(g.a.move==Thrust&&g.a.cut==L::Point&&g.a.swingSerial==2);
        g.round();assert(g.a.swingSerial==0&&g.requestedCut==L::Free);

        // Buffered input survives release of MMB as recovery ends.
        g=arena();g.a.cool=.09f;g.requestedCut=L::LowLeft;
        g.tick(dt,Light);g.requestedCut=L::Free;
        for(int i=0;i<hz/5;++i)g.tick(dt,0);
        assert(g.a.swing>0&&g.a.cut==L::LowLeft);
    }
    for(bool npc:{false,true})for(bool right:{false,true}){
        auto g=arena();armed(g,npc);
        Fighter& f=npc?g.b:g.a;
        Fighter& t=npc?g.a:g.b;
        const float before=t.hp;
        auto c=touch(Arm,right);
        t.block=true; // a body contact bypassed the raised shield
        assert(!g.measuredHit(f,t,g.boutId+1,f.swingSerial,c));
        assert(!g.measuredHit(f,t,g.boutId,f.swingSerial+1,c));
        assert(g.measuredHit(f,t,g.boutId,f.swingSerial,c));
        assert(!g.measuredHit(f,t,g.boutId,f.swingSerial,c));
        assert(t.hp<before&&t.lastSide==int(right)&&t.lastZone==Arm);
        assert((t.rightArmInjury>0)==right&&(t.injury[Arm]>0)==!right);
        assert((g.dust[0].p-c.point).len()<.001f&&!g.dust[0].hitOwner);
        assert(g.strikeSpeed[npc?0:1]==5);
    }
    for(bool parry:{false,true}){
        auto g=arena();armed(g);
        auto c=touch(Arm,false);c.shield=true;
        const float hp=g.b.hp;
        assert(!g.measuredHit(g.a,g.b,g.boutId,g.a.swingSerial,c));
        g.b.block=true;g.b.parry=parry?.11f:0;
        assert(g.measuredHit(g.a,g.b,g.boutId,g.a.swingSerial,c));
        assert(g.b.hp==hp&&!g.hits&&g.blocks==2&&bool(g.deflections)==parry);
        assert((g.a.stun>0)==parry);
    }
    for(int i=0;i<8;++i){
        auto g=arena();armed(g);
        const float before=g.b.hp;
        Contact c=touch(Arm,false);
        switch(i){
        case 0:g.b.severed=true;break;
        case 1:g.b.bothLegsLost=true;c=touch(Leg);break;
        case 2:g.b.p={-1,0,0};break;
        case 3:g.a.interrupt();break;
        case 4:g.b.p={5,0,0};break;
        case 5:g.b.dodge=.24f;break;
        case 6:c.time=2;break;
        case 7:g.a.stun=.2f;break;
        }
        assert(!g.measuredHit(g.a,g.b,g.boutId,g.a.swingSerial,c));
        assert(g.b.hp==before&&!g.hits);
    }
    auto g=arena();g.a.mounted=true;g.a.start(Slash,.2f,false);g.a.swing=.39f;
    // The mounted fallback should reach an exposed target even without
    // a live socket, independently of the intact-plate test.
    g.b.armorDamage[g.b.armorIndex(g.a.target,false)]=255;
    g.b.armorDamage[g.b.armorIndex(g.a.target,true)]=255;
    g.strike(g.a,g.b,.02f);assert(!g.a.edgeDriven&&g.hits==1);
    g=arena();g.traceMelee=false;g.tick(.01f,Aim);assert(g.a.target==Arm);
    g=arena();g.a.start(Bash,.2f,false);g.a.swing=.39f;
    g.strike(g.a,g.b,.02f);assert(!g.a.edgeDriven&&g.hits==1);
    std::puts("A duels: commitment, locks, missed edge, guard, parry, both arms, duplicate rejection passed");
}
