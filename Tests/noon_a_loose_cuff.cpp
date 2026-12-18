#define BBAEBIUS_NECK_GEOMETRY_ONLY
#include "../Source/BBAEBIUS/Performer.inl"
#undef BBAEBIUS_NECK_GEOMETRY_ONLY
#define BBAEBIUS_GRIP_TEST
#include "../Source/BBAEBIUS/Armory.inl"
#undef BBAEBIUS_GRIP_TEST
#include <cassert>
#include <cstdio>
#include <initializer_list>
using namespace Sand;

namespace {
const V axis=V{-.037f,-.082f,-.297f}.unit();
void resting(School school,int gear){
    const auto cut=RivalDress::cut(school,gear);
    const V shoulder=V{-.017f,-.207f,-.043f}.unit();
    const V n=(axis*.61f+shoulder*.52f).unit()*(-1);
    Mesh uncut,loose,collar;
    cut.shoulder(uncut,-1);
    assert(LooseSleeve::open(uncut,n,axis,cut,.06f,loose,collar));
    float least=1.f;
    // Ground setup has the box's local Y pointing down. Sweep the
    // forearm across five bends while retaining the same upper-arm fit.
    for(float side:{-.6f,-.3f,0.f,.3f,.6f}){
        const V elbow=axis*.31f,tip=elbow+V{1,side,-.35f}.unit()*.29f;
        const auto fit=LooseFit::fit({},elbow,{tip},true,false,false);
        assert(fit.count==4&&fit.half.y==.086f);
        float clearance=1.f;
        for(int k=0;k<loose.size;++k){
            const V p=fit.box.point(loose.data[k].p);
            clearance=fminf(clearance,fit.half.y-p.y);
        }
        assert(clearance>.001f&&clearance<.006f);
        least=fminf(least,clearance);
    }
    std::printf("school %d gear %d, minimum cloth clearance %.2f mm\n",
        int(school),gear,least*1000);
}
void profile(){
    const V x=cross(axis,V{1,0,0}).unit(),y=cross(axis,x);
    auto sample=[&](float a){
        const V u=x*cosf(a)+y*sinf(a);
        return LooseSleeve::tailor({u*.0925f+axis*.12f,u,Gold},axis);
    };
    for(int i=0;i<128;++i){
        const float a=Tau*i/128;
        const Vertex v=sample(a);
        const V along=(sample(a+.001f).p-sample(a-.001f).p).unit();
        assert(fabsf(dot(along,v.n))<.002f&&fabsf(v.n.len()-1)<.0001f);
        assert(fabsf(dot(v.p,axis)-.12f)<.00001f&&v.color==Gold);
        const float r=(v.p-axis*.12f).len();
        // Keep the 88 mm broad region covered on the opposite side.
        if(i>=36&&i<=44)assert(r>.089f);
        if(i<16||i>72)assert(r<.086f);
    }
}
}
int main(){
    profile();
    for(School s:{School::Open,School::Thraex,School::Slinger,School::Retiarius,
                  School::Hoplomachus,School::Secutor,School::Murmillo})resting(s,0);
    resting(School::Murmillo,RivalDress::Champion);
}
