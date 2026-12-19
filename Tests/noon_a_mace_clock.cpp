#include "../Source/BBAEBIUS/RivalRhythm.h"
#include <cassert>
#include <cmath>
#include <cstdio>
using namespace Sand;
static float duration(float hold,int action,BladeLine line,bool ai=false){
    Fighter f;
    f.weapon=1;f.charging=hold;f.held=action==Smash?Heavy:Light;
    f.start(action,hold,ai,line);
    assert(fabsf(f.swing-f.wind-.38f)<.0001f&&f.cool>f.swing);
    assert(f.charging==0&&!f.held);
    return f.wind;
}
int main(){
    for(int hz:{30,60,120,240}){
        float previous=1;
        for(int n=0;n<=hz;++n){
            float t=n/float(hz),charge=cap(t*1.4f);
            float wind=duration(charge,Smash,BladeLine::Free);
            assert(wind>=.2899f&&wind<=previous+.00001f);
            assert(wind+t>=.5249f&&wind+t<=.5251f+fmaxf(t-.235f,0));
            assert(fabsf(wind-duration(charge,Swing,BladeLine::High))<.00001f);
            previous=wind;
            for(auto l:{BladeLine::FromRight,BladeLine::FromLeft,BladeLine::LowLeft,BladeLine::LowRight})
                assert(fabsf(duration(charge,Smash,l)-(.145f+.11f*charge))<.0001f);
        }
        std::printf("%d Hz minimum draw + stroke %.3f s, charged release %.3f s\n",
            hz,duration(0,Smash,BladeLine::Free),previous);
    }
    Fighter f;f.weapon=1;
    assert(f.overhandMace(Smash,BladeLine::Free));
    for(auto act:{Slash,Thrust,Trip,Net,Bash})assert(!f.overhandMace(act,BladeLine::High));
    for(auto kit:{School::Hoplomachus,School::Murmillo,School::Secutor,School::Thraex,School::Retiarius}){
        f.school=kit;assert(!f.overhandMace(Smash,BladeLine::High));
    }
    f.school=School::Open;f.mounted=true;assert(!f.overhandMace(Smash,BladeLine::High));
    f.mounted=false;f.gear.weaponBroken=true;assert(!f.overhandMace(Smash,BladeLine::High));
    assert(fabsf(duration(1,Smash,BladeLine::High,true)-.64f)<.0001f);
    f.gear.weaponBroken=false;f.charging=.25f;f.start(Smash,.25f,false);
    assert(f.maceHeld>.17f);f.interrupt();f.start(Swing,.16f,false,BladeLine::FromLeft);
    assert(f.maceHeld==0&&f.wind<.17f);
}
