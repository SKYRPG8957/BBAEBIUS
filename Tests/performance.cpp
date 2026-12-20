#include "../Source/BBAEBIUS/Performance.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>

using namespace Sand;

static void gaitChecks(){
    Fighter f;
    auto sustained=[&](int hz,float speed,float span){
        FootCadence rhythm;
        float rate=0;
        f.speed=speed;
        for(int i=0;i<hz;i++)rate=rhythm.rate(f,1.f/hz,span,true);
        assert(rhythm.settled>.999f);
        assert(fabsf(rhythm.rate(f,1.f/hz,2.f,false)-.5f)<1e-6f);
        assert(rhythm.settled==0);
        return rate;
    };
    for(int hz:{30,60,120}){
        const float walk=sustained(hz,1.28f,.755594f);
        const float jog=sustained(hz,3.28f,.527487f);
        const float run=sustained(hz,6.44f,.486512f);
        assert(fabsf(walk-60.f/64)<.00001f&&jog>walk+.3f&&run>jog+.3f);
        f.trauma.limp=.7f;
        assert(sustained(hz,1.28f,.755594f)<walk);
        f.trauma.limp=0;
        if(hz==60)printf("cycles/s walk %.3f jog %.3f sprint %.3f\n",walk,jog,run);
    }
    // An accelerating take must keep the UE contact timing. A large increase
    // in speed is not an invitation to double-advance a second clip clock.
    FootCadence rhythm;
    for(int i=1;i<=22;i++){
        f.speed=i*.24f;
        const float span=f.speed<1.6f?.755594f:f.speed<3.6f?.527487f:.486512f;
        const float base=f.speed<1.6f?1.22f:f.speed<3.6f?2.9f:5.65f;
        assert(fabsf(rhythm.rate(f,1.f/60,span,true)-cap(f.speed/base,.65f,1.28f)/span)<.00001f);
    }
    f.speed=2.6f;
    const auto jog=PerformanceCue::actor(f,0,true,.375f);
    assert(jog.clip==7&&jog.phase==.375f&&jog.upperBlend()&&fabsf(jog.running-.5f)<.00001f);
    assert(jog.influence(2,jog.weight)>.7f&&jog.influence(6,jog.weight)>.60f);
    for(int id:{1,9,10,11,16,17,18})assert(jog.influence(id,jog.weight)==jog.weight);
    assert(jog.follow(9,.01f)==1&&jog.follow(6,.01f)>jog.follow(8,.01f));
    const auto loose=jog.follow(8,1.f/30);
    assert(fabsf(1-sq(1-jog.follow(8,1.f/60))-loose)<1.e-5f);
    f.school=School::Hoplomachus;
    const auto spear=PerformanceCue::actor(f,0,true,.375f);
    assert(spear.follow(8,1.f/30)<loose&&spear.shield);
    f.rightArmInjury=1;
    const auto hurt=PerformanceCue::actor(f,0,true,.375f);
    assert(hurt.carry(false,.7f,0,0,85).z<spear.carry(false,.7f,0,0,85).z);
    assert(hurt.carry(true,.7f,0,0,85).z==spear.carry(true,.7f,0,0,85).z);
    f.severed=true;
    assert(!PerformanceCue::actor(f,0,true,.375f).shield);
    f.start(Thrust,.74f,false);f.swing=.38f;
    const auto action=PerformanceCue::actor(f,0,false,.375f);
    assert(action.clip==13&&action.follow(8,.016f)==1);
    assert(action.carry(false,.8f,8,7,89).len()==0);
    assert(PerformanceCue{}.carry(false,.7f,6,4,95).len()==0);
}

