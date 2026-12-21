#include "../Source/BBAEBIUS/RivalRhythm.h"
#include <cassert>
#include <cstdio>
using namespace Sand;
namespace {
Game field(int n){
    Game g;
    g.field=g.playerView=g.extendedStory=true;g.level=n;g.series=Series::Story;
    g.round();g.a.p={};g.b.p={1.8f,0,0};
    g.a.face={1,0};g.b.face={-1,0};
    return g;
}
void beat(Game& g,float seconds,int zone=Arm,int move=Slash){
    auto& a=g.a;
    g.roundTime=seconds;
    ++a.swingSerial;a.target=zone;a.move=move;
    a.cut=zone==Arm?BladeLine::FromLeft:BladeLine::High;
    g.observeMelee(a,g.b,-1.f);
}
void tempo(){
    auto g=field(11);
    g.practice.random.seed=9;
    beat(g,2);
    assert(g.practice.predict<0);
    beat(g,3.12f);
    const auto prediction=g.practice.predict;
    assert(prediction>4.15f&&prediction<4.33f);
    g.learnCadence(g.a,Arm);
    assert(g.practice.chain==1&&g.practice.predict==prediction);
    // A guess is based on contact time. Changing uncommitted buttons can't
    // move that time or reveal a new guard zone to the defender.
    g.a.held=Heavy;g.a.charging=.75f;g.a.cut=BladeLine::High;
    g.roundTime=prediction-.24f;assert(!g.meetCadence(1.65f));
    g.roundTime=prediction-.12f;assert(!g.meetCadence(5.f));
    assert(g.meetCadence(1.65f)&&g.b.block&&g.b.guardZone==Arm&&!g.b.parry);
    g.roundTime=prediction-.04f;
    assert(g.meetCadence(1.69f)&&g.b.parry>0&&g.b.cool>0&&g.practice.predict<0);
    assert(!g.meetCadence(1.69f));
    // A late stroke leaves no automatic parry. A different line and move
    // start a fresh observation instead of matching the expected cycle.
    beat(g,4.24f);assert(g.practice.predict<0);
    beat(g,5.36f,Head,Thrust);
    assert(g.practice.chain==0&&g.practice.predict<0&&!g.practice.tempo);
    auto novice=field(1);
    beat(novice,2);beat(novice,3);
    assert(novice.practice.chain==1&&novice.practice.predict<0);
    beat(novice,4.58f);assert(novice.practice.chain==1);
    beat(novice,7.5f);assert(novice.practice.chain==0);
    auto mixed=field(10);
    beat(mixed,1);beat(mixed,2,Head);
    assert(!mixed.practice.chain&&mixed.practice.predict<0);
    for(int stop=0;stop<5;++stop){
        auto h=field(11);
        h.practice.predict=3.3f;h.roundTime=3.24f;
        if(stop==0)h.roundTime=3.5f;
        if(stop==1)h.b.rightArmLost=true;
        if(stop==2)h.b.breath=10;
        if(stop==3)h.a.mounted=true;
        if(stop==4)h.b.root=.1f;
        assert(!h.meetCadence(1.6f)&&h.practice.predict<0&&!h.b.parry);
    }
    for(int where=0;where<4;++where){
        auto h=field(where==3?7:11);
        if(where==0)h.series=Series::Infinite;
        if(where==1)h.extendedStory=false;
        if(where==2)h.scriptedOpponent=true;
        for(int i=0;i<6;++i)beat(h,2.f+i);
        if(where==0)assert(h.practice.chain>=2&&h.practice.predict>h.roundTime);
        else assert(!h.practice.chain&&h.practice.predict<0);
    }
}
void cuts(){
    for(int zone:{Arm,Leg})for(int mode:{0,1}){
        Dice dice{59311};
        int loss=0,opening=0,sides[2]={};
        for(int i=0;i<2000;++i){
            Fighter f;f.hp=f.maxHp=112;f.armor=.15f;
            const int side=i%2;
            for(int j=0;j<3&&f.hp>0;++j){
                const float q=dice.roll(),angle=dice.roll(),load=dice.roll();
                const float charge=mode?.54f+.46f*q:.03f+.27f*q;
                assert(f.receive(Slash,zone,.84f+.48f*load,charge,true,side,false,.29f+.71f*angle)>0);
                const auto& hit=f.touch(f.touchSerial);
                if(!hit.detached)continue;
                assert(int(hit.right)==side&&f.bleed>0);
                ++sides[side];++loss;opening+=j==0;break;
            }
        }
        assert(!opening);
        if(mode)assert(loss>=1350&&loss<=1880&&sides[0]>640&&sides[1]>640);
        else assert(!loss);
        std::printf("%s %s: L%d R%d of 2000, first %d\n",
            zone==Arm?"arm":"leg",mode?"committed":"light",sides[0],sides[1],opening);
    }
}
}
int main(){tempo();cuts();}
