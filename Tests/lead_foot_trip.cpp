#include "../Source/BBAEBIUS/FootTrip.h"
#include <cassert>
#include <cstdio>
#include <limits>
#include <utility>

using namespace Sand;
using Falls=FootTrip;
using Verdict=Falls::Reaction;

static Falls::Pose pose(V origin,int step=0,V line={1,0,0}){
    Falls::Pose p;p.id=48;p.root=origin;
    const V side=line.right();
    p.balance=origin+Up*.99f+line*.085f;
    for(int i=0;i<2;++i){
        const V base=origin+side*(i?.117f:-.117f)+line*(i==step?.12f:-.18f);
        p.sole[i]={base-line*.019f+Up*.0435f,base+line*.1305f+Up*.039f,.045f};
        p.load[i]=i==step?.18f:.44f;
    }
    return p;
}
static Falls::Piece arm(float floor=0){
    return {17,{{0,-.22f,floor+.07f},{0,.22f,floor+.07f},.07f},floor,3.8f};
}
struct World {
    Falls trips;
    Falls::Frame view;
    Game g;
    int n=0;
    Falls::Event last;
    float time=-1;
    void frame(float dt){
        g.roundTime+=dt;
        auto accept=[&](const Falls::Event& e){
            ++n;last=e;time=g.roundTime-dt*(1-e.time);
            assert(Falls::valid(e.point)&&Falls::valid(e.momentum));
            assert(e.time>=0&&e.time<=1&&e.loss>=0&&e.loss<=1);
        };
        trips.step(g,view,dt,accept);
        const int count=n;
        trips.step(g,view,dt,accept);
        assert(n==count);
    }
};

