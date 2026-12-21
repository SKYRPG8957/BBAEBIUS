#include "../Source/BBAEBIUS/Duel.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
using namespace Sand;

namespace {
Game setup(int bout,unsigned seed){
    Game g;
    g.field=g.extendedStory=g.playerView=g.traceMelee=true;
    g.series=bout<0?Series::Story:Series::Infinite;g.level=bout<0?3:bout;
    g.difficulty=bout==-1?StoryDifficulty::Hard:StoryDifficulty::Normal;
    g.climate.forced=Climate::Clear;g.round();g.roundTime=3;g.handOver=g.think=0;
    g.card.venue=Venue::Arena;g.a.mounted=g.b.mounted=false;g.entry={};
    g.a.p={};g.b.p={1.78f,0,0};g.a.face={1,0,0};g.b.face={-1,0,0};
    g.b.school=School::Murmillo;g.b.weapon=0;
    g.resetNerve();g.practice.random.seed=2246822519u*seed+12447;
    return g;
}
struct Counts {int covered=0,duck=0,evade=0,answer=0;float delay=0;};
constexpr int Runs=128;
Counts measure(int bout,int hz){
    const float dt=1.f/hz;
    Counts count;
    for(int i=0;i<Runs;++i){
        auto g=setup(bout,i);
        auto& a=g.a;auto& b=g.b;
        // An upper presentation changes to a sweep early enough to read.
        // Use the same weapon, range, time and stamina in every group.
        float time=0;
        bool low=false,duck=false,evade=false;
        while(time<.66f){
            time+=dt;g.roundTime+=dt;b.decay(dt);g.think-=dt;
            a.held=Light;a.charging=cap(1.4f*time);
            a.cut=time<.24f?BladeLine::High:BladeLine::LowRight;
            a.chamber=cap((time<.24f?time:time-.24f)/.15f);
            g.rivalReply(dt,g.distance());
            g.setGuardHeight(dt);
            low|=b.block&&b.guardZone==Leg;
            duck|=b.block&&b.guardZone==Leg&&b.posture.pose.duck>.25f;
            evade|=b.dodge>0&&dot(b.face,b.dashDir)<-.42f;
        }
        count.covered+=low;count.duck+=duck;
        a.start(Slash,a.charging,false,BladeLine::LowRight);
        g.rivalReply(dt,g.distance());
        count.delay+=g.practice.readAt-g.roundTime;
        while(a.swing>.38f){
            g.roundTime+=dt;a.swing-=dt;g.think-=dt;b.decay(dt);
            g.rivalReply(dt,g.distance());
            evade|=b.dodge>0&&dot(b.face,b.dashDir)<-.42f;
        }
        count.evade+=evade;
        count.answer+=b.dodge>.08f||(b.block&&b.guardZone==Leg);
    }
    std::printf("bout %d hz %d of %d: read %d crouch %d backstep %d guarded/evading at contact %d reaction %.4fs\n",
        bout,hz,Runs,count.covered,count.duck,count.evade,count.answer,count.delay/Runs);
    count.delay/=Runs;
    return count;
}
}
int main(){
    for(int hz:{30,60,120}){
        const auto normal=measure(-2,hz),hard=measure(-1,hz);
        assert(hard.duck>normal.duck&&hard.duck>=112&&hard.evade>0&&hard.answer>=115);
        float last=1;
        for(int n:{1,10,30,100,10000}){
            const auto c=measure(n,hz);
            assert(c.delay>0&&c.delay<last);last=c.delay;
            if(n>=30)assert(c.answer>=124);
        }
    }
    auto g=setup(-1,1);
    g.a.charging=.4f;g.a.chamber=1;g.a.cut=BladeLine::High;
    assert(g.rivalReply(.01f,g.distance()));
    g.a.cut=BladeLine::LowLeft;g.a.chamber=.01f;
    const unsigned seed=g.practice.random.seed;
    assert(!g.rivalReply(.01f,g.distance())&&g.b.guardZone!=Leg&&seed==g.practice.random.seed);
    g.a.chamber=1;g.roundTime+=.1f;
    assert(!g.rivalReply(.01f,g.distance())&&g.b.guardZone!=Leg);
    g.roundTime+=.09f;g.a.charging=.74f;
    assert(g.rivalReply(.01f,g.distance())&&g.b.block&&g.b.guardZone==Leg);
    for(int k=0;k<18;++k)g.setGuardHeight(.01f);
    assert(g.b.posture.pose.duck>.72f);
    g.a.interrupt();g.rivalReply(.01f,g.distance());g.b.block=false;
    for(int k=0;k<22;++k)g.setGuardHeight(.01f);
    assert(!g.practice.raised&&!g.b.posture.pose.duck);
    auto unarmed=setup(-1,7);
    unarmed.b.gear.shieldBroken=true;unarmed.resetNerve();
    unarmed.a.start(Slash,.87f,false,BladeLine::LowLeft);
    unarmed.rivalReply(.01f,unarmed.distance());
    unarmed.practice.roll=0;unarmed.roundTime+=.2f;unarmed.a.swing=.50f;
    assert(unarmed.rivalReply(.01f,unarmed.distance())&&unarmed.b.dodge>0);
    assert(dot(unarmed.b.dashDir,unarmed.b.face)<-.75f&&!unarmed.b.block);
    auto novice=setup(1,1),champ=setup(200,1);
    champ.a.bareHead=true;
    assert(champ.exploitOpening(Slash,Chest,.18f)==Head&&novice.exploitOpening(Slash,Chest,.18f)==Chest);
    assert(champ.endlessSchool()>.92f&&novice.endlessSchool()==0);
    champ.b.block=false;champ.a.block=true;champ.a.guardZone=Leg;
    assert(champ.exploitOpening(Thrust,Chest,.11f)==Head);
    champ.a.guardZone=Head;assert(champ.exploitOpening(Thrust,Chest,.11f)==Leg);
    champ.b.legLost=true;champ.b.block=true;champ.b.guardZone=Leg;champ.setGuardHeight(.11f);
    assert(!champ.b.posture.pose.duck);
}
