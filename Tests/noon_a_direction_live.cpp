#define BBAEBIUS_GRIP_TEST
#include "../Source/BBAEBIUS/Armory.inl"
#define BBAEBIUS_EDGE_TEST
#include "../Source/BBAEBIUS/EdgeRig.inl"
#include "../Source/BBAEBIUS/DirectionLive.h"
#include <cassert>
#include <cstdio>

using namespace Sand;
namespace {
struct Actor {float offset=0;bool shield=false;};
struct Edge {
    MeasuredStrike live;
    int samples=0;
    bool Strike(Game& g,Actor& cast,Actor& target,Fighter& owner,Fighter& victim,StrikePath::Action action,
                std::uint64_t tick,float dt,float ground,StrikePath::Hit& hit){
        ++samples;
        MeasuredStrike::Pose p;
        p.motion=AttackMotion::pose(owner,0);
        p.remaining=owner.swing;p.ground=ground;
        const float z=ground+1,y=cast.offset;
        p.frame.hand={0,y,z};
        auto& rig=p.frame.rig;
        rig.blade={{.115f,y,z},{1.14f,y,z},.033f};
        if(target.shield){
            rig.body[rig.count++]={{{.8f,-.10f,z},{.8f,-.10f,z},.055f},-2,Arm,false,false,true};
            action.guarding=g.fallGuard(victim);
            action.parry=action.guarding&&victim.parry>0;
        }
        rig.body[rig.count++]={{{.8f,0,z},{.8f,0,z},.06f},8,Arm,true,false,false};
        return live.sample(action,tick,p,dt,hit);
    }
};
struct Scene {
    Game game;
    DirectionLive view;
    Edge a,b;
    Actor hero{-.33f},other{-.21f};
    Scene(){
        game.playerView=game.field=true;game.restart();
        game.a.p={};game.b.p={1.3f,0};game.think=40;
        int keys=0;
        view.input(game,keys,.01f,0,0,true);
    }
    void arm(Fighter& f,Fighter& t){
        f.start(Slash,.44f,false,BladeLine::FromLeft);
        f.swing=.45f;
        game.strike(f,t,.01f);
    }
    unsigned sweep(){return view.sample(game,a,b,hero,other,.08f);}
    void advance(){
        game.strike(game.a,game.b,.08f);
        game.strike(game.b,game.a,.08f);
        hero.offset+=.4f;other.offset+=.4f;
    }
};
}

int main(){
    for(int test=0;test<6;++test){
        Scene q;
        auto& g=q.game;
        q.arm(g.a,g.b);
        if(test==1||test==2){g.b.block=q.other.shield=true;g.b.parry=test==2?.12f:0.f;}
        if(test==3){q.arm(g.b,g.a);g.a.hp=1;}
        assert(q.sweep()==0);
        q.advance();
        if(test==4)q.view.cancel();
        if(test==5)g.b.slot=1;
        const unsigned result=q.sweep();
        if(test<3){
            assert(result==1&&g.a.edgeClosed);
            assert(g.hits==(test==0));
            if(test==0)assert(g.b.lastZone==Arm&&g.b.lastSide==1);
            else assert(g.blocks==2&&bool(g.a.stun)==(test==2));
            int buttons=0;q.view.input(g,buttons,.04f,0,0,true);
            if(test!=2)assert(q.view.kick(g,g.a)>0);
            assert(q.view.shift(g).len()>0&&q.view.shift(g).len()<=.015f);
        }else if(test==3){
            // Both blades crossed in one pose. The earlier lethal contact
            // must cancel the later attack, even if sampled second.
            assert(result==2&&!g.a.hp&&g.b.hp==g.b.maxHp);
        }else assert(result==0&&!g.hits);
        assert(q.sweep()==0);
    }
    Scene q;auto& g=q.game;
    int keys=Focus|Aim|TurnRight;
    assert(q.view.input(g,keys,.01f,26.f,0,true)&&!keys);
    assert(g.requestedCut==BladeLine::FromRight);
    keys=0;
    assert(!q.view.input(g,keys,.01f,0,0,true)&&!keys&&g.requestedCut==BladeLine::Free);
    keys=Focus;
    assert(q.view.input(g,keys,.01f,0,0,true)&&keys==0);
    assert(!q.view.input(g,keys,.01f,0,0,true)&&keys==Focus);
    g.firstView=true;keys=Light;
    assert(q.view.input(g,keys,.01f,-26.f,0,true));
    g.tick(.01f,keys);assert(g.a.cut==BladeLine::FromRight);
    assert(q.view.input(g,keys,.01f,26.f,-30.f,true));
    g.tick(.01f,keys);assert(g.a.cut==BladeLine::High);
    g.phase=Reward;keys=Aim;
    assert(!q.view.input(g,keys,.01f,.08f,0,true)&&keys==Aim);
    std::puts("A live: C09a, C03, C04, C07, chamber, guard, chronological lethal hit, history break passed");
}
