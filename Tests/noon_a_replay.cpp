#include "../Source/BBAEBIUS/Terraces.h"
#include "../Source/BBAEBIUS/ArmoryVisit.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#define BBAEBIUS_REPLAY_NATIVE
#include "../Source/BBAEBIUS/ReplayCheck.inl"
#undef BBAEBIUS_REPLAY_NATIVE

using namespace Sand;
static bool reason(const char* why,const char* expected){return why&&std::strcmp(why,expected)==0;}

static void watchdog(){
    Game g;
    FReplayCheck watch;
    assert(!watch.Watch(g,1,false));
    for(int i=0;i<120;i++)assert(!watch.Watch(g,1,false));
    assert(reason(watch.Watch(g,1,false),"clock_frozen"));
    assert(!watch.Next(1)&&watch.Next(0)&&!watch.Next(0));
    assert(reason(watch.Watch(g,14000,false),"frame_budget"));
    assert(reason(watch.Watch(g,986,true),"frame_budget"));
    assert(reason(watch.Watch(g,47,true),"capture_gap"));
    assert(!watch.Complete(g,false,1)&&!watch.Complete(g,true,46));
    watch.Finishing=true;
    for(int i=0;i<120;i++)assert(!watch.Watch(g,1,false));
    assert(reason(watch.Watch(g,1,false),"pending_png"));
}

struct ReplayFixture {
    Game g;
    V posts[172]{};
    FReplayCheck run;
    ReplayFixture(){
        Mesh arena;
        battlefield(arena,posts);
        g.field=true;g.playerView=g.requestEntry=g.extendedStory=false;
        g.climate.random.seed=1926;g.restart();g.posts=posts;
    }
};

static void verify(bool legacy){
    ReplayFixture venue;
    auto& g=venue.g;
    auto& run=venue.run;
    int last=-1,deaths=0,advances=0;
    bool sixth=false,released=false,fall=false;
    auto snap=[&](int id){
        if(id>last){assert(run.Next(id));last=id;}
    };
    for(int n=1;n<=14000;n++){
        if(const char* fault=run.Watch(g,n-1,false)){
            assert(legacy&&reason(fault,"phase_stall"));
            assert(g.level==5&&g.phase==Reward&&g.wins()==5&&last==6);
            assert((g.prev&ContinueRun)&&g.purse.boughtBout!=g.boutId);
            std::printf("CP03 legacy stuck level=%d wins=%d frame=%d reason=%s\n",g.level,g.wins(),n,fault);
            return;
        }
        if(n==90)snap(0);
        if(n==188)snap(1);
        if(n==342)snap(2);
        if(g.level==1&&g.phase==Reward&&g.wait>.69f&&g.wait<.71f&&last==2)fall=true;
        if(g.phase==Reward&&g.wait>1){
            if(g.level==1)snap(3);
            if(g.level==5)snap(6);
        }
        if(g.phase==Champion&&g.wait>1)snap(5);
        if(g.phase==Defeat&&g.wait>1)snap(7);
        if(last==7&&g.level==1&&g.phase==Fight){
            snap(8);
            assert(!legacy&&run.Complete(g,false,n)&&run.Shots==9);
            assert(fall&&released&&sixth&&advances==5&&deaths==6&&g.purse.gold==0);
            std::printf("verify end frame=%d outcomes=%d shots=%d advances=%d reset=1\n",n,deaths,run.Shots,advances);
            return;
        }
        if(g.phase==Fight&&g.level==5&&g.elapsed>1)snap(4);
        if(n<120){g.time+=1.f/60;continue;}
        const int previous=g.phase;
        int keys=FReplayCheck::VerifyKeys(g);
        if(legacy&&previous==Reward&&g.wait>1.3f)keys=One|ContinueRun;
        if(previous==Reward&&g.level==5&&(g.prev&ContinueRun)&&keys==0)released=true;
        g.tick(1.f/60,keys);
        if(previous==Fight&&g.phase!=Fight)++deaths;
        if(previous==Reward&&g.phase==Fight){
            ++advances;
            if(g.level==6)sixth=g.endless&&g.wins()==5&&g.upgrades[0]==5;
        }
    }
    assert(false&&"verification did not terminate");
}

static void reel(){
    ReplayFixture venue;
    auto& g=venue.g;
    auto& run=venue.run;
    Shop::Visit visit;
    FReplayCheck previous;
    int beforeRoom=0,inRoom=0,missed=0;
    float rate=1,slow=0,entrance=0;
    for(int n=1;n<=986;n++){
        assert(!run.Watch(g,n-1,true));
        if(!missed){
            if(const char* why=previous.Watch(g,n-1,true)){
                assert(reason(why,"capture_gap"));missed=n-1;
            }
        }
        const float dt=rate/30;
        if(n==118)entrance=2.35f;
        if(n<118)g.time+=dt;
        else if(entrance>0)entrance=fmaxf(0,entrance-dt);
        else{
            int keys=FReplayCheck::ReelKeys(g);
            if(g.phase==Reward){visit.advance(g,dt,keys);keys=0;}
            g.tick(dt,keys);
            slow=fmaxf(0,slow-dt);
            if(g.sounds&Hit)slow=.028f;
            if(g.perfect>.74f&&(g.sounds&Clash))slow=.12f;
        }
        rate=slow>0?.26f:1.f;
        if(g.phase!=Fight)rate=.34f+.66f*cap((g.wait-.32f)*2);
        if(n<46)continue;
        const bool room=g.phase==Reward&&g.wait>.85f;
        if(room)++inRoom;
        else{
            assert(previous.Next(n-46));++beforeRoom;
        }
        assert(run.Next(n-46));
        if(g.phase!=Fight&&g.wait>2.6f){
            assert(room&&run.Complete(g,true,n)&&run.Shots==beforeRoom+inRoom);
            assert(missed==beforeRoom+46&&inRoom>0&&g.parries>0&&g.hits>0);
            assert((run.Shots*800)*30==run.Shots*24000);
            std::printf("reel end frame=%d shots=%d first_missed=%d room=%d pcm_bytes=%d\n",
                n,run.Shots,missed,inRoom,run.Shots*1600);
            return;
        }
    }
    assert(false&&"reel did not terminate");
}
int main(){watchdog();verify(true);verify(false);reel();}
