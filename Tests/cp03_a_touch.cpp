#include "../Source/BBAEBIUS/Duel.h"
#include <cassert>
#include <cmath>
#include <cstdio>

using namespace Sand;
int main(){
    int samples=0;
    for(int rate:{30,60,120})for(int player=0;player<2;++player){
        Game game;
        game.round();
        auto& t=player?game.a:game.b;
        t.hp=t.maxHp=800;t.school=School::Open;
        t.face={1,0,0};t.push={-.8f,.6f,0};
        const auto rng=game.rng.seed;
        t.block=true;t.parry=.08f;
        assert(t.receive(Slash,Arm,1,1)==0);
        assert(t.touchSerial==1&&t.touch(1).parried&&t.touch(1).guarded&&!t.bleed);
        t.dodge=.24f;
        assert(t.receive(Slash,Arm,1,1)<0&&t.touchSerial==1);
        t.dodge=0;t.block=false;t.start(Thrust,1,true);
        assert(t.receive(Slash,Arm,1,1,false,1)>0);
        const auto& right=t.touch(2);
        assert(right.right&&right.action==Slash&&right.zone==Arm&&!right.detached);
        assert(std::abs(right.incoming.y-.6f)<1e-6f&&right.depth>.9f);
        assert(!t.swing&&t.canBlock()&&t.trauma.grip>.51f&&t.cool>.25f);
        assert(!t.severed&&t.bleedRight);
        t.receive(Swing,Chest,1,0,false);
        assert(t.bleedRight&&t.bleedingZone==Arm);
        game.dripFrom(t,1.f/rate);
        assert(game.dust[0].rightSide&&game.dust[0].hitZone==Arm);
        t.receive(Slash,Arm,1,1,false,0);
        assert(!t.severed&&!t.bleedRight&&!t.canBlock());
        t.receive(Slash,Arm,1,1,false,0);
        const auto left=t.touch(5);
        assert(left.detached&&!left.right&&!t.canBlock()&&t.severed);
        assert(t.touch(1).serial==5);
        assert(game.rng.seed==rng);
        t.receive(Thrust,Chest,1,1,false);
        assert(t.lung>0&&!t.touch(6).detached&&t.touch(6).action==Thrust);
        t.receive(Slash,Leg,1,1,false,0);
        t.receive(Slash,Leg,1,1,false,0);
        assert(t.legLost&&t.hop>0&&t.touch(8).detached);
        t.receive(Slash,Leg,1,1,false);
        t.receive(Slash,Leg,1,1,false);
        assert(t.touch(10).right&&t.touch(10).detached&&t.bothLegsLost);
        t.hp=1;t.receive(Slash,Head,1,1,false);
        assert(!t.hp&&t.touch(11).finalBlow&&!t.freeToAct());
        assert(t.receive(Slash,Head,1,1,false)<0&&t.touchSerial==11);
        game.round();
        assert(!t.touchSerial&&!t.bleedRight&&!t.touch(1).serial);
        t.loseFoot(true);
        assert(t.touchSerial==1&&t.touch(1).foot&&t.touch(1).right&&t.touch(1).detached);
        ++samples;
    }
    std::printf("Contact receipt: %d dual-role sequences passed\n",samples);
}
