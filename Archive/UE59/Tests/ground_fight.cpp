#include "../Source/BBAEBIUS/Duel.h"
#include "../Source/BBAEBIUS/RecoverySupport.h"
#include <cassert>
#include <cmath>
#include <cstdio>

using namespace Sand;

int main(){
    for(int bits=0;bits<64;++bits){
        Fighter f;
        f.legLost=bits&1;f.legRight=bits&2;f.bothLegsLost=bits&4;
        f.ankle=true;f.rightFoot=bits&8;f.disarmed=bits&16;f.severed=bits&32;
        auto s=SupportInput::from(f);
        auto p=VeteranCrawl::Input::from(f,Fighter{},true,true);
        RecoverySupport hold;
        SupportPose pose;
        for(int n=0;n<100;n++)pose=hold.update(.016f,s);
        for(int i=0;i<2;i++){
            const auto& limb=s.usable[i];
            const auto& planned=i?p.right:p.left;
            assert(planned.palm==limb.palm && planned.knee==limb.knee && planned.sole==limb.sole);
            assert(limb.palm==!(i?f.disarmed:f.severed));
            assert(limb.knee==!f.missingLeg(i==1)&&limb.sole==!f.missingFoot(i==1));
            if(!limb.knee)assert(pose.side[i].knee==0);
            if(!limb.sole)assert(pose.side[i].sole==0);
            if(!limb.palm)assert(pose.side[i].palm==0);
        }
        assert(p.blade==!f.disarmed&&p.shield==!f.severed);
    }

    for(int hz:{30,60,120}){
        float dt=1.f/hz;
        Game g;
        g.field=true;
        for(bool veteran:{false,true}){
            g.round();
            g.a.p={0,0};g.b.p={4.5,0};g.a.root=60;g.think=25;
            g.b.skill=veteran?.96f:.17f;
            g.b.loseFoot(true);
            assert(g.b.hp>0&&g.phase==Fight);
            float before=g.distance();
            for(int n=0;n<4*hz;n++)g.tick(dt,0);
            if(!veteran){
                assert(g.b.trauma.ending==Condition::Incapacitated&&g.phase==Reward&&!g.lowCounters);
                continue;
            }
            assert(g.phase==Fight&&g.b.hp>0&&g.b.crawling()&&g.distance()<before);
            g.b.p={1.37f,0};g.b.face={-1,0};g.a.swing=.25f;g.a.wind=.21f;
            g.tick(dt,0);
            assert(g.lowCounters==1&&g.b.swing>0&&g.b.target==Leg);
            g.a.hp=.5f;
            for(int i=0;i<2*hz&&g.phase==Fight;i++)g.tick(dt,0);
            assert(g.phase==Defeat&&g.b.hp>0&&!g.a.hp);
            std::printf("Prone rival won at %d Hz with %.1f health. 64 support masks OK\n",hz,g.b.hp);
        }
        g.round();g.b.root=60;g.a.root=60;g.think=60;
        assert(!g.lowCounters&&!g.lowGuards);
        int exhale=0;
        for(int i=0;i<10*hz;i++){
            g.tick(dt,0);
            exhale+=g.respiration[0].exhales;
        }
        assert(exhale==2);
        g.a.disarmed=true;g.a.lung=3;
        g.tick(dt,0);
        assert(!g.respiration[0].rightLift);
    }
}
