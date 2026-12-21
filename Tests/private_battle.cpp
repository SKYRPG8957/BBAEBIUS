#include "../Source/BBAEBIUS/PrivateBattle.h"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <limits>

using namespace Sand;
using namespace Sand::Custom;
constexpr float Tick=1.f/60.f;
struct Match {
    Room room;
    Battle battle;
    Input in[MaxPlayers]{};
    Fighter& at(int i){return battle.fighters[i];}
    explicit Match(int perTeam=1,int weapon=0,int weather=0){
        room.open();
        assert(room.apply(0,Action::Weather,weather)==Error::Ok);
        assert(room.apply(0,Action::Weapon,weapon)==Error::Ok);
        for(int i=1;i<perTeam*2;++i){
            int seat=-1;
            assert(room.join(seat)==Error::Ok&&seat==i);
            assert(room.apply(i,Action::Ready,1)==Error::Ok);
            if(room.seats[i].team)in[i].yaw=.5f*Tau;
        }
        assert(room.apply(0,Action::Start)==Error::Ok);
        for(int k=0;k<180;++k)room.tick(Tick);
        assert(room.stage==Stage::Playing);
        battle.start(room);
    }
    // Original wound/kill assertions start on the far side of a breach.
    // Other cases below exercise new intact-plate exchanges on the same host.
    void breach(int seat){for(auto& part:at(seat).armorDamage)part=255;}
    void pair(float gap=1.75f){at(0).p={};at(1).p={gap,0,0};}
    void run(int n=1){while(n-->0)battle.step(room,in,Tick);}
    int hit(int key=Light,BladeLine line=BladeLine::Free,int stance=0){
        int heard=0;
        in[0].keys=key|stance;in[0].line=line;
        for(int k=0;k<55;++k){
            run();
            heard|=battle.sounds[0]|battle.sounds[1];
            in[0].keys=stance;
        }
        return heard;
    }
};

static void duel(){
    Match m;
    assert(m.battle.alive(m.room,0)==1&&m.battle.alive(m.room,1)==1);
    assert(m.battle.focus(m.room,0)==1&&m.battle.focus(m.room,1)==0);
    assert(m.battle.focus(m.room,20)==-1&&m.battle.focus(m.room,-1)==-1);
    m.run(120);
    assert(m.at(0).p.x==-6&&m.at(1).p.x==6&&m.at(1).swingSerial==0);
    assert((m.hit()&Whoosh)&&!m.at(1).touchSerial);
    m.pair();
    assert((m.hit()&Clash)&&m.at(1).hp==100&&m.at(1).touchSerial==1);
    const auto& stopped=m.at(1).touch(1);
    assert(!stopped.depth&&!stopped.guarded&&stopped.protection==1&&m.at(1).armorWear(stopped.zone,stopped.right)>0);
    assert(m.battle.lastHitBy[1]==0&&m.battle.lastHitBy[0]==-1);
    assert(!m.battle.sounds[0]&&!m.battle.sounds[1]);
    m.in[0].yaw=.5f*Tau;
    assert(!(m.hit()&Hit)&&m.at(1).touchSerial==1);

    Match guarded;
    guarded.pair();guarded.in[1].keys=Guard;
    guarded.run(20);
    assert((guarded.hit()&Clash)&&guarded.at(1).hp==100&&guarded.at(1).guard<100);
    assert(guarded.at(1).touch(1).guarded&&!guarded.at(1).touch(1).parried);
    guarded.in[1].yaw=0;guarded.breach(1);
    assert((guarded.hit()&Hit)&&guarded.at(1).hp<100);

    Match parry;
    parry.pair();parry.in[0].keys=Light;parry.run();
    parry.in[0].keys=0;parry.run(6);
    parry.in[1].keys=Guard;parry.run(6);
    assert(parry.at(1).touch(1).parried&&parry.at(0).stun>0);
    Match dodge;
    dodge.pair();dodge.in[1].keys=Dodge|Left;
    dodge.run();
    assert(dodge.at(1).dodge>.08f);
    dodge.in[1].keys=0;
    assert(!(dodge.hit()&Hit)&&!dodge.at(1).touchSerial);
}

