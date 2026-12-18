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

// A weak moving graze, an existing overlap, and two fresh targets all
// occupy this tick. The first valid one wins independent of array order.
static void earliest(){
    auto frame=[](float u,bool tie){
        Frame f;
        f.time=u*.05f;
        f.sequence=1;f.bout=1;
        const float y=-.2f+.4f*u;
        f.blade={{0,y,0},{1,y,0},.02f};
        auto add=[&](float x,float offset,int bone,bool shield=false){
            f.body[f.count++]={{{x,offset,-.2f},{x,offset,.2f},.05f},bone,shield?Arm:Chest,false,false,shield};
        };
        add(.1f,-.22f,2);
        add(.2f,-.12f+.364f*u,1);
        add(.8f,.10f,3);
        add(.9f,tie?.10f:.14f,-5,true);
        return f;
    };
    for(bool tie:{false,true}){
        FallingBlade sweep;
        auto a=frame(0,tie),b=frame(1,tie);
        Contact hit;
        assert(!sweep.sample(a,.05f,hit)&&sweep.sample(b,.05f,hit));
        assert(hit.shield==tie&&hit.bone==(tie?-2:3));
        assert(fabsf(hit.time-.575f)<.0001f&&fabsf(hit.closing-8)<.001f);
        assert(fabsf(hit.blade-(tie?.9f:.8f))<.0001f);
        assert(fabsf(hit.point.y-.05f)<.0001f&&hit.normal.y<-.999f);
        sweep.reset();
        assert(!sweep.sample(a,.05f,hit)&&!sweep.sample(b,.05f,hit));
        ++a.bout;++b.bout;
        assert(!sweep.sample(a,.05f,hit)&&sweep.sample(b,.05f,hit));
        ++a.sequence;++b.sequence;
        assert(!sweep.sample(a,.05f,hit)&&sweep.sample(b,.05f,hit));
    }
}

static void fullRig(){
    Frame a,b;
    a.blade={{0,-.2f,0},{1,-.2f,0},.02f};
    b.blade={{0,.2f,0},{1,.2f,0},.02f};
    b.time=.05f;
    constexpr int bones[]={1,2,4,6,7,8,9,10,11,13,14,15,16,17,18};
    for(int i=0;i<9;++i){
        Region strip={FallingBlade::guard(School::Open,i),-2-i,Arm,false,false,true};
        strip.axis.a.z+=1;strip.axis.b.z+=1;
        a.body[a.count++]=b.body[b.count++]=strip;
    }
    for(int id:bones){
        const float y=id==18?.05f:1.f;
        Region part={{{.6f,y,-.2f},{.6f,y,.2f},.05f},id,id==18?Leg:Chest,false,id==18};
        a.body[a.count++]=b.body[b.count++]=part;
    }
    assert(a.count==24&&b.count==24);
    Contact hit;
    FallingBlade sweep;
    assert(!sweep.sample(a,.05f,hit)&&sweep.sample(b,.05f,hit));
    assert(hit.bone==18&&hit.foot&&!hit.right);
    b.count=25;
    assert(!sweep.sample(b,.05f,hit));
}

