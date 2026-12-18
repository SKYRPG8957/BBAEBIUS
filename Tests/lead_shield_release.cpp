#include "../Source/BBAEBIUS/GladiatorGear.h"
#define BBAEBIUS_SHIELD_SUPPORT_ONLY
#include "../Source/BBAEBIUS/ShieldBody.inl"
#undef BBAEBIUS_SHIELD_SUPPORT_ONLY
#include <cassert>
#include <cstdio>

namespace {
using namespace Sand;
void compare(School kind,bool distant){
    const bool tower=kind==School::Murmillo||kind==School::Secutor;
    assert(FShieldSupport::Rails(kind)==tower);
    Mesh m;secondaryGear(m,kind,-1,distant);
    ShieldHull original,chosen;
    original.fit(m);
    FShieldSupport::Released(chosen,m,kind,distant);
    if(tower){
        // Preserve ordering as well as the support cloud supplied to Chaos.
        assert(chosen.points.size()==original.points.size());
        for(size_t i=0;i<original.points.size();++i){
            const V a=original.points[i],b=chosen.points[i];
            assert(a.x==b.x&&a.y==b.y&&a.z==b.z);
        }
    }else{
        ShieldHull candidate=original;
        FShieldSupport::Complete(candidate,m,kind,distant);
        assert(candidate.points.size()==chosen.points.size());
        if(!distant)assert(chosen.points.size()>original.points.size());
        for(int i=0;i<96;++i)for(float z:{-8.f,-4.f,-.11f,.11f,4.f,8.f}){
            const V up=(dir(Tau*i/96)+Up*z).unit();
            assert(chosen.minHeight(up)==candidate.minHeight(up));
            assert(chosen.minHeight(up)<=original.minHeight(up));
        }
    }
}
}
int main(){
    for(auto kit:{School::Open,School::Hoplomachus,School::Thraex,School::Murmillo,School::Secutor})
        for(bool distant:{false,true})compare(kit,distant);
    std::puts("Shield release: four original tower hulls, six refined round hulls.");
}
