#include "../Source/BBAEBIUS/Prologue.h"
#include "../Source/BBAEBIUS/CourtPerformance.h"
#include "../Source/BBAEBIUS/OathLetter.h"
#include "../Source/BBAEBIUS/ArenaAudio.h"
#include <cassert>
#include <cstdio>
#include <memory>

using namespace Sand;
namespace {
using Story=StoryEntrance;
// The real camera adapter takes UE centimetres. Exercise the same inl
// as the game, without importing an engine, footage or a private pose.
struct FVector {
    double X=0,Y=0,Z=0;
    FVector()=default;
    FVector(double x,double y,double z):X(x),Y(y),Z(z){}
    FVector operator+(FVector b)const{return {X+b.X,Y+b.Y,Z+b.Z};}
    FVector operator-(FVector b)const{return {X-b.X,Y-b.Y,Z-b.Z};}
    double Length()const{return sqrt(X*X+Y*Y+Z*Z);}
    V metres()const{return {float(.01*X),float(.01*Y),float(.01*Z)};}
};
FVector WorldPoint(V v){return {v.x*100.,v.y*100.,v.z*100.};}
struct FPostProcessSettings {
    float AutoExposureBias=0,VignetteIntensity=0,DepthOfFieldFocalDistance=0,DepthOfFieldFstop=0;
};
struct Lamp {
    float lumens=540;
    void SetIntensity(float value){lumens=value;}
};
struct FContractSet {
    static FVector Origin(){return WorldPoint({Story::TableX,0,0});}
    Lamp* Key=nullptr;
};
struct Rig {
    FVector skull;
    bool DoesSocketExist(const wchar_t*)const{return true;}
    FVector GetSocketLocation(const wchar_t*)const{return skull;}
};
struct Screen {
    V eye,forward,right,high;
    float tanX,bias,stop,vignette;
    V project(V p)const{
        const V delta=p-eye;
        const float distance=dot(delta,forward);
        assert(distance>.08f);
        const float width=distance*tanX;
        return {.5f+.5f*dot(delta,right)/width,.5f-.5f*dot(delta,high)*(16.f/9)/width,distance};
    }
};
struct Stage {
    Game Duel;
    Story Arrival;
    Lamp lamp;
    FContractSet Chamber{&lamp};
    struct {bool Fresh=false;} Director;
    Rig actor;
    struct {Rig* Skin=nullptr;} Hero;
#define TEXT(s) L##s
#include "../Source/BBAEBIUS/StoryCamera.inl"
#undef TEXT
    void start(){
        Duel.field=Duel.playerView=Duel.extendedStory=true;
        Duel.selectSeries(Series::Story);
        assert(Arrival.begin(Duel));
    }
    Screen view(){
        FVector eye,aim;float lens=0;
        FPostProcessSettings pp;
        pp.AutoExposureBias=.48f+(Duel.entry.enabled?.58f*(1-Duel.entry.outside):0)-
            (Arrival.shot==Story::Shot::Oath?.69f:0);
        Director.Fresh=false;
        StoryView(eye,aim,lens,pp);
        assert(Director.Fresh&&lens>20&&lens<100);
        assert(fabs((eye-aim).Length()-pp.DepthOfFieldFocalDistance)<.01);
        const V forward=(aim-eye).metres().unit(),right=forward.right().unit();
        return {eye.metres(),forward,right,cross(forward,right),tanf(lens*Tau/720),
                pp.AutoExposureBias,pp.DepthOfFieldFstop,pp.VignetteIntensity};
    }
};
using Shot=Story::Shot;
void exposure(){
    auto scene=std::make_unique<Stage>();
    auto& s=*scene;s.start();
    auto advance=[&](double to){
        while(s.Arrival.time+1.e-6<to)s.Arrival.advance(s.Duel,float(fmin(to-s.Arrival.time,.01)),false);
        return s.view();
    };
    const auto king=advance(2.15);
    const auto oath=advance(5.04);
    const float key=s.lamp.lumens;
    const auto paper=advance(8.1);
    const float restore=s.lamp.lumens;
    const auto west=advance(10.94);
    const auto field=advance(20);
    const float direct=key/540*exp2f(oath.bias+.68f);
    std::printf("Entry02 EV %.3f direct %.3f, Entry04 EV %.3f, seal %.3f, field %.3f\n",
        oath.bias,direct,west.bias,paper.bias,field.bias);
    std::fflush(stdout);
    assert(direct>.30f&&direct<.47f&&oath.bias<king.bias-.45f);
    assert(oath.vignette<king.vignette&&west.vignette<field.vignette);
    assert(restore==540&&fabsf(paper.bias+1.06f)<.001f);
    assert(west.bias>1.43f&&west.bias<1.8f&&fabsf(field.bias-.48f)<.001f);
}
void framing(){
    auto scene=std::make_unique<Stage>();
    auto& s=*scene;s.start();
    auto& a=s.Arrival;
    const V table={Story::TableX,0,0};
    a.advance(s.Duel,5.04f,false);
    const auto fallback=s.view();
    s.Hero.Skin=&s.actor;
    s.actor.skull=WorldPoint({0,0,1.66f}); // stale world space from arena
    assert((s.view().forward-fallback.forward).len()<1.e-5f);
    s.actor.skull=WorldPoint(s.Duel.a.p+V{.09f,0,1.66f});
    const auto live=s.view();
    assert(live.forward.z>fallback.forward.z&&live.forward.z-fallback.forward.z<.04f);
    for(float h:{1.45f,1.75f}){
        const V p=live.project(s.Duel.a.p+V{.09f,0,h});
        assert(p.x>.4f&&p.x<.6f&&p.y>.12f&&p.y<.74f);
    }
    s.Chamber.Key=nullptr;
    assert(s.view().bias==live.bias);
    s.Chamber.Key=&s.lamp;
    Mesh ink;
    Court::charter(ink);
    assert(ink.size>1000);
    float top=1,bottom=0,small=999,wax=0;
    a.advance(s.Duel,Story::Sign-a.age()+.0001f,false);
    for(;a.shot==Shot::Seal;a.advance(s.Duel,1.f/60,false)){
        const auto v=s.view();
        assert(s.lamp.lumens==540&&v.stop>=8);
        for(int i=0;i<ink.size;++i){
            const V p=v.project(table+ink.data[i].p);
            top=fminf(top,p.y);bottom=fmaxf(bottom,p.y);
            assert(p.x>.10f&&p.x<.90f&&p.y>.10f&&p.y<.87f);
        }
        const V mark=table+V{.127f,-.091f,.9649f};
        for(int i=0;i<64;++i){
            const V p=v.project(mark+dir(i*Tau/64)*.036f);
            assert(p.x>.12f&&p.x<.88f&&p.y>.10f&&p.y<.81f);
            wax=fmaxf(wax,p.y);
        }
        // Smallest capital on the last line of OathLetter, at 1600 x 900.
        const V line=table+V{-.038f,-.104f,.95812f};
        small=fminf(small,900*(v.project(line).y-v.project(line+V{0,.0075f,0}).y));
    }
    std::printf("charter %d vertices, y %.3f..%.3f, wax bottom %.3f, last line %.2f px\n",
        ink.size,top,bottom,wax,small);
    assert(small>16);
}
void movie(bool skip){
    Prologue book;
    assert(book.start(true,false,false,true));
    int opened=0,started=0;
    double position=0;
    for(int n=0;n<86*30&&book.active();++n){
        if(book.stage==Prologue::Stage::Playing){
            position=fmin(82.,position+1./30);
            book.ended=position>=82;
        }
        const auto event=book.step(1.f/30,position,skip&&position>1.);
        opened+=event==Prologue::Event::OpenMovie;
        started+=event==Prologue::Event::BeginDuel;
    }
    assert(!book.active()&&!book.failed&&opened==1&&started==1);
    assert(skip?position<1.1:position==82);
}
int sequence(int hz,int slow){
    auto scene=std::make_unique<Stage>();
    auto& s=*scene;s.start();
    auto& a=s.Arrival;auto& g=s.Duel;
    const float dt=1.f/(hz*slow);
    int frames=0,shots=0,stamps=0,horns=0;
    float last=2,hero=0,king=0;
    while(a.active()&&frames<32*hz*slow){
        ++frames;
        a.advance(g,dt,false);
        if(!a.active())break;
        const auto v=s.view();
        const float t=a.age();
        const float h=CourtAct::speech(a.shot,t,true),k=CourtAct::speech(a.shot,t,false);
        assert((!h||a.shot==Shot::Oath)&&(!k||a.shot==Shot::King));
        hero=fmaxf(hero,h);king=fmaxf(king,k);
        shots|=1<<int(a.shot);
        if(a.seal){++stamps;assert(a.shot==Shot::Seal&&fabsf(t-7.99f)<dt+.0001f);}
        if(a.horn){++horns;assert(a.shot==Shot::Horn&&fabsf(t-Story::Call)<dt+.0001f);}
        if(g.entry.lift>0)assert(stamps==1&&horns==1);
        if(a.shot==Shot::Prepare)assert(!g.entry.lift&&fabsf(v.bias-1.58f)<.001f);
        if(a.corridor()){
            assert(v.bias<=last+.0001f&&v.bias>=.479f);
            if(last<2)assert(last-v.bias<dt*3+.001f);
            if(a.shot==Shot::Through)assert(g.entry.lift>4.5f&&v.vignette==.31f);
            last=v.bias;
        }
        if(t>=Story::Opponent)assert(fabsf(v.bias-.48f)<.001f);
        assert(!g.roundTime&&!g.elapsed&&!g.swishes&&!g.contacts);
        assert(g.a.hp==g.a.maxHp&&g.b.hp==g.b.maxHp);
        if(frames%43==0||a.horn||a.seal){
            const double now=a.time;
            a.advance(g,.1f,true,true);
            const auto held=s.view();
            assert(!a.horn&&!a.seal&&a.time==now&&v.bias==held.bias);
            assert((held.forward-v.forward).len()<1.e-6f);
        }
    }
    assert(!a.active()&&!a.skipped&&shots==1022&&stamps==1&&horns==1);
    assert(a.stamps==1&&a.calls==1&&a.stops==1&&hero>.2f&&king>.2f);
    assert(!g.prev&&!g.entry.enabled&&(g.a.p-a.homeA).len()<.0001f);
    g.tick(.05f,Forward);
    assert(g.roundTime>0&&g.a.p.x>a.homeA.x);
    return frames;
}
void cuts(){
    auto scene=std::make_unique<Stage>();
    for(float t:{2.15f,5.04f,8.1f,8.85f,10.94f,13.42f,16.93f,20.f,22.94f,26.02f}){
        auto& s=*scene;s.start();
        auto& a=s.Arrival;auto& g=s.Duel;
        assert(s.view().bias==-.68f&&s.lamp.lumens==540);
        for(double left=t;left>0;left-=.01)a.advance(g,float(fmin(left,.01)),false);
        assert(a.active());s.view();
        a.advance(g,.01f,true);
        a.advance(g,40,false);
        assert(!a.active()&&a.skipped&&!a.horn&&!a.seal&&!g.entry.enabled);
        assert(!g.roundTime&&!g.prev&&(g.a.p-a.homeA).len()<.0001f);
    }
}
}
int main(){
    exposure();framing();movie(false);movie(true);cuts();
    int frames=0;
    for(int hz:{30,60,120})for(int slow:{1,4})frames+=sequence(hz,slow);
    auto bed=std::make_unique<ArenaAudio>();
    bed->signal();
    for(int n=0;n<3*ArenaAudio::Rate;++n)bed->brass(0);
    assert(bed->hornSamples>49000&&bed->hornPeak>.10f&&bed->callFrame<0);
    std::printf("entry %d frames, horn %d samples peak %.3f\n",frames,bed->hornSamples,bed->hornPeak);
}
