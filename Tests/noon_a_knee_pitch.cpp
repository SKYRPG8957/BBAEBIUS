#define BBAEBIUS_GRIP_TEST
#include "../Source/BBAEBIUS/Armory.inl"
#include <cassert>
#include <cstdio>
#include <initializer_list>
using namespace Sand;
int main(){
    using L=AttackMotion::Line;
    FallingBlade::Frame local;
    FallingBlade::weapon(local,School::Open,false);
    float maxRate=0;
    for(int hz:{30,60,120})for(int pose:{0,1})for(int heading=0;heading<8;++heading){
        Fighter f;
        f.held=1;f.face=dir(heading*.785398f);
        f.cut=BladeLine::LowLeft;
        const V axis=f.face*cosf(.56f)-Up*sinf(.56f);
        const V p=f.face*.34f+f.face.right()*.28f;
        float last=pose?.13f:.26f;
        for(int i=1;i<=hz/8;++i){
            const float t=float(i)/hz;
            f.chamber=cap(t/.15f);
            f.posture.pose.duck=pose?0.f:1.f;
            f.posture.pose.slide=pose?CombatStep::ease((t+.017f)/.095f):0;
            const float z=pose?.935f-.63f*CombatStep::ease(t/.104f):.55f;
            auto zAt=[&](){return BladeMount::footCut(f,f.face,p+Up*z,axis,local,L::Low);};
            auto v=zAt();
            const float pitch=asinf(v.z);
            const float rate=fabsf(pitch-last)*hz;
            assert(rate<24&&fabsf(v.len()-1)<.0001f);
            maxRate=fmaxf(maxRate,rate);
            last=pitch;
            f.swing=.48f;
            auto active=zAt();f.held=0;
            assert((active-zAt()).len()<.00001f);
            f.swing=0;
            if(f.chamber>=.4f)assert((v-zAt()).len()<.00001f);
            f.held=1;
        }
    }
    printf("low pitch entry, rate %.2f rad/s, held only\n",maxRate);
}
