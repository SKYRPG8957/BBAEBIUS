#include "../Source/BBAEBIUS/Saddle.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

using namespace Sand;
int main(){
    for(int hz:{30,60,120}){
        Game game{};
        game.field=true;game.level=4;game.round();
        const float dt=1.f/hz;
        Saddle s;
        RiderBalance balance;
        RiderPose posture;
        auto sample=[&](float seconds,float phase,const SaddleMotion* support=nullptr){
            s.step(game,seconds,phase);
            posture=s.drive.evaluate(balance,support);
        };
        for(int i=0;i<hz;++i){
            game.roundTime=i*dt;
            game.a.face=dir(Tau*.5f-.5f+i*dt);
            game.a.stride=game.a.face;
            game.a.speed=Game::Gallop;
            sample(dt,2.7f*game.roundTime);
            assert(posture.back.bank>=0&&posture.back.bank<.21f);
        }
        auto p=posture;
        assert(p.back.bank>.12f&&p.pelvis.right>2);
        assert(p.rightFoot.up>p.leftFoot.up);
        sample(0,0);
        assert(p.back.bank==posture.back.bank);
        game.roundTime=0;game.a.speed=0;
        sample(dt,0);
        assert(!posture.back.bank&&!posture.pelvis.up);
        game.a.speed=9;sample(dt,0);
        SaddleMotion support{};
        support.seat.up=5.5f;support.leftStirrup.up=3.0f;support.rightStirrup.up=4.3f;
        for(int k=0;k<hz;++k)sample(dt,0,&support);
        assert(posture.contactWeight==1&&posture.pelvis.up==support.seat.up);
        assert(posture.leftFoot.up==3.f&&posture.rightFoot.up==4.3f);
        sample(dt,0);
        assert(posture.contactWeight==1);
        game.a.mounted=false;sample(dt,0);
        assert(!posture.pelvis.forward&&!posture.back.pitch);
        std::printf("Saddle %d Hz through +/-pi: %.4f rad, outside stirrup %.3f cm lower\n",
            hz,p.back.bank,p.rightFoot.up-p.leftFoot.up);
    }
}