static void weapons(){
    Match mace(1,1);mace.pair();
    assert(mace.at(0).issuedPrimary==WeaponRemnant::Kind::Mace);
    assert((mace.hit(Heavy)&Hit)&&mace.at(1).touch(1).action==Smash);
    Match sword;sword.pair(2.77f);
    assert(!(sword.hit(Heavy)&Hit));
    Match spear(1,2);spear.pair(2.77f);
    assert(spear.at(0).issuedPrimary==WeaponRemnant::Kind::Spear);
    assert((spear.hit()&Clash)&&spear.at(1).touch(1).action==Thrust&&spear.at(1).hp==100);
    spear.at(0).gear.weaponBroken=true;
    assert(!(spear.hit()&Hit)&&spear.at(1).touchSerial==1);

    Match arms;arms.pair();arms.breach(1);
    assert(arms.hit(Light,BladeLine::FromLeft)&Hit);
    assert(arms.at(1).lastZone==Arm&&arms.at(1).lastSide==1);
    assert(arms.at(1).rightArmInjury>0&&arms.at(1).injury[Arm]==0);
    assert(arms.hit(Light,BladeLine::FromRight)&Hit);
    assert(arms.at(1).lastZone==Arm&&arms.at(1).lastSide==0);
    assert(arms.at(1).injury[Arm]>0&&!arms.at(1).touch(2).measured.valid());
    arms.at(1).severed=true;
    arms.in[1].keys=Guard;
    assert(!(arms.hit(Light,BladeLine::FromRight)&Hit)&&!arms.at(1).block);
    assert(arms.hit(Light,BladeLine::FromLeft)&Hit);
    Match low;low.pair();low.breach(1);
    assert((low.hit(Light,BladeLine::High,Crouch)&Hit)&&low.at(1).lastZone==Leg);
    assert(low.at(1).slow>0&&low.at(0).lowStrike());
    Match high;high.pair();high.breach(1);
    assert((high.hit(Light,BladeLine::LowRight,Jump)&Hit)&&high.at(1).lastZone==Head);
    Match bash;bash.pair(1.3f);
    assert((bash.hit(Shove)&Hit)&&bash.at(1).touch(1).action==Bash);
    bash.at(0).gear.shieldBroken=true;
    assert(!(bash.hit(Shove)&Hit)&&bash.at(1).touchSerial==1);
}

static void squad(){
    Match m(10);
    assert(m.battle.alive(m.room,0)==10&&m.battle.alive(m.room,1)==10);
    for(int i=0;i<MaxPlayers;++i){
        const Fighter& f=m.at(i);
        assert(f.slot==i&&f.gear.owner==unsigned(i+1));
        assert(f.p.x*f.face.x<0&&m.battle.focus(m.room,i)==(i^1));
        assert(f.p.y==m.at(i^1).p.y);
        if(i<4)assert(fabsf(f.p.y)<1.21f);
        if(i>=4)assert(fabsf(f.p.y)>fabsf(m.at(i-4).p.y));
        for(int j=0;j<i;++j){
            assert((f.p-m.at(j).p).len()>2&&f.gear.weaponId!=m.at(j).gear.weaponId);
        }
        m.in[i].keys=Forward;
    }
    m.run(120);
    for(int i=0;i<MaxPlayers;++i){
        assert(m.at(i).p.len()<=Game::FieldRadius);
        assert((m.at(i).p-m.at(i^1).p).len()>=1.039f);
        assert(fabsf(m.at(i).p.x)<.53f);
        assert(m.at(i).speed<.01f&&!(m.battle.sounds[i]&StepDust));
        m.in[i].keys=Light;
    }
    m.run();
    for(auto& input:m.in)input.keys=0;
    m.run(50);
    for(int i=0;i<MaxPlayers;++i){
        assert(m.at(i).hp==100&&m.at(i).touchSerial==1&&m.battle.lastHitBy[i]==(i^1));
        assert(m.at(i).touch(1).protection==1&&!m.at(i).touch(1).depth);
    }
    m.room.leave(1);
    m.run();
    assert(m.battle.winner==-1&&m.battle.alive(m.room,1)==9&&m.battle.focus(m.room,0)!=1);
    for(int i=3;i<MaxPlayers;i+=2)m.room.leave(i);
    m.run();assert(m.battle.winner==0&&m.battle.focus(m.room,0)==-1);

    Match group(3);
    group.at(0).p={};
    group.at(1).p={-1.1f,0,0};
    group.at(2).p={.67f,-1.f,0};
    group.at(3).p={1.5f,0,0};
    group.at(5).p={1.54f,1.06f,0};
    assert(group.battle.focus(group.room,0)==1);
    group.hit();
    for(int i=0;i<6;++i)assert(group.at(i).touchSerial==unsigned(i==3));
}

static void outcomes(){
    Match m;m.pair();
    m.at(0).hp=m.at(1).hp=1;m.breach(0);m.breach(1);
    m.in[0].keys=m.in[1].keys=Light;m.run();
    m.in[0].keys=m.in[1].keys=0;m.run(20);
    assert(m.battle.winner==2&&!m.at(0).hp&&!m.at(1).hp);
    const float end=m.battle.time;
    m.run(100);assert(m.battle.time==end&&!m.battle.sounds[0]&&!m.battle.sounds[1]);
    m.room.finish(m.battle.winner);
    assert(m.room.apply(0,Action::Return)==Error::Ok);
    m.room.seats[1].ready=true;
    assert(m.room.apply(0,Action::Start)==Error::Ok);
    m.room.tick(3);
    m.battle.start(m.room);
    assert(m.battle.time==0&&m.battle.winner==-1&&m.at(0).hp==100&&m.at(1).hp==100);
    assert(!m.at(0).touchSerial&&!m.at(0).bleed&&m.battle.lastHitBy[0]==-1);
    m.at(0).hp=.01f;m.at(0).bleed=9;
    m.run(3);
    assert(m.battle.winner==1);
}

