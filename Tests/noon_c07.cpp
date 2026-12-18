#include "../Source/BBAEBIUS/SteelContact.h"
#include "../Source/BBAEBIUS/Performance.h"
#include "../Source/BBAEBIUS/MotionComfort.h"
#include "../Source/BBAEBIUS/StoryEntrance.h"
#include "../Source/BBAEBIUS/ArenaMix.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <limits>
#include <vector>

using namespace Sand;
namespace {
using Feedback=StrikeFeedback;
using Id=Feedback::Id;
using Channel=Feedback::Channel;
using Kind=Feedback::Kind;
using Event=Feedback::Event;
constexpr Id first{3,0,42},other{3,1,91};
constexpr V n{-1,0,0},point{1,0,1.2f};
constexpr float bad=std::numeric_limits<float>::quiet_NaN();

SteelContact::Response steel(SteelContact& pair,float rain=0){
    using Part=SteelContact::Part;
    using Surface=SteelContact::Surface;
    return pair.touch(.01f,point,n,{Part::Sword,Surface::Steel,{7,0,0}},
                      {Part::Sword,Surface::Steel,{}},rain);
}
StrikePath::Hit cut(int hz,bool shield=false,bool parry=false){
    StrikePath path;
    StrikePath::Action a;
    a.active=true;a.guarding=shield;a.parry=parry;a.power=.8f;
    a.bout=first.bout;a.owner=first.owner;a.swing=first.swing;a.victim=1;
    StrikePath::Frame from,to;
    for(auto f:{&from,&to}){
        const float x=.855f+(f==&from?-4:4)/float(hz);
        f->hand={x,-.6f,1.2f};
        f->rig.blade={f->hand+V{0,.15f,0},f->hand+V{0,1.1f,0},.025f};
        f->rig.body[f->rig.count++]={{point,point,.12f},shield?-3:2,Chest,false,false,shield};
    }
    StrikePath::Hit hit;
    assert(path.sample(a,from,to,1.f/hz,hit)&&hit.touch.valid());
    assert(hit.touch.shield==shield&&dot(hit.touch.normal,n)>.999f);
    return hit;
}
bool emit(Feedback& f,Kind kind,int hz,float rain=0,bool parry=false){
    assert(f.begin(first));
    SteelContact pair;
    switch(kind){
        case Kind::Body:return f.contact(cut(hz));
        case Kind::Guard:return f.contact(cut(hz,true,parry));
        case Kind::Clash:return f.clash(first,1,steel(pair,rain),n);
        case Kind::Miss:return f.finish(first,point,{8,0,0});
        case Kind::Push:return f.push(first,1,point,n,3);
    }
    return false;
}
Event verify(Kind kind,int hz,float rain=0,bool parry=false){
    Feedback f;
    assert(emit(f,kind,hz,rain,parry));
    assert(!f.finish(first,point,{8,0,0}));
    Event e;
    assert(f.take(Channel::Hand,e)&&e.kind==kind&&e.age==0&&e.parried==parry);
    assert(e.id.bout==3&&e.id.swing==42&&e.id.owner==0);
    assert(e.victim==(kind==Kind::Miss?0u:1u));
    assert(e.strength>0&&e.strength<=1&&e.volume>0&&e.volume<=1);
    assert(!f.take(Channel::Hand,e));
    f.advance(0);
    Event copy;
    assert(f.take(Channel::Sound,copy)&&copy.age==0&&!f.take(Channel::Sound,copy));
    assert(copy.kind==e.kind&&copy.strength==e.strength&&(copy.point-e.point).len()==0);
    f.advance(1.f/hz);
    assert(f.take(Channel::Camera,copy)&&copy.age==1.f/hz&&!f.take(Channel::Camera,copy));
    assert((copy.cameraAxis-e.cameraAxis).len()==0&&copy.hand==e.hand&&f.pending()==0);
    assert(e.cameraShift(.05f,7,0).len()==0&&e.cameraShift(.05f,0,1).len()==0);
    MotionComfort comfort;
    V previous{};
    float peak=0,hand=0;
    for(int i=0;i<=hz/3;++i){
        const float t=float(i)/hz;
        MotionComfort::Input in;in.yaw=t*-4;in.pitch=t*1.2f;
        auto view=comfort.step(1.f/hz,in);
        assert(view.yaw==in.yaw&&view.pitch==in.pitch);
        V shift=e.cameraShift(t,0,0);
        assert((shift+e.cameraShift(t,1,0)).len()<1.e-6f);
        assert((shift*.33f-e.cameraShift(t,0,.67f)).len()<1.e-6f);
        assert((shift-previous).len()*hz<=MotionComfort::ShiftRate);
        assert(shift.len()<=.01401f&&shift.len()<=MotionComfort::MaxShift);
        peak=fmaxf(peak,shift.len());
        hand=fmaxf(hand,AttackMotion::rebound(t,e.hand,e.blocked()));
        previous=shift;
    }
    assert(!previous.len()&&!AttackMotion::rebound(.25f,e.hand,e.blocked()));
    if(kind==Kind::Miss)assert(!peak&&!hand&&!e.sparks);
    else assert(peak>0&&hand>0&&dot(e.handAxis,n)>0&&dot(e.cameraAxis,n)>0);
    if(hz==60&&!rain&&!parry)std::printf("C07 kind=%d strength=%.3f shift=%.2fmm hand=%.3f\n",
        int(kind),e.strength,peak*1000,hand);
    return e;
}
void duplicate(){
    SteelContact pair;
    Feedback a,b;
    assert(a.begin(first)&&b.begin(other));
    auto hit=steel(pair);
    assert(hit.onset&&a.duel(first,b,other,hit,n));
    assert(!steel(pair).onset);
    pair.separated(.06f);
    auto again=steel(pair);
    assert(again.onset&&!a.duel(first,b,other,again,n));
    assert(!b.duel(other,a,first,again,n*(-1)));
    assert(!a.contact(cut(60))&&!b.push(other,0,point,n,4));
    assert(!a.finish(first,point,{8,0,0})&&!b.finish(other,point,{-8,0,0}));
    for(auto channel:{Channel::Sound,Channel::Camera,Channel::Hand}){
        Event out;
        assert(a.take(channel,out)&&out.kind==Kind::Clash&&!a.take(channel,out));
        assert(!b.take(channel,out));
    }
    std::puts("C07 swing 42, 60ms gap: 2 raw onsets, 1 event, 1 sound / camera / hand");
}
void lifecycle(){
    Feedback f;
    Event e;
    auto h=cut(60);
    assert(!f.contact(h)&&f.begin(first)&&!f.begin(first));
    auto malformed=h;
    malformed.touch.normal={};assert(!f.contact(malformed));
    malformed=h;malformed.touch.time=2;assert(!f.contact(malformed));
    malformed=h;malformed.touch.shield=true;assert(!f.contact(malformed));
    malformed=h;malformed.force=bad;assert(!f.contact(malformed));
    assert(!f.clash(first,1,{},n)&&!f.push(first,1,point,n,0));
    assert(!f.push(first,1,{bad,0,0},n,2)&&!f.push(first,0,point,n,2));
    assert(f.cancel(first)&&!f.finish(first,point,{8,0,0})&&!f.begin(first));
    assert(!f.begin({3,0,41})&&!f.begin(other)&&!f.contact(h)&&!f.pending());
    Id id=first;++id.swing;
    assert(f.begin(id)&&!f.finish(id,point,{})); // no audible movement
    ++id.swing;
    assert(f.begin(id)&&f.push(id,4,point,n,2)&&!f.push(id,4,point,n,3));
    assert(f.take(Channel::Camera,e)&&e.victim==4);
    ++id.swing;
    assert(f.begin(id)&&f.push(id,5,point,n,2));
    assert(f.take(Channel::Camera,e)&&e.victim==5);
    assert(f.take(Channel::Hand,e)&&e.victim==4);
    f.advance(-1);f.advance(bad);f.advance(.1f);
    assert(f.take(Channel::Sound,e)&&e.victim==4&&e.age==.1f);
    assert(f.pending()==1);
    f.advance(.1f);
    assert(!f.pending()&&!f.take(Channel::Sound,e)&&!f.push(id,5,point,n,3));
    assert(f.push(id,8,point,n,2)&&f.begin({4,0,1})&&!f.pending());
    assert(!f.begin(id)&&!f.contact(h)&&!f.take(Channel::Hand,e));
    f.reset();
    assert(f.begin(first)&&f.contact(h));
    f.reset();
    assert(!f.take(Channel::Hand,e)&&!f.take(Channel::Camera,e)&&!f.take(Channel::Sound,e));
    for(unsigned s=0;s<2;++s){
        id={3,0,s};
        assert(f.begin(id));
        for(unsigned i=1;i<=16;++i)assert(f.push(id,i,point,n,3));
        assert(!f.push(id,1,point,n,3)&&!f.push(id,17,point,n,3));
        assert(!f.finish(id,point,{8,0,0}));
    }
    assert(f.pending()==32);
    id={3,0,2};
    assert(f.begin(id)&&!f.push(id,2,point,n,2)&&f.overflow()==1);
    Feedback b;
    SteelContact pair;
    assert(b.begin(other)&&!f.duel(id,b,other,steel(pair),n)&&!b.pending());
    // Even when a full queue drops the event, neither blade is a miss.
    assert(!b.finish(other,point,{-8,0,0})&&!f.finish(id,point,{8,0,0}));
    assert(f.overflow()==2);
    for(auto c:{Channel::Sound,Channel::Hand,Channel::Camera}){
        for(unsigned i=0;i<32;++i)assert(f.take(c,e)&&e.id.swing==i/16&&e.victim==i%16+1);
        assert(!f.take(c,e));
    }
    assert(f.pending()==0);
}
using PCM=std::vector<int16_t>;
using Bank=std::vector<uint8_t>;
PCM audio(const Bank& bank,Kind kind,float side=1,float distance=1,bool quiet=false,float wet=0){
    ArenaMix mix;
    if(!bank.empty())assert(mix.load(bank.data(),int(bank.size())));
    Feedback f;
    Event e;
    assert(emit(f,kind,60,wet));
    const V ear=point-V{0,distance,0},right{0,side,0};
    if(!quiet){
        assert(!f.play(mix,ear,{},e)&&!f.play(mix,{0,bad,0},right,e));
        assert(f.play(mix,ear,right,e)&&e.kind==kind);
        const unsigned issued=mix.issued;
        assert(!f.play(mix,ear,right,e)&&mix.issued==issued);
        if(mix.ready)assert(issued>0&&issued<=3);
        else assert(!issued);
    }
    PCM pcm(48000);
    mix.render(pcm.data(),int(pcm.size()/2),0,false,Fight,false,false);
    return pcm;
}
double energy(const PCM& pcm,const PCM& quiet,int channel){
    double sum=0;
    for(int i=channel;i<int(pcm.size());i+=2)sum+=sq(float(pcm[i]-quiet[i]));
    return sum;
}
void continuous(const Bank& bank,int hz){
    ArenaMix mix;
    assert(mix.load(bank.data(),int(bank.size())));
    Feedback f;
    Game g;
    g.field=g.playerView=true;
    g.round();
    g.think=100;
    g.b.p=g.a.p+g.a.face*4;
    Game reference=g;
    PCM pcm(2*(48000/hz));
    const float dt=1.f/hz;
    unsigned swings=0;
    int mutedFrames=0;
    bool restored=false;
    for(int i=0;i<3*hz;++i){
        int input=i<hz?Forward:i<2*hz?Right:Back;
        const bool mute=i>=hz&&i<2*hz;
        g.tick(dt,input);reference.tick(dt,input);
        f.advance(dt);
        if(i%(hz/5)==0){
            const Id id{g.boutId,0,++swings};
            assert(f.begin(id)&&f.push(id,1,g.a.p+g.a.face,n,4));
            assert(!f.push(id,1,g.a.p,n,4)&&!f.finish(id,point,n));
            const unsigned before=mix.issued;
            Event e;
            assert(f.play(mix,g.a.p,g.a.face.right(),e)&&mix.issued==before+2);
            assert(!f.play(mix,g.a.p,g.a.face.right(),e));
            assert(f.take(Channel::Camera,e)&&f.take(Channel::Hand,e));
            assert(!f.pending()&&!f.overflow());
            // Paused rendering cannot advance the newly started voices.
            float cursors[CloseFoley::Capacity];
            for(int j=0;j<CloseFoley::Capacity;++j)cursors[j]=mix.voices[j].cursor;
            mix.render(pcm.data(),48000/hz,0,false,Fight,true,mute);
            for(int j=0;j<CloseFoley::Capacity;++j)assert(cursors[j]==mix.voices[j].cursor);
        }
        mix.trigger(g,false,false,false);
        const float level=mix.level;
        mix.render(pcm.data(),48000/hz,g.cheer,false,g.phase,false,mute);
        if(mute){
            // CloseFoley applies a 0.994 per-sample fade. Verify the envelope
            // and require exact silence after 50 ms, even during fresh hits.
            assert(mix.level<=level*expf(-.006f*(48000/hz))+1.e-6f);
            for(int j=0;j<48000/hz;++j)
                if(mutedFrames++>=2400)assert(!pcm[2*j]&&!pcm[2*j+1]);
        }else if(i>=2*hz){
            for(auto sample:pcm)if(std::abs(int(sample))>512)restored=true;
        }
        assert(g.time==reference.time&&g.rng.seed==reference.rng.seed&&g.sounds==reference.sounds);
        assert(g.a.hp==reference.a.hp&&g.b.hp==reference.b.hp&&g.a.guard==reference.a.guard);
        assert((g.a.p-reference.a.p).len()==0&&(g.b.p-reference.b.p).len()==0);
    }
    assert(swings==15&&g.time>2.99f&&mutedFrames==48000&&restored);
}
void sound(){
    std::ifstream in("Source/Studio/Foley/Close.fol",std::ios::binary);
    const Bank bank(std::istreambuf_iterator<char>{in},{});
    assert(!bank.empty());
    for(int hz:{30,60,120})continuous(bank,hz);
    const auto quiet=audio(bank,Kind::Miss,1,1,true);
    const auto silent=audio({},Kind::Miss,1,1,true);
    std::vector<PCM> signals;
    for(auto k:{Kind::Body,Kind::Miss,Kind::Clash,Kind::Guard,Kind::Push}){
        const auto right=audio(bank,k),left=audio(bank,k,-1),far=audio(bank,k,1,12);
        assert(right!=quiet&&right!=left&&audio({},k)!=silent);
        for(const auto& previous:signals)assert(right!=previous);
        signals.push_back(right);
        assert(energy(right,quiet,1)>energy(right,quiet,0)*2);
        assert(energy(left,quiet,0)>energy(left,quiet,1)*2);
        assert(energy(far,quiet,1)<energy(right,quiet,1)*.4);
        int peak=0;
        for(auto sample:right)peak=std::max(peak,std::abs(int(sample)));
        assert(peak<31900);
        std::printf("C07 PCM kind=%d peak=%d R/L=%.2f\n",int(k),peak,
                    energy(right,quiet,1)/energy(right,quiet,0));
    }
    assert(energy(audio(bank,Kind::Clash,1,1,false,1),quiet,1)<energy(signals[2],quiet,1));
}
}
int main(){
    duplicate();lifecycle();
    for(int hz:{30,60,120}){
        const auto body=verify(Kind::Body,hz),miss=verify(Kind::Miss,hz);
        const auto clash=verify(Kind::Clash,hz),wet=verify(Kind::Clash,hz,1);
        const auto guard=verify(Kind::Guard,hz),parry=verify(Kind::Guard,hz,0,true);
        const auto shove=verify(Kind::Push,hz);
        assert(clash.sparks>wet.sparks&&clash.volume>wet.volume);
        assert(parry.hand>guard.hand&&parry.strength>guard.strength);
        const Event all[]={body,miss,clash,guard,shove};
        for(int i=0;i<5;++i)for(int j=0;j<i;++j){
            assert(fabsf(all[i].strength-all[j].strength)>.001f);
            assert((all[i].handAxis-all[j].handAxis).len()>.04f);
        }
    }
    sound();
}
