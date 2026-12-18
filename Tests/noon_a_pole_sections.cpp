#include "../Source/BBAEBIUS/PoleHookView.inl"
#define BBAEBIUS_GRIP_TEST
#include "../Source/BBAEBIUS/Armory.inl"
#undef BBAEBIUS_GRIP_TEST
#include <cassert>
#include <cstdio>
using namespace Sand;
namespace {
using H=PoleHook;
constexpr V Front{1,0,0},Side{0,1,0};
constexpr float dt=1.f/60;
H::Sample arm(float side=0,float lift=0){
    H::Sample s;
    s.kit=School::Hoplomachus;s.bout=4;s.swing=23;s.source=1;s.target=2;s.weapon=7;s.mesh=13;
    s.remaining=.445f;s.grip={{0,side,1.35f+lift},Side,Up,Front};
    Fighter f;f.school=s.kit;f.move=Thrust;f.swing=s.remaining;f.wind=.22f;
    s.motion=AttackMotion::pose(f,0);
    s.count=1;
    const V elbow{2.018f,-.18f,1.35f};
    auto fit=LooseFit::fit({elbow+Up*.3103f},elbow,{elbow+Side*.3163f,Front,Up,Side*(-1)},true,false,false);
    auto& p=s.parts[0];
    p.box=fit.box;p.half=fit.half;p.site=Arm;p.mass=3.8f;p.id=11;
    p.count=fit.count;
    for(int i=0;i<fit.count;++i)p.caps[i]=fit.caps[i];
    p.principal={elbow+Side*.087f+Up*.072f,Side,Up,Front};
    p.inertia={.046f,.089f,.118f};
    assert(p.count==4&&H::usable(p,0)&&fabsf(p.bottom()-fit.bottom())<.00001f);
    return s;
}
void clipping(){
    const Segment axis{Side*(-.1f),Side*.1f,.04f};
    assert(fabsf(H::inCapsule(axis,Front*.057f,Front)-.08f)<.00001f);
    assert(fabsf(H::inCapsule(axis,Side*.21f,Side)-.07f)<.00001f);
    assert(fabsf(H::inCapsule(axis,Side*.04f,Side)-.14f)<.00001f);
    assert(!H::inCapsule(axis,Up*.041f,Front));
    Dice d;
    for(int i=0;i<300;++i){
        auto rnd=[&](){return V{d.roll()-.5f,d.roll()-.5f,d.roll()-.5f};};
        const Segment c{rnd(),rnd(),.02f+.08f*d.roll()};
        const V p=c.at(d.roll())+rnd()*.20f,dir=rnd().unit();
        const float exact=H::inCapsule(c,p,dir);
        int inside=0;
        for(int j=0;j<1400;++j){
            V q=p-dir*((j+.5f)*.0001f);
            inside+=closest(c,{q,q,0}).dist2<=sq(c.radius);
        }
        assert(exact>=0&&exact<=.140001f&&fabsf(exact-inside*.0001f)<.00015f);
    }
}
H::Pull advance(H& h,H::Sample& s,float x){
    s.remaining-=dt;s.grip.origin.x=x;
    return h.step(s,dt);
}
void contact(float side,float lift,float distance,int section){
    H h;auto s=arm(side,lift);
    assert(!h.step(s,dt).id);
    const auto hit=advance(h,s,distance);
    if(section<0){assert(!hit.id&&!h.held&&!h.pending);return;}
    assert(hit.caught&&hit.id==11&&h.section==section&&hit.seated>=.008f);
    const auto& p=s.parts[0];
    assert(p.inside(p.box.point(hit.point),section));
    assert(hit.impulse.len()+2*hit.moment.len()/hit.seated<=p.mass*83.f*dt+.0001f);
    assert(fabsf(dot(hit.moment,Front))<.00001f);
    const auto stay=advance(h,s,distance);
    assert(stay.id==11&&!stay.caught&&h.section==section);
    s.parts[0].caps[1].a.z+=.01f;
    assert(!advance(h,s,distance).id&&!h.held);
}
void safety(){
    H h;auto s=arm();
    assert(!h.step(s,dt).id&&!advance(h,s,.064f).id&&h.pending);
    assert(!advance(h,s,.043f).id&&!h.held&&!h.pending);
    auto p=s.parts[0];
    assert(p.bottom()<p.box.origin.z-.20f);
    assert(!H::usable(p,p.bottom()+.019f));
    p.count=5;assert(!H::usable(p,0));
    p.count=4;p.inertia.x=0;assert(!H::usable(p,0));
    p=s.parts[0];p.caps[1].radius=0;assert(!H::usable(p,0));
    // A second rail within the 14.5 cm displacement limit cannot take
    // over the first rail's grip after a lateral exit.
    s=arm();auto& q=s.parts[0];
    q.count=2;
    q.caps[0].radius=.035f;q.caps[1]=q.caps[0];
    const V shift=q.box.vector(Up*.10f);
    q.caps[1].a=q.caps[1].a+shift;q.caps[1].b=q.caps[1].b+shift;
    H rail;
    assert(!rail.step(s,dt).id&&advance(rail,s,.135f).id&&rail.section==1);
    s.grip.origin.z+=.10f;
    assert(q.sectionAt(q.box.point(s.grip.origin+Front*1.88f))==2);
    assert(!advance(rail,s,.135f).id&&!rail.held);
}
}

int main(){
    clipping();
    contact(-.18f,.16f,.10f,0);
    contact(0,0,.10f,1);
    contact(.194f,.01f,.14f,2);
    contact(.259f,.036f,.14f,3);
    contact(0,.16f,.18f,-1);
    contact(0,-.080f,.18f,-1);
    safety();
    std::puts("compound pole contacts, empty elbow, depth and release passed");
}