static float slide(int weather){
    Match m(1,0,weather);
    m.at(1).p.x=75;
    m.in[0].keys=Forward;m.run(66);
    assert(m.at(0).speed>4.2f);
    const float x=m.at(0).p.x;
    m.in[0].keys=Forward|Creep;
    m.run();
    assert(m.at(0).sliding());
    m.in[0].keys=0;
    m.run(85);
    assert(!m.at(0).posture.busy());
    assert(m.at(0).posture.abrasions==(weather==Climate::Storm?0:1));
    return m.at(0).p.x-x;
}

static void motion(){
    const float dry=slide(Climate::Clear),wet=slide(Climate::Storm),ice=slide(Climate::Winter);
    assert(wet>dry&&ice>dry);
    Match m;
    m.at(1).p.x=80;
    m.in[0].keys=Forward|Creep;m.run(40);
    assert(!m.at(0).sliding()&&m.at(0).speed<1.3f);
    m.in[0].keys=Forward;m.run(65);assert(m.at(0).speed>6);
    m.in[0].keys=Back;m.run();assert(m.at(0).face.x>.99f);
    m.run(35);
    assert(m.at(0).face.x>.999f&&m.at(0).stride.x<-.99f);
    m.in[0].keys=Back|Right;m.run(35);
    assert(m.at(0).face.x>.999f&&m.at(0).stride.x<-.69f&&m.at(0).stride.y>.69f);
    m.in[0].keys=Back|Creep;
    for(int i=0;i<30;++i){m.run();assert(!m.at(0).sliding());}
    assert(m.at(0).speed<1.3f&&m.at(0).stride.x<-.99f);
    m.in[0].keys=0;m.run(30);assert(m.at(0).speed<.01f);
    m.in[0].freeLook=true;m.in[0].keys=Forward;m.in[0].yaw=.25f*Tau;
    m.run(24);assert(m.at(0).stride.x>.95f);
    m.in[0].freeLook=false;m.in[0].keys=0;m.run(30);
    m.at(0).p={Game::FieldRadius-.02f,0,0};
    m.in[0].keys=Forward;m.in[0].yaw=0;m.run(100);
    assert(m.at(0).p.len()<=Game::FieldRadius+.001f);
    m.at(0).p=m.at(1).p;
    m.in[0].keys=0;m.run();
    assert((m.at(0).p-m.at(1).p).len()>1.03f);

    Match full(10,0,Climate::Storm);
    // Find a near strike from the actual climate RNG, then exercise all
    // 20 bits of the lightning mask with bodies inside the impact radius.
    unsigned seed=1;
    for(;seed<2000000;++seed){
        Dice dice{seed};
        if(dice.roll()<Tick*.18f&&dice.roll()<.005f)break;
    }
    assert(seed<2000000);
    full.battle.climate.random.seed=seed;
    for(auto& f:full.battle.fighters)f.p={};
    full.run();
    assert(full.battle.climate.freshBolt&&full.battle.climate.struck==(1<<MaxPlayers)-1);
    for(int i=0;i<MaxPlayers;++i){
        assert(full.at(i).hp==61&&full.battle.lastHitBy[i]==-1&&(full.battle.sounds[i]&Hit));
    }
    full.run();
    assert(!full.battle.climate.freshBolt);
    for(int i=0;i<MaxPlayers;++i)assert(full.at(i).hp==61&&!(full.battle.sounds[i]&Hit));
}

static void integrity(){
    Match m;
    m.in[0].keys=Ride|Restart|Aim|One|CycleRival|Focus;
    m.in[0].yaw=std::numeric_limits<float>::quiet_NaN();
    m.in[0].line=static_cast<BladeLine>(255);
    m.run(2);
    assert(!m.at(0).mounted&&m.at(0).target==Chest&&std::isfinite(m.at(0).p.x));
    const float time=m.battle.time;
    for(float dt:{0.f,-Tick,1.f,std::numeric_limits<float>::quiet_NaN()})
        m.battle.step(m.room,m.in,dt);
    ++m.room.round;m.run(3);
    assert(m.battle.time==time);
    m.room.bans=1;
    m.battle.start(m.room);
    assert(!m.battle.alive(m.room,0)&&!m.battle.alive(m.room,1));
    m.run();assert(m.battle.winner==2);
    Match g(2);
    g.at(1).finish(Condition::Immediate);
    g.in[1].keys=Forward|Light;
    g.run(120);
    assert(g.battle.winner==-1&&g.at(1).fall==1&&!g.at(1).swingSerial);
    assert(g.battle.focus(g.room,1)==-1&&g.battle.focus(g.room,0)==3);
    g.room.leave(3);
    g.battle.step(g.room,nullptr,Tick);assert(g.battle.winner==0);
}