static void equipment(){
    Frame f;
    FallingBlade::weapon(f,School::Open,false);
    assert(f.blade.b.z==1.14f&&f.extras==0);
    FallingBlade::weapon(f,School::Open,true);
    assert(f.blade.b.z==.94f&&f.blade.radius>.09f);
    FallingBlade::weapon(f,School::Thraex,false);
    assert(f.extras==2&&f.extra[1].b.y==.26f);
    FallingBlade::weapon(f,School::Hoplomachus,false);
    assert(f.extras==0&&f.blade.b.z==1.88f);
    FallingBlade::weapon(f,School::Retiarius,false);
    f.count=1;
    f.body[0]={{{.14f,.13f,1.62f},{.14f,.13f,1.66f},.035f},2,Chest};
    auto next=f;next.time=.05f;
    next.blade.a.x=next.blade.b.x=.28f;
    for(auto& edge:next.extra)edge.a.x=edge.b.x=.28f;
    FallingBlade sweep;
    Contact hit;
    assert(!sweep.sample(f,.05f,hit)&&sweep.sample(next,.05f,hit));
    assert(hit.point.y>.12f&&hit.bone==2);
    f.extras=next.extras=0;
    FallingBlade shaft;
    assert(!shaft.sample(f,.05f,hit)&&!shaft.sample(next,.05f,hit));
    for(auto kit:{School::Open,School::Murmillo,School::Secutor,School::Hoplomachus,School::Thraex}){
        auto middle=FallingBlade::guard(kit,4);
        float extent=middle.b.x+middle.radius;
        assert(fabsf(extent-(kit==School::Open?.35f:kit==School::Murmillo?.56f:
            kit==School::Secutor?.49f:.252f))<.0001f);
        for(int i=1;i<9;++i){
            auto a=FallingBlade::guard(kit,i-1),b=FallingBlade::guard(kit,i);
            assert(closest(a,b).dist2<=sq(a.radius+b.radius));
        }
    }
    assert(!FallingBlade::guard(School::Retiarius,4).radius);
    assert(!FallingBlade::guard(School::Slinger,4).radius);
}

static void onePerFall(){
    auto chest=pass(60,false,Chest,2),rim=pass(60,true);
    Game g;g.field=true;g.series=Series::Story;g.level=7;g.round();g.a.mounted=false;
    assert(g.card.teams());
    g.a.topple(.8f);
    assert(g.fallHit(g.a,g.b,chest));
    assert(g.hits==1&&g.hurtRival==1&&(g.contacts&2)&&!(g.blocks&2));
    const auto touch=g.b.touch(g.b.touchSerial);
    assert(touch.serial==1&&!touch.guarded&&touch.measured.valid());
    assert(touch.measured.bone==chest.bone&&!touch.measured.shield);
    assert((touch.measured.point-chest.point).len()<1e-6f);
    assert((touch.measured.relative-chest.relative).len()<1e-6f);
    g.swapFocus(g.lanes[0]);g.clearAudioEvents();
    assert(!g.fallHit(g.a,g.b,chest)&&!g.sounds&&g.hurtRival==1);
    g.b.topple(.8f);
    assert(g.fallHit(g.b,g.a,chest));
    g.swapFocus(g.lanes[0]);
    g.b.topple(.8f);
    assert(g.fallHit(g.b,g.a,chest)&&g.hurtHero==2);
    g.swapFocus(g.lanes[0]);
    assert(!g.fallHit(g.b,g.a,chest));
    g.series=Series::Classic;g.level=1;g.round();
    g.a.topple(.89f);
    g.b.block=true;g.b.guard=1;
    g.debris[7].active=true;
    assert(!g.fallHit(g.a,g.b,rim));
    g.debris[7].active=false;
    assert(g.fallHit(g.a,g.b,rim)&&g.b.broken>0&&!g.b.guard);
    const auto guard=g.b.touch(g.b.touchSerial);
    assert(guard.guarded&&guard.measured.shield&&guard.measured.valid()&&!guard.depth);
    assert(guard.measured.bone==rim.bone);
    assert(!g.hurtRival&&g.b.hp==g.b.maxHp&&!g.fallHit(g.a,g.b,chest));
    g.round();g.a.topple(.89f);g.b.block=true;
    assert(g.fallHit(g.a,g.b,chest)&&g.b.guard==100&&g.b.hp<g.b.maxHp);
    g.round();g.a.topple(.89f);g.b.hp=1;
    g.a.swing=.39f;
    assert(!g.fallHit(g.a,g.b,chest)); // normal attacks cannot enter the fall path
    g.a.interrupt();
    const int before=g.hits;
    assert(g.fallHit(g.a,g.b,chest)&&!g.b.hp);
    assert(!g.fallHit(g.b,g.a,chest));
    g.tick(.016f,0);g.tick(.016f,0);
    assert(g.phase==Reward&&g.hits==before+1&&g.hurtRival==1);
    assert(!g.fallHit(g.a,g.b,chest));
    for(int i=0;i<10;++i)g.tick(.1f,0);
    g.tick(.016f,One);g.tick(.016f,ContinueRun);
    assert(g.phase==Fight&&g.level==2&&g.upgrades[0]==1&&g.hits==before+1);
}

