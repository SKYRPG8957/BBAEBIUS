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
    assert(jet.opened==1&&jet.shots==(detached?5u:1u)&&out.landed>0);
    assert(out.peak>(detached?(zone==Leg?.53f:1.f):.10f)&&out.reach>(detached?.39f:.06f));
    g.round();jet.step(g,.1f,base,anchor);mesh.size=0;jet.draw(mesh);
    assert(!jet.opened&&!jet.spray.emitted&&!jet.spray.landed&&!mesh.size);
    return out;
}
int main(){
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
    for(int type=0;type<7;++type){
        auto& h=f.note(Arm,type==4?Swing:Slash,false,false,1.f);
        h.depth=type==0?.56f:1.f;h.guarded=type==1;h.parried=type==2;h.measured.shield=type==3;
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
