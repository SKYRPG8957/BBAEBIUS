#include "../Source/BBAEBIUS/BodyReaction.h"
#include "../Source/BBAEBIUS/HitMotion.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
#include <cmath>
#include <type_traits>

using namespace Sand;
namespace {
using Original=BodyReaction(*)(const Fighter&,float,float);
static_assert(std::is_same_v<decltype(&BodyReaction::derive),Original>);
static_assert(std::is_trivially_copyable_v<BodyReaction>);
Fighter front(int site,int side,float strength){
    Fighter f;
    f.hp=f.maxHp=500;
    f.face={1,0,0};f.push={-1,0,0};
    f.trauma.transfer(f.push,f.push,{},{},.5f,false);
    assert(f.receive(Slash,site,strength,.65f,false,side)>0);
    f.decay(.11f);
    return f;
}
void originalCall(){
    for(int zone:{Arm,Leg}){
        BodyReaction samples[2];
        for(int side:{0,1}){
            auto& q=samples[side];
            q=BodyReaction::derive(front(zone,side,1),.11f,.25f);
            const auto soft=BodyReaction::derive(front(zone,side,.2f),.11f,.25f);
            assert(q.turn*(side?1:-1)>0&&fabsf(q.turn)>1.9f*fabsf(soft.turn));
            assert(!q.low&&!q.oneLeg&&q.active);
            if(zone==Leg)assert(q.buckle[side]>q.buckle[1-side]&&q.buckle[side]>.025f);
            if(zone==Arm)assert(q.buckle[0]==0&&q.buckle[1]==0);
        }
        assert(fabsf(samples[0].turn+samples[1].turn)<.00001f);
    }
}
bool close(float a,float b){return fabsf(a-b)<.00001f;}
HitMark measured(int zone,int side,float depth,V v,bool foot=false){
    Contact c;
    c.time=.23f;c.zone=zone;c.right=side==1;c.foot=foot;c.relative=v;
    return HitMark::measured(c,depth);
}
void repeated(int hz){
    int bodies=0,blocked=0,feet=0;
    const float dt=1.f/hz;
    for(int victim:{0,1})for(int side:{0,1})for(int site:{Chest,Arm,Leg,Head})
    for(int dirIndex=0;dirIndex<8;dirIndex++){
        Game g;g.round();
        auto& f=victim?g.b:g.a;
        f.hp=f.maxHp=500;f.school=School::Open;
        f.face=dir(.43f+victim*Tau*.5f);
        f.push=f.face; // Deliberately inconsistent with the actual hit.
        f.breath=38;f.warmth=64;
        const auto v=f.face*(-cosf(dirIndex*Tau/8))+f.face.right()*sinf(dirIndex*Tau/8);
        float old=0;
        for(int follow:{0,1}){
            const auto depth=f.receive(Slash,site,follow?.19f:1.f,follow?.16f:.78f,false,side,site==Leg);
            assert(depth>0);
            auto mark=measured(site,side,depth,v*4,site==Leg);
            for(int i=0;i<hz/5;++i)f.decay(dt);
            const auto native=HitMotion::from(f,mark);
            const auto before=BodyReaction::derive(f,f.hitAge,.16f);
            const auto hp=f.hp,age=f.hitAge,bleed=f.bleed,clock=f.cool;
            const auto use=BodyUse::from(f);
            auto q=before;
            q.refine(f,mark);
            assert(q.active&&q.reaction.active&&q.reaction.side==side);
            assert(close(q.chestPitch-before.chestPitch,native.pitch-before.reaction.pitch));
            assert(close(q.chestRoll-before.chestRoll,native.roll-before.reaction.roll));
            assert(close(q.turn,native.turn)&&close(q.lookYaw,native.lookYaw));
            assert(q.breathing==before.breathing&&q.release==before.release&&q.head==before.head);
            assert(q.support.usable[0].palm==before.support.usable[0].palm);
            if(site==Arm||site==Leg){
                if(!dirIndex)assert(q.turn*(side?1:-1)>0);
                if(dirIndex==4)assert(q.turn*(side?1:-1)<0);
            }
            if(site==Leg){
                auto shin=before;
                auto calf=mark;calf.foot=false;
                shin.refine(f,calf);
                assert(close(q.reaction.sink,1.08f*shin.reaction.sink));
                assert(q.buckle[side]>q.buckle[1-side]);
                assert(q.reaction.shift*(side?1:-1)<0);
                ++feet;
            }
            if(site==Head)assert(!q.lookPitch&&!q.lookYaw);
            if(follow)assert(q.reaction.hurt<old*.5f);
            old=q.reaction.hurt;
            auto same=q;
            same.chestPitch+=.052f; // Another consumer's breathing contribution.
            for(int j=0;j<5;++j)same.refine(f,mark);
            auto stale=mark;stale.side=1-side;same.refine(f,stale);
            stale=mark;stale.zone=(site+1)%4;same.refine(f,stale);
            same.refine(f,{});
            assert(close(same.chestPitch,q.chestPitch+.052f)&&same.chestRoll==q.chestRoll);
            assert(same.turn==q.turn&&same.lookPitch==q.lookPitch&&same.reaction.hurt==q.reaction.hurt);
            assert(f.hp==hp&&f.bleed==bleed&&f.hitAge==age&&f.cool==clock);
            for(int a=Slash;a<=Net;++a)assert(use.allows(a)==bodyAllows(f,a));
            ++bodies;
        }
        g.round();f.school=School::Open;f.block=true;
        f.parry=dirIndex%2?.16f:0;
        const auto hp=f.hp;
        assert(f.receive(Slash,site,1,.77f,true,side,site==Leg)==0);
        auto guard=BodyReaction::derive(f,0,0);
        guard.refine(f,measured(site,side,1,v));
        assert(!guard.reaction.active&&!guard.turn&&!guard.lookYaw&&hp==f.hp&&!f.bleed);
        ++blocked;
    }
    assert(bodies==256&&feet==64&&blocked==128);
    std::printf("C10a %dHz hits %d including feet %d, guards/parries %d, duplicate deltas 0\n",hz,bodies,feet,blocked);
}
void glance(int hz){
    for(int zone:{Arm,Leg})for(int side:{0,1}){
        auto f=front(zone,side,1);
        float peak=0,last=0,peakSpeed=0;
        for(int i=0;i<=hz;++i){
            f.hitAge=float(i)/hz;
            const auto q=BodyReaction::derive(f,f.hitAge,cap(.36f-f.hitAge));
            if(f.hitAge<.095f||f.hitAge>.88f)assert(!q.lookPitch&&!q.lookYaw);
            assert(q.lookYaw*(side?1:-1)>=0&&q.lookPitch>=0&&q.lookPitch<=.86f);
            peak=fmaxf(peak,q.lookPitch);
            peakSpeed=fmaxf(peakSpeed,fabsf(q.lookPitch-last)*hz);
            last=q.lookPitch;
        }
        assert(peak>(zone==Arm?.58f:.71f)&&peakSpeed<7.f);
        f.hitAge=.33f;
        const auto hard=BodyReaction::derive(f,.33f,.03f);
        auto graze=hard;
        graze.refine(f,measured(zone,side,.12f,f.push,zone==Leg));
        assert(graze.lookPitch<hard.lookPitch*.5f);
        f.start(Slash,.25f,false);
        assert(BodyReaction::derive(f,.33f,.03f).lookPitch<hard.lookPitch*.2f);
    }
}
void guardSequence(int hz){
    int accepted=0,ignored=0;
    for(int side:{0,1})for(int zone:{Chest,Arm,Leg,Head})
    for(bool parry:{true,false})for(bool guardFirst:{false,true}){
        Fighter f;
        f.face={1,0,0};f.push={-1,0,0};
        auto guard=[&]{
            f.block=true;f.parry=parry?.1f:0;
            assert(f.receive(Slash,Chest,1,.4f,true,0)==0);
            f.block=false;
        };
        if(guardFirst)guard();
        f.decay(1.f/hz);
        const auto depth=f.receive(Slash,zone,.47f,.4f,false,side,zone==Leg);
        assert(depth>0);
        const auto mark=measured(zone,side,depth,f.push,zone==Leg);
        f.decay(1.f/hz);
        if(!guardFirst)guard();
        f.decay(1.f/hz);
        auto pose=BodyReaction::derive(f,.1f,.25f);
        const auto shieldClock=f.recoil;
        pose.refine(f,mark);
        assert(shieldClock>0&&f.recoil==shieldClock);
        if(guardFirst){
            assert(pose.reaction.active&&pose.reaction.side==side);
            ++accepted;
        }else{
            assert(!pose.reaction.active&&!pose.turn&&!pose.lookYaw);
            ++ignored;
        }
    }
    assert(accepted==16&&ignored==16);
}
void ownership(){
    for(int side:{0,1}){
        auto f=front(Arm,side,1);
        f.throwing=side?Throw::Stone:Throw::CastNet;
        auto released=BodyReaction::derive(f,.11f,.25f);
        released.refine(f,measured(Arm,side,.71f,f.push));
        assert(released.reaction.hand[side].back==0&&released.reaction.hand[side].down==0);
        const auto raw=front(Arm,side,.2f);
        for(int i=0;i<9;++i){
            auto off=raw;
            switch(i){
                case 0:off.topple(.67f);break;
                case 1:off.mounted=true;break;
                case 2:off.dodge=.3f;break;
                case 3:off.loseFoot(side);break;
                case 4:off.finish(Condition::Incapacitated);break;
                case 5:off.finish(Condition::Immediate);break;
                case 6:off.legLost=true;off.hop=1.5f;break;
                case 7:off.recoil=.17f;break;
                case 8:off.decay(1.2f);break;
            }
            auto pose=BodyReaction::derive(off,.1f,0);
            const auto old=pose;
            pose.refine(off,measured(Arm,side,1,f.push));
            assert(!pose.reaction.active&&pose.reaction.weight(8)==1);
            assert(old.buckle[0]==pose.buckle[0]&&old.buckle[1]==pose.buckle[1]);
            if(off.legLost)assert(pose.oneLeg&&pose.buckle[0]==0&&pose.buckle[1]>0);
            if(off.ankle)assert(!pose.support.usable[side].sole);
            if(!off.hp)assert(!pose.active&&!bodyAllows(off,Slash));
        }
    }
    auto f=front(Arm,0,1);
    f.receive(Slash,Arm,1.f,1.f,false,0);
    f.decay(.22f);
    auto q=BodyReaction::derive(f,.22f,.14f);
    assert(f.severed&&!q.shieldArm&&!q.release&&q.lookYaw<0&&!q.support.usable[0].palm);
    assert(q.reaction.hand[0].down==0&&bodyAllows(f,Slash)&&!bodyAllows(f,Bash));
}
}
int main(){
    originalCall();ownership();
    for(int hz:{30,60,120}){repeated(hz);guardSequence(hz);glance(hz);}
}
