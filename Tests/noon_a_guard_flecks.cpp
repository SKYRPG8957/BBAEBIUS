#define BBAEBIUS_FLECK_TEST
#include "../Source/BBAEBIUS/Afterglow.inl"
#include <cassert>
#include <cstdio>
#include <limits>
using namespace Sand;
using S=ImpactRoute::Surface;
static int shot(bool metal,V velocity,float wet,bool resolve,int hz){
    Game g;g.field=g.playerView=true;g.restart();
    GuardFlecks guard;
    ImpactRoute::Panels panels;
    assert(guard.step(g,panels)==0);
    auto& b=g.a;
    auto& t=b.note(Arm,Slash,false,false,.62f);
    const V n={1,0,0},at={0,0,1.38f};
    const auto serial=t.serial;
    t.measured.time=.62f;t.measured.shield=t.guarded=true;
    t.measured.point=at-n*.13f;t.measured.relative=velocity;
    t.measured.normal=n;
    GearStress::Result gear;gear.accepted=true;
    assert(panels.set(g,b,metal?S::Wood:S::Metal,gear));
    if(resolve)assert(panels.fit(g,b,serial,at,n,metal));
    g.climate.rain=wet;
    const auto wear=b.gear.shieldWear;
    const int count=guard.step(g,panels);
    assert(guard.step(g,panels)==0&&b.gear.shieldWear==wear);
    int live=0;
    for(const auto& m:guard.marks)if(m.duration>0){
        ++live;
        assert(m.start.x>.003f&&(m.start-at).len()<.08f);
        assert(m.velocity.x>0&&m.velocity.len()<9.f);
        assert(m.width<=.0028f&&m.duration<.14f);
        assert(m.fade(g.time)>m.fade(g.time+m.duration*.5f));
        assert(m.fade(g.time+.16f)==0);
        assert(m.at(.06f).z<m.start.z+m.velocity.z*.06f);
        if(velocity.y>8)assert(m.velocity.y>0);
    }
    assert(count==live&&count<=10);
    for(int i=0;i<hz/5;++i){
        g.time+=1.f/hz;assert(!guard.step(g,panels));
    }
    g.round();assert(!guard.step(g,panels));
    for(const auto& m:guard.marks)assert(!m.duration);
    return count;
}
int main(){
    for(int hz:{30,60,120}){
        const V strike={-11,9,-2};
        const int dry=shot(true,strike,0,true,hz);
        const int wet=shot(true,strike,1,true,hz);
        const int graze=shot(true,{-3,2,0},0,true,hz);
        assert(dry>wet&&dry>graze&&wet<=2);
        assert(!shot(false,strike,0,true,hz));
        assert(!shot(true,strike,0,false,hz));
        assert(!shot(true,{11,9,-2},0,true,hz));
        assert(!shot(true,{-.15f,0,0},0,true,hz));
        std::printf("%d Hz dry %d wet %d light %d wood/receding/unfitted 0\n",hz,dry,wet,graze);
    }
    GuardFlecks guard;
    ImpactRoute::Pulse p;p.gear.fitted=true;p.serial=1;p.guarded=true;
    p.surface=S::Metal;p.normal={0,1,0};p.relative={0,-14,0};
    for(int i=0;i<1000;++i){
        p.serial++;assert(guard.emit(p,i*.01f,0)>0);
        assert(guard.next>=0&&guard.next<GuardFlecks::Capacity);
    }
    p.relative.x=std::numeric_limits<float>::infinity();
    assert(!guard.emit(p,0,0));p.relative={0,-8,0};p.guarded=false;
    assert(!guard.emit(p,0,0));
}
