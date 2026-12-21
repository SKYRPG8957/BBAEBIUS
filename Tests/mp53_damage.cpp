#include "../Source/BBAEBIUS/Duel.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>

using namespace Sand;
namespace {
struct Region {int zone;bool right;};
constexpr Region parts[]={{Head,false},{Chest,false},{Arm,false},{Arm,true},{Leg,false},{Leg,true}};

void plates(){
    for(int i=0;i<6;++i){
        const auto& part=parts[i];
        assert(Fighter::armorIndex(part.zone,part.right)==i);
        Fighter f;
        f.hp=f.maxHp=1500;f.armor=.32f;
        int seen=1;
        float priorDepth=0,priorProtection=1,priorLoss=0;
        for(int n=0;n<9;++n){
            int phase=f.armorStage(part.zone,part.right);
            const float before=f.hp;
            float d=f.receive(Swing,part.zone,1,.5f,false,int(part.right));
            const auto& t=f.touch(f.touchSerial);
            const float loss=before-f.hp;
            assert(t.zone==part.zone&&t.right==part.right&&!t.detached);
            assert(d>=priorDepth&&t.protection<=priorProtection&&loss+.001f>=priorLoss);
            if(phase==0)assert(t.protection==f.armor);
            if(phase==3)assert(t.protection==0&&d>.67f&&loss>8.f);
            if(!n)assert(!f.armorBroken(part.zone,part.right));
            seen|=1<<f.armorStage(part.zone,part.right);
            for(int j=0;j<6;++j)if(i!=j)assert(!f.armorDamage[j]);
            priorDepth=d;priorProtection=t.protection;priorLoss=loss;
        }
        assert(seen==15&&f.armorDamage[i]==255);
        assert(f.armorWear(part.zone,part.right)==1&&!f.headLost&&!f.severed&&!f.legLost);
    }
    Fighter base,hammer,pierce,glance,plate;
    base.receive(Slash,Chest,1,.65f,false);
    hammer.receive(Smash,Chest,1,.65f,false);
    pierce.receive(Thrust,Chest,1,.65f,false);
    glance.receive(Slash,Chest,1,.65f,false,0,false,.20f);
    plate.armor=.35f;plate.receive(Slash,Chest,1,.65f,false);
    assert(hammer.armorWear(Chest)>pierce.armorWear(Chest));
    assert(pierce.armorWear(Chest)>base.armorWear(Chest));
    assert(plate.armorWear(Chest)<base.armorWear(Chest));
    assert(glance.armorWear(Chest)<base.armorWear(Chest));
    assert(glance.hp>base.hp&&plate.hp>base.hp);
    assert(!base.armorWear(-1)&&base.armorStage(42)==0);
}

void cuts(){
    for(auto zone:{Arm,Leg,Head}){
        for(int mode=0;mode<4;++mode){
            Fighter f;
            f.hp=f.maxHp=2500;
            for(int j=0;j<20;++j){
                f.block=mode>=2;f.guard=100;f.parry=mode==3?.1f:0;
                float d=f.receive(Slash,zone,1.7f,mode==0?.12f:1.f,true,0,false,mode==1?.24f:1.f);
                assert((d==0)==(mode>=2));
                assert(!f.severed&&!f.legLost&&!f.headLost&&!f.ankle&&!f.touch(f.touchSerial).detached);
            }
            assert(!f.armorBroken(zone));
            if(mode>=2)assert(f.hp==f.maxHp&&!f.armorWear(zone)&&!f.bleed);
        }
    }
    for(auto zone:{Arm,Leg}){
        Fighter body;
        body.hp=body.maxHp=500;
        body.receive(Slash,zone,1,1,false,1);
        body.receive(Slash,zone,1,1,false,0);
        assert(!body.severed&&!body.legLost&&!body.bothLegsLost&&body.injury[zone]==1);
        assert((zone==Arm?body.rightArmInjury:body.remainingLegInjury)==1);
        body.receive(Slash,zone,1,1,false,0);
        assert(body.touch(3).detached&&body.bleed>0&&body.bleedingZone==zone&&!body.bleedRight);
        const float hp=body.hp;
        assert(body.receive(Slash,zone,1,1,false,0)<0&&body.touchSerial==3&&body.hp==hp);
        body.receive(Slash,zone,1,1,false,1);
        assert(body.touch(4).right&&body.touch(4).detached);
        if(zone==Leg)assert(body.bothLegsLost&&!body.hop);
        else assert(body.severed&&body.rightArmLost&&!body.armed()&&body.trauma.grip>0&&!body.canBlock());
    }
}

void rightSide(){
    // The weapon-side arm and leg can go first. A third contact on the
    // absent limb is rejected, never re-routed to the other side.
    for(auto zone:{Arm,Leg}){
        Fighter f;
        f.hp=f.maxHp=500;f.face={1,0,0};f.push={-1,0,0};
        for(int j=0;j<2;++j)assert(f.receive(Slash,zone,1,1,false,1)>0);
        assert(f.touchSerial==2&&f.touch(2).detached&&f.touch(2).right);
        assert(f.receive(Slash,zone,1,1,false,1)<0&&f.touchSerial==2);
        assert(f.armorBroken(zone,true)&&!f.armorWear(zone,false));
        assert(!f.severed&&!f.lostLeg(false)&&!f.bothLegsLost&&f.canBlock());
        assert(f.lostLeg(true)==(zone==Leg)&&f.rightArmLost==(zone==Arm));
        assert(f.armed()==(zone==Leg));
        assert(!f.injury[zone]);
        f.decay(.11f);
        auto reaction=BodyReaction::derive(f,.11f,0);
        auto hit=HitMotion::from(f);
        if(zone==Leg){
            assert(!hit.active&&reaction.oneLeg&&reaction.support.usable[0].sole);
            assert(!reaction.support.usable[1].sole&&reaction.buckle[0]>0&&!reaction.buckle[1]);
        }else{
            assert(hit.active&&hit.side==1&&f.trauma.grip>0&&hit.hand[1].back==0);
            assert(!reaction.support.usable[1].palm&&reaction.support.usable[0].palm);
        }
    }
    Game g;
    g.field=true;
    g.a.p={};g.a.face={1,0};g.b.p={1.4f,0};g.b.face={-1,0};
    Contact foot;
    foot.time=.52f;foot.zone=Leg;foot.right=foot.foot=true;
    foot.velocity=foot.closing=7;foot.blade=.92f;
    g.traceMelee=true;
    for(float charge:{.08f,1.f}){
        g.a.start(Slash,charge,false);g.a.edgeDriven=true;
        assert(g.measuredHit(g.a,g.b,g.boutId,g.a.swingSerial,foot));
        assert(g.b.ankle==(charge==1)&&!g.b.legLost);
    }
    assert(g.b.rightFoot&&g.b.touch(2).foot&&g.b.touch(2).detached);
    // Exposed feet do not wear the unrelated shin plates.
    assert(!g.b.armorWear(Leg,true)&&!g.b.armorWear(Leg,false));
    assert(!Game::fallPartPresent(g.b,Leg,true,true)&&Game::fallPartPresent(g.b,Leg,false,true));
}

void duel(){
    for(bool reverse:{false,true}){
        Game g;
        Fighter& a=reverse?g.b:g.a;
        Fighter& t=reverse?g.a:g.b;
        a.p={};a.face={1,0};t.p={1.43f,0};t.face={-1,0};
        a.weapon=1;g.equipGear(a,reverse?2:1);
        t.armor=.28f;
        for(int n=0;n<5&&!t.gear.shieldBroken;++n){
            t.guard=100;t.block=true;
            a.start(Smash,.7f,false);
            g.strike(a,t,1);
            assert(t.touchSerial==unsigned(n+1)&&t.touch(t.touchSerial).guarded);
            const float wear=t.gear.shieldWear;
            assert(wear>0&&t.hp==t.maxHp&&!t.armorWear(Chest));
            g.resolveMelee(a,t,a.face,Chest,true,nullptr);
            assert(t.touchSerial==unsigned(n+1)&&t.gear.shieldWear==wear);
        }
        assert(t.gear.shieldBroken&&!t.canBlock()&&!t.block);
        a.start(Smash,.7f,false);g.strike(a,t,1);
        assert(t.hp<t.maxHp&&t.armorWear(Chest)>0);
        const unsigned serial=t.touchSerial;
        a.start(Slash,1,false);
        const unsigned swing=a.swingSerial;
        a.finish(Condition::Immediate);a.start(Slash,1,false);
        g.strike(a,t,1);
        g.resolveMelee(a,t,a.face,Chest,true,nullptr);
        assert(!a.swing&&a.swingSerial==swing&&t.touchSerial==serial);
        g.round();
        assert(!t.gear.shieldBroken&&!t.armorWear(Chest)&&!a.resolvedSwing&&!a.swingSerial);
    }
}

void separateSources(){
    Game g;
    auto& a=g.a;auto& b=g.b;
    g.traceMelee=g.field=true;
    a.p={};a.face={1,0};b.p={1.42f,0};b.face={-1,0};
    a.weapon=1;g.equipGear(a,1);
    b.block=true;a.start(Swing,.70f,false);a.edgeDriven=true;
    Contact c;c.time=.5f;c.closing=7;c.velocity=7;c.zone=Chest;c.shield=true;
    c.normal=Up;c.relative=Up*-7.f;c.point={.28f,0,.09f};c.blade=.93f;
    assert(g.measuredHit(a,b,g.boutId,a.swingSerial,c));
    assert(!g.measuredHit(a,b,g.boutId,a.swingSerial,c));
    assert(b.touch(1).measured.valid()&&b.touch(1).guarded&&b.gear.shieldWear==0);
    GearStress::Input i;
    i.bout=g.boutId;i.owner=a.gear.owner;i.victim=b.gear.owner;
    i.swing=a.swingSerial;i.weaponId=a.gear.weaponId;i.shieldId=b.gear.shieldId;
    i.touch=c;i.weapon=GearStress::Weapon::Mace;
    i.hand=c.point+V{-.86f,0,.02f};i.tip=i.hand+V{.94f,0,0};i.cutAxis={0,1,0};
    assert(a.gear.strike(b.gear,i).accepted&&b.gear.shieldWear>0);
    const float wear=b.gear.shieldWear;
    assert(!a.gear.stanceBlock(b.gear,i.swing,i.weapon,1,.7f,1,1));
    assert(!a.gear.strike(b.gear,i).accepted&&b.gear.shieldWear==wear);
    ++i.swing;
    assert(a.gear.stanceBlock(b.gear,i.swing,i.weapon,1,.7f,1,1));
    assert(!a.gear.strike(b.gear,i).accepted);
    assert(!a.gear.stanceBlock(b.gear,i.swing+1,i.weapon,1,.1f,1,1));
    assert(!a.gear.stanceBlock(b.gear,i.swing+1,i.weapon,1,.7f,1,.2f));
}
}

int main(){
    plates();cuts();rightSide();duel();separateSources();
    std::puts("All six plates, unilateral wounds, weak/guard/parry controls, shared and measured impacts passed");
}
