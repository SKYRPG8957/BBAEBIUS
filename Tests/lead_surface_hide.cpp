#include "../Source/BBAEBIUS/Scene.h"
#include "../Source/BBAEBIUS/DirectionLive.h"
#include "../Source/BBAEBIUS/BleedTrace.h"
#define BBAEBIUS_SURFACE_SCENARIO_ONLY
#include "../Source/BBAEBIUS/SurfaceCheck.inl"
#undef BBAEBIUS_SURFACE_SCENARIO_ONLY
#include <cassert>
#include <cstdio>

using namespace Sand;

static void verifyReadout(){
    FSurfaceScenario::HideReport good;
    auto add=[](FSurfaceScenario::HideReport& report,V p,float alpha=8,bool corner=false){
        report.read({p,Up,0},p,p-Up*.00021f,Up,{},6,corner,8,alpha,24);
    };
    add(good,{});add(good,{.006f,0,0});add(good,{0,.005f,0});
    assert(good.pass(3,.00025f));
    assert(!good.pass(2,.00025f)&&!good.pass(3,.0005f));
    auto bad=good;
    add(bad,{.042f,0,0});
    assert(!bad.pass(4,.00025f));
    bad=good;add(bad,{},8,true);assert(!bad.pass(4,.00025f));
    bad=good;add(bad,{},115);assert(!bad.pass(4,.00025f));
    bad=good;bad.shift=0;assert(!bad.pass(3,.00025f));
    bad=good;bad.wear=0;assert(!bad.pass(3,.00025f));
    bad=good;bad.invalid=1;assert(!bad.pass(3,.00025f));
    bad=good;bad.samples=12289;assert(!bad.pass(12289,.00025f));
    bad={};
    for(int i=0;i<20;++i)add(bad,{i*.001f,0,0});
    assert(!bad.pass(20,.00025f));
    bad=good;
    bad.read({{},Up,0},{},Up*-.0019f,Up,{},0,false,8,8,0);
    assert(bad.invalid&&!bad.pass(3,.00025f));
}

int main(){
    verifyReadout();
    Game g;
    DirectionLive blade;
    FSurfaceScenario check;
    assert(check.Cases==2);
    check.begin(g,false,0,true);
    assert(!check.hide&&check.layer()==WoundLayer::Plate);
    for(int i=0;i<check.Attempts;++i){
        check.begin(g,true,i,true);
        assert(check.hide&&check.pole&&check.layer()==WoundLayer::Leather);
        assert(g.b.school==School::Retiarius&&!g.b.gear.shieldId);
        assert(g.a.school==School::Hoplomachus&&g.a.gear.weaponId);
        const auto hp=g.b.hp;
        int sweeps=0;
        while(!check.expired()){
            int keys=check.keys(g);
            blade.input(g,keys,1.f/60,check.mouseX()*.003f,0,true);
            g.tick(1.f/60,keys);
            if(g.a.swing&&g.a.edgeDriven){
                ++sweeps;
                assert(g.a.move==Thrust&&g.a.cut==BladeLine::Point);
            }
            assert(g.b.hp==hp&&!g.b.touchSerial);
            assert(!check.matches(g,{},1,3,.0004f));
        }
        assert(sweeps>0&&g.a.swingSerial==1&&!check.complete());
        check.begin(g,true,i);
        assert(!check.hide&&g.b.school==School::Open&&check.layer()==WoundLayer::Plate);
    }
    std::printf("%d leather thrust schedules, no forced contacts, plate reset and readout rejection OK\n",
                check.Attempts);
}
