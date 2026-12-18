#include "../Source/BBAEBIUS/MountedContact.h"
#include <cassert>
#include <cstdio>

struct Harness {
#define BBAEBIUS_RIDE_SCENARIO_ONLY
#include "../Source/BBAEBIUS/TechnicalTest.inl"
#undef BBAEBIUS_RIDE_SCENARIO_ONLY
};
int main(){
    using namespace Sand;
    using Script=Harness::FRideScenario;
    Game g;
    g.mountedContact=&resolveMounted;
    float speed=0,peak=0;
    int oldHits=0,oldHurt=0;
    for(int n=1;n<=Script::Last+6;++n){
        const int keys=Script::Keys(g,n);
        g.tick(1.f/60,keys);
        assert(&Script::subject(g,n)==(n<721?&g.b:&g.lanes[0].rival));
        if(n<283)speed=fmaxf(speed,g.a.speed);
        if(n>=121&&n<283)peak=fmaxf(peak,g.b.launchHeight());
        if(g.mount.hits!=oldHits||int(g.hurtHero)!=oldHurt||n==112||n==276||n==553||n==639||n==709||n==836){
            std::printf("ride frame=%d speed=%.2f hits=%d hp=%.2f foe=%.2f extra=%.2f fall=%d lift_peak=%.2f gap=%.2f\n",
                         n,speed,g.mount.hits,g.a.hp,g.b.hp,g.lanes[0].rival.hp,g.a.trauma.sequence,peak,(g.parked-g.a.p).len());
            std::fflush(stdout);
            oldHits=g.mount.hits;oldHurt=int(g.hurtHero);
        }
        if(n==112){
            assert(g.a.mounted&&speed>3&&speed<4&&!g.hurtRival&&!g.b.trauma.sequence);
            speed=0;
        }
        if(n==276){
            assert(speed>14&&g.hurtRival==1&&g.b.trauma.sequence==1);
            assert(peak>.22f&&peak<.7f&&g.b.p.len()>1.55f);
        }
        if(n==369||n==454)
            assert(g.a.mounted&&g.a.hp==g.a.maxHp&&!g.hurtHero&&g.mount.hits==(n==369?1:2));
        if(n==553)
            assert(!g.a.mounted&&g.mount.fled&&g.mount.hits==3&&!g.hurtHero&&g.a.hp==g.a.maxHp&&g.a.trauma.sequence==1&&g.saddleWeight()==0);
        if(n==639)
            assert(g.a.freeToAct()&&!g.a.mounted&&!g.horseUnlocked()&&g.horseVisible()&&(g.parked-g.a.p).len()>8);
        if(n==709)assert(g.hurtHero==1&&g.a.hp<g.a.maxHp&&g.mount.hits==3);
        if(n==836)
            assert(!g.focused&&g.b.slot==0&&g.b.hp==g.b.maxHp&&g.lanes[0].rival.hp<g.lanes[0].rival.maxHp&&
                   g.mount.hits==1&&g.a.hp==g.a.maxHp);
    }
}
