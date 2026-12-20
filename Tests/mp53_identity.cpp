#include "../Source/BBAEBIUS/PrivateSession.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>

using namespace Sand::Custom;
using Wire::Byte;
using Wire::Op;
namespace {
constexpr unsigned pin=520731;
constexpr int connection=7;
static_assert(Wire::Version==4&&Wire::RoomBytes==376&&Wire::NameBytes==16);
static_assert(Minwoo==6&&ChampionCount==7&&VariantCount==2&&WeaponCount==3);
static_assert(int(Action::Character)==11&&int(Action::Variant)==12);

template<int N> constexpr Alias named(const char16_t (&text)[N]){
    static_assert(N<=Alias::Limit+1);
    Alias name;
    for(int i=0;i<N-1;++i)name.units[i]=std::uint16_t(text[i]);
    return name;
}
constexpr Alias chief=named(u"황제_01"),guestName=named(u"검투사_007A");
bool same(Alias a,Alias b){return !std::memcmp(a.units,b.units,sizeof a.units);}

Fault deliver(Session& src,int from,Session& dst,int to,int slice=64){
    auto& stream=src.links[from].tx;
    while(stream.size()){
        const int bytes=std::min(stream.size(),slice);
        const auto result=dst.receive(to,stream.data(),bytes);
        stream.pop(bytes);
        if(result!=Fault::None)return result;
    }
    return Fault::None;
}

struct Pair {
    Session host,guest;
    Pair(){
        host.host(pin,true,chief);
        assert(host.attach(connection));
        guest.join(pin,guestName);
        const auto& hello=guest.links[0].tx;
        assert(hello.size()==26&&hello.data()[2]==Wire::Version&&hello.data()[3]==Byte(Op::Hello));
        assert(Wire::u16(hello.data()+4)==20&&Wire::u32(hello.data()+6)==pin);
        for(int i=0;i<8;++i)assert(Wire::u16(hello.data()+10+2*i)==guestName.units[i]);
        assert(deliver(guest,0,host,connection,1)==Fault::None);
        host.advance(0,{});
        assert(host.links[connection].tx.size()==Wire::Header+376);
        assert(deliver(host,connection,guest,0,1)==Fault::None);
        assert(host.joined()&&guest.joined()&&guest.local==1&&host.local==0);
        for(auto* s:{&host,&guest}){
            assert(same(s->room.seats[0].alias,chief));
            assert(same(s->room.seats[1].alias,guestName));
        }
    }
    void poll(float dt=0){
        assert(deliver(guest,0,host,connection)==Fault::None);
        host.advance(dt,{});
        assert(deliver(host,connection,guest,0,7)==Fault::None);
        assert(host.failed==Fault::None&&guest.failed==Fault::None);
    }
    void choose(Action action,int value,Error expected=Error::Ok){
        unsigned before=guest.noticeSerial;
        assert(guest.command(action,value)==Error::Ok);
        poll();
        if(expected!=Error::Ok)assert(guest.noticeSerial==before+1&&guest.notice==expected);
        else assert(guest.noticeSerial==before);
    }
};

void exerciseLoadouts(){
    using Kind=Sand::WeaponRemnant::Kind;
    constexpr Kind expected[]={Kind::Sword,Kind::Mace,Kind::Spear};
    constexpr Champion stats[]={{100,100,0},{91,110,0},{95,105,0},{108,93,0},{94,96,12},{102,98,0},{100,104,0}};
    int trials=0;
    for(int hero=0;hero<ChampionCount;++hero)for(int weapon=0;weapon<WeaponCount;++weapon)
    for(int skin=0;skin<VariantCount;++skin){
        auto test=std::make_unique<Pair>();
        auto& h=test->host;
        auto& g=test->guest;
        // Both ends exercise every combination with different choices.
        assert(h.command(Action::Character,ChampionCount-1-hero)==Error::Ok);
        assert(h.command(Action::Weapon,2-weapon)==Error::Ok);
        assert(h.command(Action::Variant,1-skin)==Error::Ok);
        test->choose(Action::Character,hero);
        test->choose(Action::Weapon,weapon);
        test->choose(Action::Variant,skin);
        test->choose(Action::Ready,1);
        assert(h.command(Action::Start)==Error::Ok);
        test->poll();
        assert(g.room.stage==Stage::Loading);
        test->choose(Action::Variant,1-skin,Error::Busy);
        assert(h.command(Action::Prepared)==Error::Ok);
        test->choose(Action::Prepared,0);
        assert(g.room.stage==Stage::Countdown);
        for(int n=0;n<30;++n)test->poll(.1f);
        assert(h.fighting()&&g.fighting()&&h.room.round==1&&g.room.round==1);
        assert(h.frames==1&&g.frames==1&&g.battle.time==0);
        for(const auto* s:{&h,&g})for(int slot:{0,1}){
            const Seat& selected=s->room.seats[slot];
            const int role=slot?hero:ChampionCount-1-hero,tool=slot?weapon:2-weapon;
            assert(selected.hero==role&&selected.variant==(slot?skin:1-skin)&&selected.weapon==tool);
            assert(same(selected.alias,slot?guestName:chief));
            const auto& actor=s->battle.fighters[slot];
            const auto& preset=stats[role];
            assert(actor.hp==preset.health&&actor.maxHp==preset.health);
            assert(std::fabs(actor.power-.01f*preset.impact)<.002f);
            assert(std::fabs(actor.armor-.01f*preset.plate)<.002f);
            assert(actor.weapon==int(tool==1)&&actor.issuedPrimary==expected[tool]);
            assert(actor.school==(tool==2?Sand::School::Hoplomachus:Sand::School::Open));
            assert(actor.gear.owner==unsigned(slot+1)&&actor.canBlock());
        }
        test->choose(Action::Character,(hero+1)%ChampionCount,Error::Busy);
        assert(g.room.seats[1].hero==hero&&h.room.seats[1].hero==hero);
        const float before=g.battle.fighters[1].p.x;
        g.advance(.05f,{Sand::Forward,.5f*Sand::Tau});test->poll(.05f);
        assert(g.battle.fighters[1].p.x<before&&g.frames>1);
        ++trials;
    }
    assert(trials==42);
    std::printf("v4 two sessions, fragmented UTF-16 names, 42 loadouts per side, ready barrier and BPS3 movement passed\n");
}

void permissions(){
    auto test=std::make_unique<Pair>();
    auto& h=test->host;
    auto& g=test->guest;
    for(auto command:{Action::Weather,Action::Kick,Action::Ban,Action::Start,Action::Limit,
                      Action::Return,Action::Cancel}){
        assert(g.command(command,1)==Error::Denied&&!g.links[0].tx.size());
        // A client bypassing its local UI still has no host permissions.
        const auto before=g.noticeSerial;
        Byte data[6]={Byte(command),1};
        Wire::put32(data+2,g.revision);
        assert(g.links[0].send(Op::Action,data,6));
        test->poll();
        assert(g.noticeSerial==before+1&&g.notice==Error::Denied&&h.room.stage==Stage::Lobby);
        assert(h.room.weather==0&&!h.room.bans&&h.room.limit==10&&h.room.seats[1].present);
    }
    assert(h.command(Action::Character,-1)==Error::Invalid&&h.command(Action::Variant,2)==Error::Invalid);
    test->choose(Action::Ready,1);
    for(auto invalid:{7,8,255})test->choose(Action::Character,invalid,Error::Invalid);
    for(auto invalid:{2,3,255})test->choose(Action::Variant,invalid,Error::Invalid);
    assert(h.room.seats[1].ready&&h.room.seats[1].hero==Minwoo&&h.room.seats[1].variant==0);
    test->choose(Action::Character,5);
    assert(!h.room.seats[1].ready&&h.command(Action::Start)==Error::NotReady);
    test->choose(Action::Ready,1);
    test->choose(Action::Variant,1);
    assert(!g.room.seats[1].ready&&g.room.seats[1].hero==5);
    test->choose(Action::Weapon,1);
    test->choose(Action::Ready,1);
    assert(h.command(Action::Ban,1)==Error::Ok);
    test->poll();
    test->choose(Action::Weapon,1,Error::Banned);
    assert(!g.room.seats[1].ready&&g.room.seats[1].weapon==0&&g.room.seats[1].variant==1);
    assert(h.command(Action::Ban,0)==Error::Ok&&h.command(Action::Ban,2)==Error::LastWeapon);
    for(int hero=0;hero<ChampionCount;++hero){
        test->choose(Action::Character,hero);
        assert(g.room.seats[1].hero==hero&&g.room.seats[1].weapon==2);
    }
    assert(h.command(Action::Kick,1)==Error::Ok);
    assert(deliver(h,connection,g,0)==Fault::Kicked);
    assert(!h.room.seats[1].present&&same(h.room.seats[1].alias,{})&&h.room.seats[1].variant==0);
    int slot=-1;
    assert(h.room.join(slot)==Error::Ok&&slot==1);
    assert(h.room.seats[1].hero==Minwoo&&!h.room.seats[1].variant&&same(h.room.seats[1].alias,{}));
    std::puts("Authority checked on both ends, invalid choices, bans, readiness and seat reuse passed");
}

void invalidProfiles(){
    assert(named(u"가힣A_z50").valid()&&guestName.valid()&&Alias{}.valid());
    for(unsigned bad:{1u,10u,32u,60u,127u,0x202eu,0xabffu,0xd7a4u,0xd800u,0xdc00u,0xffffu,0u}){
        auto alias=guestName;alias.units[2]=std::uint16_t(bad);
        assert(!alias.valid());
        auto host=std::make_unique<Session>();
        auto guest=std::make_unique<Session>();
        host->host(pin,true,chief);guest->join(pin,alias);
        assert(host->attach(connection));
        assert(deliver(*guest,0,*host,connection,1)==Fault::Malformed);
        assert(deliver(*host,connection,*guest,0)==Fault::Malformed);
        assert(!guest->joined()&&host->room.count(0)==1&&!host->room.count(1));
    }
    Room room;
    room.open();
    int joined=-1;
    assert(room.join(joined)==Error::Ok&&joined==1);
    Seat& s=room.seats[1];s.alias=guestName;s.ready=true;s.hero=5;s.variant=1;
    assert(room.canStart()==Error::Ok);
    Byte payload[Wire::RoomBytes];
    constexpr int base=16+MaxPlayers,profile=base+Wire::IdentityBytes;
    Wire::writeRoom(payload,room,1,882);
    assert(payload[profile]==13&&Wire::u16(payload+profile+1)==guestName.units[0]);
    auto reject=[&](int at,int value){
        auto saved=payload[at];
        payload[at]=Byte(value);
        Room original;original.open();original.seats[0].alias=chief;
        int seat=17;unsigned revision=21;
        assert(!Wire::readRoom(payload,sizeof payload,original,seat,revision));
        assert(seat==17&&revision==21&&same(original.seats[0].alias,chief)&&!original.seats[1].present);
        auto remote=std::make_unique<Session>();
        remote->join(pin,guestName);
        Wire::Stream bytes;
        assert(bytes.send(Op::Room,payload,sizeof payload));
        assert(remote->receive(0,bytes.data(),bytes.size())==Fault::Malformed&&!remote->joined());
        payload[at]=saved;
    };
    for(int invalid:{7,15,16,255})reject(profile,invalid);
    reject(profile+2,0xd8); // unpaired surrogate
    reject(profile+Wire::IdentityBytes,1); // profile on an empty seat
    reject(profile+Wire::IdentityBytes+1,'A');
    s.alias.units[2]=0;
    assert(room.canStart()==Error::Invalid);
    s.alias=guestName;s.hero=ChampionCount;
    assert(room.canStart()==Error::Invalid);
    Battle battle;
    battle.start(room);
    assert(!battle.fighters[1].hp);
    s.hero=0;s.variant=2;
    assert(room.canStart()==Error::Invalid);
    battle.start(room);
    assert(!battle.fighters[1].hp);
    std::puts("Rejected invalid names, UTF-16 gaps, profile bits and invalid seats before use");
}
}
int main(){exerciseLoadouts();permissions();invalidProfiles();}
