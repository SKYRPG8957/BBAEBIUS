#include "../Source/BBAEBIUS/Performance.h"
#include "../Source/BBAEBIUS/BodyReaction.h"
#include "../Source/BBAEBIUS/StrikePath.h"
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
void captures(){
    Performance bank;std::ifstream input("Content/Field/Movement.bin",std::ios::binary);
    if(!input){std::puts("C04 BMC1 unavailable, motion math only");return;}
    std::vector<std::uint8_t> bytes(std::istreambuf_iterator<char>{input},{});
    assert(bank.load(bytes.data(),bytes.size()));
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
    const float dt=1.f/hz;
    for(int move:{Slash,Swing,Smash,Thrust,Trip,Bash})
    for(auto kit:{School::Open,School::Murmillo,School::Hoplomachus,School::Retiarius,School::Thraex})
    for(bool npc:{false,true})for(int style:{0,1}){
        Fighter f;f.school=kit;f.face=dir(.4f);
        f.start(move,.54f,npc);
        const float start=f.swing;
        auto a=Attack::pose(f,style);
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
        clocks(hz);
        for(int move:{Slash,Swing,Smash,Trip})for(int style:{0,1})blade(hz,move,style);
        std::printf("C04 %d Hz 120 clocks, 8 animated blade paths OK\n",hz);
    }
}
