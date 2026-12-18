#include "../Source/BBAEBIUS/Duel.h"
#include <cassert>
#include <cstdio>
#include <set>

using namespace Sand;
using G=GearStress;

static G::Input contact(Game& game,Fighter& f,Fighter& t,bool mace){
    G::Input i;
    i.bout=game.boutId;i.owner=f.gear.owner;i.victim=t.gear.owner;
    i.weaponId=f.gear.weaponId;i.shieldId=t.gear.shieldId;i.swing=f.swingSerial;
    i.weapon=G::weaponFor(f.school,mace);i.kit=t.school;
    i.touch.point={mace?.21f:.34f,0,.09f};i.touch.normal=Up;
    i.touch.relative=Up*(mace?-12.f:-14.f);
    i.touch.time=.51f;i.touch.shield=true;i.touch.blade=.93f;
    i.hand=i.touch.point+V{mace?-.86f:-1.03f,0,.033f};
    i.tip=i.hand+V{mace?.94f:1.14f,0,0};i.cutAxis={0,1,0};
    return i;
}

static void activeBreak(bool mace,bool hero){
    Game g;
    Fighter& f=hero?g.a:g.b;
    Fighter& t=hero?g.b:g.a;
    f.p={};t.p={1.29f,0};f.face={1,0};t.face={-1,0};
    f.weapon=int(mace);g.equipGear(f,hero?1:2);
    const auto tool=f.gear.weaponId,board=t.gear.shieldId;
    assert(tool&&board&&tool!=board);
    const float hp=t.hp;
    G::Input i;
    int count=0;
    while(!f.gear.weaponBroken&&!t.gear.shieldBroken){
        assert(++count<6);
        t.guard=100;t.block=true;
        f.start(mace?Swing:Slash,.12f,false);
        g.strike(f,t,1);
        assert(t.hp==hp&&t.touch(t.touchSerial).guarded);
        i=contact(g,f,t,mace);
        const auto r=f.gear.strike(t.gear,i);
        assert(r.accepted&&!f.gear.strike(t.gear,i).accepted);
        f.applyGearDamage();t.applyGearDamage();
        assert(f.gear.weaponId==tool&&t.gear.shieldId==board);
        g.equipGear(f,f.gear.owner);g.equipGear(t,t.gear.owner);
        assert(f.gear.weaponId==tool&&t.gear.shieldId==board);
    }
    assert(t.gear.shieldBroken==mace&&f.gear.weaponBroken!=mace);
    ++i.swing;assert(!f.gear.strike(t.gear,i).accepted);
    if(mace){
        t.block=true;t.parry=.2f;
        const auto serial=t.swingSerial;
        t.start(Bash,1,false);
        assert(!t.canBlock()&&!t.swing&&serial==t.swingSerial&&!bodyAllows(t,Bash));
        f.start(Swing,.12f,false);g.strike(f,t,1);
        assert(t.hp<hp&&!t.touch(t.touchSerial).guarded&&!f.stun);
        t.severed=true;g.detach(t,Up);
        assert(!g.shieldFor(t).active&&t.gear.shieldId==board);
        assert(g.debris[hero?4:0].active);
    }else{
        assert(t.canBlock()&&f.canBlock()&&f.weaponLoss()>.65f);
        t.block=false;t.p.x=1.8f;
        f.start(Slash,0,false);g.strike(f,t,1);assert(t.hp==hp);
        t.p.x=1.29f;f.start(Slash,0,false);g.strike(f,t,1);
        assert(t.hp<hp&&t.touch(t.touchSerial).action==Slash);
    }
    g.round();
    assert(!f.gear.weaponBroken&&!t.gear.shieldBroken&&t.canBlock());
    assert(f.gear.weaponId!=tool&&t.gear.shieldId!=board&&!f.gear.strike(t.gear,i).accepted);
}

static void reach(){
    for(auto kit:{School::Open,School::Thraex,School::Murmillo,School::Secutor,School::Retiarius,School::Hoplomachus})
    for(int mace:{0,1})for(bool mounted:{false,true})for(bool high:{false,true}){
        Fighter intact,target;intact.mounted=mounted;target.mounted=high;
        intact.weapon=mace;intact.school=kit;
        const auto rem=WeaponRemnant::profile(kit,mace!=0);
        for(auto action:{Slash,Thrust,Swing,Smash,Bash,Net}){
            intact.move=action;
            Fighter broken=intact;broken.gear.weaponBroken=true;
            const float loss=action==Bash||action==Net?0:rem.loss();
            assert(fabsf(intact.reach()-broken.reach()-loss)<.0001f);
            assert(fabsf(intact.strikeReach(target)-broken.strikeReach(target)-loss)<.0001f);
            if(rem.blunt&&(action==Thrust||action==Slash))assert(broken.contactMove()==Swing);
            broken.throwing=Throw::Stone;
            assert(intact.reach()==broken.reach());
        }
    }
    Game g;g.a.school=School::Hoplomachus;g.equipGear(g.a,1);
    g.a.gear.weaponBroken=true;g.a.p={};g.b.p={1.22f,0};
    g.a.target=Chest;g.a.start(Thrust,1,false);g.strike(g.a,g.b,1);
    assert(g.b.touchSerial&&g.b.touch(g.b.touchSerial).action==Swing&&!g.b.lung&&!g.b.bleed);
    Fighter f;f.start(Bash,.6f,false);f.gear.shieldBroken=true;
    f.applyGearDamage();assert(!f.swing&&!f.canBlock());
    f.start(Slash,.5f,false);f.applyGearDamage();assert(f.swing>0);
}
static void roster(){
    Game g;g.field=true;g.series=Series::Story;g.level=7;g.round();
    assert(g.card.teams()&&g.a.gear.owner==1);
    std::set<unsigned> owners,weapons,boards;
    auto record=[&](const Fighter& f){
        assert(f.gear.bout==g.boutId&&f.gear.weaponId>0);
        assert(owners.insert(f.gear.owner).second&&weapons.insert(f.gear.weaponId).second);
        if(usesShield(f.school))assert(f.gear.shieldId&&boards.insert(f.gear.shieldId).second);
        else assert(!f.gear.shieldId&&!f.canBlock());
    };
    record(g.a);record(g.b);
    for(auto& lane:g.lanes){record(lane.ally);record(lane.rival);}
    assert(owners.size()==10&&*owners.rbegin()==10);
    for(auto id:boards)assert(!weapons.count(id));
    auto& lane=g.lanes[0];
    const auto original=g.b.gear.weaponId,next=lane.rival.gear.weaponId;
    lane.rival.gear.weaponBroken=true;g.swapFocus(lane);
    assert(g.b.gear.weaponId==next&&g.b.gear.weaponBroken);
    assert(lane.rival.gear.weaponId==original&&!lane.rival.gear.weaponBroken);
    g.swapFocus(lane);
    assert(g.b.gear.weaponId==original&&lane.rival.gear.weaponBroken);
}
int main(){
    for(bool hero:{true,false})for(bool mace:{true,false})activeBreak(mace,hero);
    reach();roster();
    std::puts("Guard threshold, follow-up, retained grip, mounted reach, duplicate and roster isolation passed.");
}
