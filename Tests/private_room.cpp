#include "../Source/BBAEBIUS/PrivateRoom.h"
#include <cassert>
#include <climits>
#include <cstdio>
#include <initializer_list>
#include <limits>
#include <type_traits>

using namespace Sand::Custom;
static_assert(MaxPlayers==20&&TeamSize==10&&WeaponCount==3);
static_assert(std::is_trivially_copyable_v<Room>);

static void unchanged(const Room& a,const Room& b){
    assert(a.stage==b.stage&&a.limit==b.limit&&a.weather==b.weather&&a.bans==b.bans);
    assert(a.round==b.round&&a.countdown==b.countdown&&a.winner==b.winner);
    for(int i=0;i<MaxPlayers;++i){
        const auto& x=a.seats[i];
        const auto& y=b.seats[i];
        assert(x.present==y.present&&x.ready==y.ready&&x.team==y.team&&x.weapon==y.weapon);
    }
}
static void deny(Room& r,int actor,Action action,int value,Error expected){
    const auto before=r;
    assert(r.apply(actor,action,value)==expected);
    unchanged(r,before);
}
static void noJoin(Room& r,Error expected){
    int seat=9;
    const auto before=r;
    assert(r.join(seat)==expected&&seat==-1);
    unchanged(r,before);
}
static void add(Room& r,int expected){
    int seat=-1;
    assert(r.join(seat)==Error::Ok&&seat==expected);
    assert(r.seats[seat].present&&!r.seats[seat].ready&&r.allowed(r.seats[seat].weapon));
}
static void ready(Room& r){
    for(int i=1;i<MaxPlayers;++i)if(r.seats[i].present)
        assert(r.apply(i,Action::Ready,1)==Error::Ok);
}
static void checked(const Room& r){
    assert(r.count(0)<=r.limit&&r.count(1)<=r.limit&&r.limit>0&&r.limit<=TeamSize);
    assert(r.bans<7&&r.weather>=0&&r.weather<=2);
    assert(r.countdown>=0&&r.countdown<=3&&((r.stage==Stage::Countdown)==(r.countdown>0)));
    assert((r.stage==Stage::Results)==(r.winner>=0)&&r.winner<=2);
    int n=0;
    for(const Seat& s:r.seats){
        if(!s.present){assert(!s.ready);continue;}
        assert((s.team==0||s.team==1)&&r.allowed(s.weapon));
        ++n;
    }
    assert(n==r.count(0)+r.count(1)&&(n>0)==r.seats[0].present);
    if(r.stage==Stage::Countdown)assert(r.count(0)&&r.count(1));
}
static void capacity(){
    Room r;
    noJoin(r,Error::Busy);
    for(int limit=1;limit<=TeamSize;++limit){
        r.open();
        assert(r.count(0)==1&&r.count(1)==0&&r.canStart()==Error::EmptyTeam);
        assert(r.apply(0,Action::Limit,limit)==Error::Ok);
        for(int i=1;i<limit*2;++i){
            add(r,i);
            assert(r.seats[i].team==i%2);
            checked(r);
        }
        noJoin(r,Error::Full);
        ready(r);
        assert(r.canStart()==Error::Ok);
        deny(r,1,Action::Team,0,Error::TeamFull);
        if(limit>1)deny(r,0,Action::Limit,limit-1,Error::TeamFull);
        assert(r.apply(0,Action::Kick,1)==Error::Ok);
        add(r,1);
        assert(r.seats[1].team==1&&r.canStart()==Error::NotReady);
        // Full teams, including ten against ten, can complete a round.
        ready(r);
        assert(r.apply(0,Action::Start)==Error::Ok);
        r.tick(3);
        assert(r.stage==Stage::Playing);
        r.finish(1);
        assert(r.stage==Stage::Results&&r.winner==1);
        assert(r.apply(0,Action::Return)==Error::Ok);
        assert(r.limit==limit&&r.round==1&&r.canStart()==Error::NotReady);
    }
    r.open();
    for(int i=1;i<=10;++i){
        add(r,i);
        if(i>1)assert(r.apply(i,Action::Team,0)==Error::Ok);
    }
    ready(r);
    assert(r.count(0)==10&&r.count(1)==1&&r.canStart()==Error::Ok);
    assert(r.apply(0,Action::Start)==Error::Ok);
}
static void rules(){
    for(int first=0;first<3;++first)for(int second=0;second<3;++second){
        if(first==second)continue;
        const int last=3-first-second;
        Room r;r.open();add(r,1);add(r,2);
        for(int i=0;i<3;++i)assert(r.apply(i,Action::Weapon,i)==Error::Ok);
        ready(r);
        assert(r.apply(0,Action::Ban,first)==Error::Ok);
        assert(!r.allowed(first)&&!r.seats[1].ready&&!r.seats[2].ready);
        assert(r.apply(0,Action::Ban,second)==Error::Ok);
        add(r,3);
        for(int i=0;i<=3;++i)assert(r.seats[i].weapon==last);
        ready(r);
        deny(r,0,Action::Ban,last,Error::LastWeapon);
        deny(r,1,Action::Weapon,first,Error::Banned);
        assert(r.canStart()==Error::Ok);
        assert(r.apply(0,Action::Ban,first)==Error::Ok);
        assert(r.allowed(first)&&!r.allowed(second)&&r.canStart()==Error::NotReady);
        ready(r);
        assert(r.apply(1,Action::Weapon,first)==Error::Ok);
        assert(!r.seats[1].ready&&r.seats[2].ready&&r.seats[3].ready);
        ready(r);
        assert(r.apply(1,Action::Weapon,first)==Error::Ok&&r.seats[1].ready);
        assert(r.apply(0,Action::Weather,2)==Error::Ok);
        assert(!r.seats[1].ready&&!r.seats[2].ready&&!r.seats[3].ready);
        ready(r);
        assert(r.apply(0,Action::Weather,2)==Error::Ok&&r.canStart()==Error::Ok);
        assert(r.apply(0,Action::Limit,3)==Error::Ok&&r.canStart()==Error::NotReady);
        ready(r);
        assert(r.apply(0,Action::Limit,3)==Error::Ok&&r.canStart()==Error::Ok);
        assert(r.apply(0,Action::Team,1)==Error::Ok&&r.canStart()==Error::NotReady);
        assert(r.apply(2,Action::Team,1)==Error::TeamFull);
        checked(r);
    }
}
static void transitions(){
    for(int hz:{24,30,60,72,90,100,120,144,165,240,360}){
        Room r;r.open();add(r,1);add(r,2);
        assert(r.apply(0,Action::Ban,0)==Error::Ok);
        assert(r.apply(0,Action::Weather,1)==Error::Ok);
        deny(r,0,Action::Start,0,Error::NotReady);
        ready(r);
        assert(r.apply(0,Action::Start)==Error::Ok);
        r.tick(2.99f);
        assert(r.stage==Stage::Countdown);
        r.leave(2);
        assert(r.stage==Stage::Lobby&&r.round==0&&r.countdown==0&&!r.seats[1].ready);
        for(int win:{0,1,2}){
            ready(r);
            assert(r.apply(0,Action::Start)==Error::Ok);
            assert(r.countdown==3&&r.stage==Stage::Countdown);
            noJoin(r,Error::Busy);
            deny(r,0,Action::Start,0,Error::Busy);
            deny(r,0,Action::Kick,1,Error::Busy);
            deny(r,1,Action::Ready,0,Error::Busy);
            auto before=r;
            r.finish(0);r.leave(2);r.tick(0);r.tick(-9);
            r.tick(std::numeric_limits<float>::infinity());
            r.tick(std::numeric_limits<float>::quiet_NaN());
            unchanged(r,before);
            for(int n=0;n<3*hz;++n){
                assert(r.stage==Stage::Countdown);
                r.tick(1.f/float(hz));
            }
            assert(r.stage==Stage::Playing&&r.round==unsigned(win+1));
            noJoin(r,Error::Busy);
            deny(r,0,Action::Kick,1,Error::Busy);
            deny(r,1,Action::Weapon,1,Error::Busy);
            deny(r,0,Action::Return,0,Error::Busy);
            before=r;
            r.tick(100);r.finish(-1);r.finish(INT_MAX);
            unchanged(r,before);
            r.finish(win);
            assert(r.stage==Stage::Results&&r.winner==win);
            before=r;
            r.finish((win+1)%3);
            unchanged(r,before);
            noJoin(r,Error::Busy);
            deny(r,1,Action::Return,0,Error::Denied);
            assert(r.apply(0,Action::Return)==Error::Ok);
            assert(r.stage==Stage::Lobby&&r.weather==1&&r.bans==1);
            assert(r.winner==-1&&r.seats[1].weapon==1&&!r.seats[1].ready);
            checked(r);
        }
    }
    for(Stage stage:{Stage::Lobby,Stage::Countdown,Stage::Playing,Stage::Results}){
        Room r;r.open();add(r,1);ready(r);
        if(stage!=Stage::Lobby)assert(r.apply(0,Action::Start)==Error::Ok);
        if(stage==Stage::Playing||stage==Stage::Results)r.tick(6);
        if(stage==Stage::Results)r.finish(2);
        assert(r.stage==stage);
        if(stage==Stage::Playing){
            r.leave(1);
            assert(!r.seats[1].present&&r.stage==Stage::Playing&&r.winner==-1);
        }
        r.leave(0);r.tick(5);r.finish(1);r.leave(0);
        unchanged(r,Room{});
        noJoin(r,Error::Busy);
    }
}
static void invalid(){
    Room r;r.open();add(r,1);ready(r);
    for(int value:{INT_MIN,-1,MaxPlayers,INT_MAX}){
        assert(!r.allowed(value)&&r.count(value)==0);
        const auto before=r;r.leave(value);unchanged(r,before);
        deny(r,value,Action::Team,0,Error::Invalid);
        for(Action a:{Action::Limit,Action::Kick,Action::Team,Action::Ban,Action::Weather,
                      Action::Weapon,Action::Start})deny(r,0,a,value,Error::Invalid);
        deny(r,1,Action::Ready,value,Error::Invalid);
    }
    deny(r,0,Action::Kick,0,Error::Denied);
    deny(r,0,Action::Kick,2,Error::Invalid);
    deny(r,2,Action::Weapon,0,Error::Invalid);
    deny(r,0,Action::Ready,1,Error::Denied);
    deny(r,0,Action::Limit,0,Error::Invalid);
    deny(r,0,Action::Limit,11,Error::Invalid);
    deny(r,0,Action::Ban,3,Error::Invalid);
    deny(r,0,Action::Weapon,3,Error::Invalid);
    deny(r,0,Action::Weather,3,Error::Invalid);
    deny(r,0,Action::Team,2,Error::Invalid);
    deny(r,1,Action::Ready,2,Error::Invalid);
    deny(r,1,Action::Character,ChampionCount,Error::Invalid);
    deny(r,1,Action::Variant,VariantCount,Error::Invalid);
    for(unsigned k=unsigned(Action::Variant)+1;k<=255;++k)
        deny(r,0,static_cast<Action>(k),0,Error::Invalid);
    for(Action a:{Action::Limit,Action::Kick,Action::Weather,Action::Ban,Action::Start,Action::Return})
        deny(r,1,a,0,Error::Denied);
    assert(r.apply(1,Action::Ready,0)==Error::Ok);
    assert(r.apply(1,Action::Ready,0)==Error::Ok&&r.canStart()==Error::NotReady);
    assert(r.apply(1,Action::Team,0)==Error::Ok);
    ready(r);deny(r,0,Action::Start,0,Error::EmptyTeam);
}
// Mix ordinary traffic and stale requests. Rejections must never partially
// change a seat, the remaining start time or a previously recorded result.
static void mixed(){
    Room r;
    unsigned state=52;
    auto pick=[&](unsigned n){
        state=state*1664525u+1013904223u;
        return int((state>>8)%n);
    };
    int starts=0,cancelled=0,results=0,rejected=0;
    for(int i=0;i<100000;++i){
        const auto before=r;
        Error status=Error::Ok;
        if(!r.seats[0].present)r.open();
        else if(r.stage==Stage::Countdown){
            if(pick(4)==0){
                r.leave(pick(MaxPlayers));
                if(r.stage==Stage::Lobby)++cancelled;
            }else r.tick(.125f*float(1+pick(14)));
        }else if(r.stage==Stage::Playing){
            ++results;r.finish(pick(3));
        }else if(r.stage==Stage::Results){
            status=r.apply(pick(2),Action::Return);
        }else{
            const int actor=pick(3)?pick(MaxPlayers):0;
            switch(pick(14)){
            case 0:case 1:case 2:{
                int slot=-1;status=r.join(slot);
                if(status==Error::Ok){
                    assert(slot>0&&slot<MaxPlayers&&!before.seats[slot].present);
                    for(int j=0;j<slot;++j)assert(before.seats[j].present);
                    assert(before.count(r.seats[slot].team)<=before.count(1-r.seats[slot].team));
                }else assert(slot==-1);
                break;
            }
            case 3:r.leave(pick(MaxPlayers));break;
            case 4:ready(r);break;
            case 5:
                status=r.apply(0,Action::Start);
                if(status==Error::Ok)++starts;
                break;
            case 6:status=r.apply(actor,Action::Team,pick(3));break;
            case 7:status=r.apply(actor,Action::Weapon,pick(5)-1);break;
            case 8:status=r.apply(actor,Action::Weather,pick(4));break;
            case 9:status=r.apply(actor,Action::Ban,pick(4));break;
            case 10:status=r.apply(actor,Action::Limit,pick(12));break;
            case 11:status=r.apply(actor,Action::Kick,pick(22)-1);break;
            default:status=r.apply(actor,Action::Ready,pick(2));break;
            }
        }
        if(status!=Error::Ok){++rejected;unchanged(r,before);}
        checked(r);
    }
    assert(starts>100&&cancelled>10&&results>100&&rejected>1000);
    std::printf("100000 mixed steps: %d starts, %d cancelled, %d results, %d requests safely rejected\n",
                starts,cancelled,results,rejected);
}
static void synchronizeLoad(){
    Room r;r.open(true);add(r,1);add(r,2);ready(r);
    assert(r.apply(0,Action::Start)==Error::Ok&&r.stage==Stage::Loading);
    r.tick(90);
    assert(r.apply(0,Action::Prepared)==Error::Ok&&r.stage==Stage::Loading);
    assert(r.apply(2,Action::Prepared)==Error::Ok&&r.stage==Stage::Loading);
    deny(r,2,Action::Cancel,0,Error::Denied);
    deny(r,0,Action::Weather,2,Error::Busy);
    assert(r.apply(1,Action::Prepared)==Error::Ok&&r.stage==Stage::Countdown);
    r.tick(2.9f);assert(r.stage==Stage::Countdown);
    assert(r.apply(0,Action::Cancel)==Error::Ok&&r.stage==Stage::Lobby&&!r.seats[1].ready);
    ready(r);r.apply(0,Action::Start);
    assert(r.stage==Stage::Loading);
    r.leave(2);assert(r.stage==Stage::Lobby&&!r.seats[1].ready);
}
int main(){
    synchronizeLoad();
    capacity();rules();transitions();invalid();mixed();
    std::puts("PASS private room: limits 1..10, 10v10 and 10v1, all ban orders, 11 tick rates, permissions, leave, return and invalid input");
}
