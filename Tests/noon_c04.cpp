#include "../Source/BBAEBIUS/Performance.h"
#include "../Source/BBAEBIUS/BodyReaction.h"
#include "../Source/BBAEBIUS/StrikePath.h"
#include "../Source/BBAEBIUS/Footing.h"
#define BBAEBIUS_STRIDE_TEST
#include "../Source/BBAEBIUS/CastMotion.cpp"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <initializer_list>

using namespace Sand;
namespace {
using Attack=AttackMotion;
using Line=Attack::Line;
using Cue=PerformanceCue;
V turn(const float* q,V v){
    V b{q[0],q[1],q[2]};
    return v+cross(b,cross(b,v)+v*q[3])*2;
}
// Rounded Littoral41 bind offsets in cm. BMC1 starts at the pelvis.
// These are local rotations before UE's base take, IK and cloth.
V hand(const Performance& bank,int id,float phase,bool left){
    Performance::Pose p;
    assert(bank.sample(id,phase,p));
    auto& q=p.rotation;
    const float s=left?-1.f:1.f;
    const int j=left?11:4;
    const V wrist=turn(q[j+3],left?V{}:V{4,-2,-5});
    const V fore=turn(q[j+2],V{12.2f,2.2f*s,-29.1f}+wrist);
    const V arm=turn(q[j+1],V{-3.7f,8.2f*s,-29.7f}+fore);
    const V collar=turn(q[j],V{-1.7f,20.7f*s,-4.3f}+arm);
    const V torso=turn(q[1],V{2.1f,3.2f*s,33.6f}+collar);
    const auto& h=p.translation;
    return V{h[0],h[1],h[2]}+turn(q[0],V{0,0,17.4f}+torso);
}
Fighter actor(int move,float power=.4f){
    Fighter f;f.face={1,0,0};f.start(move,power,false);f.swing=.38f;
    return f;
}
// Reproduce the shared ready/brace gates without altering their timings.
// Measure only the sampled hand offset (cm), before the UE arm solve.
void guardExit(const Performance& bank,int hz,int divisor){
    const int ticks=hz*divisor;
    const float dt=1.f/ticks;
    int runs=0;
    float peak=0;
    for(float speed:{.8f,1.2f,1.59f,1.6f,2.f,3.f,3.59f,3.6f,5.f,6.5f})
    for(float sign:{1.f,-1.f,0.f}){
        Fighter f;f.school=School::Open;f.speed=speed;f.face={1,0};
        f.stride={sign,sign==0?1.f:0.f};f.gear.equip(1,2,3,4);
        GuardStride guard;
        f.block=true;guard.update(f,.1f,1,7,true,0);
        assert(guard.moving&&guard.weight==1);
        assert(f.receive(Swing,Chest,1,.12f,true)==0&&f.recoil==.18f);
        f.gear.shieldBroken=true;f.applyGearDamage();
        StrideWarp warp;FootCadence cadence;cadence.previous=speed;
        const float span=bank.ready()?bank.seconds(speed<3.6f?7:9):1;
        V previous{};
        float brace=1,ready=0,alpha=0,phase=0;
        bool walking=false,opened=false,blended=false;
        for(int i=0;i<=ticks;++i){
            if(i)f.decay(dt);
            guard.update(f,dt,1,7,guard.weight>0,0);
            assert(!guard.moving&&!guard.weight&&!guard.at&&guard.take<0);
            const bool moving=!f.recoil;
            const float rate=cadence.rate(f,dt,span,moving);
            if(moving&&!walking){phase=0;walking=true;}
            phase=FootCadence::advance(phase,rate*dt,f,moving);
            auto cue=Cue::actor(f,0,moving,phase);
            cue.guard=guard;
            warp.step(moving,f.stride*(speed*i*100.f*dt),f.face,cue,speed,dt);
            assert(cue.move()==moving&&!cue.shield);
            brace=f.recoil>.02f?1.f:fmaxf(0,brace-6*dt);
            if(!moving)continue;
            ready=fminf(speed<1.6f?.61f:speed<3.6f?.54f:.48f,ready+5*dt);
            alpha=fminf(cue.weight,alpha+6.5f*dt);
            if(brace>.001f)continue;
            Performance::Pose sample;sample.translation[2]=84.5f;
            if(bank.ready())assert(bank.sample(cue.clip,cue.phase,sample));
            const auto& v=sample.translation;
            auto offset=[&](const Cue& c,bool left){
                return c.carry(left,alpha,v[0],v[1],v[2])*ready;
            };
            auto settled=cue;settled.guard={};
            const V target=offset(settled,true),now=offset(cue,true);
            assert((offset(settled,false)-offset(cue,false)).len()==0);
            if(!opened){assert(now.len()<.05f&&target.len()>5);opened=true;}
            if(now.len()>.1f&&now.len()<target.len()-.1f)blended=true;
            peak=fmaxf(peak,(now-previous).len());
            previous=now;
            if(i*dt>=.56f)assert((target-now).len()==0);
        }
        assert(opened&&blended);
        ++runs;
    }
    assert(runs==30&&peak<100*dt+.01f);
    std::printf("C04d %d Hz x1/%d, %d releases, peak left offset %.3f cm\n",hz,divisor,runs,peak);
}
// A copied pose must release the old board on a refit or focus change.
// A fresh swing still owns the whole upper body during the hand-off.
void afterBreak(int hz){
    Fighter f;f.school=School::Open;f.speed=1.2f;f.face={1,0};f.gear.equip(1,2,3,4);
    GuardStride g;
    f.block=true;g.update(f,.10f,1,7,true,0);
    f.recoil=.18f;f.gear.shieldBroken=true;f.applyGearDamage();
    g.update(f,0,1,7,true,0);
    const float dt=1.f/hz;
    for(int i=0;i<hz*2/5;++i){f.decay(dt);g.update(f,dt,1,7,false,0);}
    assert(g.freeArm()>0&&g.freeArm()<1&&!f.recoil);
    const float partial=g.freeArm();
    for(float frozen:{0.f,-dt}){
        g.update(f,frozen,1,7,false,0);
        assert(g.freeArm()==partial);
    }
    for(int change:{0,1,2,3,4}){
        auto other=f;auto pose=g;
        if(change==0)other.severed=true;
        if(change==1)other.gear.equip(1,2,3,0);
        if(change==2){other.gear.equip(1,2,3,5);other.block=true;}
        if(change==3){other.gear.equip(1,4,6,7);other.gear.shieldBroken=true;}
        if(change==4)other.school=School::Retiarius;
        pose.update(other,dt,1,7,other.block,0);
        assert(pose.freeArm()==1&&bool(pose.weight)==(change==2));
    }
    const unsigned serial=f.swingSerial;
    f.start(Bash,.4f,false);assert(!f.swing&&f.swingSerial==serial);
    f.start(Slash,.4f,false);assert(f.swing>0&&f.swingSerial==serial+1);
    const auto start=Attack::pose(f,0);
    float duration=0;
    while(f.swing>0){
        const auto strike=Attack::pose(f,0);
        g.update(f,dt,1,7,false,0);
        auto c=Cue::actor(f,0,false,0);c.guard=g;
        assert(!c.shield&&c.clip==strike.clip&&c.attack==strike.line&&c.phase==strike.phase);
        assert(!c.carry(true,1,0,0,84.5f).len()&&!g.weight&&g.take<0);
        const float previous=f.swing;
        f.swing=fmaxf(0,f.swing-dt);
        const auto w=strike.window(previous,f.swing);
        if(w.valid())duration+=(w.to-w.from)*(previous-f.swing);
    }
    assert(fabsf(duration-start.lead-start.follow)<.00001f&&g.freeArm()==1);
    f.recoil=.18f;g.update(f,dt,1,7,false,0);
    assert(g.freeArm()==1); // An unrelated later bump cannot replay this loss.
}
// CP05. Hold S+F for 56 ticks at 60 Hz, keep S, count the first
// released sample as F0. At F9 brace ended on the jog -> run switch.
// Inspect what the two UE solves receive, before skinning and grip fit.
void lowerGuard(const Performance& bank,int hz,bool half,int direction,bool first){
    Game g;g.field=g.playerView=true;g.requestEntry=false;g.round();
    g.think=g.b.root=99;g.firstView=first;
    auto& f=g.a;f.face={1,0};g.yaw=0;g.b.p=f.p+V{19,0,0};
    f.school=School::Open;g.equipGear(f,f.gear.owner);
    GuardStride guard;FootCadence cadence;
    float phase=0,alpha=0,brace=0,ready=0,take=0,upper=0;
    int clip=-1;
    bool opened=false,switched=false,settled=false;
    const bool repro=first&&direction==Back&&hz==60&&!half;
    for(int i=-int(roundf(hz*.93f));i<hz*3/5;++i){
        const float dt=(half&&i==0?.5f:1.f)/hz;
        g.tick(dt,direction|(i<0?Guard:0));
        assert(f.block==(i<0)&&f.hasShield()&&f.canBlock());
        guard.update(f,dt,1.340948f,7,f.block||guard.weight>0,0);
        take=cap(take+dt*(i<0?16.f:-10.f));
        assert(guard.weight==take&&guard.moving==(i<0&&f.speed>.12f));
        assert((guard.take==7)==(take>0));
        const float previous=brace;
        brace=cap(brace+dt*(f.block?18.f:-6.f));
        const bool moving=f.speed>.12f&&(!f.block||guard.moving);
        if(!direction){
            assert(!moving&&Cue::actor(f,0,false,phase).clip<0);
            continue;
        }
        const float span=f.speed<1.6f?.763465f:f.speed<3.6f?.532982f:.491579f;
        phase=FootCadence::advance(phase,dt*cadence.rate(f,dt,span,moving),f,moving);
        auto c=Cue::actor(f,0,moving,phase);c.guard=guard;
        if(!moving){alpha=fmaxf(0,alpha-9*dt);clip=-1;continue;}
        assert(c.move()&&c.shield);
        ready+=cap((f.block?0.f:f.speed<1.6f?.61f:f.speed<3.6f?.54f:.48f)-ready,-5*dt,5*dt);
        alpha+=cap(c.weight-alpha,-6.5f*dt,6.5f*dt);
        const float next=c.influence(2,alpha);
        assert(c.influence(1,alpha)==alpha&&c.influence(10,alpha)==alpha);
        if(i>=0&&clip==7&&c.clip==9&&i<hz*.48f){
            switched=true;
            if(repro){
                assert(i==9&&f.speed>3.64f&&f.speed<3.65f);
                std::printf("C04e retreat F8/F9 upper %.5f -> %.5f, brace %.4f\n",upper,next,brace);
                std::fflush(stdout);
            }
            assert(fabsf(next-upper)<.02f);
            auto plain=c;plain.guard={};
            for(int id:{2,5,6,8,12,13,15})assert(c.follow(id,dt)<plain.follow(id,dt));
            for(int id:{1,9,10,11,16,17,18})assert(c.follow(id,dt)==1);
        }
        upper=next;clip=c.clip;
        if(i<0||brace>.001f||ready<=.001f)continue;
        Performance::Pose sample;sample.translation[2]=84.5f;
        if(bank.ready())assert(bank.sample(clip,phase,sample));
        const auto& p=sample.translation;
        auto normal=c;normal.guard={};
        for(bool left:{false,true}){
            const V at=c.carry(left,alpha,p[0],p[1],p[2])*ready;
            const V full=normal.carry(left,alpha,p[0],p[1],p[2])*ready;
            if(previous>.001f)assert(at.len()<.05f);
            if(i>hz*.4f){assert((at-full).len()==0);settled=true;}
        }
        opened=true;
    }
    assert(!direction||(opened&&settled));
    if(repro)assert(switched);
}
// Starting a new block, interrupting the pose and changing equipment
// must not retain the last board's normal lowering motion.
void interruptGuard(int hz){
    const float dt=1.f/hz;
    for(float grip:{0.f,.65f})for(bool tap:{false,true}){
        Fighter f;f.school=School::Open;f.gear.equip(1,2,3,4);
        f.trauma.grip=grip;f.speed=3.4f;f.block=true;
        GuardStride g;g.update(f,tap?dt:.2f,1,7,true,0);
        assert(g.take==7&&g.moving&&g.weight==(tap?cap(16*dt):1));
        f.block=false;
        float brace=fminf(1-.24f*grip,tap?18*dt:1.f);
        float previous=0;
        bool seen=false;
        for(int i=0;i<hz/2;++i){
            g.update(f,dt,1,7,g.weight>0,0);
            brace=fmaxf(0,brace-6*dt);
            assert(!g.moving&&g.freeArm()==1);
            if(brace>.001f)continue;
            auto cue=Cue::actor(f,0,true,.5f);cue.guard=g;
            const float ratio=g.carryGain();
            auto full=cue;full.guard={};
            for(bool left:{false,true}){
                const V goal=full.carry(left,.7f,0,0,84.5f);
                assert(goal.len()>1);
                assert((cue.carry(left,.7f,0,0,84.5f)-goal*ratio).len()<.0001f);
            }
            assert(ratio>=previous&&ratio<=1&&ratio-previous<9*dt);
            if(!seen){assert(ratio==0);seen=true;}
            previous=ratio;
            if(ratio<=0||ratio>=1)continue;
            auto paused=g;paused.update(f,0,1,7,false,0);
            assert(paused.lowering==g.lowering&&paused.runBlend==g.runBlend);
            auto reset=[&](Fighter changed,float pain=0){
                auto state=g;
                state.update(changed,dt,1,7,changed.block||state.weight>0,pain);
                assert(!state.lowering&&!state.runBlend&&!state.brace&&!state.weight&&state.take<0);
            };
            auto a=f;a.dodge=.2f;reset(a);
            a=f;a.hp=0;reset(a);
            a=f;a.headLost=true;reset(a);
            a=f;a.severed=true;reset(a);
            a=f;a.gear.equip(1,2,3,6);reset(a);
            a=f;a.gear.shieldBroken=true;reset(a);
            a=f;a.school=School::Retiarius;reset(a);
            a=f;a.start(Slash,.4f,false);reset(a);
            reset(f,.2f);
            a=f;a.block=true;
            auto again=g;again.update(a,dt,1,7,true,0);
            assert(again.weight==cap(dt*16)&&again.moving&&again.at==dt);
            assert(!again.lowering&&!again.runBlend);
        }
        assert(seen&&previous==1);
    }
}
void captures(){
    Performance bank;std::ifstream input("Content/Field/Movement.bin",std::ios::binary);
    if(input){
        std::vector<std::uint8_t> bytes(std::istreambuf_iterator<char>{input},{});
        assert(bank.load(bytes.data(),bytes.size()));
    }
    for(int hz:{24,30,60,120})interruptGuard(hz);
    for(int hz:{60,24,30,48,120,240})for(bool half:{false,true})for(bool first:{true,false})
        for(int direction:{int(Back),int(Forward),int(Left),int(Right),0})
            lowerGuard(bank,hz,half,direction,first);
    for(int hz:{24,30,60,120})for(int divisor:{1,2,4})guardExit(bank,hz,divisor);
    if(!bank.ready()){std::puts("C04 BMC1 unavailable, motion math only");return;}
    int frames=0;
    float minimum=1.e5f;
    for(int i=10;i<=15;++i){
        const int n=bank.range[i].frames;
        for(int k=0;k<n;++k){
            const float phase=float(k)/(n-1);
            const V a=hand(bank,i,phase,false),b=hand(bank,i,phase,true);
            minimum=fminf(minimum,(a-b).len());
            assert((a-b).len()>9.f&&a.len()<260.f&&b.len()<260.f);
            ++frames;
        }
    }
    float nearest=10,prior=10;int glances=0,clipped=0;
    for(int move:{Slash,Swing,Smash,Thrust,Trip})for(int style:{0,1}){
        auto f=actor(move);f.lastZone=Arm;f.lastSide=1;
        for(int k=1;k<=28;k++){
            f.swing=k/120.f;f.hitAge=.6f-f.swing;
            const auto gaze=BodyReaction::derive(f,.8f,0);
            if(gaze.lookPitch<=.02f)continue;
            const auto m=Attack::pose(f,style);
            const V socket=hand(bank,m.clip,m.phase,false)*.01f;
            const V other=hand(bank,m.clip,m.phase,true)*.01f;
            auto axis=m.axis;
            const float before=sqrtf(closest({socket,socket+axis*1.14f,0},{other,other,0}).dist2);
            prior=fminf(prior,before);
            if(before<.081f)++clipped;
            // Socket to tip vs the free wrist sphere (4.8 + 3.3 + 0.5 cm).
            assert(Attack::clearHand(socket,other,.086f,axis));
            const float d=sqrtf(closest({socket,socket+axis*1.14f,0},{other,other,0}).dist2);
            nearest=fminf(nearest,d);
            assert(d>.0859f);++glances;
        }
    }
    assert(glances>200);
    assert(clipped>0);
    std::printf("C04 gaze %d samples, wrist clips %d -> 0, gap to blade axis %.2f -> %.2f cm\n",
        glances,clipped,prior*100,nearest*100);
    auto movement=[&](int move,int style){
        const auto c=Cue::actor(actor(move),style,false,0);
        return hand(bank,c.clip,c.phase+.07f,false)-hand(bank,c.clip,c.phase-.07f,false);
    };
    assert(movement(Slash,0).y>20&&movement(Slash,1).y<-20);
    assert(movement(Swing,0).z>20&&movement(Smash,0).z<-20);
    auto lunge=Cue::actor(actor(Thrust),0,false,0);
    assert(lunge.clip==13&&lunge.influence(8,lunge.weight)<.10f);
    std::printf("C04 clips 10..15 %d poses, hand origins min %.2f cm, rise/drop %.2f/%.2f cm\n",
        frames,minimum,movement(Swing,0).z,movement(Smash,0).z);
}
void clocks(int hz){
    int started=0,refused=0;
    const float dt=1.f/hz;
    for(int move:{Slash,Swing,Smash,Thrust,Trip,Bash})
    for(auto kit:{School::Open,School::Murmillo,School::Hoplomachus,School::Retiarius,School::Thraex})
    for(bool npc:{false,true})for(int style:{0,1}){
        Fighter f;f.school=kit;f.face=dir(.4f);
        const unsigned serial=f.swingSerial;
        const float breath=f.breath;
        f.start(move,.54f,npc);
        const float start=f.swing;
        auto a=Attack::pose(f,style);
        if(move==Bash&&kit==School::Retiarius){
            assert(!f.canBlock()&&start==0&&f.swingSerial==serial&&f.breath==breath);
            assert(a.clip<0&&!a.window(.5f,.1f).valid());
            ++refused;
            continue;
        }
        assert(f.swingSerial==serial+1);
        ++started;
        assert(a.clip>=10&&a.clip<=15&&a.phase<1.e-5f&&a.weight<1.e-5f);
        float duration=0;
        while(f.swing>0){
            float old=f.swing;f.swing=fmaxf(0,f.swing-dt);
            auto w=a.window(old,f.swing);
            if(w.valid()){
                assert(w.from>=0&&w.to<=1&&w.to>w.from);
                duration+=(old-f.swing)*(w.to-w.from);
            }
            if(f.swing==0)break;
            const auto b=Attack::pose(f,style);
            const auto c=Cue::actor(f,style,false,0);
            assert(b.clip==a.clip&&c.clip==b.clip&&c.phase==b.phase);
            assert(b.phase>=a.phase&&b.phase<=1&&b.take>=a.take&&b.take<=1);
            assert(fabsf(b.axis.len()-1)<.0001f&&dot(b.axis,a.axis)>.54f);
            assert(c.weight>=0&&c.weight<=1);
            for(int id=1;id<19;++id)assert(c.influence(id,1)>=0&&c.influence(id,1)<=1);
            a=b;
        }
        assert(start>.50f&&!a.window(.21f,start).valid());
        assert(fabsf(duration-(move==Bash?0:a.lead+a.follow))<.00001f);
        assert(Attack::pose(f,style).clip<0);
    }
    assert(started==116&&refused==4);
}
// A missing board frees the left arm. A missing arm must not be animated
// by the same fallback. Exercise the published equipment state on both sides
// of applyGearDamage(), then give this fighter a replacement board.
void shieldLoss(int hz){
    const float dt=1.f/hz;
    int runs=0;
    for(auto kit:{School::Open,School::Murmillo,School::Thraex,School::Hoplomachus})
    for(bool npc:{false,true})for(int style:{0,1})for(float speed:{1.2f,3.f,5.f}){
        Fighter f;f.school=kit;f.speed=speed;f.face=dir(.4f);
        f.gear.equip(1,2,3,4);
        auto step=[&](const Fighter& x){return Cue::actor(x,style,true,.35f);};
        const auto loaded=step(f);
        assert(loaded.move()&&loaded.shield);
        auto delayed=f;delayed.shieldDelay=.15f;
        assert(!delayed.canBlock()&&step(delayed).shield);
        auto bash=f;bash.start(Bash,.4f,npc);
        assert(step(bash).attack==Line::Shield);
        auto cut=f;cut.start(Slash,.4f,npc);cut.swing=.38f;
        const auto intact=step(cut);
        assert(intact.shield&&intact.attack!=Line::None);

        f.block=true;
        GuardStride guard;guard.update(f,dt,1,3,true,0);
        assert(guard.weight>0);
        f.gear.shieldBroken=true;f.applyGearDamage();
        guard.update(f,dt,1,3,true,0);
        assert(!f.block&&!guard.weight&&!f.hasShield());
        const auto free=step(f);
        assert(free.clip==loaded.clip&&free.phase==loaded.phase&&!free.shield);
        assert(free.follow(15,dt)>loaded.follow(15,dt));
        assert(free.follow(8,dt)==loaded.follow(8,dt));
        auto carry=[](const Cue& c,bool left){return c.carry(left,.5f,0,0,84.5f);};
        assert(carry(free,true).z<carry(loaded,true).z);
        assert((carry(free,false)-carry(loaded,false)).len()==0);

        cut.gear.shieldBroken=true;cut.applyGearDamage();
        const auto armed=step(cut);
        assert(!armed.shield&&!armed.lostShieldArm&&armed.attack==intact.attack);
        assert(armed.clip==intact.clip&&armed.phase==intact.phase&&armed.weight==intact.weight);
        assert(armed.influence(14,1)>intact.influence(14,1));
        for(int id=5;id<=8;++id)assert(armed.influence(id,1)==intact.influence(id,1));
        cut.severed=true;assert(step(cut).influence(14,1)==0);

        bash.gear.shieldBroken=true;
        assert(bash.swing>0&&Attack::pose(bash,style).clip<0&&step(bash).attack==Line::None);
        bash.applyGearDamage();assert(bash.swing==0);
        bash.start(Slash,.4f,npc);
        assert(step(bash).attack!=Line::None&&!step(bash).shield);
        f.gear.equip(1,2,3,4);assert(!step(f).shield);
        f.gear.equip(1,2,3,0);assert(!step(f).shield);
        f.gear.equip(1,2,3,5);assert(step(f).shield);
        f.start(Bash,.4f,npc);assert(step(f).attack==Line::Shield);
        ++runs;
    }
    std::printf("C04c %d Hz %d shield losses, guard release, free arm and refit OK\n",hz,runs);
}
void motion(){
    auto f=actor(Slash);
    auto a=Attack::pose(f,0);
    assert(a.line==Line::LeftCut&&Attack::pose(f,1).line==Line::RightCut);
    for(int zone:{Arm,Head,Chest,Leg}){
        f.target=zone;
        assert((Attack::pose(f,0).axis-a.axis).len()==0);
    }
    assert(Attack::pose(f,0,true).line==Line::Low);
    auto overhead=Attack::pose(actor(Smash,.8f),0);
    assert(overhead.clip==13&&overhead.line==Line::Down);
    auto lunge=Attack::pose(actor(Thrust),0);
    assert(fabsf(lunge.take-2.f/11)<.001f&&lunge.axis.x>.99f);
    assert(Attack::pose(actor(Trip),0).axis.z<-.42f);
    f.headLost=true;assert(Attack::pose(f,0).clip<0);
    f=actor(Slash);f.throwing=Throw::CastNet;assert(Attack::pose(f,0).clip<0);
    f=actor(Slash);f.school=School::Slinger;assert(Attack::pose(f,0).clip<0);
    f=actor(Slash);f.interrupt();assert(Attack::pose(f,0).clip<0);
    f=actor(Slash);f.finish(Condition::Immediate);assert(Attack::pose(f,0).clip<0);
}
void reaction(){
    auto f=actor(Slash);f.swing=.18f;f.lastZone=Arm;f.lastSide=1;f.hitAge=.31f;
    auto g=f;g.hitAge=10;
    auto gaze=BodyReaction::derive(f,.65f,0);
    assert(gaze.lookYaw>0&&gaze.lookPitch>0&&!gaze.support.usable[1].palm);
    auto watching=Cue::actor(f,0,false,0),normal=Cue::actor(g,0,false,0);
    assert(watching.influence(4,1)<normal.influence(4,1));
    assert(watching.influence(8,1)==normal.influence(8,1)); // no extra wrist turn to look down
    g.breath=0;
    assert(BodyReaction::derive(g,.65f,0).breathing>gaze.breathing);
    assert(Cue::actor(g,0,false,0).weight<normal.weight);
    f.rightArmInjury=1;f.trauma.grip=.9f;
    assert(Cue::actor(f,0,false,0).influence(6,1)<normal.influence(6,1));
    f.severed=true;assert(Cue::actor(f,0,false,0).influence(15,1)==0);
    f=actor(Slash);int peak=0;float maximum=0;
    for(int i=-10;i<=200;i++){
        float t=.001f*i;
        float r=Attack::rebound(t,.8f,true);
        assert(r>=0&&r<=1&&(!r||(t>0&&t<.18f)));
        if(r>maximum){maximum=r;peak=i;}
        assert(r>=Attack::rebound(t,.8f,false));
    }
    assert(peak>15&&peak<70&&maximum>.6f);
    assert(Cue::actor(f,0,false,0,false,maximum).influence(6,1)<Cue::actor(f,0,false,0).influence(6,1));
    auto back=Attack::pose(f,0,false,maximum);
    assert(dot(back.axis,Attack::pose(f,0).axis)>.96f&&back.axis.y<-.04f);
    for(int i=0;i<360;i++){
        V axis=dir(i*Tau/360),free=axis*.38f;
        assert(Attack::clearHand({},free,.09f,axis));
        assert(fabsf(axis.len()-1)<.001f&&closest({{},axis,0},{free,free,0}).dist2>=sq(.0899f));
    }
    V axis{1,0,0};
    assert(!Attack::clearHand({},{.01f,0,0},.09f,axis));
    assert(Attack::clearHand({},V{-.4f,0,0},.09f,axis)&&axis.x==1);
}
// A settled veteran may attack from the ground. The right wrist is busy,
// never a load-bearing palm during the same strike. No upright leg take.
Fighter crawlingFighter(int move,bool npc,int loss){
    Fighter f;
    f.skill=.7f;f.face=dir(npc?2.4f:.0f);f.grounded=true;f.trauma.low=1;
    f.ankle=loss==0;f.legLost=loss>0;f.bothLegsLost=loss==2;
    assert(f.crawling()&&f.freeToAct());
    f.start(move,.5f,npc);f.swing=.38f;
    return f;
}
void grounded(int hz){
    int runs=0;
    for(bool npc:{false,true})for(int move:{Slash,Thrust,Swing,Smash})for(int loss:{0,1,2}){
        auto f=crawlingFighter(move,npc,loss);
        f.severed=loss==2;
        const auto body=BodyReaction::derive(f,1,0);
        assert(body.low&&body.support.grounded&&!body.support.usable[1].palm);
        const bool thrust=move==Thrust;
        const auto motion=Attack::pose(f,0);
        assert(motion.window(.39f,.37f).valid());
        assert(motion.line==(thrust?Line::Point:Line::Low));
        assert(motion.clip==(thrust?13:14)&&fabsf(motion.axis.z)<.08f);
        const auto c=Cue::actor(f,0,true,.8f);
        assert(c.attack==motion.line&&c.clip==motion.clip&&!c.move()&&!c.recovery());
        for(int id=1;id<=18;++id){
            if(id>=5&&id<=8)assert(c.influence(id,1)>0);
            else assert(c.influence(id,1)==0);
        }
        f.target=Head;
        assert((Attack::pose(f,0).axis-motion.axis).len()==0);
        const V base{2,-4,.26f};
        const V point=base+f.face*(thrust?1.14f:.82f);
        auto frame=[&](float swing){
            f.swing=swing;
            const auto m=Attack::pose(f,0);
            const auto cue=Cue::actor(f,0,false,0);
            assert(cue.attack==m.line&&cue.phase==m.phase&&cue.influence(1,1)==0);
            assert(fabsf(m.axis.len()-1)<.0001f&&m.axis.z>=-.07f);
            StrikePath::Frame x;
            // Measured in metres. The controlled hand sample is the input to
            // C03, not a hit point or an assumption about the victim's zone.
            x.hand=base+f.face*(thrust?3.2f*(.38f-swing):0);
            x.rig.blade={x.hand+m.axis*.115f,x.hand+m.axis*1.14f,.033f};
            x.rig.body[0]={{point,point,.062f},11,Leg,true,true,false};
            x.rig.count=1;
            return x;
        };
        StrikePath path;
        StrikePath::Action action;
        action.active=true;action.owner=1;action.victim=2;action.power=.5f;action.thrust=thrust;
        int hits=0;
        const float dt=1.f/hz;
        for(float t=.38f+f.wind;t>.14f;t-=dt){
            const auto w=motion.window(t,t-dt);
            if(!w.valid())continue;
            const auto x=frame(t-w.from*dt),y=frame(t-w.to*dt);
            StrikePath::Hit h;
            if(path.sample(action,x,y,(w.to-w.from)*dt,h)){
                assert(h.touch.foot&&h.touch.right&&h.touch.zone==Leg);
                assert(h.kind==(thrust?StrikePath::Kind::Thrust:StrikePath::Kind::SideCut));
                ++hits;
            }
        }
        assert(hits==1);++runs;
    }
    std::printf("C04a %d Hz %d grounded attack paths, 1 first contact per path\n",hz,runs);
}
void groundedLimits(){
    auto f=crawlingFighter(Slash,false,0);
    auto unavailable=[](Fighter g){
        assert(Attack::pose(g,0).line==Line::None);
        assert(Cue::actor(g,0,true,.2f).attack==Line::None);
    };
    auto g=f;g.skill=.59f;unavailable(g);
    g=f;g.grounded=false;unavailable(g);
    g=f;g.breath=0;unavailable(g);
    g=f;g.knock=.1f;unavailable(g);
    g=f;g.stun=.1f;unavailable(g);
    g=f;g.broken=.1f;unavailable(g);
    g=f;g.hp=0;unavailable(g);
    g=f;g.headLost=true;unavailable(g);
    g=f;g.trauma.ending=Condition::Delayed;unavailable(g);
    g=f;g.topple(.5f);unavailable(g);
    g=f;g.mounted=true;unavailable(g);
    g=f;g.throwing=Throw::CastNet;unavailable(g);
    g=f;g.move=Trip;unavailable(g);
    g=f;g.move=Bash;
    assert(Attack::pose(g,0).line==Line::Shield&&!Attack::pose(g,0).window(.39f,.37f).valid());
    g.severed=true;unavailable(g);
    f.interrupt();
    assert(Cue::actor(f,0,true,.55f).clip<0);
}
void blade(int hz,int move,int style){
    auto f=actor(move);
    const auto centre=Attack::pose(f,style);
    V target=V{0,0,1.15f}+centre.axis*.83f;
    auto current=[&](float at){
        f.swing=at;
        StrikePath::Frame frame;frame.hand={0,0,1.15f};
        auto axis=Attack::pose(f,style).axis;
        frame.rig.blade={frame.hand+axis*.115f,frame.hand+axis*1.14f,.033f};
        frame.rig.body[0]={{target,target,.052f},2,Chest,false,false,false};
        frame.rig.count=1;
        return frame;
    };
    StrikePath path;StrikePath::Action action;
    action.active=true;action.owner=1;action.victim=2;action.power=.4f;
    int hits=0;
    for(float t=f.wind+.38f;t>.12f;t-=1.f/hz){
        const auto w=centre.window(t,t-1.f/hz);
        if(!w.valid())continue;
        const auto before=current(t-w.from/hz),now=current(t-w.to/hz);
        StrikePath::Hit hit;
        if(path.sample(action,before,now,(w.to-w.from)/hz,hit)){
            const float when=.38f-t+w.from/hz+hit.seconds;
            assert(when<0&&when>-.045f);
            ++hits;
        }
    }
    assert(hits==1);
}
}
int main(){
    captures();motion();reaction();
    for(int hz:{30,60,120}){
        clocks(hz);shieldLoss(hz);afterBreak(hz);grounded(hz);
        for(int move:{Slash,Swing,Smash,Trip})for(int style:{0,1})blade(hz,move,style);
        std::printf("C04 %d Hz 116 attacks, 4 refused bashes, 8 animated blade paths OK\n",hz);
    }
    groundedLimits();
}
