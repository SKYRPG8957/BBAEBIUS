#define BBAEBIUS_GRIP_TEST
#include "../Source/BBAEBIUS/Armory.inl"
#include "../Source/BBAEBIUS/CourtPerformance.h"
#define BBAEBIUS_EDGE_TEST
#include "../Source/BBAEBIUS/EdgeRig.inl"
#include "../Source/BBAEBIUS/SteelContact.h"
#include <cassert>
#include <cstdio>
#include <limits>
#include <utility>

using namespace Sand;
namespace {
using Sampler=MeasuredStrike;
using Pose=Sampler::Pose;
using Action=StrikePath::Action;
using Kind=StrikePath::Kind;
using Result=StrikePath::Hit;
Action attack(){
    Action a;a.bout=7;a.swing=20;a.owner=0;a.victim=1;a.active=true;a.power=.5f;
    return a;
}
void body(Pose& p,V x,float radius=.06f,int bone=2,int zone=Chest){
    auto& r=p.frame.rig;
    r.body[r.count++]={{x,x,radius},bone,zone,bone==8||bone==11,bone==11,bone<0};
}
Pose flat(float remaining,float y,float height=1){
    Fighter f;f.face={1,0};f.start(Slash,.5f,false);f.swing=remaining;
    Pose p;p.remaining=remaining;p.motion=AttackMotion::pose(f,0);
    p.frame.hand={0,y,height};
    p.frame.rig.blade={{.115f,y,height},{1.14f,y,height},.033f};
    body(p,{.8f,0,height});
    return p;
}
bool pair(Pose first,Pose last,Result& h,Action a=attack()){
    Sampler s;const float dt=first.remaining-last.remaining;
    assert(!s.sample(a,41,first,dt,h)&&!h.touch.valid());
    return s.sample(a,42,last,dt,h);
}
void fitting(){
    // Same held object before and after the standard single court fitting.
    WeaponGrip::Arm arm{};
    arm.shoulder={.004f,.239f,1.349f};arm.elbow={-.033f,.321f,1.052f};
    arm.wrist={.089f,.343f,.761f};arm.palmOffset=CourtAct::palm(false);
    const V palm=arm.wrist+arm.palmOffset;
    const V old=arm.wrist+V{.04f,-.02f,-.05f};
    const auto fit=CourtAct::grip(arm,old,Up,false);
    assert(fit.accepted&&Sampler::attached(palm,fit.origin));
    assert(!Sampler::attached(palm,old));
    for(float yaw:{0.f,.74f,1.63f,3.13f,-1.41f}){
        const V base{11,-8,1};
        const V x=dir(yaw),y=x.right();
        const auto world=[&](V v){return base+x*v.x+y*v.y+Up*v.z;};
        const auto socket=world(palm);
        assert(Sampler::attached(socket,world(fit.origin)));
        assert(Sampler::attached(socket,world(palm)+x*.003f));
        assert(!Sampler::attached(socket,world(palm)+y*.0032f));
        assert(!Sampler::attached(socket,socket-Up*.005f));
        assert(!Sampler::attached(socket,world(old)));
    }
    const float nan=std::numeric_limits<float>::quiet_NaN();
    assert(!Sampler::attached({nan,0,0},palm)&&!Sampler::attached(palm,{0,nan,0}));
}
void eligibility(){
    Fighter f,t;
    f.face={1,0,0};f.start(Slash,.25f,false);
    assert(Sampler::swinging(f,t)&&!Sampler::swinging(f,f));
    for(bool lost:{false,true}){
        // In the team rig severed means the shield arm only.
        f.severed=lost;f.rightArmInjury=.95f;
        assert(Sampler::swinging(f,t));
        for(int i=0;i<15;i++){
            auto owner=f,victim=t;
            switch(i){
                case 0:owner.finish(Condition::Immediate);break;
                case 1:victim.finish(Condition::Immediate);break;
                case 2:owner.headLost=true;break;
                case 3:victim.headLost=true;break;
                case 4:owner.knock=.1f;break;
                case 5:owner.held=Light;break;
                case 6:owner.interrupt();break;
                case 7:owner.trauma.ending=Condition::Immediate;break;
                case 8:victim.trauma.ending=Condition::Immediate;break;
                case 9:owner.throwing=Throw::Stone;break;
                case 10:owner.move=Bash;break;
                case 11:owner.move=Net;break;
                case 12:owner.charging=.2f;break;
                case 13:owner.stun=.2f;break;
                case 14:owner.move=Trip;owner.legLost=true;break;
            }
            assert(!Sampler::swinging(owner,victim));
        }
    }
}
void trim(){
    Result h;
    // An early touch at .1175 of the tick precedes the usable interval.
    auto start=flat(.50f,-.14f),end=flat(.40f,.26f);
    assert(fabsf(end.motion.window(.50f,.40f).from-.19f)<.00001f);
    assert(!pair(start,end,h)&&!h.touch.valid());
    start=flat(.50f,-.25f);end=flat(.40f,.15f);
    assert(pair(start,end,h));
    assert(fabsf(h.touch.time-.3925f)<.0002f&&fabsf(h.seconds-.03925f)<.00002f);
    assert(fabsf(h.touch.velocity-4)<.0001f);
    assert(!pair(flat(.31f,-.25f),flat(.21f,.15f),h));
    assert(pair(flat(.31f,-.14f),flat(.21f,.26f),h));
    assert(fabsf(h.touch.time-.1175f)<.0002f);
    assert(!pair(flat(.62f,-.2f),flat(.56f,.2f),h));
    assert(!pair(flat(.21f,-.2f),flat(.16f,.2f),h));
}
void ground(){
    Result h;Sampler s;auto a=attack();
    auto p=flat(.40f,-.22f,.32f),q=flat(.36f,.22f,.32f);
    p.ground=q.ground=.30f;
    assert(!s.sample(a,1,p,.04f,h));
    assert(!s.sample(a,2,q,.04f,h)&&s.grounded()&&!h.touch.valid());
    auto up=flat(.32f,-.22f,1);
    assert(!s.sample(a,3,up,.04f,h)&&s.grounded());
    ++a.swing;
    assert(!s.sample(a,4,flat(.40f,-.22f),.04f,h)&&!s.grounded());
    assert(s.sample(a,5,flat(.36f,.22f),.04f,h));
    // The floor lies on opposite sides of the body's first contact in time.
    p=flat(.4f,-.2f,.5f);q=flat(.36f,.2f,.2f);
    for(auto* x:{&p,&q}){
        x->frame.rig.count=0;body(*x,{.8f,0,.35f});x->ground=.26f;
    }
    assert(pair(p,q,h)&&h.touch.point.z>.26f);
    p.ground=q.ground=.43f;
    assert(!pair(p,q,h)&&!h.touch.valid());
    // Both sampled tips clear the floor. Their rotation around the hand
    // clips it between samples. Neither a point test nor a chord sees it.
    auto down=[](float u,float t,float z){
        Pose x=flat(t,0,1);x.frame.hand={0,0,z};
        const V d{0,sinf(u),-cosf(u)};
        x.frame.rig.blade={x.frame.hand+d*.115f,x.frame.hand+d*1.14f,.033f};
        assert(x.frame.rig.blade.b.z>.033f);
        return x;
    };
    for(float z:{1.15f,1.174f}){
        Sampler edge;
        assert(!edge.sample(a,21,down(-.32f,.4f,z),.04f,h));
        assert(!edge.sample(a,22,down(.32f,.36f,z),.04f,h));
        assert(edge.grounded()==(z<1.173f));
    }
    // A trident's outer tine, and no other section, scrapes the ground.
    auto fork=[](float t,float y){
        auto x=flat(t,y,.14f);x.frame.hand={0,y,.14f};
        FallingBlade::weapon(x.frame.rig,School::Retiarius,false);
        auto place=[&](Segment& e){
            auto point=[&](V v){return x.frame.hand+V{v.z,v.x,v.y};};
            e.a=point(e.a);e.b=point(e.b);
        };
        place(x.frame.rig.blade);for(auto& e:x.frame.rig.extra)place(e);
        return x;
    };
    Sampler tines;
    assert(!tines.sample(a,12,fork(.4f,-.2f),.04f,h));
    assert(!tines.sample(a,13,fork(.36f,.2f),.04f,h)&&tines.grounded());
}
void history(){
    auto a=attack();Result h;
    auto p=flat(.42f,-.22f),q=flat(.40f,.22f);
    Sampler s;
    assert(!s.sample(a,100,p,.02f,h));
    assert(!s.sample(a,100,q,.02f,h)&&!s.sample(a,99,q,.02f,h));
    assert(s.sample(a,101,q,.02f,h)&&h.touch.bone==2);
    assert(!s.sample(a,101,q,.02f,h)&&!h.touch.valid());
    s.cut(); // No second contact on this attack across a camera cut.
    assert(!s.sample(a,102,flat(.38f,-.2f),.02f,h));
    assert(!s.sample(a,103,flat(.36f,.2f),.02f,h));
    ++a.swing;
    assert(!s.sample(a,104,p,.02f,h)&&s.sample(a,105,q,.02f,h));
    ++a.bout;a.swing=1;
    assert(!s.sample(a,1,p,.02f,h)&&s.sample(a,2,q,.02f,h));
    --a.bout;
    assert(!s.sample(a,400,p,.02f,h)&&!s.sample(a,401,q,.02f,h));
    s.reset();assert(!s.sample(a,10,p,.02f,h)&&!s.sample(a,12,q,.02f,h));
    for(int bad=0;bad<19;bad++){
        auto b=attack(),c=b;
        auto x=p,y=q;float dt=.02f;
        const float nan=std::numeric_limits<float>::quiet_NaN();
        switch(bad){
            case 0:y.frame.rig.count=25;break;
            case 1:y.frame.rig.extras=-1;break;
            case 2:x.frame.hand.z=nan;break;
            case 3:y.frame.rig.blade.b.y=nan;break;
            case 4:x.ground=nan;break;
            case 5:c.active=false;break;
            case 6:c.victim=3;break;
            case 7:c.owner=c.victim;break;
            case 8:y.motion.line=AttackMotion::Line::Shield;break;
            case 9:y.frame.hand.x=3;break;
            case 10:y.frame.rig.body[0].bone=8;break;
            case 11:dt=.2f;break;
            case 12:dt=0;break;
            case 13:y.remaining=.43f;break;
            case 14:y.frame.rig.blade.b.x=.89f;break;
            case 15:y.weaponId=5;break; // same geometry, new attachment
            case 16:y.bodyId=3;break;
            case 17:y.shieldId=9;break;
            case 18:y.frame.rig.level=1;break;
        }
        Sampler gap;
        assert(!gap.sample(b,3,x,.02f,h));
        assert(!gap.sample(c,4,y,dt,h)&&!h.touch.valid());
    }
}
void moving(){
    // A moving, re-ordered right foot crosses a slide. Q's torso capsule
    // stays clear and a second frame cannot create another contact.
    Pose x=flat(.45f,-.3f,.12f),y=flat(.39f,.3f,.12f);
    for(auto* p:{&x,&y}){
        p->motion.line=AttackMotion::Line::Low;
        p->frame.rig.count=0;
        body(*p,{.7f,0,.95f});
        body(*p,{.97f,p==&x?.085f:-.035f,.12f},.052f,11,Leg);
    }
    std::swap(y.frame.rig.body[0],y.frame.rig.body[1]);
    Result h;auto a=attack();a.slide=true;
    assert(pair(x,y,h,a)&&h.kind==Kind::LowSweep&&h.touch.foot&&h.touch.right);
    assert(fabsf(h.bodyVelocity.y+2)<.0001f&&fabsf(h.touch.closing-12)<.001f);
    // A forward-pointing blade driven by the actual moving wrist.
    x=flat(.43f,0);y=flat(.37f,0);
    for(auto* p:{&x,&y}){
        const V shift{p==&x?0.f:.28f,0,0};
        p->frame.hand=shift+Up;
        auto& r=p->frame.rig;
        r.blade.a=r.blade.a+shift;r.blade.b=r.blade.b+shift;
        r.count=0;body(*p,{1.36f,0,1},.06f,4,Head);
        p->motion.line=AttackMotion::Line::Point;
    }
    a.slide=false;a.thrust=a.air=true;
    assert(pair(x,y,h,a)&&h.kind==Kind::Thrust&&h.airborne&&h.touch.zone==Head);
}
void guard(){
    Result h;
    auto p=flat(.46f,-.36f),q=flat(.40f,.36f);
    auto a=attack();a.guarding=true;
    for(Pose* x:{&p,&q}){
        auto& r=x->frame.rig;
        for(int i=0;i<9;++i){
            auto strip=FallingBlade::guard(School::Murmillo,i);
            auto map=[](V v){return V{.81f+v.y,-.02f-v.z,1+v.x};};
            strip.a=map(strip.a);strip.b=map(strip.b);
            r.body[r.count++]={strip,-2-i,Arm,false,false,true};
        }
        for(int j=1;j<15;j++)body(*x,{.81f,2.f+j*.01f,1},.03f,20+j);
        assert(r.count==24);
    }
    std::swap(q.frame.rig.body[0],q.frame.rig.body[7]);
    assert(pair(p,q,h,a)&&h.touch.shield&&h.kind==Kind::Guard&&h.touch.bone<0);
    a.parry=true;assert(pair(p,q,h,a)&&h.kind==Kind::Parry);
    a.guarding=false;
    assert(pair(p,q,h,a)&&!h.touch.shield&&h.touch.bone==2);
    p.frame.rig.count=1;a.guarding=true;
    assert(!pair(p,q,h,a)); // newly attached shield has no history
}
void armed(int hz){
    int bodyHits=0,guards=0,misses=0;
    const float dt=1.f/hz;
    for(auto school:{School::Open,School::Murmillo,School::Secutor,School::Thraex,School::Hoplomachus,School::Retiarius})
    for(int style:{0,1})for(int outcome:{0,1,2})for(bool tired:{false,true}){
        Fighter f;f.face=dir(style?2.8f:-1.3f);f.school=school;
        if(tired){f.breath=4;f.trauma.grip=.74f;f.trauma.fatigue=.86f;}
        const bool mace=BladeMount::mace(0,style);
        f.weapon=mace&&school==School::Open;
        f.start(Slash,.5f,false);
        const float start=f.swing;
        const V right=f.face.right(),origin=f.face*.43f+right*.19f+Up*1.2f;
        auto capture=[&](float remaining){
            Pose x;x.remaining=remaining;
            f.swing=remaining;
            const auto cue=PerformanceCue::actor(f,style,false,0);
            x.motion=BladeMount::motion(f,style,cue);
            auto g=BladeMount::solve(f,x.motion,mace,origin,origin-right*.75f);
            assert(g.ready);
            x.frame.hand=origin-CourtAct::palm(false);
            auto& r=x.frame.rig;FallingBlade::weapon(r,school,mace);
            auto place=[&](Segment& e){e.a=g.world(e.a);e.b=g.world(e.b);};
            place(r.blade);for(int i=0;i<r.extras;i++)place(r.extra[i]);
            return x;
        };
        auto target=capture(.38f).frame.rig.blade.at(.69f);
        if(!outcome)target=target+Up*3;
        Sampler s;Action a=attack();a.guarding=outcome==2;
        StrikeFeedback event;assert(event.begin({a.bout,a.owner,a.swing}));
        int count=0;unsigned tick=0;
        for(float t=start;t>0;t-=dt){
            auto x=capture(t);body(x,target,.048f,8,Arm);
            if(a.guarding)body(x,target,.062f,-2,Arm);
            Result h;
            if(s.sample(a,++tick,x,dt,h)){
                ++count;
                assert(h.touch.shield==a.guarding&&h.seconds>=0&&h.seconds<=dt);
                assert(event.contact(h)&&!event.contact(h));
                if(a.guarding)++guards;else ++bodyHits;
            }
            assert(!s.sample(a,tick,x,dt,h)&&!h.touch.valid());
        }
        if(!outcome)++misses;
        assert(count==int(outcome!=0));
    }
    assert(bodyHits==24&&guards==24&&misses==24);
    std::printf("C09 %dHz first contacts body/guard/miss %d/%d/%d duplicate=0\n",hz,bodyHits,guards,misses);
}
}
int main(){
    fitting();eligibility();trim();ground();history();guard();moving();
    for(int hz:{30,60,120,144,240})armed(hz);
}