static void guardChecks(){
    // Portrait24 branches plus two representative descendants. The ancestry
    // mask must move fingers with the shield and leave every toe on its leg.
    constexpr int parents[]={-1,0,1,2,3,2,5,6,7,1,9,10,2,12,13,14,1,16,17,15,18};
    auto parent=[&](int id){return parents[id];};
    for(int id=0;id<=18;++id)
        assert(GuardStride::upper(id,parent)==PerformanceCue::upperJoint(id));
    assert(GuardStride::upper(19,parent)&&!GuardStride::upper(20,parent));
    constexpr int guardTake=7;
    constexpr float span=1.279996f;
    for(int hz:{30,60,120})for(bool first:{false,true}){
        Game game;
        game.field=game.playerView=true;game.requestEntry=false;
        game.round();game.firstView=first;game.think=99;game.b.root=99;
        game.a.face={1,0,0};game.yaw=0;game.b.p=game.a.p+V{19,0,0};
        const float dt=1.f/hz;
        GuardStride shield;
        FootCadence rhythm;
        float cycle=.15f;
        for(int sign:{1,-1}){
            float turns=0;
            // Guarded retreats keep the view-facing shield in either camera.
            // The back step therefore runs the leg cadence in reverse.
            const int phase=sign;
            for(int i=0;i<2*hz;i++){
                game.tick(dt,Guard|(sign>0?Forward:Back));
                const auto& f=game.a;
                const float previous=shield.at;
                shield.update(f,dt,span,guardTake,true,0);
                assert(f.block&&shield.take==guardTake);
                assert(fabsf(shield.at-fmodf(previous+dt,span))<1.e-5f);
                const float rate=rhythm.rate(f,dt,.755594f,shield.moving);
                if(!shield.moving)continue;
                const float next=FootCadence::advance(cycle,rate*dt,f,true);
                const float step=remainderf(next-cycle,1.f);
                if(i>(first?hz/4:hz/2)){
                    assert(phase*step>0&&fabsf(step)<.05f&&shield.weight==1);
                    assert(PerformanceCue::actor(f,0,true,next).clip==7);
                    turns+=step;
                }
                cycle=next;
            }
            assert(phase*turns>1.5f);
            assert(game.a.face.x>.99f&&dot(game.a.stride,game.a.face)*sign>.99f);
            if(hz==60)printf("guard movement %.3f m/s phase travel %+.3f cycles\n",game.a.speed,turns);
        }
        for(int i=0;i<hz/3;++i){
            game.tick(dt,Guard);shield.update(game.a,dt,span,guardTake,true,0);
        }
        assert(!shield.moving&&shield.weight==1&&shield.take==guardTake);
        game.tick(dt,0);shield.update(game.a,dt,span,guardTake,true,0);
        assert(shield.weight>0&&shield.weight<1);
        for(int i=0;i<hz/3;++i)shield.update(game.a,dt,span,guardTake,true,0);
        assert(shield.weight==0&&shield.take<0);
    }
    Fighter rival;rival.school=School::Secutor;rival.speed=2.7f;rival.block=true;
    GuardStride ready;
    ready.update(rival,.10f,span,guardTake,true,0);
    assert(ready.moving&&ready.weight==1);
    for(int i=0;i<15;++i){
        Fighter f=rival;GuardStride state=ready;
        switch(i){
            case 0:f.start(Thrust,.7f,true);break;
            case 1:f.recoil=.12f;break;
            case 2:f.stun=.1f;break;
            case 3:f.ankle=true;break;
            case 4:f.severed=true;break;
            case 5:f.mounted=true;break;
            case 6:f.dodge=.15f;break;
            case 7:f.topple(.84f);break;
            case 8:f.legLost=true;f.hop=.1f;break;
            case 9:f.charging=.8f;break;
            case 10:f.hp=0;break;
            case 11:f.school=School::Retiarius;break;
            case 12:f.shieldDelay=.2f;break;
            default:break;
        }
        state.update(f,.016f,span,guardTake,i!=13,i==14?.1f:0.f);
        assert(!state.moving&&!state.weight&&state.take<0&&!state.at);
    }
}

