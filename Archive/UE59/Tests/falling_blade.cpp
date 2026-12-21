#include "../Source/BBAEBIUS/FallingBlade.h"
#include "../Source/BBAEBIUS/Duel.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>

using namespace Sand;
using Frame=FallingBlade::Frame;
using Region=FallingBlade::Region;

static Frame pose(float t,float radians=9.5f){
    Frame p;
    p.sequence=1;p.level=1;p.time=t;
    p.blade={{0,0,.12f},dir((t-.11f)*radians)*1.07f+Up*.12f,.033f};
    return p;
}
static Contact pass(int hz,bool shield,int zone=Leg,int bone=11,float radians=9.5f){
    FallingBlade sweep;
    Contact result;
    int reported=0;
    for(int tick=0;tick<hz*.221f;++tick){
        float u=float(tick)/hz;
        auto f=pose(u,radians);
        // A moving capsule crosses the rotational arc. Reverse the array
        // order during the swing to represent removal of a different limb.
        Region foot={{{.94f,.075f-.4f*u,.065f},{.94f,.075f-.4f*u,.203f},.075f},bone,zone,true,bone==11};
        Region behind={{{.81f,.24f,.07f},{.81f,.24f,.25f},.066f},18,Leg,false,true};
        f.body[0]=tick%2?foot:behind;
        f.body[1]=tick%2?behind:foot;
        f.count=2;
        if(shield)f.body[f.count++]={{{.76f,-.14f,.01f},{.76f,-.14f,.4f},.05f},-4,Arm,false,false,true};
        Contact hit;
        if(sweep.sample(f,1.f/hz,hit)){
            reported++;
            result=hit;
        }
    }
    assert(reported<=1);
    return result;
}

int main(){
    for(int hz:{30,60,120}){
        Game g;g.field=true;g.round();
        g.a.p={};g.b.p={.94f,0,0};
        g.a.topple(.89f);
        auto hit=pass(hz,false);
        assert(hit.valid()&&hit.foot&&hit.right&&hit.bone==11&&!hit.shield);
        assert(hit.closing>8.f&&hit.blade>.8f&&hit.velocity>8.f);
        assert(g.fallHit(g.a,g.b,hit));
        assert(g.b.hp>0&&g.b.ankle&&g.b.rightFoot&&g.b.trauma.falling());
        auto health=g.b.hp;
        assert(!g.fallHit(g.a,g.b,hit)&&g.b.hp==health);
        g.a.trauma.sequence++;
        assert(!g.fallHit(g.a,g.b,hit)); // destroyed contact
        g.round();g.a.topple(.92f);g.b.block=true;
        auto rim=pass(hz,true);
        assert(rim.valid()&&rim.shield&&rim.bone==-2&&!rim.foot&&rim.zone==Arm);
        assert(g.fallHit(g.a,g.b,rim));
        assert(!g.b.ankle&&g.b.hp==g.b.maxHp&&g.b.guard<100);
        assert(g.cues.metal[0].onset&&g.cues.metal[0].hitSound>0);
        g.round();g.b.topple(.92f);
        assert(!g.fallHit(g.b,g.a,rim));
        g.a.block=true;g.a.parry=.18f;
        int before=g.parries;
        assert(g.fallHit(g.b,g.a,rim));
        assert(g.parries==before+1&&g.a.hp==g.a.maxHp&&g.perfect>0&&g.b.stun>0);
        assert(!g.fallHit(g.b,g.a,rim)&&g.parries==before+1);
        for(int zone:{Head,Chest,Arm,Leg}){
            g.round();g.a.topple(.86f);
            auto other=pass(hz,false,zone,zone==Head?4:zone==Chest?2:zone==Arm?7:10);
            assert(other.valid()&&other.zone==zone&&!other.foot);
            assert(g.fallHit(g.a,g.b,other)&&g.b.lastZone==zone);
            assert(g.b.lastBone==other.bone&&!g.b.ankle);
        }
        assert(!pass(hz,false,Leg,11,.55f).valid());
        std::printf("Fall %d Hz rotational contact %.3f m/s at %.3f, shield precedence, all zones, one per fall OK\n",
            hz,hit.velocity,hit.blade);
    }
    FallingBlade sweep;
    auto a=pose(.06f),b=pose(.12f);
    Region axis={{{.92f,-.083f,.03f},{.92f,-.083f,.35f},.08f},11,Leg,true,true};
    a.body[0]=b.body[0]=axis;a.count=b.count=1;
    Contact hit;
    assert(!sweep.sample(a,.06f,hit));
    b.sequence++;
    assert(!sweep.sample(b,.06f,hit));
    b.time+=.06f;
    b.blade.a.x+=5;b.blade.b.x+=5;
    assert(!sweep.sample(b,.06f,hit));
}
