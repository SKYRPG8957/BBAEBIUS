#include "../Source/BBAEBIUS/Scene.h"
#include "../Source/BBAEBIUS/DirectionLive.h"
#include "../Source/BBAEBIUS/BleedTrace.h"
#define BBAEBIUS_SURFACE_SCENARIO_ONLY
#include "../Source/BBAEBIUS/SurfaceCheck.inl"
#undef BBAEBIUS_SURFACE_SCENARIO_ONLY
#include <cassert>
#include <cstdio>
#include <initializer_list>

using namespace Sand;

int main(){
    Game g;
    DirectionLive blade;
    FSurfaceScenario s;
    const Segment edge{{0,0,0},{0,0,1},.04f};
    assert(fabsf(s.gap(edge,{.06f,0,.6f})-.02f)<1.e-6f);
    assert(fabsf(s.gap(edge,{0,0,1.12f})-.08f)<1.e-6f);
    assert(fabsf(s.gap(edge,{0,0,-.01f})+.03f)<1.e-6f);
    // A spear dropping over the upper chest can close on the capsule
    // while moving backwards along its own axis. Do not certify this as
    // the demonstration of a through-going forward thrust.
    Contact touch;
    touch.time=.4f;touch.blade=1;
    const V outside{-1,0,0};
    Segment before{{1.787f,-.078f,1.381f},{2.247f,-.078f,1.381f},.042f};
    Segment down{{1.782f,-.067f,1.324f},{2.242f,-.067f,1.324f},.042f};
    touch.relative=(down.b-before.b)*60;
    const auto glance=s.approach(before,down,touch,outside);
    assert(glance.along<0&&!glance.thrust(touch));
    const Segment drive{before.a+V{.031f,0,.006f},before.b+V{.031f,0,.006f},.042f};
    touch.relative=(drive.b-before.b)*60;
    const auto forward=s.approach(before,drive,touch,outside);
    assert(forward.thrust(touch)&&forward.normal>1.8f&&forward.axial>.95f);
    assert(!s.approach(before,drive,touch,outside*(-1)).thrust(touch));
    assert(!s.approach(before,drive,touch,Up).thrust(touch));
    assert(!s.approach({},drive,touch,outside).thrust(touch));
    touch.blade=.5f;
    assert(!s.approach(before,drive,touch,outside).thrust(touch));
    FSurfaceScenario::Layers layer;
    const Vertex front{{0,0,0},Up,0},back{{0,0,-.006f},Up*(-1),0};
    const Vertex side{{.01f,0,0},Up,0},corner{{0,.01f,0},Up,0};
    layer.see(back,back.p-Up*.0008f,Up,0);
    assert(layer.inner==1&&layer.back>.0007f&&!layer.outer&&layer.peak==-1);
    layer.see(front,front.p+Up*.001f,Up,1);
    assert(!layer.outer); // an outward bump is not a dent
    for(int i=2;i<6;++i)layer.see(front,front.p-Up*.0002f,Up,i);
    assert(layer.sites==1&&layer.peak==2&&layer.outer==4);
    layer.see(side,side.p-Up*.0003f,Up,6);
    layer.see(side,side.p-Up*.0003f,Up,7);
    assert(layer.sites==2&&layer.peak==6);
    layer.see(corner,corner.p-Up*.00025f,Up,8);
    assert(layer.sites==3&&layer.depth<layer.back&&layer.peak==6);
    int cases=0;
    bool centre=false,left=false,right=false;
    for(bool spear:{false,true})for(int i=0;i<s.Attempts;++i){
        s.begin(g,spear,i);
        auto& target=spear?g.b:g.a;
        auto& striker=spear?g.a:g.b;
        assert(!s.lastAge&&!s.lastBlade.radius);
        assert(!target.touchSerial&&g.phase==Fight&&!target.block&&!striker.mounted);
        assert(&s.wielder(g)==&striker&& &s.victim(g)==&target);
        assert(g.a.school==(spear?School::Hoplomachus:School::Open));
        assert(striker.weapon==int(!spear)&&g.b.school==School::Open);
        assert(fabsf((g.a.p-g.b.p).len()-s.setup.range)<.001f);
        if(spear){
            centre|=fabsf(s.setup.yaw)<.0001f;
            left|=s.setup.yaw<-.001f;
            right|=s.setup.yaw>.001f;
        }
        const auto before=target;
        const auto initialHP=target.hp;
        const auto start=striker.p;
        int steps=0;
        int frame=0;
        while(!s.expired()){
            int keys=s.keys(g);
            if(keys&Forward)++steps;
            assert(s.capture()==(s.age==s.Ready+s.Hold-4?0:-1));
            blade.input(g,keys,1.f/60,s.mouseX()*.003f,0,true);
            g.tick(1.f/60,keys);
            assert(g.traceMelee&&!target.touchSerial&&target.hp==initialHP);
            if(!striker.edgeDriven||!striker.swing)continue;
            ++frame;
            if(!spear){
                assert(dot(target.face,striker.face)>.70f);
                assert(target.block);
            }
            assert(striker.move==(spear?Thrust:Swing));
            assert(striker.cut==(spear?BladeLine::Point:BladeLine::FromLeft));
            assert(!s.matches(g,{},1,1,.001f)); // a timed attack alone is never proof
        }
        assert(frame>0&&striker.swingSerial==1&&!s.complete());
        assert(steps==(s.setup.advance?20+s.setup.advance:0));
        if(steps)assert(striker.p.x>start.x+.1f);
        // Exercise the verdict with a controlled data sample. Only the UE
        // run obtains a real sweep, a rendered section and capture files.
        auto& hit=target.note(Chest,striker.move,false,false,.9f);
        hit.measured.time=.42f;hit.measured.zone=Chest;hit.depth=.73f;
        hit.measured.bone=2;hit.measured.relative={8,0,0};hit.measured.normal={-1,0,0};
        BleedTrace trace;trace.reset(g.boutId);
        auto m=trace.record(g,g.boutId,hit.serial,before,target,hit.measured,
                            Move(hit.action),hit.depth,hit.load,hit.protection).resolved(target);
        assert(!s.matches(g,m,1,2,.001f));
        m.layer=WoundLayer::Plate;
        assert(!s.matches(g,m,1,2,.001f)); // expired
        s.age=s.Ready+s.Hold+13;
        assert(s.matches(g,m,1,2,.001f));
        m.point.z=.418f;assert(!s.matches(g,m,1,2,.001f));m.point.z=.16f;
        m.normal=Up;assert(!s.matches(g,m,1,2,.001f));m.normal={-1,0,0};
        assert(!s.matches(g,m,0,2,.001f)&&!s.matches(g,m,2,2,.001f));
        assert(!s.matches(g,m,1,0,.001f)&&!s.matches(g,m,1,2,.003f));
        assert(!s.matches(g,m,1,2,0));
        assert(!s.matches(g,m,1,2,-.0001f));
        hit.guarded=true;assert(!s.matches(g,m,1,2,.001f));hit.guarded=false;
        // An arm intercepted the point. Never accept that as proof of
        // contact with the breastplate, even if an earlier mark remains.
        hit.measured.zone=Arm;assert(!s.matches(g,m,1,2,.001f));hit.measured.zone=Chest;
        hit.measured.shield=true;assert(!s.matches(g,m,1,2,.001f));hit.measured.shield=false;
        hit.measured.time=2;assert(!s.matches(g,m,1,2,.001f));hit.measured.time=.42f;
        s.accepted=s.age;
        assert(!s.complete()&&!s.expired()&&!s.matches(g,m,1,2,.001f));
        assert(s.capture()==3);
        for(int n=1;n<=s.Settle;++n){
            s.keys(g);
            assert(s.capture()==(n==2?1:n==s.Settle?2:-1));
        }
        assert(s.complete());
        ++cases;
    }
    assert(centre&&left&&right);
    std::printf("%d input runs and verdicts, no synthetic damage from schedule\n",cases);
}
