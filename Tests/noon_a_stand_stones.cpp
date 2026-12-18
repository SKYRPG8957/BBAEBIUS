#include "../Source/BBAEBIUS/StandStones.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
#include <limits>

using namespace Sand;
namespace {
struct Run {V land{},stop{};float speed=0,spin=0,time=0;};

Run throwOne(int hz,float water,float ice){
    StandStones stones;
    const V observer=dir(.61f)*114;
    const auto* s=stones.cast(observer,73,ice);
    assert(s&&s->serial==1&&AudienceSeats::open(s->seat));
    assert((s->aim-observer).len()>=1.9f&&s->hand.z>4.4f);
    assert(s->rock.v.len()<=13.4f&&s->rock.awake&&!s->rock.grounded);
    const float dt=1.f/hz;
    Gravel::Surface floor;
    floor.water=water;floor.ice=ice;
    Run result;
    int contacts=0;
    float elapsed=0;
    const auto touch=[&](const StandStones::Shot& stone,V p,float strength){
        ++contacts;
        assert(stone.landed&&p.z<.001f&&p.z>=0&&strength>.65f&&strength<=1);
        assert((p-stone.aim).len()<.095f);
        result.land=p;result.speed=stone.rock.v.len();result.time=elapsed;
    };
    stones.step(0,floor,touch);
    assert((s->rock.p-s->hand).len()==0);
    for(int n=0;n<30*hz&&s->rock.awake;++n){
        elapsed+=dt;
        stones.step(dt,floor,touch);
        const auto& r=s->rock;
        const float d=std::hypot(r.p.x,r.p.y);
        if(d>=Game::FieldRadius-r.radius)assert(r.p.z>StandStones::WallHeight+r.radius);
        assert(r.p.z>=r.radius-.0001f);
    }
    assert(contacts==1&&s->landed&&!s->rock.awake&&s->rock.grounded);
    assert(s->rock.v.len()==0&&s->rock.spin.len()==0&&s->rock.angle>8);
    assert((result.land-s->rock.p).len()>.30f);
    result.stop=s->rock.p;result.spin=s->rock.angle;
    for(int i=0;i<hz;++i)stones.step(dt,floor,touch);
    assert(contacts==1&&(s->rock.p-result.stop).len()==0);
    stones.reset();assert(!stones.count());
    const auto* next=stones.cast(observer,73,ice);
    assert(next&&next->serial==2);
    return result;
}
}

int main(){
    StandStones s;
    assert(!s.cast({},82,0)&&!s.cast(dir(.78f)*72,82,0));
    assert(!s.cast({std::numeric_limits<float>::infinity(),0},23,0));
    int near=0;
    for(int i=0;i<AudienceSeats::Front;++i){
        s.reset();
        const V p=dir(AudienceSeats::angle(i))*116.f;
        const auto* item=s.cast(p,181+i,0);
        if(!item)continue;
        ++near;
        const auto& r=item->rock;
        assert(AudienceSeats::open(item->seat)&&r.radius>.05f&&r.radius<.07f);
        assert(std::hypot(item->aim.x,item->aim.y)<Game::FieldRadius-1);
        assert(std::abs(std::hypot(item->hand.x,item->hand.y)-(AudienceSeats::Rail-.31f))<.001f);
        assert((item->hand-p).len()<20.f);
        int floor=0;
        for(int n=0;n<75&&!item->landed;++n){
            s.step(1.f/30,{},[&](const auto&,V landing,float){
                ++floor;assert((landing-item->aim).len()<.095f);
            });
            if(std::hypot(r.p.x,r.p.y)>=Game::FieldRadius-r.radius)
                assert(r.p.z>StandStones::WallHeight+r.radius);
        }
        assert(floor==1);
    }
    assert(near>800);
    s.reset();
    for(int i=0;i<StandStones::Capacity;++i)assert(s.cast(dir(.25f)*114,500+i,0));
    assert(s.count()==StandStones::Capacity&&!s.cast(dir(.25f)*114,55,0));
    const auto base=throwOne(240,0,0);
    for(int hz:{30,60,120,144,240}){
        const auto dry=throwOne(hz,0,0),wet=throwOne(hz,1,0),ice=throwOne(hz,0,1);
        assert((dry.stop-base.stop).len()<.001f&&std::abs(dry.time-base.time)<1.1f/hz);
        assert((dry.stop-dry.land).len()>(wet.stop-wet.land).len());
        assert((ice.stop-ice.land).len()>(dry.stop-dry.land).len());
        std::printf("Stand %dHz %.3fs roll metres dry %.2f wet %.2f ice %.2f\n",hz,dry.time,
            (dry.stop-dry.land).len(),(wet.stop-wet.land).len(),(ice.stop-ice.land).len());
    }
    std::printf("Stand stones: %d seat bearings, real rail clearance, first bounce, spin, sleep and capacity passed\n",near);
}
