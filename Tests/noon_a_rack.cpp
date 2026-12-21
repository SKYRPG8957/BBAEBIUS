#include "../Source/BBAEBIUS/ArmoryVisit.h"
#include "../Source/BBAEBIUS/ArmorerGoods.h"
#include <cassert>
#include <cstdio>
using namespace Sand;
using Shop::Visit;
int main(){
    for(int hz:{30,60,120}){
        Game g;g.field=g.playerView=g.extendedStory=true;g.series=Series::Story;g.level=1;g.round();
        Visit v;auto& p=g.purse;
        auto tick=[&](int key=0,int wheel=0){assert(!v.advance(g,1.f/hz,key,0,0,wheel));};
        auto wait=[&](){for(int i=0;i<hz;++i)tick();};
        auto win=[&](){
            g.phase=Reward;g.wait=2;p.settle(g.boutId,g.level,false);
            v.begin(g,0);v.enterRoom(g);v.openCatalog(g);wait();
        };
        win();
        // At the edge of the counter the same E key must not also open the rack.
        v.position={-2.105f,-.9567f,0};v.yaw=-.47f;
        assert(v.atCounter()&&!v.atRack());
        tick(Shove);assert(!v.rack&&v.stage==Visit::Approach);
        v.begin(g,0);v.enterRoom(g);v.openCatalog(g);
        v.position={-2.105f,-.9567f,0};v.yaw=-.47f;
        tick(Aim);assert(v.rack);
        v.begin(g,0);v.enterRoom(g);v.openCatalog(g);wait();
        tick(Aim);wait();assert(v.rack&&v.rackId==-1&&v.rackMask==0);
        tick(Shove);tick(Right);tick(0,-1);
        assert(!v.sold&&p.weapon==-1&&p.gold==100&&v.rackId==-1);
        tick(Back);wait();
        // Buy with the real counter. Recover the sword after a later purchase.
        v.position={-1.7f,0,0};tick(Shove);wait();tick(Shove);
        assert(v.sold&&p.gold==15);wait();wait();wait();
        assert(v.stored(Armorer::Sword)&&v.canRest()&&v.shopping());
        tick(Back);wait();
        tick(Aim);wait();tick(Shove);assert(v.rackId==Armorer::Sword&&p.gold==15);
        tick(Aim);wait();assert(v.atCounter()&&!v.rack);
        for(int id:{Armorer::Pass,Armorer::Mace,Armorer::Cuirass,Armorer::Shield,Armorer::Spear}){
            ++g.level;g.round();win();
            assert(p.order(g.boutId,id,id!=Armorer::Pass,g.upgrades));
        }
        v.begin(g,0);v.enterRoom(g);v.openCatalog(g);
        const int gold=p.gold,count=g.upgrades[0];const unsigned bought=p.boughtBout;
        v.position={-3.f,-1.16f,0};v.yaw=-1.57f;
        tick(Shove);wait();
        assert(v.rack&&v.rackId==Armorer::Spear&&v.guide().target==Visit::Guide::Hidden);
        tick(Left);tick(Left);assert(v.rackId==Armorer::Mace);
        tick(Shove);wait();assert(p.mace&&v.cue==Visit::Quiet);
        assert(fabsf(v.eye().x-Visit::peg(v.rackId))<.001f);
        // The entire mace and blade must fit between caption and inventory label.
        const auto camera=v.view();
        assert(camera.eye.y+2.32f>1.78f&&camera.forward().y<-.99f);
        for(float tip:{1.78f,2.90f}){
            const float slope=(tip-camera.eye.z)/(camera.eye.y+2.32f);
            assert(fabsf(slope-camera.forward().z)<.33f);
        }
        tick(0,-1);tick(ContinueRun);assert(!p.mace&&p.weapon==Armorer::Sword);
        tick(0,-1);tick(Shove);assert(v.rackId==Armorer::Shield&&p.weapon==Armorer::Sword);
        tick(Left);tick(Shove);assert(v.rackId==Armorer::Cuirass&&p.weapon==Armorer::Sword);
        tick(Left);tick(Shove);assert(p.weapon==Armorer::Spear);
        tick(Heavy);wait();assert(!v.rack&&v.rackPan==0&&v.canRest()&&v.atRack());
        assert(p.gold==gold&&p.boughtBout==bought&&g.upgrades[0]==count);
        assert(g.leaveArmory());Shop::fitPlayer(g);
        assert(g.a.school==School::Hoplomachus&&g.a.armor>0);
        g=Game{};g.round();v.begin(g,0);
        assert(v.rackMask==0&&!v.rack&&!v.stored(Armorer::Pass));
    }
    puts("30/60/120 Hz: room -> buy -> wall -> re-equip -> fight, no double payment");
}
