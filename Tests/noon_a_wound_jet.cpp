#include "../Source/BBAEBIUS/WoundJet.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
#include <limits>
using namespace Sand;
using J=WoundJet;
struct Run {unsigned total=0,landed=0,pulses=0; float peak=0,reach=0;int maxLinks=0;};
Run check(int hz,float base,bool hero,int zone,int mode){
    Game g;g.round();
    auto& f=hero?g.a:g.b;
    f.p.z=base;f.face={1,0,0};
    const auto id=hero?0:f.slot+1;
    J jet;
    const auto anchor=[&](const Fighter& target,const J::Emitter& p){
        assert(&target==&f&&p.zone==zone&&p.serial==1);
        return f.p+Up*(zone==Head?1.62f:zone==Leg?.59f:1.36f);
    };
    Mesh mesh;
    const bool detached=mode==0;
    auto& h=f.note(zone,mode==2?Thrust:Slash,false,false,1);
    h.depth=mode==1?.68f:.95f;h.detached=detached;h.protection=0;
    if(detached){f.severed=zone==Arm;f.legLost=zone==Leg;}
    const auto rng=g.rng.seed;
    const float hp=f.hp,bleed=f.bleed;
    Run out;
    jet.step(g,0,base,anchor);
    assert(jet.opened==1&&jet.shots==1&&jet.spray.emitted>0);
    for(int frame=1;frame<=4*hz;++frame){
        g.roundTime=float(frame)/hz;
        jet.step(g,1.f/hz,base,anchor);
        mesh.size=0;
        jet.draw(mesh);
        out.peak=fmaxf(out.peak,jet.peak);
        out.reach=fmaxf(out.reach,jet.reach);
        if(jet.connections>out.maxLinks)out.maxLinks=jet.connections;
        assert(jet.connections<=J::MaxLinks);
        for(auto& a:jet.spray.arcs)if(a.width>0){
            assert(a.owner==id&&a.age>=0&&a.age<a.land&&a.point(a.age).z>=base-.0001f);
        }
        for(int k=0;k<mesh.size;++k){
            const auto& v=mesh.data[k];
            if(!(std::isfinite(v.p.len())&&fabsf(v.n.len()-1)<.001f)){
                fprintf(stderr,"frame=%d vert=%d normal=%g %g %g height=%g landed=%u\n",frame,k,v.n.x,v.n.y,v.n.z,v.p.z-base,jet.spray.landed);
                assert(false);
            }
        }
        if(frame==hz/2){
            const auto count=jet.spray.emitted;
            jet.step(g,0,base,anchor);
            assert(jet.spray.emitted==count);
        }
    }
    assert(f.hp==hp&&f.bleed==bleed&&f.touchSerial==1&&g.rng.seed==rng);
    for(auto& a:jet.spray.arcs)assert(!a.width);
    out.total=jet.spray.emitted;out.landed=jet.spray.landed;out.pulses=jet.shots;
    assert(jet.opened==1&&jet.shots==(detached?5u:3u)&&out.landed>0);
    assert(out.peak>(detached?(zone==Leg?.53f:1.f):.10f)&&out.reach>(detached?.39f:.06f));
    g.round();jet.step(g,.1f,base,anchor);mesh.size=0;jet.draw(mesh);
    assert(!jet.opened&&!jet.spray.emitted&&!jet.spray.landed&&!mesh.size);
    return out;
}
static void paired(){
    Game g;g.round();
    J jet;
    auto locate=[](const Fighter& f,const J::Emitter& e){return f.p+Up*(e.zone==Arm?1.34f:.64f);};
    auto& a=g.a.note(Arm,Slash,false,false,1.f);
    a.depth=1;a.detached=true;
    auto& b=g.a.note(Leg,Thrust,false,false,1.f);
    b.depth=.75f;b.measured.time=.44f;b.measured.relative={0,4,-3};b.measured.normal={1,0,0};
    auto& c=g.b.note(Arm,Slash,true,false,1.f);
    c.depth=.39f;c.protection=.22f;
    jet.step(g,0,0,locate);
    assert(jet.opened==3&&jet.shots==3);
    const auto& first=jet.bodies[0].ports[0];
    assert(first.detached&&first.serial==1&&jet.bodies[0].ports[1].point);
    assert(J::pressure(first,.06f)>J::pressure(first,.06f+J::Period));
    assert(J::pressure(first,.43f)==0&&J::pressure(first,first.life)==0);
    auto& guard=g.a.note(Arm,Slash,false,false,1.f);
    guard.detached=guard.guarded=true;guard.depth=1;
    jet.step(g,.03f,0,locate);
    assert(first.detached&&first.age>0&&jet.opened==3);
    for(int i=0;i<100;++i)jet.step(g,1.f/60,0,locate);
    assert(jet.shots>=7&&jet.spray.landed>0);
    Fighter::Touch probe{};
    probe.action=Slash;probe.serial=22;probe.depth=.18f;
    assert(J::launch(probe)>0);
    probe.protection=.9f;assert(J::launch(probe)==0);
    probe.action=Thrust;probe.protection=0;assert(J::launch(probe)==0);
    probe.depth=.36f;const auto shallow=J::launch(probe);
    probe.depth=.79f;assert(shallow>0&&shallow<J::launch(probe));
}
static void room(){
    Game g;g.round();
    J jet;
    Fighter players[J::Seats]{};
    const Fighter* roster[J::Seats]{};
    int visits[J::Seats]{};
    for(int i=0;i<J::Seats;++i){
        auto& f=players[i];
        f.p={float(i),0,0};f.face={1,0,0};
        auto& h=f.note(Arm,Slash,false,false,.9f);
        h.depth=.82f;
        roster[i]=&f;
    }
    const auto locate=[&](int id,const Fighter& f,const J::Emitter& e){
        assert(&f==&players[id]&&e.zone==Arm);
        ++visits[id];return f.p+Up*1.44f;
    };
    jet.field(g,0,0,roster,locate);
    assert(jet.opened==J::Seats);
    for(int i=0;i<J::Seats;++i)assert(visits[i]==1&&jet.bodies[i].seen==1);
    const unsigned before=jet.spray.emitted;
    roster[6]=nullptr;
    // A change of camera focus cannot transfer a live emitter to a new seat.
    g.b=players[18];
    jet.field(g,0,0,roster,locate);
    assert(!jet.bodies[6].seen&&jet.bodies[19].seen==1&&jet.spray.emitted==before);
    bool airborne=false;
    for(const auto& a:jet.spray.arcs)if(a.width>0&&a.owner==6)airborne=true;
    assert(airborne);
    Mesh mesh;
    for(int tick=0;tick<36;++tick){
        g.roundTime+=1.f/60;
        jet.field(g,1.f/60,0,roster,locate);
        mesh.size=0;jet.draw(mesh);
        assert(jet.connections<=J::MaxLinks);
        for(const auto& a:jet.spray.arcs)if(a.width>0){
            assert(a.owner>=0&&a.owner<J::Seats);
            assert(fabsf(a.origin.x-a.owner)<.001f);
        }
    }
    assert(jet.opened==J::Seats&&visits[6]==1&&visits[19]>1);
    g.round();
    for(auto& f:roster)f=nullptr;
    jet.field(g,0,0,roster,locate);
    assert(!jet.spray.emitted&&!jet.bodies[19].seen);
}
int main(){
    room();
    paired();
    for(float base:{0.f,DeckZ})for(bool hero:{false,true})for(int zone:{int(Arm),int(Leg),int(Head)})
    for(int mode:{0,1,2}){
        Run ref{};
        for(int hz:{30,60,90,120,160}){
            const auto now=check(hz,base,hero,zone,mode);
            if(hz==30)ref=now;
            assert(ref.total==now.total&&ref.landed==now.landed&&ref.pulses==now.pulses);
            assert(fabsf(now.peak-ref.peak)<.012f);
        }
        if(!base&&hero&&zone==Arm)
            printf("mode %d, %u launches, %u landed stains, %u pulses, %.3fm peak, %.3fm connection, %d links\n",
                mode,ref.total,ref.landed,ref.pulses,ref.peak,ref.reach,ref.maxLinks);
    }
    Game g;g.round();
    J j;
    const auto locate=[](const Fighter& f,const J::Emitter&){return f.p+Up;};
    auto& f=g.a;
    for(int type=0;type<8;++type){
        auto& h=f.note(Arm,type==4?Swing:Slash,false,false,1.f);
        h.straw=type==7;h.depth=type==0?.11f:1.f;h.guarded=type==1;h.parried=type==2;h.measured.shield=type==3;
        if(type==5)h.depth=std::numeric_limits<float>::quiet_NaN();
        if(type==6)h.protection=2;
        j.step(g,.021f,0,locate);assert(!j.opened&&!j.spray.emitted);
    }
    auto& cut=f.note(Arm,Slash,false,false,1.f);cut.depth=1;cut.detached=true;
    j.step(g,.016f,0,locate);
    const auto old=j.spray.arcs[0];
    f.p.x+=4;f.face={-1,0,0};
    j.step(g,.035f,0,locate);
    const auto& released=j.spray.arcs[0];
    assert(j.stops==1&&j.opened==1&&(old.point(.035f)-released.point(released.age)).len()<.0001f);
    for(auto& a:j.spray.arcs)if(a.width>0)assert(fabsf(a.origin.x-old.origin.x)<.01f||fabsf(a.origin.x-f.p.x)<.01f);
    printf("180 trajectories, quiet blocks, pose discontinuity and clean round OK\n");
}