static float pass(int hz,bool hero,bool self,int lead,bool deck,float pace,V axis,Verdict want){
    World w;
    auto& g=w.g;
    const float dt=1.f/hz,z=deck?DeckZ:0;
    if(deck)g.card.venue=Venue::Bridge;
    auto& f=hero?g.a:g.b;
    auto& donor=self?f:hero?g.b:g.a;
    donor.severed=true;
    const int actor=Falls::actor(g,f),id=Falls::actor(g,donor)*Falls::Parts+Falls::ShieldArm;
    auto chunk=arm(z);
    chunk.axis.a=axis.right()*(-.22f)+Up*(z+.07f);
    chunk.axis.b=axis.right()*.22f+Up*(z+.07f);
    w.view.pieces[id]=chunk;
    f.speed=pace;f.face=axis;f.stride=axis;
    f.swing=.34f;f.edgeClosed=false;f.held=Light;f.charging=.27f;
    g.pendingAttack=Heavy;g.bufferTime=.16f;
    const float health=f.hp;
    unsigned seed=g.rng.seed;
    for(int j=0;j<3*hz&&!w.n;++j){
        f.p=axis*(-1.32f+j*pace*dt)+Up*z;
        w.view.poses[actor]=pose(f.p,lead,axis);
        w.frame(dt);
    }
    assert(w.n==1&&w.last.foot==lead&&w.last.walker==actor&&w.last.part==id);
    assert(w.last.reaction==want&&dot(w.last.momentum,axis)>0&&w.last.momentum.len()<=10.08f);
    assert(f.hp==health&&f.touchSerial==0&&!g.contacts&&!g.hits&&g.rng.seed==seed);
    assert(f.severed==self&&!f.bleed&&f.trauma.ending==Condition::Active);
    if(want==Verdict::Brush){
        assert(!f.stun&&f.swing>0&&g.pendingAttack==Heavy&&f.held==Light);
        assert(w.trips.legs[actor].catchStep.sideVelocity*(lead?1.f:-1.f)>0);
    }else{
        assert(f.edgeClosed&&!f.swing&&!f.held&&!f.charging&&!f.parry&&!f.block);
        assert(hero?(!g.pendingAttack&&!g.bufferTime):(g.pendingAttack==Heavy));
        assert((want==Verdict::Fall)==f.trauma.falling());
        if(want==Verdict::Fall){
            assert(f.knock&&f.trauma.sequence==1&&dot(f.trauma.impulse,axis)>0&&f.push.z==0);
        }else assert(f.stun>0&&f.slow>0&&!f.knock);
        float low=0;
        for(int i=0;i<4*hz;++i){
            f.decay(dt);
            low=fmaxf(low,f.trauma.low);
            w.frame(dt);
        }
        assert(w.n==1&&!f.knock&&!f.trauma.falling()&&f.trauma.low==0&&f.freeToAct());
        assert(want==Verdict::Fall?low>.99f:low==0);
        assert(f.hp==health&&f.severed==self);
    }
    return w.time-dt;
}
static void excluded(int hz,int why){
    World w;
    w.g.b.severed=true;
    auto& f=w.g.a;
    auto& body=w.view.pieces[Falls::Parts];
    body=arm();
    for(int i=0;i<hz;++i){
        f.p={-1.52f+5.f*i/hz,0,0};
        auto& p=w.view.poses[0];
        p=pose(f.p);
        switch(why){
            case 0:f.hp=0;break;
            case 1:f.mounted=true;break;
            case 2:f.legLost=true;break;
            case 3:f.ankle=true;f.rightFoot=true;break;
            case 4:f.bothLegsLost=true;break;
            case 5:f.hop=.1f;break;
            case 6:f.dodge=.3f;break;
            case 7:f.knock=.25f;break;
            case 8:body.bottom=.065f;break;
            case 9:body.id=0;break;
            case 10:body.axis.a.x=std::numeric_limits<float>::quiet_NaN();break;
            case 11:p.load[1]=std::numeric_limits<float>::infinity();break;
            case 12:w.g.phase=Reward;break;
            case 13:w.g.b.severed=false;break;
            case 14:body.mass=0;break;
            case 15:for(auto& sole:p.sole){sole.a.z+=.26f;sole.b.z+=.26f;}break;
            case 16:p.id=0;break;
            case 17:body.id+=1;break;
            case 18:body.axis.a.y+=1;body.axis.b.y+=1;break;
            case 19:w.g.card.venue=Venue::Bridge;break;
            case 20:p.root.x=i&1?-.45f:.46f;break;
            case 21:f.p={-.1f,0,0};p.root=f.p;p.balance.x=f.p.x;break;
            case 22:f.trauma.ending=Condition::Immediate;break;
            case 23:body.axis.a.x=body.axis.b.x=f.p.x+.40f;break;
            case 24:p.id+=unsigned(i);break;
            case 25:w.g.boutId+=1;break;
            case 26:p.sole[0].a.x=p.sole[0].b.x=100;break;
        }
        w.frame(1.f/hz);
    }
    assert(!w.n&&!f.trauma.sequence);
}
static void slots(int hz){
    World w;
    w.g.card.venue=Venue::Teams;w.g.card.rank=3;w.g.card.school=School::Retiarius;
    w.g.prepareCard();
    auto& pair=w.g.lanes[2];
    int owner=Falls::actor(w.g,pair.rival);
    int target=Falls::actor(w.g,pair.ally);
    pair.rival.severed=true;
    w.view.pieces[owner*Falls::Parts]=arm();
    for(int i=0;i<hz/2;++i){
        if(i==hz/8)w.g.swapFocus(pair);
        w.view.poses[target]=pose({-1.65f+5.4f*i/hz,0,0});
        w.frame(1.f/hz);
    }
    assert(w.n==1&&w.last.walker==target&&w.last.part==owner*Falls::Parts);
    assert(pair.ally.knock&&!pair.rival.knock&&!w.g.a.knock&&!w.g.b.knock);
    w.g.restart();w.frame(1.f/hz);
    assert(!w.trips.objects[owner*Falls::Parts].before.id&&!w.g.a.knock&&!w.g.b.knock);
}
static void latch(){
    World w;
    w.g.a.severed=true;w.view.pieces[0]=arm();
    for(int i=0;i<420;++i){
        // Stop in contact, then small animation shifts. No repeated kick.
        float x=-.58f+fminf(.26f,i*.012f);
        if(i>23)x+=.012f*sinf(float(i)*.9f);
        w.view.poses[0]=pose({x,0,0});
        w.frame(1.f/60);
    }
    assert(w.n==1);
    for(int i=0;i<=52;++i){
        w.view.poses[0]=pose({-.32f-.012f*(26-std::abs(i-26)),0,0});
        w.frame(1.f/60);
    }
    assert(w.n==2);
    w.trips.step(w.g,w.view,0,[](const auto&){assert(false);});
    assert(!w.trips.objects[0].before.id);
    w.trips.step(w.g,w.view,1,[](const auto&){assert(false);});
    assert(!w.trips.objects[0].before.id);
}
int main(){
    int cases=0;
    float first=9,last=0;
    for(int hz:{30,60,120}){
        for(bool hero:{false,true})for(bool self:{false,true})for(int foot:{0,1})
            for(bool deck:{false,true})for(V heading:{V{1,0},V{0,-1},V{-1,0}}){
                pass(hz,hero,self,foot,deck,1.28f,heading,Verdict::Brush);
                pass(hz,hero,self,foot,deck,2.95f,heading,Verdict::Stumble);
                const auto at=pass(hz,hero,self,foot,deck,5.6f,heading,Verdict::Fall);
                first=fminf(first,at);last=fmaxf(last,at);
                cases+=3;
            }
        for(int test=0;test<27;++test)excluded(hz,test);
        slots(hz);
    }
    latch();
    assert(last-first<.0003f);
    std::printf("FootTrip: %d crossings, 81 exclusions, swaps, recovery, restart. Run contact %.6f to %.6f s\n",
                cases,first,last);
}