static void anatomy(){
    auto arm=pass(60,false,Arm,7),shin=pass(60,false,Leg,10),foot=pass(60,false);
    Game g;g.field=true;
    for(auto hit:{arm,shin,foot}){
        g.round();g.a.topple(.8f);
        g.b.injury[hit.zone]=1.5f;
        assert(g.fallHit(g.a,g.b,hit));
        assert(!g.b.severed&&!g.b.legLost&&g.b.ankle==hit.foot);
    }
    g.round();g.a.topple(.8f);g.b.injury[Arm]=1.5f;
    arm.right=false;arm.bone=14;
    assert(g.fallHit(g.a,g.b,arm)&&g.b.severed&&g.debris[7].active);
    ++g.a.trauma.sequence;
    assert(!g.fallHit(g.a,g.b,arm));
    arm.right=true;arm.bone=7;
    assert(g.fallHit(g.a,g.b,arm)&&g.b.lastZone==Arm);
    g.round();g.a.topple(.8f);g.b.legLost=true;
    shin.right=false;shin.bone=17;
    assert(!g.fallHit(g.a,g.b,shin));
    shin.right=true;shin.bone=10;
    assert(g.fallHit(g.a,g.b,shin)&&g.b.lastZone==Leg);
    for(auto school:{School::Open,School::Hoplomachus,School::Retiarius}){
        g.round();g.a.topple(.8f);g.a.school=school;g.a.weapon=school==School::Open;
        assert(g.fallHit(g.a,g.b,foot)&&!g.b.ankle);
        assert(g.b.trauma.kind==(school==School::Open?InjuryKind::Bruise:InjuryKind::Puncture));
    }
    g.round();g.a.topple(.8f);g.a.school=School::Slinger;
    assert(!g.fallHit(g.a,g.b,foot));
    g.a.school=School::Open;g.b.dodge=.10f;
    assert(!g.fallHit(g.a,g.b,foot));
    g.b.dodge=0;g.a.trauma.fallTime=g.a.trauma.contact+.066f;
    assert(!g.fallHit(g.a,g.b,foot));
}

int main(){
    earliest();fullRig();equipment();onePerFall();anatomy();
    for(int hz:{24,30,60,120,240}){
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
        assert((g.sounds&Clash)&&(g.blocks&2)&&(g.contacts&2)&&g.strikeSpeed[1]==rim.velocity);
        g.round();g.b.topple(.92f);
        assert(!g.fallHit(g.b,g.a,rim));
        g.a.block=true;g.a.parry=.18f;
        int before=g.parries;
        assert(g.fallHit(g.b,g.a,rim));
        assert(g.parries==before+1&&g.a.hp==g.a.maxHp&&g.perfect>0&&g.b.stun>0);
        assert(g.roundParries==1&&(g.deflections&1)&&(g.blocks&1));
        assert(!g.fallHit(g.b,g.a,rim)&&g.parries==before+1);
        for(int zone:{Head,Chest,Arm,Leg}){
            g.round();g.a.topple(.86f);
            auto other=pass(hz,false,zone,zone==Head?4:zone==Chest?2:zone==Arm?7:10);
            assert(other.valid()&&other.zone==zone&&!other.foot);
            assert(g.fallHit(g.a,g.b,other)&&g.b.lastZone==zone);
            assert(g.lastContact.zone==other.zone&&g.impact>0&&!g.b.ankle);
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
