// The rig below is a controlled mechanical sweep, not captured character
// motion. It uses C09a, all nine real guard strips and the actual stress law.
// The game check itself never substitutes these poses or fake render data.
#define BBAEBIUS_EDGE_TEST
#include "../Source/BBAEBIUS/EdgeRig.inl"
#undef BBAEBIUS_EDGE_TEST
#include "../Source/BBAEBIUS/DirectionLive.h"
#include "../Source/BBAEBIUS/CameraTuning.h"
namespace Sand {
#include "../Source/BBAEBIUS/GearStress.h"
#include "../Source/BBAEBIUS/WeaponRemnant.h"
}
// The Unreal forward utility also exists in global scope.
template<class T> T&& Forward(T&&);
#define BBAEBIUS_FRACTURE_SCENARIO_ONLY
#include "../Source/BBAEBIUS/FractureCheck.inl"
#undef BBAEBIUS_FRACTURE_SCENARIO_ONLY
#include <cassert>
#include <cstdio>
#include <initializer_list>

namespace {
using namespace Sand;
using S=FFractureScenario;
using G=GearStress;
constexpr float Hz60=1.f/60;
struct Rig {
    G tool,board;
    G::Input at{};
    G::Result response{};
    StrikePath::Hit hit{};
    const G::Frame shield{{0,0,1.4f},{1,0,0},{0,0,1},{0,-1,0}};
    bool collide(Game& g,bool sword,unsigned serial,int hz,bool body=false,bool distant=false,bool full=false){
        const float dt=1.f/hz;
        auto owner=g.a;
        owner.face={1,0};owner.start(sword?Slash:Swing,.51f,false,BladeLine::FromRight);
        MeasuredStrike trace;
        StrikePath::Action a;
        a.bout=g.boutId;a.owner=1;a.victim=2+g.b.slot;a.swing=serial;
        a.active=true;a.guarding=!body;a.power=.51f;
        auto world=[&](V v){return shield.origin+shield.x*v.x+shield.y*v.y+shield.z*v.z;};
        const float spin=sword?19.f:15.f;
        const float side=sword?.313f:.12f;
        const V hand=world({body?-.32f:sword?-1.08f:-.88f,side,sword?.135f:.26f});
        int count=0;
        for(int k=0;k<=hz/8;++k){
            const float t=k*dt;
            const float yaw=(t-.056f)*spin;
            V axis{cosf(yaw),sinf(yaw),0};
            MeasuredStrike::Pose p;
            owner.swing=p.remaining=.47f-t;p.motion=AttackMotion::pose(owner,0);
            p.frame.hand=hand;
            auto& r=p.frame.rig;
            FallingBlade::weapon(r,School::Open,!sword);
            if(body&&sword&&!full)assert(WeaponRemnant::trim(r,School::Open,false,true));
            r.blade={hand+axis*r.blade.a.z,hand+axis*r.blade.b.z,r.blade.radius};
            if(body){
                const V q=(!sword||distant)?hand+V{.83f,0,0}:world({0,side,.135f});
                r.body[r.count++]={{q,q,.067f},3,Chest,false,false,false};
            }else for(int i=0;i<9;++i){
                auto strip=FallingBlade::guard(School::Open,i);
                strip.a=world(strip.a);strip.b=world(strip.b);
                r.body[r.count++]={strip,-2-i,Arm,false,false,true};
            }
            StrikePath::Hit h;
            if(!trace.sample(a,k+1,p,dt,h))continue;
            ++count;hit=h;
            if(body){assert(!h.touch.shield);continue;}
            const float moment=(t-dt+h.seconds-.056f)*spin;
            const V z{cosf(moment),sinf(moment),0};
            at=G::measured(h,shield,hand,hand+z*(sword?1.14f:.95f),Up,
                  sword?G::Weapon::Sword:G::Weapon::Mace,School::Open,11,22);
            response=tool.strike(board,at);
            assert(!tool.strike(board,at).accepted);
        }
        assert(count<=1);
        return count==1;
    }
    void init(const Game& g){
        tool.equip(g.boutId,1,11,12);
        board.equip(g.boutId,2+g.b.slot,21,22);
    }
};
void sweep(bool sword,int hz){
    Game g;S s;s.Begin(g,sword);
    Rig rig;rig.init(g);
    int contacts=0;
    while(!rig.tool.weaponBroken&&!rig.board.shieldBroken&&contacts<20){
        ++contacts;
        assert(rig.collide(g,sword,contacts,hz));
        assert(rig.response.accepted&&rig.response.local.closing>0);
        assert(fabsf(S::Incidence(rig.response)-rig.hit.angle*57.29577951f)<.08f);
    }
    std::printf("calibrated %s %d Hz %d hits closing %.2f angle %.2f side %.4f weapon %.4f board %.4f\n",
        sword?"rim":"wood",hz,contacts,rig.response.local.closing,S::Incidence(rig.response),
        rig.response.sideLoad,rig.tool.weaponWear,rig.board.shieldWear);
    std::fflush(stdout);
    assert(contacts>=2&&contacts<16);
    assert(rig.tool.weaponBroken==sword&&rig.board.shieldBroken!=sword);
    assert(rig.collide(g,sword,contacts+1,hz,true));
}
void noContact(bool sword,int seed,bool first){
    S s;Game g;s.Begin(g,sword,seed,first);
    Rig rig;rig.init(g);
    DirectionLive blade;CameraTuning tune;
    int launched=0;
    for(int i=0;!s.Complete()&&i<S::MaxTicks+1;++i){
        int keys=s.Keys(g);
        if(keys&(Light|Heavy))assert(bool(keys&Focus)!=first);
        const auto delta=tune.look(s.mouse.x*34,s.mouse.y*34,(keys&Focus)!=0);
        blade.input(g,keys,Hz60,delta.yaw,-delta.pitch,true);
        g.tick(Hz60,keys);
        if(g.a.swingSerial>unsigned(launched)){
            ++launched;
            assert(g.a.cut==s.line&&g.traceMelee&&g.a.edgeDriven);
            assert(g.b.block&&g.a.move==(sword?Slash:Swing));
        }
        s.Read(g,rig.tool,rig.board,{});
    }
    assert(launched>=5&&s.Complete()&&!s.Passed()&&!s.breakAt&&!s.guardHits&&!s.errors);
    assert(g.b.hp==g.b.maxHp&&!g.b.touchSerial&&!rig.tool.weaponWear&&!rig.board.shieldWear);
}
// Optional on a standalone geometry checkout. An integrated Game must reject
// the broken shield in Fighter::canBlock, without an extra flag in this test.
template<class T>auto install(T& f,const G& actual,int)->decltype(f.gear=actual,bool()){
    f.gear=actual;return true;
}
template<class T>bool install(T&,const G&,long){return false;}
void calibratedSequence(bool sword,bool first){
    S s;Game g;s.Begin(g,sword,2,first);
    Rig rig;rig.init(g);
    const bool integrated=install(g.b,rig.board,0);
    install(g.a,rig.tool,0);
    DirectionLive blade;CameraTuning tune;
    unsigned serial=0;
    for(int i=0;!s.Complete()&&i<=S::MaxTicks+S::After;++i){
        int keys=s.Keys(g);
        if(keys&(Light|Heavy))assert(bool(keys&Focus)!=first);
        const auto delta=tune.look(s.mouse.x*34,s.mouse.y*34,(keys&Focus)!=0);
        blade.input(g,keys,Hz60,delta.yaw,-delta.pitch,true);
        g.tick(Hz60,keys);
        if(g.a.swing&&g.a.swing<=.38f&&g.a.swingSerial>serial){
            serial=g.a.swingSerial;
            const bool body=s.breakAt!=0;
            if(body&&sword&&!s.missAt){
                // The same mechanically swept capsule reaches the stationary
                // target only with the former full length. Neither observation
                // is injected into gameplay, which must close the empty swing.
                assert(g.a.move==Thrust&&g.distance()>=1.66f);
                assert(rig.collide(g,true,serial,60,true,true,true));
                assert(!rig.collide(g,true,serial,60,true,true));
            }else{
                assert(rig.collide(g,sword,serial,60,body));
                const auto before=g.b.hp;
                // Mechanical fixture supplies only the swept contact. The actual
                // melee resolver owns guard loss, the injury ledger and damage.
                assert(g.measuredHit(g.a,g.b,g.boutId,serial,rig.hit.touch));
                if(body){
                    assert(g.b.hp<before);
                }else{
                    assert(g.b.hp==before&&rig.response.accepted);
                    install(g.a,rig.tool,0);install(g.b,rig.board,0);
                    if(rig.response.shieldBroke)g.b.block=false;
                    s.Watch(rig.at,rig.response);
                }
                assert(!g.measuredHit(g.a,g.b,g.boutId,serial,rig.hit.touch));
            }
        }
        S::Parts v;
        // These stand-ins exercise the verdict logic only. No claim of
        // rendered motion or physical settling is made in this native test.
        if(!s.breakAt){
            v.original=true;v.bend=rig.tool.weaponWear*1.8f;
        }else{
            v.count=v.visible=v.physical=sword?1:3;
            v.grip=sword;v.reach=sword?48:0;
            v.low=v.high=s.age-s.breakAt<32?73.f:.28f;
            v.fast=s.age-s.breakAt<32?212.f:0;
        }
        s.Read(g,rig.tool,rig.board,v);
        if(!integrated&&!sword&&s.breakAt){
            assert(!s.Passed()&&s.errors); // a live guard after a snap
            return;
        }
    }
    assert(s.Passed()&&s.followAt>s.breakAt&&s.landAt>s.shownAt&&s.guardHits>=2);
    if(sword){
        assert(s.missAt>s.breakAt&&s.followAt>s.missAt&&s.probeSwing<g.a.swingSerial);
        auto badProbe=s;badProbe.seen&=~S::FarMiss;assert(!badProbe.Passed());
    }
    auto copy=s;copy.seen&=~S::Follow;assert(!copy.Passed());
    copy=s;copy.seen&=~(sword?S::Deformed:S::Unarmed);assert(!copy.Passed());
    copy=s;copy.seen|=S::BlockedAgain;assert(!copy.Passed());
    copy=s;copy.shownAt=copy.breakAt+17;assert(!copy.Passed());
    copy=s;copy.settled=1;assert(!copy.Passed());
    copy=s;copy.Watch(s.sample,s.result);copy.Watch(s.sample,s.result);
    assert(copy.errors&&!copy.Passed());
    S::Parts bad;
    bad.original=bad.grip=true;bad.reach=114;
    bad.count=bad.physical=bad.visible=sword?1:3;
    bad.low=bad.high=-5;
    copy=s;copy.Read(g,rig.tool,rig.board,bad);assert(!copy.Passed());
    std::printf("calibrated verdict %s guard_hits=%d snap=%d later_hit=%d integrated=%d\n",
                sword?"blade":"shield",s.guardHits,s.breakAt,s.followAt,int(integrated));
}
}
int main(){
    for(bool sword:{false,true}){
        for(int hz:{30,60,90,120,144,240})sweep(sword,hz);
        for(bool first:{false,true}){
            for(int seed=0;seed<6;++seed)noContact(sword,seed,first);
            calibratedSequence(sword,first);
        }
    }
}