int main(){
    gaitChecks();guardChecks();
    Performance bank;
    using Bytes=std::vector<std::uint8_t>;
    Bytes stream={'B','M','C','1',21,0,18,0};
    auto append=[&](int n){
        const auto bits=std::uint16_t(n);
        stream.push_back(bits&255);stream.push_back(bits>>8);
    };
    for(int k=0;k<21;++k){
        append(2);append(k>=16?30:60);
        for(int i=0;i<2;i++){
            append(i*400-200);append(0);append(8500+500*i);
            for(int j=0;j<18;j++){
                append(0);append(0);append(0);append(i?-32767:32767);
            }
        }
    }
    Performance::Pose sample;
    assert(!bank.ready()&&!bank.sample(0,0,sample));
    assert(bank.load(stream.data(),stream.size()));
    assert(bank.seconds(-1)==0&&bank.seconds(21)==0);
    assert(!bank.sample(-1,0,sample)&&!bank.sample(21,1,sample));
    assert(!bank.sample(10,1.1f,sample)&&!bank.sample(10,-.1f,sample));
    assert(bank.sample(20,.5f,sample)&&sample.translation[0]==0);
    assert(fabsf(sample.translation[2]-87.5f)<.0002f);
    for(auto& q:sample.rotation)assert(fabsf(q[3]-1)<.00001f);
    assert(!bank.load(nullptr,stream.size())&&!bank.ready());
    assert(!bank.load(stream.data(),stream.size()-1));
    for(int bad:{0,3,4,6,8,10,25}){
        auto corrupt=stream;corrupt[bad]=0;
        assert(!bank.load(corrupt.data(),corrupt.size()));
        assert(!bank.ready()&&!bank.sample(0,0,sample));
    }
    stream.push_back(0);
    assert(!bank.load(stream.data(),stream.size()));
    Fighter f;f.speed=1.2f;
    assert(PerformanceCue::actor(f,0,true,.5f).clip==7);
    f.speed=5;
    assert(PerformanceCue::actor(f,0,true,.5f).clip==9);
    f.slow=1;
    assert(PerformanceCue::actor(f,0,true,.5f).clip==6);
    f.trauma.limp=.86f;
    assert(PerformanceCue::actor(f,0,true,.5f).clip==8);
    f.mounted=true;
    assert(PerformanceCue::actor(f,0,true,.5f).clip<0);
    f.mounted=false;f.start(Thrust,.74f,false);f.swing=.38f;
    assert(PerformanceCue::actor(f,0,false,0).clip==13);
    f.topple(.88f);f.trauma.fallTime=f.trauma.contact;
    auto fall=PerformanceCue::actor(f,0,false,0);
    assert(fall.recovery()&&fall.weight>.85f&&fall.phase==0);
    f.hp=0;assert(PerformanceCue::actor(f,0,false,0).clip<0);
    assert(PerformanceCue::spectator(0,.1f,.8f,0).clip==16);
    assert(PerformanceCue::spectator(1,.1f,0,.8f).clip==20);
    for(int clip=16;clip<=20;++clip){
        PerformanceCue cue;cue.clip=clip;
        assert(cue.freeHands(0)==1&&cue.freeHands(.75f)==.25f&&cue.freeHands(1)==0);
    }
    assert(PerformanceCue{}.freeHands(1)==1);
    std::ifstream source("Content/Field/Movement.bin",std::ios::binary);
    if(source){
        Bytes real(std::istreambuf_iterator<char>{source},{});
        assert(bank.load(real.data(),real.size()));
        int total=0;
        for(int k=0;k<Performance::Clips;++k){
            int frames=bank.range[k].frames;total+=frames;
            for(int j=0;j<frames;++j){
                assert(bank.sample(k,float(j)/(frames-1),sample));
                for(auto& q:sample.rotation)
                    assert(fabsf(sq(q[0])+sq(q[1])+sq(q[2])+sq(q[3])-1)<.00002f);
            }
        }
        for(int id:{7,9}){
            Fighter runner;runner.speed=id==7?1.28f:6.44f;
            const auto cue=PerformanceCue::actor(runner,0,true,0);
            assert(cue.clip==id);
            float low=100,high=-100;
            for(int j=0;j<bank.range[id].frames;j++){
                assert(bank.sample(id,float(j)/(bank.range[id].frames-1),sample));
                const auto& h=sample.translation;
                const auto offset=cue.carry(false,cue.weight,h[0],h[1],h[2]);
                low=fminf(low,offset.x);high=fmaxf(high,offset.x);
                assert(offset.len()<19);
            }
            assert(high-low>(id==7?3.f:6.f));
            printf("clip %d ready guide range %.2f cm\n",id,high-low);
        }
        printf("performance clips %d frames %d\n",Performance::Clips,total);
    }
    puts("performance ok");
}
