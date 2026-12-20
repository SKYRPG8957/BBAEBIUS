#include "../Source/BBAEBIUS/PrivateSnapshot.h"
#if defined(BBAEBIUS_SNAPSHOT_BATTLE_TEST)
#include "../Source/BBAEBIUS/PrivateBattle.h"
#endif
#include <cassert>
#include <cstdio>
#include <cstring>
#include <limits>

using namespace Sand;
using Sand::Custom::Snapshot;
constexpr unsigned full=(1u<<20)-1;
constexpr int bound=Snapshot::Capacity;
static bool nearValue(float a,float b,float error=.0041f){return std::fabs(a-b)<error;}

struct Frame {
    Fighter f[20]{};
    Climate c{};
    float seconds=0;
    int sounds[20]{},by[20]{};
    Frame(){for(auto& i:by)i=-1;}
    int put(unsigned char* p,int n=bound,unsigned mask=full)const{
        return Snapshot::encode(p,n,f,c,seconds,mask,sounds,by);
    }
    bool get(const unsigned char* p,int n,unsigned mask=full){
        return Snapshot::decode(p,n,f,c,seconds,mask,sounds,by);
    }
};
static void populate(Frame& a){
    a.seconds=123.456f;
    a.c.forced=Climate::Storm;
    a.c.season(1);
    a.c.impact={-114.768f,3.2f,2.15f};
    a.c.ice=.123f;a.c.bolt=.37f;a.c.thunder=.64f;
    a.c.struck=(1<<19)|1;a.c.freshBolt=true;
    for(int i=0;i<20;++i){
        Fighter& f=a.f[i];
        f.slot=i;f.rank=i%6;f.school=School(i%7);f.weapon=i%2;
        f.gear.equip(341,i+1,2*i+1,2*i+2);
        f.gear.shieldWear=.43f;f.gear.weaponWear=.71f;
        f.p={float(i)-9.687f,-115.f+i,.1f*i};f.face=dir(.31f*i);
        f.stride=f.face.right();f.speed=2.875f+i*.25f;f.step=500.f+i;
        f.hp=95.75f-i;f.breath=35+i;f.guard=50+i;f.skill=.51f;
        a.sounds[i]=i?StepDust|Whoosh:63;a.by[i]=i?i-1:19;
    }
    auto& b=a.f[0];
    b.receive(Slash,Arm,1,1,false);
    b.receive(Slash,Arm,1,1,false);
    assert(b.severed&&!b.canBlock());
    auto& m=b.touches[b.touchSerial%Fighter::TouchCount].measured;
    m.zone=Arm;m.time=.421f;m.blade=.82f;m.bone=50;
    m.point={1,2,3};m.normal={0,-1,0};m.relative={.9f,18,-.25f};
    m.velocity=m.relative.len();m.closing=18;
    a.f[1].start(Slash,.82f,false,BladeLine::LowLeft);
    a.f[2].beginEvade(a.f[2].face,.32f,.08f);
    a.f[3].block=true;a.f[3].parry=.05f;
    a.f[3].receive(Bash,Chest,1,1);
    a.f[4].posture.phase=CombatStep::Phase::Slide;
    a.f[4].posture.pose.slide=.81f;a.f[4].posture.pose.right=true;
    a.f[5].posture.phase=CombatStep::Phase::Air;a.f[5].posture.height=.34f;
    a.f[6].gear.shieldBroken=true;a.f[6].gear.weaponBroken=true;
    a.f[7].receive(Smash,Chest,1,1,false);
    a.f[7].decay(.185f);
    a.f[8].loseFoot(true);
    a.f[9].held=Heavy;a.f[9].charging=.58f;a.f[9].chamber=.73f;
    a.f[10].receive(Thrust,Chest,1,1,false);
    a.f[11].finish(Condition::Delayed);
    a.f[12].hp=.00001f;a.f[12].maxHp=500;
    a.f[13].receive(Slash,Leg,1,1,false);
    a.f[13].receive(Slash,Leg,1,1,false);
    a.f[14].mounted=true;a.f[14].saddleAim={-.7f,true};
    a.f[15].posture.pose.fold(.96f,.2f);
    a.f[16].receive(Slash,Arm,1,1,false,1);
    a.f[17].throwing=Throw::Stone;
    a.f[18].lastZone=Head;a.f[18].headLost=true;a.f[18].finish(Condition::Immediate);
    a.f[15].cut=BladeLine::ChopLeft;a.f[16].cut=BladeLine::Last;
    a.f[19].gear.weaponId=0xf2345678u;a.f[19].swingSerial=0xffffffffu;
    const unsigned char limits[]={47,48,143,144,254,255};
    for(int j=0;j<6;++j)a.f[19].armorDamage[j]=limits[j];
}
static void roundTrip(){
    Frame a,b;
    populate(a);
    unsigned char packet[bound]{};
    int n=a.put(packet);
    assert(n==42+20*240);
    assert(packet[0]=='B'&&packet[1]=='P'&&packet[2]=='S'&&packet[3]=='3');
    assert(packet[4]==255&&packet[5]==255&&packet[6]==15&&packet[7]==0);
    assert(b.get(packet,n));
    assert(nearValue(b.seconds,a.seconds,.001f)&&b.c.freshBolt&&b.c.struck==a.c.struck);
    assert(b.c.forced==Climate::Storm&&b.c.sky==a.c.sky&&b.c.random.seed==a.c.random.seed);
    assert(nearValue(b.c.water,a.c.water)&&nearValue(b.c.ice,a.c.ice));
    assert(nearValue(b.c.impact.x,a.c.impact.x)&&nearValue(b.c.bolt,a.c.bolt));
    for(int i=0;i<20;++i){
        const auto& f=b.f[i];const auto& h=a.f[i];
        assert(f.slot==i&&f.rank==h.rank&&f.school==h.school&&f.weapon==h.weapon);
        assert(f.gear.owner==unsigned(i+1)&&f.gear.shieldId==h.gear.shieldId);
        assert(nearValue(f.p.x,h.p.x)&&nearValue(f.p.z,h.p.z)&&nearValue(f.speed,h.speed));
        assert((f.face-h.face).len()<.007f&&(f.stride-h.stride).len()<.007f);
        assert(f.step==h.step&&f.touchSerial==h.touchSerial);
        for(int j=0;j<6;++j){
            assert(f.armorDamage[j]==h.armorDamage[j]);
            assert(packet[42+240*i+231+j]==h.armorDamage[j]);
        }
        assert(b.sounds[i]==a.sounds[i]&&b.by[i]==a.by[i]);
    }
    const auto& t=b.f[0].touch(2);
    assert(b.f[0].touch(1).serial==0&&t.serial==2&&t.detached&&t.zone==Arm);
    assert(t.measured.valid()&&t.measured.bone==50&&nearValue(t.measured.time,.421f));
    assert(t.measured.point.z==3&&t.measured.relative.y==18&&t.measured.closing==18);
    assert(b.f[0].severed&&!b.f[0].canBlock()&&b.f[0].bleed==8);
    assert(b.f[1].cut==BladeLine::LowLeft&&nearValue(b.f[1].progress(),a.f[1].progress()));
    assert(b.f[2].evading()&&b.f[2].evade.roll&&nearValue(b.f[2].evadePhase(),a.f[2].evadePhase()));
    assert((b.f[2].evade.velocity-a.f[2].evade.velocity).len()<.007f);
    assert(b.f[3].block&&b.f[3].touch(1).parried&&b.f[3].touch(1).guarded);
    assert(b.f[4].sliding()&&b.f[4].posture.pose.right&&b.f[4].lowStrike());
    assert(nearValue(b.f[5].launchHeight(),.34f));
    assert(!b.f[6].shieldIntact()&&b.f[6].usingRemnant());
    assert(b.f[7].trauma.falling()&&nearValue(b.f[7].trauma.low,a.f[7].trauma.low));
    assert(b.f[8].ankle&&b.f[8].rightFoot&&b.f[8].touch(1).foot);
    assert(b.f[9].held==Heavy&&nearValue(b.f[9].charging,.58f));
    assert(b.f[10].lung>0&&b.f[11].hp==0&&b.f[11].trauma.ending==Condition::Delayed);
    assert(b.f[12].hp>0&&b.f[12].maxHp==500);
    assert(b.f[13].legLost&&b.f[13].hop>0);
    assert(b.f[14].mounted&&b.f[14].saddleAim.high&&nearValue(b.f[14].saddleAim.lateral,-.7f));
    assert(b.f[15].posture.pose.cower>.85f&&b.f[16].rightArmInjury>0);
    assert(b.f[15].cut==BladeLine::ChopLeft&&b.f[16].cut==BladeLine::Last);
    assert(b.f[17].throwing==Throw::Stone&&b.f[18].headLost&&b.f[18].hp==0);
    assert(b.f[19].gear.weaponId==0xf2345678u&&b.f[19].swingSerial==0xffffffffu);
    const auto& plate=b.f[19];
    assert(plate.armorStage(Head)==0&&plate.armorStage(Chest)==1);
    assert(plate.armorStage(Arm)==1&&plate.armorStage(Arm,true)==2);
    assert(!plate.armorBroken(Leg)&&plate.armorBroken(Leg,true));
    unsigned char copy[bound]{};
    assert(b.put(copy)==n&&std::memcmp(packet,copy,n)==0);
    const unsigned sparse=(1u<<19)|1;
    int two=a.put(packet,n,sparse),one=a.put(copy,n,1);
    int stride=two-one,header=one-stride;
    assert(stride>0&&stride<=240&&n==header+20*stride);
    std::printf("snapshot v3: header=%d seat=%d total=%d sparse=%d\n",header,stride,n,two);
    assert(b.get(packet,two,sparse));
    assert(b.f[19].slot==19&&b.f[19].swingSerial==0xffffffffu);
    assert(!b.f[8].ankle&&!b.f[11].touchSerial&&b.by[9]==-1&&b.sounds[10]==0);
}
static void malformed(){
    Frame a,b;
    populate(a);b.f[19].hp=9;b.seconds=88;b.by[0]=19;b.sounds[19]=Gasp;
    unsigned char packet[bound+1]{},before[sizeof b];
    std::memcpy(before,&b,sizeof b);
    const int n=a.put(packet);
    assert(n>0);
    assert(!b.get(nullptr,n)&&!b.get(packet,-1)&&!b.get(packet,bound+1));
    assert(!b.get(packet,n,full-1)&&!b.get(packet,n,0)&&!b.get(packet,n,full+1));
    assert(!b.get(packet,n+1)&&!a.put(nullptr)&&!a.put(packet,0));
    assert(!a.put(packet,bound,0)&&!a.put(packet,bound,1u<<20));
    for(int len=0;len<n;++len)assert(!b.get(packet,len));
    assert(std::memcmp(before,&b,sizeof b)==0);
    const int stride=n-a.put(packet,bound,full-1);
    assert(a.put(packet)==n);
    const int end=n-stride;
    for(int off:{0,6,11,12,13,14,17,end,end+1,end+2,end+3,end+4,end+5,end+6,end+7,
                 end+8,end+9,end+10,end+11,end+12,end+13,end+14,end+17,n-3-6-7,n-1}){
        const unsigned char saved=packet[off];
        packet[off]=255;
        assert(!b.get(packet,n));
        assert(std::memcmp(before,&b,sizeof b)==0);
        packet[off]=saved;
    }
    packet[3]='1';
    assert(!b.get(packet,n)&&std::memcmp(before,&b,sizeof b)==0);
    packet[3]='2';
    assert(!b.get(packet,n)&&std::memcmp(before,&b,sizeof b)==0);
    packet[3]='3';
    packet[n-1]=0x53;
    assert(a.put(packet,n-1)==0&&packet[n-1]==0x53);
    assert(a.put(packet,n)==n&&b.get(packet,n));
    auto bad=[&](auto alter){
        Frame c=a;
        alter(c);
        assert(!c.put(packet));
    };
    bad([](Frame& c){c.seconds=-1;});
    bad([](Frame& c){c.f[19].face.y=std::numeric_limits<float>::infinity();});
    bad([](Frame& c){c.c.water=std::numeric_limits<float>::quiet_NaN();});
    bad([](Frame& c){c.f[1].p.z=1.e30f;});
    bad([](Frame& c){c.f[1].hp=-1;});
    bad([](Frame& c){c.f[0].hp=110;});
    bad([](Frame& c){c.f[0].gear.owner=21;});
    bad([](Frame& c){c.f[0].lastZone=4;});
    bad([](Frame& c){c.f[0].held=1;});
    bad([](Frame& c){c.f[0].move=7;});
    bad([](Frame& c){c.f[0].cut=BladeLine(int(BladeLine::Last)+1);});
    bad([](Frame& c){c.f[0].school=School(7);});
    bad([](Frame& c){c.f[1].wind=0;});
    bad([](Frame& c){c.f[0].touches[2].measured.time=1.3f;});
    bad([](Frame& c){c.f[0].touches[2].measured.zone=-1;});
    bad([](Frame& c){c.f[0].touches[2].serial=44;});
    bad([](Frame& c){c.by[19]=20;});
    bad([](Frame& c){c.sounds[19]=64;});
    std::printf("Rejected all %d shortened packets, trailing bytes, invalid enums, values and masks\n",n);
}
static void gameplay(int hz){
    Frame a,b;
    Game g;
    g.field=g.playerView=g.extendedStory=true;g.series=Series::Story;g.level=1;
    g.climate.forced=Climate::Storm;g.round();
    unsigned char packet[bound]{};
    int count=0;
    for(int k=0;k<hz*16;++k){
        const float dt=1.f/hz;
        const int pattern=(k*10/hz)%24;
        int keys=pattern<6?Forward:pattern<10?Light:pattern<12?0:pattern<15?Guard:
                 pattern<18?Crouch|Forward:pattern<20?Right|Dodge:pattern<22?Jump:Heavy;
        g.tick(dt,keys);
        if(k%(hz/30))continue;
        a.seconds=k*dt;a.f[0]=g.a;a.f[19]=g.b;a.c=g.climate;
        unsigned mask=1u|(1u<<19);
        int n=a.put(packet,bound,mask);
        assert(n>0&&b.get(packet,n,mask));
        for(int i:{0,19}){
            const Fighter& f=a.f[i];const Fighter& r=b.f[i];
            assert((r.p-f.p).len()<.007f);
            assert(r.touchSerial==f.touchSerial&&r.swingSerial==f.swingSerial);
            assert(r.canBlock()==f.canBlock()&&r.evading()==f.evading());
            assert(r.posture.phase==f.posture.phase&&r.trauma.kind==f.trauma.kind);
            assert(r.move==f.move&&r.cut==f.cut&&r.held==f.held);
        }
        ++count;
    }
    std::printf("Game::tick %d Hz: %d host samples verified\n",hz,count);
}
#if defined(BBAEBIUS_SNAPSHOT_BATTLE_TEST)
static void liveBattle(int weather,int rate){
    using namespace Sand::Custom;
    constexpr float dt=1.f/60;
    Room room;
    room.open();
    assert(room.apply(0,Action::Weather,weather)==Error::Ok);
    Input input[MaxPlayers]{};
    for(int i=1;i<MaxPlayers;++i){
        int index=-1;
        assert(room.join(index)==Error::Ok&&index==i);
        assert(room.apply(i,Action::Weapon,i%3)==Error::Ok);
        assert(room.apply(i,Action::Ready,1)==Error::Ok);
        input[i].yaw=room.seats[i].team?.5f*Tau:0;
    }
    assert(room.apply(0,Action::Start)==Error::Ok);
    for(int k=0;k<180;++k)room.tick(dt);
    assert(room.stage==Stage::Playing);
    Battle host;
    host.start(room);
    Frame client;
    unsigned char packet[bound]{};
    int count=0,contacts=0;
    for(int k=0;k<60*24&&host.winner<0;++k){
        for(int i=0;i<MaxPlayers;++i){
            auto& v=input[i];
            int phase=(k+7*i)%103;
            v.keys=k<80?Forward:phase<20?Forward|Light:
                phase<36?Forward:phase<52?Heavy:phase<63?Guard:
                phase<70&&i%2?Jump:phase<85?Crouch|Light:Forward;
            v.line=BladeLine((k/103+i)%7);
        }
        host.step(room,input,dt);
        if((k+1)*rate/60==k*rate/60)continue;
        int n=Snapshot::encode(packet,bound,host.fighters,host.climate,host.time,full,
                               host.sounds,host.lastHitBy);
        assert(n>0&&client.get(packet,n));
        assert(client.c.sky==weather&&nearValue(host.time,client.seconds,.001f));
        for(int i=0;i<MaxPlayers;++i){
            const Fighter& a=host.fighters[i];const Fighter& b=client.f[i];
            assert(b.slot==i&&b.gear.owner==unsigned(i+1)&&b.school==a.school);
            assert(b.canBlock()==a.canBlock()&&(b.hp>0)==(a.hp>0));
            assert(b.touchSerial==a.touchSerial&&b.swingSerial==a.swingSerial);
            assert(client.by[i]==host.lastHitBy[i]&&client.sounds[i]==host.sounds[i]);
            for(int part=0;part<6;++part)assert(a.armorDamage[part]==b.armorDamage[part]);
            if(b.touchSerial){
                const auto& t=b.touch(b.touchSerial);
                assert(t.serial==b.touchSerial&&!t.measured.valid());
            }
        }
        ++count;
    }
    for(const auto& f:host.fighters)contacts+=int(f.touchSerial);
    assert(count>rate&&contacts>0);
    std::printf("10v10 sky=%d host 60 Hz, sample %d Hz: %d snapshots, %d contacts\n",
                weather,rate,count,contacts);
}
#endif
int main(){
    roundTrip();malformed();
    for(int hz:{30,60,120})gameplay(hz);
#if defined(BBAEBIUS_SNAPSHOT_BATTLE_TEST)
    for(int weather=0;weather<3;++weather)for(int rate:{15,24,30})liveBattle(weather,rate);
#endif
}
