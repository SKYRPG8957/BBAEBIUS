#define BBAEBIUS_EVADE_ONLY
#include "../Source/BBAEBIUS/Performer.inl"
#undef BBAEBIUS_EVADE_ONLY
#include <cassert>
#include <cstdio>
#include <initializer_list>
using namespace Sand;

int main(){
    for(float ready:{0.f,.48f,.54f,.61f,.85f,1.f}){
        CombatStep::Pose p{};
        assert(cowerCarry(p,ready)==ready);
        p.duck=1;assert(cowerCarry(p,ready)==ready);
        p={};p.slide=1;assert(cowerCarry(p,ready)==ready);
        p={};p.land=1;assert(cowerCarry(p,ready)==ready);
        p={};p.jump=1;assert(cowerCarry(p,ready)==ready);
    }
    for(int hz:{30,60,120}){
        DuelNerve n;
        n.enter(DuelNerve::Move::Fold,4.35f);
        float last=.85f,peak=0;
        int free=0;
        for(int i=0;i<=5*hz;++i){
            const float age=float(i)/hz;
            n.age=age;
            CombatStep::Pose p{};
            p.fold(n.sink(),age);
            const float carry=cowerCarry(p,.85f);
            peak=fmaxf(peak,fabsf(carry-last)*hz);
            assert(carry>=0&&carry<=.85f&&cowerCarry(p,0)==0);
            if(age<1)assert(carry<=last);
            if(age>3)assert(carry>=last);
            if(p.duck==1){++free;assert(carry==0);}
            last=carry;
        }
        // The unguarded arm interpolator in Performer moves at 5 per second.
        assert(free>=2*hz&&peak<5&&last==.85f);
        printf("%d Hz no combat-ready IK for %.3f s, peak %.3f/s\n",hz,float(free)/hz,peak);
    }
}
