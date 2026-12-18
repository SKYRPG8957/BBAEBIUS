#include "../Source/BBAEBIUS/FootTrip.h"
#include <cassert>
#include <cstdio>

// Real field movement, damage, gait clock, fall, recovery and the live
// sensor. Only the boot and rigid body locations come from a fixture.
namespace {
using namespace Sand;
using Solver=FootTrip;

void prepare(Game& g,bool deck){
    g.field=g.playerView=true;
    g.series=deck?Series::Story:Series::Classic;
    g.level=deck?8:1;
    g.requestEntry=false;
    g.climate.forced=Climate::Clear;
    g.round();g.think=99;
    assert(g.card.bridge()==deck);
    g.a.mounted=g.b.mounted=false;
    g.a.p={-4.2f,0,deck?DeckZ:0};g.b.p={8,0,g.a.p.z};g.b.root=99;
    g.a.face={1,0,0};g.b.face={-1,0,0};g.yaw=0;
    g.a.push=g.a.face;
    g.a.receive(Slash,Arm,1,1,false);
    g.a.receive(Slash,Arm,1,1,false);
    g.detach(g.a,{.94f,0,0});
    assert(g.a.severed&&g.a.bleed>0&&g.a.hp>0);
}

Solver::Pose boots(const Fighter& f,int foot){
    Solver::Pose out{};
    if(f.sliding())return out;
    out.id=38;out.root=f.p;
    out.balance=f.p+Up*.99f+V{.085f,0,0};
    for(int i=0;i<2;++i){
        const V b=f.p+V{i==foot?.12f:-.18f,i?.117f:-.117f,0};
        out.sole[i]={b+V{-.019f,0,.0435f},b+V{.1305f,0,.039f},.045f};
        out.load[i]=i==foot?.18f:.44f;
    }
    return out;
}
float play(int hz,bool deck,bool obstruct,int foot){
    Game g;prepare(g,deck);
    const float dt=1.f/hz,z=g.a.p.z,initial=g.a.hp;
    const unsigned serial=g.a.touchSerial;
    Solver sensor;Solver::Frame view;
    const float y=obstruct?0:1.1f;
    view.pieces[0]={127,{{0,y-.22f,z+.07f},{0,y+.22f,z+.07f},.07f},z,3.8f};
    int events=0;
    bool down=false,recovered=false;
    float first=-1;
    for(int i=0;i<4*hz;++i){
        g.tick(dt,i<hz*1.3f?Forward:0);
        auto& f=g.a;
        assert(f.hp>0&&g.phase==Fight&&f.severed&&f.bleed>0);
        assert(!f.sliding()&&fabsf(f.p.z-z)<.0001f);
        view.poses[0]=boots(f,foot);
        const float hp=f.hp,bleed=f.bleed;
        const auto sequence=f.trauma.sequence;
        sensor.step(g,view,dt,[&](const Solver::Event& e){
            ++events;
            first=g.roundTime-dt*(1-e.time);
            assert(e.reaction==Solver::Reaction::Fall&&e.foot==foot&&e.walker==0&&e.part==0);
            assert(e.momentum.x>0&&f.trauma.sequence==sequence+1);
            assert(f.knock>0&&f.trauma.falling()&&!f.freeToAct());
        });
        assert(f.hp==hp&&f.bleed==bleed&&f.touchSerial==serial);
        assert(!g.hits&&!g.contacts&&events<=1);
        if(events){
            down|=f.trauma.low>.80f;
            recovered|=down&&!f.knock&&!f.trauma.falling()&&f.freeToAct();
        }
    }
    assert(g.a.hp<initial&&events==int(obstruct));
    assert(obstruct?(down&&recovered):(!down&&!recovered&&g.a.p.x>0));
    if(obstruct){
        g.tick(dt,Light);
        assert(g.a.held||g.a.swing);
        assert(!g.a.canBlock());
    }
    return first;
}
}
int main(){
    float low=99,high=0;
    for(int hz:{30,60,120})for(bool deck:{false,true})for(int foot:{0,1}){
        assert(play(hz,deck,false,foot)<0);
        const float t=play(hz,deck,true,foot);
        assert(t>.4f&&t<1.3f);
        low=fminf(low,t);high=fmaxf(high,t);
    }
    assert(high-low<.025f);
    std::printf("FootTripLive: 12 falls and recoveries, 12 clear runs. Contact %.5f to %.5f s\n",low,high);
}
