#include "../Source/BBAEBIUS/StrikePath.h"
#include "../Source/BBAEBIUS/ArmorResponse.h"
#ifdef BBAEBIUS_GEAR_C09
#define BBAEBIUS_EDGE_TEST
#include "../Source/BBAEBIUS/EdgeRig.inl"
#undef BBAEBIUS_EDGE_TEST
#endif
namespace Sand {
#include "../Source/BBAEBIUS/GearStress.h"
}
#include <cassert>
#include <cstdio>
#include <initializer_list>
#include <limits>

using namespace Sand;
namespace {
using G=GearStress;
using W=G::Weapon;
using M=G::Material;
struct Pair {
    G a,b;
    Pair(){a.equip(7,0,11,12);b.equip(7,1,21,22);}
    G::Result apply(const G::Input& i){return a.strike(b,i);}
};
G::Input sample(float radius,float speed,W weapon=W::Sword){
    G::Input i;
    i.bout=7;i.owner=0;i.victim=1;i.swing=1;i.weaponId=11;i.shieldId=22;
    i.touch.point={radius,0,.09f};i.touch.normal=Up;i.touch.relative=Up*(-speed);
    i.touch.time=.51f;i.touch.shield=true;i.touch.blade=.93f;
    i.hand=i.touch.point+V{-1.03f,0,.033f};i.tip=i.hand+V{1.14f,0,0};
    i.cutAxis={0,1,0};i.weapon=weapon;
    return i;
}
void shield(){
    Pair wood,metal,parry,spread,centre,edge;
    auto i=sample(.21f,12,W::Mace);
    i.hand.x+=.17f;i.tip.x=i.hand.x+.94f;
    auto j=i;j.material=M::Metal;
    auto p=i;p.parry=true;
    const auto first=wood.apply(i),plate=metal.apply(j),deflect=parry.apply(p);
    assert(first.accepted&&first.dent>0&&!first.crack&&!first.shieldBroke);
    assert(plate.ring>first.ring&&plate.dent>0&&metal.b.shieldWear<wood.b.shieldWear);
    assert(deflect.energy<first.energy&&deflect.recoil<first.recoil&&parry.b.shieldWear<wood.b.shieldWear);
    ArmorResponse dents;
    dents.equip(7,22,ArmorPart::Shield);
    assert(dents.strike(7,22,1,first.local,first.dent));
    assert(dents.sample(first.local.point,.005f).offset.z<0);
    auto c=sample(0,12,W::Mace),e=sample(.34f,12,W::Mace);
    assert(centre.apply(c).accepted&&edge.apply(e).rim>.95f);
    assert(edge.b.shieldWear>centre.b.shieldWear);
    float crack=0;
    spread.apply(i);
    int n=1;
    while(!wood.b.shieldBroken&&n<12){
        i.swing=j.swing=++n;
        const auto r=wood.apply(i),m=metal.apply(j);
        assert(r.accepted&&r.crack>=crack&&!m.crack);
        if(r.shieldBroke)assert(crack>0);
        crack=r.crack;
        const V old=i.touch.point;
        auto different=i;
        different.touch.point=dir(Tau*(n-1)/5.f)*.21f+Up*.09f;
        const V move=different.touch.point-old;
        different.hand=i.hand+move;different.tip=i.tip+move;
        assert(spread.apply(different).accepted);
    }
    assert(wood.b.shieldBroken&&wood.b.shieldWear==1&&n>=3&&n<12);
    assert(!wood.a.weaponBroken&&!spread.b.shieldBroken&&!metal.b.shieldBroken);
    ++i.swing;assert(!wood.apply(i).accepted);
    wood.b.equip(7,1,21,22);
    assert(wood.b.shieldBroken);
    wood.b.equip(7,1,21,23);
    assert(!wood.b.shieldBroken&&wood.b.shieldWear==0&&!wood.apply(i).accepted);
    i.shieldId=23;assert(wood.apply(i).accepted);
    std::printf("wood failure on %d, distributed %.3f, metal %.3f\n",n,
        spread.b.shieldWear,metal.b.shieldWear);
}
void blade(){
    auto i=sample(.34f,14);
    for(int mode=0;mode<9;++mode){
        Pair g;
        auto weak=i;
        if(mode==0)weak.cutAxis=Up; // edge aligned
        if(mode==1)weak.cutAxis={}; // unknown
        if(mode==2)weak.cutAxis={1,0,0}; // longitudinal axis is not an edge
        if(mode==3){weak.hand.x+=.84f;weak.tip.x+=.84f;}
        if(mode==4){weak.hand=weak.touch.point+Up*1.02f;weak.tip=weak.hand-Up*1.14f;}
        if(mode==5)weak.parry=true;
        if(mode==6)weak.touch.relative={17,0,-1};
        if(mode==7)weak=sample(.22f,16);
        if(mode==8)weak=sample(.34f,5);
        for(int j=0;j<3;++j){
            weak.swing=j+1;
            const auto r=g.apply(weak);
            assert(r.accepted&&!r.weaponBroke&&!r.sideLoad&&!g.a.weaponWear);
            if(mode==6)assert(r.scrape>0&&r.dent==0&&g.b.shieldWear==0);
        }
    }
    Pair g;
    auto r=g.apply(i);
    assert(r.accepted&&r.sideLoad>.95f&&!r.weaponBroke&&g.a.weaponWear>0);
    const float first=g.a.weaponWear;
    for(int j=0;j<240;++j)assert(!g.apply(i).accepted&&g.a.weaponWear==first);
    ++i.swing;r=g.apply(i);
    assert(r.accepted&&r.weaponBroke&&!r.shieldBroke&&g.a.weaponBroken&&g.a.weaponWear==1);
    ++i.swing;assert(!g.apply(i).accepted);
    const float shieldWear=g.b.shieldWear;
    g.a.equip(7,0,13,12);
    assert(!g.a.weaponBroken&&g.a.weaponWear==0&&!g.apply(i).accepted);
    i.weaponId=13;assert(g.apply(i).accepted&&g.b.shieldWear>shieldWear);
    g.a.equip(8,0,13,12);g.b.equip(8,1,21,22);
    assert(!g.b.shieldWear&&!g.a.weaponWear&&!g.apply(i).accepted);
    i.bout=8;i.swing=1;assert(g.apply(i).accepted);
    std::printf("blade flat on rim %.3f then failure, edge/axial/near grip/unknown 0\n",first);
}
void reject(){
    Pair g;
    const auto valid=sample(.34f,14);
    const float bad=std::numeric_limits<float>::quiet_NaN();
    for(int mode=0;mode<17;++mode){
        auto i=valid;
        switch(mode){
            case 0:i.touch.time=2;break;
            case 1:i.touch.time=bad;break;
            case 2:i.touch.relative=Up;break;
            case 3:i.touch.relative={20,0,0};break;
            case 4:i.touch.shield=false;break;
            case 5:i.weapon=W::Net;break;
            case 6:i.material=M::Bare;break;
            case 7:i.touch.point.x=bad;break;
            case 8:i.touch.normal={};break;
            case 9:i.touch.relative.y=std::numeric_limits<float>::infinity();break;
            case 10:i.tip=i.hand;break;
            case 11:i.cutAxis.z=bad;break;
            case 12:i.shieldId++;break;
            case 13:i.victim=3;break;
            case 14:i.touch.point.x=1;break;
            case 15:i.kit=School::Retiarius;break;
            case 16:i.weaponId=0;break;
        }
        assert(!g.apply(i).accepted&&!g.a.weaponWear&&!g.b.shieldWear);
    }
    auto extreme=valid;extreme.touch.relative=Up*(-100000.f);
    const auto r=g.apply(extreme);
    assert(r.accepted&&r.energy<=550&&r.dent<=1&&r.recoil<=1&&r.sideLoad<=1&&
           !r.weaponBroke&&!r.shieldBroke);
    auto stale=valid;stale.swing=0;assert(!g.apply(stale).accepted);
    G other;other.equip(7,2,31,32);
    auto next=valid;next.victim=2;next.shieldId=32;
    assert(g.a.strike(other,next).accepted&&!g.a.strike(other,next).accepted);
    assert(G::weaponFor(School::Open,true)==W::Mace);
    assert(G::weaponFor(School::Secutor,true)==W::Sword);
    assert(G::weaponFor(School::Hoplomachus,false)==W::Pole);
}
#ifdef BBAEBIUS_GEAR_C09
// C09a's real active window and nine guard strips. No mocked hit location.
void activeWindow(int hz,bool parry){
    Pair g;
    Fighter f;f.face={1,0};f.start(Slash,.5f,false);
    StrikePath::Action act;
    act.bout=7;act.owner=0;act.victim=1;act.swing=1;act.power=.5f;
    act.active=act.guarding=true;act.parry=parry;
    const G::Frame shield{{.81f,-.02f,1},Up,{-1,0,0},{0,-1,0}};
    const float dt=1.f/hz;
    MeasuredStrike path;
    V previous;
    int hits=0;
    for(int k=0;k<hz/7;++k){
        const float t=k*dt;
        MeasuredStrike::Pose p;
        f.swing=p.remaining=.47f-t;
        p.motion=AttackMotion::pose(f,0);
        const V hand{0,-.69f+t*12,1};
        p.frame.hand=hand;
        auto& rig=p.frame.rig;
        rig.blade={hand+V{.115f,0,0},hand+V{1.14f,0,0},.033f};
        auto world=[&](V v){return shield.origin+shield.x*v.x+shield.y*v.y+shield.z*v.z;};
        for(int i=0;i<9;++i){
            auto strip=FallingBlade::guard(School::Murmillo,i);
            strip.a=world(strip.a);strip.b=world(strip.b);
            rig.body[rig.count++]={strip,-2-i,Arm,false,false,true};
        }
        StrikePath::Hit h;
        if(path.sample(act,k+1,p,dt,h)){
            const V at=mix(previous,hand,h.touch.time);
            const auto i=G::measured(h,shield,at,at+V{1.14f,0,0},Up,W::Sword,School::Murmillo,11,22);
            const auto r=g.apply(i);
            assert(i.parry==parry&&r.accepted&&r.dent>0&&!r.weaponBroke&&!r.shieldBroke);
            assert(fabsf(r.local.closing-12)<.003f&&r.local.normal.z>.99f);
            assert(!g.apply(i).accepted);
            ++hits;
        }
        previous=hand;
    }
    assert(hits==1);
    std::printf("C09a %d Hz parry %d one guard, shield %.4f\n",hz,int(parry),g.b.shieldWear);
}
#endif
void measured(int hz,bool reversed){
    Pair g;
    G& a=reversed?g.b:g.a;
    G& b=reversed?g.a:g.b;
    StrikePath path;
    StrikePath::Action act;
    act.bout=7;act.owner=a.owner;act.victim=b.owner;act.swing=1;
    act.active=act.guarding=true;act.power=.75f;
    StrikePath::Frame previous{};
    const float dt=1.f/hz;
    int accepted=0;
    for(int step=0;step<=hz/6;++step){
        const float t=step*dt;
        StrikePath::Frame current;
        current.hand={0,-.85f+16*t,1.2f};
        current.rig.blade={current.hand+V{.115f,0,0},current.hand+V{1.14f,0,0},.033f};
        V centre{1.03f,-.4f+2*t,1.2f};
        current.rig.body[0]={{centre,centre,.07f},-3,Arm,false,false,true};
        current.rig.count=1;
        StrikePath::Hit h;
        if(step&&path.sample(act,previous,current,dt,h)){
            const V hand=mix(previous.hand,current.hand,h.touch.time);
            const float now=t-dt+h.seconds;
            G::Frame frame{{.69f,-.4f+2*now,1.2f},{1,0,0},{0,0,1},{0,-1,0}};
            const auto adapter=[&](){
                return G::measured(h,frame,hand,hand+V{1.14f,0,0},Up,W::Sword,School::Open,
                                   a.weaponId,b.shieldId);
            };
            const auto request=adapter();
            const auto r=a.strike(b,request);
            assert(r.accepted&&!r.shieldBroke&&!r.weaponBroke);
            assert((r.local.point-V{.34f,0,.07f}).len()<.0003f);
            assert(fabsf(r.local.closing-14.f)<.001f&&fabsf(r.lever-1.03f)<.0002f);
            assert(fabsf(r.energy-93.1f)<.02f&&fabsf(a.weaponWear-.56f)<.001f);
            for(int i=0;i<hz;++i)assert(!a.strike(b,request).accepted);
            h.kind=StrikePath::Kind::Parry;assert(adapter().parry);
            h.kind=StrikePath::Kind::SideCut;assert(!adapter().touch.valid());
            h.kind=StrikePath::Kind::Guard;frame.z=frame.y;assert(!adapter().touch.valid());
            ++accepted;
        }
        previous=current;
    }
    assert(accepted==1);
    std::printf("C03 %d Hz owner %u one guard, blade %.3f, shield %.3f\n",hz,a.owner,a.weaponWear,b.shieldWear);
}
}
int main(){
    shield();blade();reject();
    for(int hz:{30,60,120,144}){
        measured(hz,false);measured(hz,true);
#ifdef BBAEBIUS_GEAR_C09
        activeWindow(hz,false);activeWindow(hz,true);
#endif
    }
}
