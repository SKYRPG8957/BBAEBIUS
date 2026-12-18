#include "../Source/BBAEBIUS/PoleHookView.inl"
#include <cassert>
#include <cstdio>
#include <initializer_list>
#include <limits>

using namespace Sand;
namespace {
using Hook=PoleHook;
using Sample=Hook::Sample;
constexpr V Front{1,0,0},Side{0,1,0};
Sample start(School kit=School::Hoplomachus,float mass=3.8f){
    Sample s;
    s.kit=kit;s.bout=4;s.swing=23;s.source=1;s.target=2;s.weapon=7;s.mesh=13;
    s.remaining=.445f;
    s.grip={{0,0,1.35f},Side,Up,Front};
    Fighter f;f.school=kit;f.move=Thrust;f.swing=s.remaining;f.wind=.22f;
    s.motion=AttackMotion::pose(f,0);
    assert(s.motion.line==AttackMotion::Line::Point);
    s.count=1;
    auto& b=s.parts[0];
    b.box={{2.01f,.17f,1.35f},Front,Up,Side*(-1)};
    b.half={.07f,.07f,.36f};b.mass=mass;b.site=mass>5||mass<2?Leg:Arm;b.ankle=mass<2;b.id=11;
    return s;
}
// Isolated rigid-box integration in SI units. UE drives its own body.
void integrate(Hook::Part& p,const Hook::Pull& pin,float dt){
    if(pin.id){
        assert(pin.id==p.id&&Hook::finite(pin.impulse)&&Hook::finite(pin.moment));
        const V moment=p.box.vector(cross(pin.point-p.box.origin,pin.impulse)+pin.moment);
        V h=p.half;
        const V delta={moment.x/(sq(h.y)+sq(h.z)),moment.y/(sq(h.z)+sq(h.x)),moment.z/(sq(h.x)+sq(h.y))};
        p.spin=p.spin+(p.box.x*delta.x+p.box.y*delta.y+p.box.z*delta.z)*(3/p.mass);
        p.velocity=p.velocity+pin.impulse*(1/p.mass);
    }
    p.velocity=p.velocity-Up*(9.81f*dt);
    p.box.origin=p.box.origin+p.velocity*dt;
    p.spin=p.spin*expf(-2.6f*dt);
    if(p.spin.len()<.001f)return;
    const V axis=p.spin.unit();
    const float theta=p.spin.len()*dt;
    auto turn=[&](V a){return a*cosf(theta)+cross(axis,a)*sinf(theta)+axis*(dot(a,axis)*(1-cosf(theta)));};
    p.box.x=turn(p.box.x);p.box.y=turn(p.box.y);p.box.z=turn(p.box.z);
}
void simulate(int hz,float mass){
    const float dt=1.f/hz;
    Hook hook;auto s=start(School::Hoplomachus,mass);
    auto& p=s.parts[0];
    int catches=0,frames=0;
    float omega=0,velocity=0,gap=0,largest=0;
    bool freeFlight=false;
    for(int i=0;i*dt<.395f;++i){
        const float t=i*dt;
        s.remaining=.445f-t;
        s.grip.origin.x=fminf(.185f,t*2.30f);
        const V before=p.box.origin;
        const auto pull=hook.step(s,dt);
        assert((before-p.box.origin).len()==0);
        if(pull.id){
            catches+=pull.caught;++frames;
            omega=fmaxf(omega,p.spin.len());velocity=fmaxf(velocity,p.velocity.len());
            gap=fmaxf(gap,(Hook::world(p.box,hook.anchor)-(s.grip.origin+Front*(1.88f-hook.depth))).len());
            largest=fmaxf(largest,pull.impulse.len()/dt);
        }
        const V v=p.velocity;
        integrate(p,pull,dt);
        if(!pull.id&&catches){
            assert((p.velocity-(v-Up*(9.81f*dt))).len()<.0001f);
            freeFlight=true;
        }
    }
    assert(catches==1&&frames*dt>.11f&&frames*dt<.28f&&freeFlight&&!hook.held);
    assert(omega>.4f&&omega<18&&velocity>.2f&&velocity<4&&gap<.065f&&largest<=470.01f);
}
void skim(){
    constexpr float dt=1.f/60;
    for(int i=0;i<4;++i){
        Hook hook;auto s=start();
        assert(!hook.step(s,dt).id);
        s.remaining-=dt;s.grip.origin.x=.064f; // 4 mm inside the near face
        assert(!hook.step(s,dt).id&&hook.pending&&!hook.held);
        s.remaining-=dt;
        if(i==0)s.grip.origin.x-=.01f;
        if(i==1)s.grip.origin.z+=.09f;
        if(i==2)s.grip.origin.x+=.018f;
        const auto pin=hook.step(s,dt);
        if(i!=2){assert(!pin.id&&!hook.pending&&!hook.held);continue;}
        assert(pin.caught&&pin.id==11&&pin.seated>.018f);
        s.remaining-=dt;s.grip.origin.z+=.095f; // clear the shaft sideways
        assert(!hook.step(s,dt).id&&!hook.held&&!hook.pending);
    }
}
void lifted(School kit){
    // Short arm with a rising tip, then a gentle retract. This checks
    // contact duration and the free swing about the weapon independently.
    Hook hook;auto s=start(kit);
    const float dt=1.f/60;
    const float length=kit==School::Retiarius?1.794f:1.88f;
    auto& p=s.parts[0];
    p.half.z=.23f;p.box={{1.98f,.053f,1.10f},Front,Up*(-1),Side};
    int frames=0;float tilt=0,peak=0,seated=0,drop=0;
    for(int i=0;i<42;++i){
        Fighter actor;actor.move=Thrust;actor.school=kit;actor.wind=.23f;
        s.remaining=actor.swing=.372f-i*dt;
        s.motion=AttackMotion::pose(actor,0);
        const V axis=s.motion.axis;
        const V tip={1.9f+fminf(i,6)*.026f-fmaxf(i-9,0)*.009f,0,
                     1.10f+.021f*i-.016f*fminf(i,2)};
        const V lateral=cross(Up,axis).unit();
        s.grip={tip-axis*length,lateral,cross(axis,lateral),axis};
        const auto pin=hook.step(s,dt);
        if(pin.id){
            ++frames;
            const float couple=pin.seated>.00001f?2*pin.moment.len()/pin.seated:0;
            assert(pin.impulse.len()+couple<=fminf(470.f,p.mass*83.f)*dt+.0001f);
            assert(pin.seated<=hook.depth+.0001f&&pin.seated<=.0931f);
            assert(fabsf(dot(p.box.vector(pin.moment),hook.bore))<.00001f);
            assert((tip-axis*hook.depth-Hook::world(p.box,hook.anchor)).len()<=.1451f);
            tilt=fmaxf(tilt,fabsf(p.box.z.z));peak=fmaxf(peak,p.spin.len());
            seated=fmaxf(seated,pin.seated);drop=p.box.origin.z;
        }
        integrate(p,pin,dt);
    }
    std::printf("Rising %d frames %d spin %.2f tilt %.2f seated %.3f descent %.2f\n",
        int(kit),frames,peak,tilt,seated,drop-p.box.origin.z);
    assert(frames>=10&&frames<=14&&peak<20&&tilt>.15f&&seated>.05f&&!hook.held&&drop-p.box.origin.z>.20f);
}
void tines(){
    constexpr float dt=1.f/60;
    for(int k=0;k<3;++k){
        Hook hook;
        auto s=start(School::Retiarius);
        auto& box=s.parts[0].box;
        const float height=k==0?0.f:k==1?-.135f:.135f;
        box.origin={(k?1.72f:1.794f)+.13f,.17f,1.35f+height};
        assert(!hook.step(s,dt).id);
        s.remaining-=dt;s.grip.origin.x+=.09f;
        const auto first=hook.step(s,dt);
        assert(first.caught&&first.id==11&&hook.tine==k);
        s.remaining-=dt;
        const auto next=hook.step(s,dt);
        assert(next.id==11&&!next.caught);
        s.remaining-=dt;s.grip.origin.x-=.115f;
        assert(!hook.step(s,dt).id&&!hook.held);
    }
    Hook order;auto s=start();s.count=2;s.parts[1]=s.parts[0];s.parts[1].id=15;
    s.parts[1].box.origin.x-=.03f;
    assert(!order.step(s,dt).id);
    s.remaining-=dt;s.grip.origin.x+=.09f;
    assert(order.step(s,dt).id==15);
    --s.count;s.remaining-=dt;
    assert(!order.step(s,dt).id&&!order.held); // no transfer to the other object
}
void reject(){
    constexpr float dt=1.f/60;
    for(int i=0;i<16;++i){
        Hook hook;
        auto s=start();
        auto& p=s.parts[0];
        switch(i){
        case 0:s.motion.line=AttackMotion::Line::LeftCut;break;
        case 1:s.kit=School::Open;break;
        case 2:s.remaining=.6f;break;
        case 3:p.site=Head;break;
        case 4:p.site=Chest;break;
        case 5:p.mass=0;break;
        case 6:s.grip.origin.z=.004f;p.box.origin.z=.07f;break;
        case 7:s.grip.origin.x=.08f;break;
        case 8:p.box.origin.y=1.f;break;
        default:break;
        }
        assert(!hook.step(s,dt).id);
        s.remaining-=dt;s.grip.origin.x+=.09f;
        switch(i){
        case 9:s.grip.origin.x+=1;break;
        case 10:s.grip.origin.x=0;p.box.origin.x-=.09f;break;
        case 11:p.box.origin.z=std::numeric_limits<float>::quiet_NaN();break;
        case 12:++p.id;break;
        case 13:++s.swing;break;
        case 14:s.remaining+=dt;break;
        case 15:s.motion.lead=std::numeric_limits<float>::infinity();break;
        default:break;
        }
        assert(!hook.step(s,dt).id&&!hook.held);
    }
}
void disconnect(){
    constexpr float dt=1.f/60;
    for(int i=0;i<12;++i){
        Hook hook;
        auto s=start();
        assert(!hook.step(s,dt).id);
        s.remaining-=dt;s.grip.origin.x+=.09f;
        assert(hook.step(s,dt).caught);
        s.remaining-=dt;
        switch(i){
        case 0:++s.weapon;break;
        case 1:++s.mesh;break;
        case 2:++s.bout;break;
        case 3:++s.source;break;
        case 4:++s.target;break;
        case 5:s.count=0;break;
        case 6:hook.cut();break;
        case 7:s.parts[0].box.origin.x+=2.f;break;
        case 8:s.grip.origin.z+=1.5f;break;
        case 9:s.parts[0].mass=std::numeric_limits<float>::infinity();break;
        case 10:s.floor=1.34f;break;
        case 11:s.parts[0].spin=Up*60;break;
        }
        assert(!hook.step(s,dt).id&&!hook.held);
        hook.cut();
        s=start();s.remaining=.37f;
        assert(!hook.step(s,dt).id);
        s.remaining-=dt;s.grip.origin.x+=.09f;
        assert(!hook.step(s,dt).id); // same swing, even after a pause or dropped mesh
        ++s.swing;s.remaining=.435f;s.grip.origin.x=0;
        assert(!hook.step(s,dt).id);
        s.remaining-=dt;s.grip.origin.x+=.09f;
        assert(hook.step(s,dt).caught);
    }
    Fighter f;
    assert(!Hook::loose(f,Arm,false)&&!Hook::loose(f,Leg,false));
    f.severed=true;f.legLost=true;
    assert(Hook::loose(f,Arm,false)&&Hook::loose(f,Leg,false)&&!Hook::loose(f,Hook::RightLeg,false));
    f.ankle=f.rightFoot=true;
    assert(Hook::loose(f,Hook::RightLeg,true)&&!Hook::loose(f,Leg,true));
    f=Fighter{};f.school=School::Hoplomachus;f.start(Thrust,.7f,true);f.edgeDriven=true;
    assert(Hook::eligible(f));
    f.gear.weaponBroken=true;assert(!Hook::eligible(f));
    f.gear.weaponBroken=false;f.hp=0;assert(!Hook::eligible(f));
}
}
int main(){
    tines();reject();disconnect();skim();
    lifted(School::Hoplomachus);lifted(School::Retiarius);
    for(int hz:{30,60,100,120,144})
        for(float mass:{3.8f,8.8f,1.25f})simulate(hz,mass);
    std::puts("Pole contact, three tines, 15 rigid-body trials, identity, floor and release passed");
}
