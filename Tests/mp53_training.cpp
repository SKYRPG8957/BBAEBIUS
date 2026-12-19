#define BBAEBIUS_EDGE_TEST
#include "../Source/BBAEBIUS/EdgeRig.inl"
#include "../Source/BBAEBIUS/DirectionLive.h"
#include "../Source/BBAEBIUS/Training.h"
#include <cassert>
#include <cstdio>

using namespace Sand;
namespace {
using T=Training::Lesson;

// Synthetic socket and chest capsules only. The real MeasuredStrike,
// DirectionLive and Game path must accept contact for the final lesson.
struct Actor {};
struct Edge {
    bool crossing=false;
    MeasuredStrike path;
    bool Strike(Game&,Actor&,Actor&,Fighter& owner,Fighter& target,
                StrikePath::Action action,std::uint64_t tick,float dt,float ground,StrikePath::Hit& hit){
        MeasuredStrike::Pose pose;
        pose.motion=AttackMotion::pose(owner,0);
        pose.remaining=owner.swing;pose.ground=ground;
        const float x=owner.p.x+.45f,y=crossing?(.38f-owner.swing)*5.f:-.55f;
        const float z=ground+1.15f;
        pose.frame.hand={x,y,z};
        auto& rig=pose.frame.rig;
        rig.blade={{x+.115f,y,z},{x+1.14f,y,z},.033f};
        rig.body[rig.count++]={{{target.p.x,0,z-.16f},{target.p.x,0,z+.16f},.08f},8,Chest,false,false,false};
        return path.sample(action,tick,pose,dt,hit);
    }
};
struct LessonRun {
    Game g;
    Training tutorial;
    DirectionLive blade;
    Edge first,second;
    Actor hero,other;
    float dt;
    int hz;
    unsigned hits=0;
    explicit LessonRun(int rate,bool eyes=false):dt(1.f/rate),hz(rate){
        g.firstView=eyes;
        g.playerView=g.field=g.requestEntry=true;
        g.series=Series::Infinite;g.level=65;g.purse.gold=300;
        tutorial.begin(g);
        assert(g.firstView==eyes&&!g.entry.holding()&&!g.card.teams()&&!g.a.mounted);
        assert(tutorial.active&&tutorial.step==T::Walk&&g.phase==Fight&&g.scriptedOpponent);
        assert(g.distance()>=2.6f&&g.distance()<=2.7f);
    }
    void frame(int input=0,float dx=0,float dy=0,bool live=true){
        tutorial.before(g,input,dt);
        blade.input(g,input,dt,dx,dy,live);
        g.tick(dt,input);
        hits+=blade.sample(g,first,second,hero,other,dt)&1u;
        tutorial.after(g,dt);
        assert(g.phase==Fight&&g.a.hp>0&&g.b.hp>0&&!g.purse.gold&&!g.purse.paidBout&&!g.wins());
        assert(tutorial.success>=0&&tutorial.success<=.60001f);
        assert(g.scriptedOpponent&&!g.b.mounted);
    }
    void advance(T next){
        assert(tutorial.success>0);
        for(int i=0;i<2*hz&&tutorial.success>0;++i)frame();
        assert(tutorial.step==next&&tutorial.success==0&&!tutorial.misses);
    }
    void walk(int key){
        for(int i=0;i<3*hz&&!tutorial.success;++i)frame(key);
        assert(tutorial.walked==Training::Approach);
        advance(T::Right);
    }
    void strike(float dx,float dy,int input=Light,bool live=true){
        frame(input,dx,dy,live);
        assert(g.a.held&&!tutorial.success);
        frame(0,0,0,live);
    }
    void direction(float dx,float dy,T next){
        const auto expected=Training::desired(tutorial.step);
        assert(DirectionInput::stroke(dx,dy)==expected);
        first.crossing=true;
        const auto prior=hits;
        strike(dx,dy);
        assert(g.a.swing>0&&g.a.cut==expected);
        for(int i=0;i<2*hz&&!tutorial.success;++i)frame();
        assert(tutorial.success&&hits==prior+1&&g.b.touch(g.b.touchSerial).straw);
        first.crossing=false;
        advance(next);
    }
    void miss(){
        for(int i=0;i<hz*4&&!tutorial.misses;++i)frame();
        assert(tutorial.misses==1&&!tutorial.success);
    }
    void all(){
        frame(Light|Heavy|Guard|Dodge|Ride);
        assert(!g.a.swingSerial&&!g.a.held&&!g.a.dodge&&!tutorial.walked);
        walk(Forward);
        strike(-24,0); // valid swipe in the wrong direction
        assert(!tutorial.success&&tutorial.misses==1&&tutorial.step==T::Right);
        for(int i=0;i<hz;++i)frame();
        strike(22,0,Heavy);
        assert(!tutorial.success&&tutorial.misses==2&&g.a.cut==BladeLine::Point);
        for(int i=0;i<hz;++i)frame();
        direction(24,0,T::Left);
        direction(-24,0,T::High);
        direction(0,-24,T::Diagonal);
        direction(24,-24,T::Reverse);
        direction(-24,-24,T::Block);
        // Missing the crossbar’s first hit keeps us in the same drill.
        miss();
        assert(tutorial.step==T::Block);
        for(int i=0;i<4*hz&&!tutorial.success;++i)frame(Guard);
        assert(g.blocks&1);
        advance(T::Escape);
        frame(Dodge); // too early
        miss();
        assert(tutorial.step==T::Escape);
        bool dodged=false;
        for(int i=0;i<4*hz&&!tutorial.success;++i){
            const bool evade=!dodged&&g.b.swing>.38f&&g.b.swing<=.56f;
            frame(evade?Dodge|Sand::Left:0);
            dodged|=evade;
        }
        assert(dodged&&g.a.evading()&&!g.a.touchSerial);
        advance(T::Spar);
        assert(hits==5);hits=0;
        strike(25,0); // no contact at all
        miss();
        assert(tutorial.step==T::Spar&&!hits);
        for(int i=0;i<2*hz;++i)frame();
        strike(25,0,Light,false);
        for(int i=0;i<hz;++i)frame(0,0,0,false);
        assert(tutorial.step==T::Spar&&!hits&&tutorial.misses==2);
        for(int i=0;i<hz;++i)frame();
        first.crossing=true;
        strike(25,0);
        for(int i=0;i<2*hz&&!tutorial.success;++i)frame();
        assert(hits==1&&g.hits==1&&g.b.hp<g.b.maxHp&&g.b.touch(g.b.touchSerial).measured.valid());
        assert(g.b.touch(g.b.touchSerial).straw&&g.b.bleed==0&&!g.b.severed&&!g.b.headLost&&g.a.hp==g.a.maxHp);
        advance(T::Complete);
        for(int i=0;i<hz;++i)frame(Light|Dodge|ContinueRun|Restart);
        assert(tutorial.active&&tutorial.step==T::Complete&&hits==1);
    }
};
void recovery(){
    LessonRun s(60);
    s.g.a.root=2;s.frame(Forward);
    assert(!s.g.a.root&&s.tutorial.misses==1);
    s.g.a.finish(Condition::Incapacitated);s.frame();
    assert(s.tutorial.misses==2);
    s.g.b.finish(Condition::Incapacitated);s.frame();
    assert(s.tutorial.misses==3);
    s.g.a.stun=3;s.frame();
    assert(s.tutorial.misses==4);
    s.walk(Forward);
    s.tutorial.active=false;
    int untouched=Heavy|Guard;
    s.tutorial.before(s.g,untouched,.02f);
    assert(untouched==(Heavy|Guard));
}
}

int main(){
    recovery();
    for(int key:{Back,Sand::Right,Sand::Left}){
        LessonRun run(60);
        for(int i=0;i<42;++i)run.frame(key);
        assert(run.tutorial.step==T::Walk&&!run.tutorial.success&&run.tutorial.walked<.15f);
        if(key==Back)run.walk(Forward);
    }
    for(int rate:{10,30,60,120,240})for(bool first:{false,true}){
        LessonRun run(rate,first);run.all();
        std::printf("%d Hz first=%d: movement, 5 strokes, real bash block/dodge, synthetic measured contact, no payout OK\n",rate,int(first));
    }
}