static void stanceAndCost(){
    Match raised;raised.pair();raised.breach(1);
    raised.in[1].keys=Guard;raised.in[1].elevation=-.25f;raised.run(20);
    assert((raised.hit(Light,BladeLine::LowLeft)&Hit)&&raised.at(1).lastZone==Leg);
    Match duck;duck.pair();
    duck.in[1].keys=Crouch;duck.run(20);
    assert(!(duck.hit(Light,BladeLine::High)&Hit)&&duck.at(1).touchSerial==0);

    // This is host logic time only. No renderer, transport or frame pacing.
    using Clock=std::chrono::steady_clock;
    Match full(10);
    for(auto& input:full.in)input.keys=Forward;
    full.run(120);
    const auto start=Clock::now();
    constexpr int ticks=3600;
    full.run(ticks);
    const double micros=std::chrono::duration<double,std::micro>(Clock::now()-start).count();
    assert(full.battle.winner<0&&full.battle.time>61);
    for(int i=0;i<MaxPlayers;++i){
        assert(full.at(i).speed<.01f&&!full.at(i).touchSerial);
        assert(fabsf(full.at(i).p.x)<.53f&&full.at(i).step<22);
    }
    std::printf("Blocked 10v10, %d ticks, %.2f us/tick (simulation only)\n",ticks,micros/ticks);
}

static void cameraAndCancel(){
    Match q;
    q.in[0].firstPerson=true;q.in[0].keys=Back;
    q.run(40);assert(q.at(0).p.x<-6.5f&&q.at(0).face.x>.99f);
    q.in[0].keys=Right;q.run(40);
    assert(q.at(0).p.y>.65f&&q.at(0).face.x>.99f);
    q.in[0].keys=Light;q.run(9);
    assert(q.at(0).held==Light);
    const auto before=q.at(0).swingSerial;
    q.in[0].cancel=true;q.run(3);q.in[0].cancel=false;q.in[0].keys=0;q.run(4);
    assert(!q.at(0).held&&!q.at(0).swing&&!q.at(0).charging&&q.at(0).swingSerial==before);
    q.in[0].keys=Light;q.run(5);q.in[0].keys=0;q.run(2);
    assert(q.at(0).swing>0);
    q.in[0].cancel=true;q.run(2);assert(q.at(0).swing>0&&q.at(0).swingSerial>before);
}

void shaftActions(){
    for(float range:{1.22f,1.71f,2.37f})for(int key:{int(Light),int(Heavy)}){
        Match m(1,2);m.pair(range);
        assert(m.at(0).school==School::Hoplomachus);
        assert(m.hit(key)&(range<1.78f?Hit:Clash));
        const auto& victim=m.at(1);
        assert(victim.touchSerial==1);
        const auto& contact=victim.touch(1);
        assert(contact.action==(range<1.78f?Swing:key==Light?Thrust:Slash));
        assert(!contact.measured.valid()&&bool(contact.depth>0)==(range<1.78f));
        assert(range<1.78f?victim.hp<100:victim.hp==100);
    }
    Match closing(1,2);closing.pair(2.44f);
    closing.in[0].keys=Light;closing.run(7);
    assert(closing.at(0).cut==BladeLine::Point);
    closing.pair(1.28f);closing.run(8);
    assert(closing.at(0).cut==BladeLine::FromRight&&!closing.at(0).swingSerial);
    closing.in[0].keys=0;closing.run(47);
    assert(closing.at(0).move==Slash&&closing.at(1).touchSerial==1);
    assert(closing.at(1).touch(1).action==Swing);
    Match low(1,2);low.pair(2.23f);low.in[0].keys=Crouch;low.run(21);
    low.in[0].keys|=Light;low.run(10);
    assert(low.at(0).cut==BladeLine::Point&&low.at(0).target==Leg);
    low.in[0].keys=Crouch;low.run(45);
    assert(low.at(1).touchSerial==1&&low.at(1).touch(1).action==Thrust);
    Match m(1,2);m.pair(-1.21f);assert(!(m.hit()&Hit));
    assert(m.at(0).move==Thrust&&!m.at(1).touchSerial);
}

int main(){
    shaftActions();
    cameraAndCancel();
    duel();weapons();squad();outcomes();motion();integrity();stanceAndCost();
    std::puts("PrivateBattle 1v1 / 10v10 passed");
}
