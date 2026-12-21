#include "../Source/BBAEBIUS/WetEdge.h"
#include "../Source/BBAEBIUS/GladiatorGear.h"
#include <cassert>
#include <cstdio>
#include <limits>
using namespace Sand;

static Fighter::Touch contact(int kind,float place){
    Fighter::Touch h{};
    h.action=kind;h.serial=19;h.depth=.64f;h.load=.78f;h.protection=.07f;
    h.measured.time=.29f;h.measured.blade=place;h.measured.velocity=9.8f;
    return h;
}
static void deposited(School school,int part,float fraction,int action,int gear=0){
    Mesh original,film;
    primaryGear(original,school,false,gear,true);
    WetEdge edge;
    auto h=contact(action,fraction);
    assert(edge.press(school,false,part,h,{0,4,2}));
    const auto& mark=edge.marks[0];
    FallingBlade::Frame shape{};
    FallingBlade::weapon(shape,school,false);
    const auto point=shape.edge(part).at(fraction);
    assert(edge.sample(point).density>0);
    for(int i=0;i<original.size;i+=3){
        auto* v=original.data+i;
        edge.coat(film,v[0].p,v[1].p,v[2].p,v[0].n+v[1].n+v[2].n);
    }
    assert(film.size>=18&&film.size<=30000&&film.size%3==0);
    float nearest=4,far=0;
    for(int i=0;i<film.size;++i){
        const auto& v=film.data[i];
        nearest=fminf(nearest,(v.p-point).len());
        far=fmaxf(far,(v.p-mark.centre).len());
        assert(fabsf(v.n.len()-1)<.0002f&&v.p.z>=(edge.pole?1.404f:.12f));
        assert((v.color>>16)>((v.color>>8)&255)*2);
    }
    printf("school %d piece %d, %d vertices, near %.3f far %.3f\n",int(school),part,film.size,nearest,far);
    assert(nearest<.031f&&far<.48f);
    if(school==School::Retiarius&&part!=0)assert(edge.sample({0,0,point.z}).density<0);
}
static void gravity(int rate,float tilt){
    WetEdge edge;
    auto h=contact(Slash,.52f);
    assert(edge.press(School::Secutor,false,0,h,{-1,1,0}));
    int drops=0;
    const auto emit=[&](V spot,float ink,int ordinal){
        assert(spot.z>.28f&&spot.z<.9f&&ink>.35f&&ordinal>0);++drops;
    };
    assert(!edge.step(0,0,Up*tilt,emit)&&drops==0);
    for(int i=0;i<3*rate;++i)edge.step(1.f/rate,0,Up*tilt,emit);
    assert(drops==4&&fabsf(edge.marks[0].run-.058f*tilt)<.0003f);
    for(int i=0;i<12*rate;++i)edge.step(1.f/rate,1,Up*tilt,emit);
    assert(drops==4&&edge.sample(edge.marks[0].centre).density<0);
}
static void successive(){
    Mesh steel,film;
    primaryGear(steel,School::Open,false,0,true);
    WetEdge edge;
    for(int k=0;k<8;++k){
        const float at=k>=7?.98f:(k%5)*.19f+.08f;
        auto h=contact(k==7?Thrust:Slash,at);
        h.serial+=unsigned(k);
        assert(edge.press(School::Open,false,0,h,{0,k%2?5.f:-5.f,-1}));
        assert(edge.marks[k%5].skew*(k%2?1:-1)>0);
        film.size=0;
        float height=0;
        for(int i=0;i<steel.size;i+=3){
            const auto* p=steel.data+i;
            edge.coat(film,p[0].p,p[1].p,p[2].p,p[0].n+p[1].n+p[2].n);
        }
        assert(film.size>0&&film.size<29994);
        for(int i=0;i<film.size;++i)height=fmaxf(height,film.data[i].p.z);
        if(k==7)assert(height>1.08f);
    }
    assert(edge.count==WetEdge::Capacity);
    auto h=contact(Slash,1);
    WetEdge chip;
    assert(chip.press(School::Open,false,0,h,Up,false,true));
    assert(chip.marks[0].centre.z<.48f);
    assert(!chip.press(School::Hoplomachus,false,0,h,Up,false,true));
    assert(!chip.press(School::Open,false,0,h,Up,true));
    assert(!chip.press(School::Open,false,0,h,{std::numeric_limits<float>::infinity(),0,0}));
}
int main(){
    successive();
    for(int i=0;i<12;++i){
        auto h=contact(i==5?Smash:i==6?Swing:Slash,.56f);
        h.straw=i==0;h.guarded=i==1;h.parried=i==2;h.measured.shield=i==3;
        if(i==4)h.depth=0;
        if(i==7)h.measured.time=2;
        if(i==8)h.measured.blade=std::numeric_limits<float>::quiet_NaN();
        if(i==9)h.load=1.5f;
        WetEdge e;
        assert(!e.press(School::Open,i==10,i==11?4:0,h,Up));
        assert(!e.count);
    }
    WetEdge net;
    auto h=contact(Thrust,.8f);
    h.measured.time=2;
    assert(net.press(School::Hoplomachus,false,0,h,Up,true));
    assert(net.marks[0].centre.z>1.6f);
    for(int i=0;i<12;++i)net.press(School::Hoplomachus,false,0,h,Up,true);
    assert(net.count==WetEdge::Capacity);
    for(int hz:{24,30,60,120})for(float tilt:{-1.f,0.f,1.f})gravity(hz,tilt);
    deposited(School::Open,0,.3f,Slash);
    deposited(School::Secutor,0,.85f,Slash);
    deposited(School::Murmillo,0,.99f,Thrust);
    deposited(School::Hoplomachus,0,.86f,Thrust);
    for(int k=0;k<3;++k){
        deposited(School::Thraex,k,.63f,Slash);
        deposited(School::Retiarius,k,.79f,Thrust);
    }
    puts("Wet steel: resolved surfaces, curved edges, isolated tines, blocks, hosts, gravity, wash and frame invariance OK");
}
