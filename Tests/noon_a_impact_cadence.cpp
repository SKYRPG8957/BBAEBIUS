#include "../Source/BBAEBIUS/ImpactCadence.h"
#include <cassert>
#include <cstdio>
#include <limits>
using namespace Sand;
namespace {
struct Pose {
    int Current=4;
    float At=.28f;
    PerformanceCue Cue;
    Pose(){Cue.clip=10;Cue.phase=.44f;Cue.attack=AttackMotion::Line::RightCut;}
    void advance(float t){At=.28f+.61f*t;Cue.phase=.44f+.79f*t;Cue.kick=0;}
};
struct Trial {
    ImpactCadence beat;
    ImpactRoute::Panels panels;
    Game g;
    Pose a,b;
    Trial(){
        g.field=g.playerView=g.traceMelee=true;
        g.restart();g.a.p={};g.b.p={1.64f,0,0};
        g.a.swing=.39f;g.a.swingSerial=1;
        g.b.swing=.38f;g.b.swingSerial=1;
    }
    void strike(bool incoming=false,bool guard=false){
        Fighter& actor=incoming?g.b:g.a;
        Fighter& victim=incoming?g.a:g.b;
        actor.edgeClosed=true;
        auto& t=victim.note(Chest,Smash,false,false,.80f);
        t.guarded=guard;t.parried=guard;
        t.measured.time=.52f;t.measured.relative={7.4f,8.2f,0};
        t.measured.velocity=11.1f;t.measured.closing=10;
        t.depth=.9f;
        g.contacts|=incoming?1:2;
    }
    void step(float dt,int mode=0,bool live=true,float reduce=0){
        g.firstView=mode==1;
        beat.step(g,dt,mode,live,{-.004f,-.004f,0},&a,&b,panels,reduce);
        g.clearAudioEvents();
    }
};
void run(int hz,int camera,bool mounted){
    Trial t;
    const float dt=1.f/hz;
    t.g.a.mounted=mounted;
    const float limit=ImpactCadence::limit(camera,mounted);
    t.strike();t.step(dt,camera);
    assert(t.beat.wind[0].serial==unsigned(!mounted)&&!t.beat.wind[1].serial);
    const float swing=t.g.a.swing;
    float previous=t.a.At,phase=t.a.Cue.phase,slow=0,peak=0;
    int calls=0;
    auto wall=[&](V,V){++calls;return 1.f;};
    V last{};
    for(int i=1;i<=hz;++i){
        float age=i*dt;
        t.g.time=age;
        t.a.advance(age);t.b.advance(age);
        const float before=t.a.At;
        const V eye=camera==1?V{.12f,0,1.70f}:V{-2.48f,.84f,1.71f};
        const V aim=eye+V{8,0,0};
        t.step(dt,camera);
        assert(t.a.At>=previous-.0001f&&t.a.At<=before+.0001f);
        assert(t.a.Cue.phase>=phase-.0001f&&t.b.At==before);
        assert(t.g.a.swing==swing);
        previous=t.a.At;phase=t.a.Cue.phase;
        slow=fmaxf(slow,(before-previous)/.61f);
        const auto v=t.beat.place(t.g,eye,aim,false,wall);
        const auto aimShift=t.beat.place(t.g,eye,aim,true,wall);
        assert((aim-eye-(aim+v-(eye+v))).len()<.00001f);
        assert(fabsf(aimShift.y)<=(t.g.b.p.x-eye.x)*.00036f+.00001f);
        assert((v-last).len()<=limit*dt*32+.0001f);
        last=v;
        peak=fmaxf(peak,v.len());
        assert(v.len()<=limit+.00001f);
        const auto half=t.beat.place(t.g,eye,aim,false,[](V,V){return .5f;});
        assert((v-half*2).len()<.00001f);
        assert(!t.beat.place(t.g,eye,aim,false,[](V,V){return 0.f;}).len());
        assert(!t.beat.place(t.g,eye,aim,false,[](V,V){return std::numeric_limits<float>::quiet_NaN();}).len());
        if(age>=.16f)assert(previous==before&&!v.len());
    }
    assert(calls&&(mounted?slow==0:slow>.005f)&&slow<.036f&&peak>limit*.59f);
    if(hz==60)std::printf("view %d mounted %d max offset %.2f mm, pose delay %.1f ms\n",
        camera,int(mounted),peak*1000,slow*1000);
}
void measured(){
    constexpr float dt=1.f/60;
    Trial t;
    auto& g=t.g;
    g.a.p={};g.b.p={1.28f,0,0};g.a.face={1,0,0};g.b.face={-1,0,0};
    g.a.swing=0;g.b.swing=0;
    g.a.start(Slash,.42f,false,BladeLine::FromLeft);
    g.a.swing=.421f;g.strike(g.a,g.b,.05f);
    assert(g.a.edgeDriven&&!g.a.edgeClosed&&g.swishes);
    t.a.Cue=PerformanceCue::actor(g.a,0,false,0);
    assert(t.a.Cue.attack!=AttackMotion::Line::None);
    Contact measured;
    measured.shield=false;measured.zone=Arm;measured.right=true;
    measured.time=.8f;measured.relative={4,6,0};measured.normal={-1,0,0};
    measured.velocity=7.2f;measured.closing=4;measured.point={1,.21f,1.13f};
    assert(g.measuredHit(g.a,g.b,g.boutId,g.a.swingSerial,measured));
    assert(g.contacts==2&&g.a.edgeClosed);
    const float at=g.a.swing,hp=g.b.hp;
    t.step(dt);assert(t.beat.wind[0].serial==g.a.swingSerial);
    for(int n=1;n<=10;++n){
        g.strike(g.a,g.b,dt);
        t.a.advance(n*dt);t.a.Cue=PerformanceCue::actor(g.a,0,false,0);
        const float raw=t.a.Cue.phase;
        t.step(dt);
        if(n==1)assert(t.a.Cue.phase<raw&&t.a.Cue.kick>0);
        if(n==10)assert(t.a.Cue.phase==raw);
        assert(fabsf(g.a.swing-(at-n*dt))<.0001f&&g.b.hp==hp);
        assert(!g.measuredHit(g.a,g.b,g.boutId,g.a.swingSerial,measured));
    }
}
void lifecycle(){
    constexpr float dt=1.f/60;
    Trial t;
    t.g.swishes=1;t.step(dt);
    assert(!t.beat.wind[0].serial&&!t.beat.shift.len());
    t.strike();t.strike(true,true);t.step(dt);
    assert(t.beat.wind[0].serial&&t.beat.wind[1].serial);
    t.g.a.swingSerial++;t.b.Cue.clip=11;t.step(dt);
    assert(!t.beat.wind[0].serial&&!t.beat.wind[1].serial);
    t.g.freeLook=true;t.step(dt);
    assert(!t.beat.shift.len());
    t.g.freeLook=false;t.strike();t.step(dt,1);t.step(dt,1,true,1);
    assert(!t.beat.shift.len());
    t.g.a.edgeClosed=false;t.strike();t.g.a.edgeClosed=false;t.step(dt);
    assert(!t.beat.wind[0].serial);
    t.g.a.edgeClosed=true;t.strike();t.step(dt);t.step(dt);
    assert(t.beat.shift.len()>0);
    t.g.restart();t.step(dt);
    assert(!t.beat.shift.len()&&!t.beat.wind[0].serial);
    t.step(dt,0,false);assert(!t.beat.contact.live);
    t.beat.shift={.008f,0,0};
    V wall{t.g.radius()+.548f,0,1};
    assert(!t.beat.place(t.g,wall,wall+V{1,0,0},false,[](V,V){return 1.f;}).len());
    t.g.phase=Reward;t.step(dt);assert(!t.beat.shift.len());
}
}
int main(){
    for(int hz:{30,60,90,120,144,240})for(int mode:{0,1,2,3}){
        run(hz,mode,false);run(hz,mode,true);
    }
    lifecycle();measured();
    float reference=0;
    for(int hz:{30,60,90,120,144,240}){
        Sand::ImpactCadence::Accent punch;
        punch.begin(.89f,false,true,false,false,false);
        float slow=0,peak=0;
        for(int i=0;i<hz/2;++i){
            const float rate=punch.advance(1.f/hz);
            assert(rate>=.2199f&&rate<=1.f);
            slow+=(1-rate)/hz;
            peak=fmaxf(peak,punch.fov());
        }
        if(!reference)reference=slow;
        assert(fabsf(reference-slow)<.00001f&&slow>.022f&&slow<.035f);
        assert(!punch.fov()&&peak>1.1f&&peak<1.65f);
        punch.begin(.4f,true,false,false,false,true);
        assert(punch.advance(1.f/60)>.60f&&punch.fov()<.53f);
        assert(punch.advance(NAN)==1&&!punch.fov());
    }
    std::puts("Impact cadence: 48 view/rate combinations, wall sweep, input, interruption and restart");
}
