#define BBAEBIUS_GRIP_TEST
#include "../Source/BBAEBIUS/Armory.inl"
#include "../Source/BBAEBIUS/ShieldHull.h"
#include "../Source/BBAEBIUS/RunSave.h"
#include <cassert>
#include <cstdio>

namespace {
using namespace Sand;
Game bout(int level=3){
    Game g;
    g.field=g.playerView=g.extendedStory=true;
    g.series=Series::Story;g.difficulty=StoryDifficulty::Hard;g.level=level;
    g.climate.forced=Climate::Clear;g.round();
    g.roundTime=4;g.think=0;
    g.a.p={};g.a.face={1,0,0};g.b.p={1.72f,0,0};g.b.face={-1,0,0};
    g.b.school=School::Thraex;g.resetNerve();
    return g;
}
void safety(){
    auto g=bout();
    const auto seed=g.practice.random.seed;
    g.pendingAttack=Heavy;g.prev=Light;g.requestedCut=BladeLine::High;
    assert(!g.rivalReply(.01f,g.distance()));
    assert(!g.practice.raised&&!g.b.dodge&&seed==g.practice.random.seed);
    g.a.charging=.52f;g.a.chamber=1;g.a.cut=BladeLine::Point;
    g.practice.random.seed=1;
    assert(g.rivalReply(.01f,g.distance())&&g.practice.raised);
    assert(g.practice.retreat>g.roundTime);
    V v{};assert(g.playDistance(v,g.distance())&&dot(v,g.b.face)<0);
    const auto after=g.practice.random.seed;
    assert(!g.rivalReply(.01f,g.distance())&&after==g.practice.random.seed);
    g.a.interrupt();g.rivalReply(.01f,g.distance());
    assert(!g.practice.raised&&!g.practice.counter);
    g.roundTime=g.practice.retreat+.1f;
    assert(g.playDistance(v,2.42f)&&dot(v,g.b.face)>0);
    g.b.school=School::Hoplomachus;g.roundTime+=1;
    assert(g.playDistance(v,1.83f)&&dot(v,g.b.face)<-1);
    assert(g.playDistance(v,3.06f)&&dot(v,g.b.face)>1);
    for(int mode=0;mode<13;++mode){
        auto q=bout();
        switch(mode){
        case 0:q.b.root=.4f;break;
        case 1:q.b.stun=.2f;break;
        case 2:q.b.legLost=true;break;
        case 3:q.b.breath=7;break;
        case 4:q.b.ankle=true;break;
        case 5:q.b.lung=1;break;
        case 6:q.b.locked=.4f;break;
        case 7:q.b.knock=.2f;break;
        case 8:q.b.trauma.limp=.9f;break;
        case 9:q.b.gear.weaponBroken=true;break;
        case 10:q.b.mounted=true;break;
        case 11:q.scriptedOpponent=true;break;
        case 12:q.difficulty=StoryDifficulty::Easy;break;
        }
        assert(!q.startWheel(q.distance()));
        if(mode<9)assert(!q.slipLine(true));
        assert(!q.b.swing&&!q.b.evading());
    }
    auto edge=bout();edge.b.p={edge.radius()-.5f,0,0};
    assert(!edge.slipLine(false)&&!edge.b.evading());
}
void response(){
    auto g=bout();
    g.a.start(Thrust,.63f,false,BladeLine::Point);g.a.swing=.62f;
    g.practice.roll=.12f;
    assert(g.evadeOrCatch(1.82f,false)&&!g.b.evading()&&!g.practice.replied);
    g.a.swing=.489f;g.practice.random.seed=1;
    assert(g.evadeOrCatch(1.82f,false)&&g.b.evading());
    assert(g.b.breath==86&&fabsf(dot(g.b.face,g.b.dashDir))<.2f);
    assert(!g.practice.counter&&!g.counterStep(1.81f));
    g.a.edgeClosed=true;
    g.observeMelee(g.a,g.b,-1,true);
    assert(g.practice.counter==g.a.swingSerial);
    assert(g.counterStep(1.83f)&&!g.b.swing);
    g.roundTime+=.55f;g.b.stopEvade();
    auto stale=g;stale.a.start(Thrust,.55f,false);
    assert(!stale.counterStep(1.83f)&&!stale.b.swing);
    auto injured=g;injured.observeMelee(injured.a,injured.b,.27f);
    assert(!injured.counterStep(1.83f)&&!injured.b.swing);
    auto distant=g;assert(!distant.counterStep(4.1f)&&!distant.b.swing);
    assert(g.counterStep(1.83f)&&g.b.swing&&g.b.wind>=.235f&&g.b.force==.60f);
    assert(!g.counterStep(1.83f)&&g.b.swingSerial==1);
    auto r=bout();
    assert(r.slipLine(false)&&dot(r.b.face,r.b.dashDir)<-.5f);
}
void train(int hz){
    const float dt=1.f/hz;
    auto g=bout();
    g.a.start(Thrust,.35f,false,BladeLine::Point);
    g.a.aimPoint(.53f);
    assert(!g.rivalReply(dt,g.distance()));
    const float delay=g.practice.readAt-g.roundTime;
    assert(delay>=.0699f&&!g.b.dodge&&!g.b.parry);
    // Leave a committed rival exposed. Neither a new input nor a fresh
    // camera angle may cancel the attack or skip the reaction time.
    auto busy=g;
    busy.b.start(Slash,.5f,true);
    busy.roundTime+=.15f;busy.a.swing=.50f;
    assert(!busy.rivalReply(dt,busy.distance())&&!busy.b.dodge&&!busy.b.parry);
    g.practice.roll=.01f;
    g.practice.nextEvade=g.roundTime+1;
    g.practice.random.seed=1;
    g.a.swing=.489f;g.roundTime+=delay+.001f;
    assert(g.rivalReply(dt,g.distance())&&g.b.block&&g.b.guardZone==Leg);
    const auto seed=g.practice.random.seed;
    assert(!g.rivalReply(dt,g.distance())&&seed==g.practice.random.seed);
    g.nerve.enter(DuelNerve::Move::GiveGround,.56f);
    g.b.parry=.11f;
    g.resolveMelee(g.a,g.b,{1,0,0},Chest,true,nullptr);
    assert(g.a.stun>0&&g.b.hp==g.b.maxHp&&g.practice.counter);
    assert(g.nerve.move==DuelNerve::Move::Watch);
    const float start=g.roundTime;
    while(!g.b.swing&&g.roundTime<start+.65f)g.tick(dt,0);
    assert(g.b.swing&&g.b.swingSerial==1&&g.roundTime-start>=.08f&&g.a.stun>0);
    auto slow=bout();slow.b.block=false;slow.b.stun=1;
    slow.a.start(Slash,.5f,false);
    slow.markOpening(slow.a,0,true);assert(!slow.practice.counter);
    auto step=bout();assert(step.slipLine(true));
    step.b.stopEvade();assert(!step.slipLine(true));
    step.roundTime=step.practice.nextEvade+.01f;assert(step.slipLine(true));
}
// Use complete authored shield geometry as a reference, including the boss
// and rim. A cross-body wind-up used to put the sword through the scutum.
void guards(){
    int blocked=0,checked=0;
    Mesh mesh;
    for(auto school:{School::Secutor,School::Murmillo,School::Thraex,School::Open}){
        mesh.size=0;secondaryGear(mesh,school,1);
        ShieldHull support;support.fit(mesh);
        assert(mesh.size&&support.points.size()>3);
        Fighter f;f.school=school;f.weapon=school==School::Open;
        const float radius=f.weapon?.097f:.033f;
        for(float angle:{0.f,1.77f,-2.7f}){
            f.face=dir(angle);
            const V side=f.face.right(),normal=(f.face*.49f-side).unit();
            const V offset=f.face*.19f-side*.57f;
            auto local=[&](V p){return offset+Up*p.x+cross(normal,Up)*p.y+normal*p.z;};
            AttackMotion cut;
            cut.line=AttackMotion::Line::LeftCut;
            cut.axis=(f.face*.36f-side*.93f+Up*.07f).unit();
            auto clean=BladeMount::passRim(f,cut,f.weapon,support.points,local);
            assert(clean.axis.len()>.9999f&&fabsf(cut.axis.z-clean.axis.z)<.00001f);
            const V original=cross(Up,cut.axis).unit(),away=cross(Up,clean.axis).unit();
            bool crossed=false;
            for(int i=0;i<mesh.size;++i){
                const V vertex=local(mesh.data[i].p);
                if(dot(vertex,cut.axis)>0&&dot(vertex,original)>-radius)crossed=true;
                if(dot(vertex,clean.axis)>0)assert(dot(vertex,away)<-radius);
            }
            blocked+=crossed;
            auto lost=f;lost.severed=true;
            auto free=BladeMount::passRim(lost,cut,f.weapon,support.points,local);
            assert((free.axis-cut.axis).len()<1.e-5f);
            auto centred=cut;centred.axis=f.face;
            assert((BladeMount::passRim(f,centred,f.weapon,support.points,local).axis-f.face).len()<1.e-5f);
            ++checked;
        }
    }
    assert(checked==12&&blocked>=6);
    std::printf("Shield clearance: %d real shield poses, %d incoming overlaps cleared\n",checked,blocked);
}
void wheel(int hz){
    auto g=bout();
    g.a.p={};g.b.p={1.62f,0,0};
    g.practice.side=-1;
    const float old=g.b.breath;
    assert(g.startWheel(g.distance())&&g.b.turningCut());
    assert(g.b.breath<old-16&&g.b.power==1&&g.b.swingSerial==1&&!g.b.block);
    auto saved=g;
    saved.tick(.075f,0);
    Game resumed;Shop::Visit shop;RunSave::Info info;
    auto bytes=RunSave::encode(saved,shop,128);
    assert(RunSave::decode(bytes.data(),bytes.size(),resumed,shop,info));
    assert(resumed.b.wheel==-1&&resumed.b.turningCut()&&resumed.practice.wheelAt>resumed.roundTime);
    while(saved.b.swing){
        saved.tick(1.f/hz,0);resumed.tick(1.f/hz,0);
        assert((saved.b.face-resumed.b.face).len()<.0001f&&saved.a.hp==resumed.a.hp);
    }
    assert(!resumed.b.wheel&&resumed.a.touchSerial==1);
    auto stopped=g;stopped.b.stun=.3f;stopped.tick(1.f/hz,0);
    assert(!stopped.b.swing&&!stopped.b.wheel);
    auto miss=g;miss.a.p={1.63f,2.3f,0};
    const float dt=1.f/hz;
    float turn=0;
    bool back=false;
    const V start=g.b.face;
    for(int tick=0;tick<2*hz&&g.b.swing;++tick){
        const V before=g.b.face;
        g.tick(dt,0);miss.tick(dt,0);
        const float d=atan2f(dot(before.right(),g.b.face),dot(before,g.b.face));
        assert(fabsf(d)<.54f&&d<=.001f);
        turn+=d;back|=dot(start,g.b.face)<-.90f;
    }
    assert(back&&fabsf(turn+Tau)<.01f&&!g.b.wheel);
    assert(g.a.touchSerial==1&&g.b.swingSerial==1&&miss.a.touchSerial==0);
    assert(!g.startWheel(1.6f));
    assert(miss.recoveringWheel());
    for(int i=0;i<hz/4;++i){
        const auto before=miss.b.face;
        miss.tick(dt,0);
        assert(!miss.b.block&&!miss.b.parry&&!miss.b.swing&&!miss.b.dodge);
        assert(fabsf(atan2f(dot(before.right(),miss.b.face),dot(before,miss.b.face)))<2.72f*dt);
    }
    for(int i=0;i<hz/3;++i)miss.tick(dt,0);
    assert(!miss.recoveringWheel());
    std::printf("Rival %d Hz  %.1f degrees  contacts %u / dodge lane %u\n",
                hz,360.f*turn/Tau,g.a.touchSerial,miss.a.touchSerial);
}
}
int main(){
    safety();response();guards();
    for(int fps:{30,60,120}){train(fps);wheel(fps);}
}
