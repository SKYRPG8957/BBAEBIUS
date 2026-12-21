#include "../Source/BBAEBIUS/DefeatScene.h"
#include <cassert>
#include <cstdio>
#include <cwchar>
#include <limits>
using namespace Sand;
static Game arena(Series mode){
    Game g;
    g.extendedStory=g.playerView=g.field=g.traceMelee=true;
    g.selectSeries(mode);
    g.a.p={};g.b.p={1.53f,0,0};g.a.face={1,0,0};g.b.face={-1,0,0};
    g.a.hp=.1f;g.b.school=School::Thraex;
    g.b.start(Thrust,.6f,true);g.b.edgeDriven=true;g.b.swing=.378f;
    g.b.cut=BladeLine::Point;g.b.pointPitch=-.23f;
    return g;
}
static void fell(Game& g,DefeatScene& end){
    const auto before=g.a;
    Contact h;
    h.time=.42f;h.velocity=6;h.closing=5;h.zone=Head;
    h.point={.07f,.02f,1.68f};h.normal={1,0,0};h.relative={-6,.5f,0};
    assert(g.measuredHit(g.b,g.a,g.boutId,g.b.swingSerial,h));
    assert(!g.a.hp&&g.phase==Fight);
    end.record(g,before,2);
    g.tick(.01f,0);
    assert(g.phase==Defeat);
    end.settle(g);
}
static void story(int hz,Series mode){
    Game g=arena(mode);
    DefeatScene end;fell(g,end);
    assert(end.last.swing&&end.last.zone==Head&&end.last.move==Thrust);
    const auto touches=g.a.touchSerial,serial=g.b.swingSerial,bout=g.boutId;
    const auto gold=g.purse.gold;
    const float dt=1.f/hz;
    int edits=0,frames=0;
    float prev=1;
    for(;end.playing(g)&&frames<hz*6;++frames){
        Fighter winner=g.b;
        auto cue=end.pose(g,winner);
        assert(!g.b.swing&&!g.a.hp&&g.b.swingSerial==serial&&g.a.touchSerial==touches);
        assert(winner.swing<=prev&&winner.swing>=0&&cue.rest>=0&&cue.rest<=1);
        if(winner.swing)assert(winner.pointPitch==-.23f&&winner.cut==BladeLine::Point);
        prev=winner.swing;
        const auto s=end.frame(g,{0,.03f,1.2f-g.a.fall},{1.56f,0,1.21f},dt,
            [](V,V){return 1.f;});
        assert(s.eye.z>.10f&&s.aim.z>0&&s.fov>=44&&s.fov<70);
        edits+=s.edit;
        g.tick(dt,0);
    }
    assert(frames/hz==3&&edits==2&&end.black(g)>.99f);
    assert(g.boutId==bout&&g.purse.gold==gold&&!g.purse.paidBout);
    for(int i=0;i<hz;++i){
        Fighter idle=g.b;
        const auto gesture=end.pose(g,idle);
        assert(!idle.swing&&gesture.rest==1&&!gesture.gaze);
        auto s=end.frame(g,{0,0,.28f},{1.53f,0,1.24f},dt,[](V,V){return 1.f;});
        assert(s.edit==(i==0)&&end.take==3);
        // The verdict occupies the left third. Both actors must stay to its right.
        const auto right=(s.aim-s.eye).right().unit();
        assert(dot(g.a.p-s.eye,right)>0&&dot(g.b.p-s.eye,right)>0);
        g.tick(dt,0);
    }
    assert(g.a.touchSerial==touches&&g.b.swingSerial==serial&&!g.purse.paidBout);
    g.tick(dt,Restart);
    assert(g.phase==Fight&&!end.owns(g)&&!end.playing(g));
}
int main(){
    for(int hz:{30,60,120})for(auto mode:{Series::Story,Series::Infinite,Series::Classic})story(hz,mode);
    auto g=arena(Series::Story);DefeatScene end;fell(g,end);
    g.wait=.90f;
    short wave[]{10000,12000,-10000,-12000};
    end.hush(g,wave,2,false);
    assert(wave[0]>0&&wave[0]<5000&&wave[2]<0);
    const auto old=wave[0];end.hush(g,wave,2,true);
    assert(wave[0]==old);
    auto img=end.frame(g,{std::numeric_limits<float>::infinity(),0,0},g.b.p,.01f,
        [](V a,V b){return b.z>a.z+1?1.f:.1f;});
    assert(img.eye.z>2&&img.edit);
    assert(end.skip(g)&&!end.skip(g));
    for(int i=0;i<5;++i)g.tick(.1f,0);
    assert(!end.playing(g)&&g.phase==Defeat);
    auto idle=g.b;
    assert(end.pose(g,idle).rest==1&&!idle.swing);
    Fighter::Touch h;
    h.zone=Arm;h.right=true;assert(!std::wcscmp(end.region(h),L"오른팔"));
    h.zone=Leg;h.right=false;assert(!std::wcscmp(end.region(h),L"왼다리"));
    h.foot=h.right=true;assert(!std::wcscmp(end.region(h),L"오른발"));
    assert(!std::wcscmp(end.blow(Thrust),L"찌르기")&&!std::wcscmp(end.blow(Slash),L"베기"));
    g.a.trauma.ending=Condition::Delayed;g.wait=.2f;end.settle(g);
    assert(end.playing(g)&&!end.last.swing);
    auto actor=g.b;end.pose(g,actor);assert(!actor.swing);
    g.trainingPell=true;end.settle(g);assert(!end.playing(g));
    g.trainingPell=false;g.extendedStory=false;end.settle(g);assert(!end.playing(g));
    std::puts("Defeat: last contact, two camera takes, 3 modes, skip, arena audio, delayed loss and retry OK");
}
