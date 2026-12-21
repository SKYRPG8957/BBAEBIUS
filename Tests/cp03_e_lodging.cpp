#include "../Source/BBAEBIUS/ArmoryVisit.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>

using namespace Sand;
using Visit=Shop::Visit;

struct Play {
    Game game;
    Visit visit;
    int hz,coins=0,departures=0,refused=0;
    explicit Play(int rate):hz(rate){
        game.extendedStory=true;
        game.selectSeries(Series::Story);
        game.restart();
    }
    void victory(){
        assert(game.phase==Fight);
        // Same sole fixture as the manual walk. Never set inventory,
        // level, position, stage, orientation or the result of a purchase.
        game.b.hp=0;
        for(int n=0;n<=hz;++n)game.tick(1.f/hz,0);
        assert(game.phase==Reward&&game.purse.paidBout==game.boutId);
        visit.begin(game,0);visit.openCatalog(game);visit.enterRoom(game);
    }
    void key(int input=0){
        const bool done=visit.advance(game,1.f/hz,input);
        game.tick(1.f/hz,0);
        coins+=visit.cue==Visit::Coins;
        refused+=visit.cue==Visit::Refuse;
        if(visit.resting()){
            assert(!visit.hasProduct()&&!visit.reach&&!visit.focus()&&!visit.lift&&!visit.push);
            assert(!visit.denial&&visit.denial==game.purse.denied);
        }
        assert(std::isfinite(visit.eye().len())&&fabsf(visit.direction().len()-1)<.0001f);
        assert(visit.eye().z>.7f&&visit.fade()>=0&&visit.fade()<=1);
        if(done){assert(game.leaveArmory()&&!game.leaveArmory());++departures;}
    }
    void hold(int input,float seconds){
        const int frames=int(seconds*hz+.5f);
        for(int n=0;n<frames;++n)key(input);
    }
    void tap(int input){key(input);key();}
    void counter(){
        hold(Forward,.95f);assert(visit.atCounter());
        hold(Shove,1);key();assert(visit.stage==Visit::Inspect);
    }
    void product(int input){
        tap(input);hold(0,.75f);assert(visit.stage==Visit::Inspect);
    }
    void leave(){
        assert(visit.atDoor()&&visit.guide().target==Visit::Guide::Exit);
        const int before=departures;
        tap(Shove);
        for(int i=0;i<hz&&game.phase==Reward;i++)key(Shove);
        assert(game.phase==Fight&&departures==before+1);
    }
    void closeCounter(){
        assert(visit.shopping());
        tap(Back);hold(0,.74f);
        assert(visit.stage==Visit::Explore);
    }
    void bed(bool skip){
        closeCounter();
        hold(Back,.65f);hold(Right,.40f);key();
        assert(visit.atBed()&&visit.canRest());
        tap(Shove);hold(0,.31f);
        const V before=visit.eye(),face=visit.direction();
        key(Heavy);assert(visit.stage==Visit::SitUp);
        assert((visit.eye()-before).len()<.0001f&&(visit.direction()-face).len()<.0001f);
        hold(0,.73f);
        assert(visit.canRest()&&visit.stage==Visit::Explore);
        tap(Shove);hold(0,1.6f);
        assert(visit.stage==Visit::Night&&visit.night()==1);
        const auto saved=visit.saveRest();
        Visit replay;
        assert(replay.restoreRest(game,saved,0));
        assert((replay.eye()-visit.eye()).len()<.0001f&&(replay.direction()-visit.direction()).len()<.0001f);
        if(skip){tap(ContinueRun);assert(visit.stage==Visit::Night);tap(Jump);}
        hold(0,skip?1.8f:4.7f);
        assert(visit.rested&&!visit.canRest()&&visit.stage==Visit::Explore);
        assert(dot(visit.direction(),(Visit::Door-visit.eye()).unit())>.999f);
        hold(Forward,.57f);key();leave();
    }
};

// Reproduce B's UE 5.9 trace on #41, both ends inclusive.
static void merchant(){
    Play p(60);p.victory();
    auto& v=p.visit;
    auto& purse=p.game.purse;
    for(int n=1;n<=1136;++n){
        int keys=0;
        if(n>=54&&n<=111)keys=Forward;
        if((n>=117&&n<=173)||n==540||(n>=667&&n<=681)||n==897||n==1112)keys=Shove;
        if(n==198||n==309||n==419||(n>=870&&n<=892))keys=Right;
        if(n>=1070&&n<=1104)keys=Forward;
        if(n==256)keys=Light;
        if(n==363||n==601)keys=Aim;
        if(n==478||n==779)keys=Heavy;
        if(n>=830&&n<=868)keys=Back;
        if(n==965)keys=Jump;
        p.key(keys);
        if(n==256)assert(p.refused==1&&purse.gold==100&&purse.price(v.display)-purse.gold==45);
        if(n==530)assert(v.stage==Visit::Explore&&!v.sold&&!purse.denied&&purse.selected==Armorer::Pass);
        if(n==722)assert(v.sold&&purse.gold==15&&purse.tier(Armorer::Sword)==1);
        if(n==823)assert(v.stage==Visit::Explore&&fabsf(v.position.x+1.558f)<.001f&&!v.reach);
        if(n==915)assert(v.stage==Visit::Recline&&fabsf(v.position.x+2.891f)<.001f&&
                         fabsf(v.position.y-.786f)<.001f&&v.canRest()&&v.direction().z<-.55f);
        if(n==1065)assert(v.stage==Visit::Explore&&v.rested);
        if(n==1110)assert(v.atDoor()&&!v.canRest()&&v.position.y>1.9f);
    }
    assert(p.departures==1&&p.coins==1&&p.game.level==2&&purse.gold==15&&p.game.upgrades[0]==1);
}
static void journeys(int hz){
    Play p(hz);
    auto& g=p.game;auto& v=p.visit;auto& a=g.purse;
    p.victory();
    // No purchase today. The door consumes the visit for free.
    p.hold(Forward,.42f);p.hold(Right,1);p.key();
    assert(!v.canRest()&&!v.sold);p.leave();
    assert(a.gold==100&&p.coins==0&&g.level==2);
    p.victory();p.counter();
    assert(a.gold==208);
    p.tap(Shove);p.hold(0,2.7f);
    assert(a.weapon==Armorer::Sword&&a.gold==123&&a.tier(0)==1);
    p.bed(false);
    p.victory();p.counter();
    assert(a.gold==239);
    p.product(Two);p.tap(Shove);p.hold(0,2.7f);
    assert(a.weapon==Armorer::Mace&&a.gold==94&&a.tier(1)==1);
    p.bed(true);
    p.victory();p.counter();
    const int balance=a.gold;
    p.product(One);p.tap(Shove);
    assert(!v.sold&&a.weapon==Armorer::Sword&&a.gold==balance&&p.coins==2);
    p.tap(Dodge|Shove);p.hold(0,2.7f);
    assert(v.sold&&a.gold==balance-85&&a.tier(0)==2&&g.upgrades[0]==3);
    p.closeCounter();
    p.hold(Back,.65f);p.hold(Right,1);p.key();p.leave();
    assert(!v.rested&&p.refused==0);
    assert(g.level==5&&p.coins==3&&p.departures==4);
    std::printf("%d Hz: skip shop 100, sword 208->123, mace 239->94, equip %d->%d, upgrade ->%d\n",
        hz,balance,balance,a.gold);
}
static bool framed(const Visit& v,V mark){
    const V forward=v.direction(),side=forward.right().unit(),up=cross(forward,side);
    const V offset=mark-v.eye();
    const float half=dot(offset,forward)*tanf(81*Tau/720);
    return fabsf(dot(offset,side))<half&&fabsf(dot(offset,up))<half*9/16;
}
static void room(){
    Visit v;v.lodging=true;v.age=.42f;
    assert(framed(v,{0,0,1.28f})&&framed(v,Visit::Door)&&framed(v,{-3.83f,1.43f,.51f}));
    // Also cover the host's N148 jump out of Inspect, bypassing Withdraw.
    v.sold=true;v.position={-2.95f,.84f,0};
    v.reach=v.blend=v.push=v.lift=v.denial=1;
    v.next(Visit::Recline);v.elapsed=16.f/60;
    assert(!v.reach&&!v.focus()&&!v.lift&&!v.push&&!v.denial&&!v.hasProduct());
    assert(framed(v,{-3.83f,2.01f,.59f})&&!framed(v,{0,0,1.86f}));
    v.elapsed=.50f;assert(framed(v,{-3.83f,1.42f,.51f}));
    v.next(Visit::Night);
    assert((v.eye()-Visit::Pillow).len()<.0001f&&v.direction().z>.97f);
    v.next(Visit::Wake);v.elapsed=.18f;assert(framed(v,{-4.36f,1.42f,2.94f}));
    v.elapsed=1.03f;assert(framed(v,Visit::Door));
    v.elapsed=Visit::WakeTime;
    assert((v.eye()-v.walkView().eye).len()<.0001f&&dot(v.direction(),(Visit::Door-v.eye()).unit())>.9999f);
    v.position={-2.891f,1.982f,0};v.next(Visit::Depart);v.elapsed=.24f;
    assert(framed(v,{-3,2.405f,1.08f}));
    float speed=0,turn=0;
    for(int hz:{30,60,120})for(int rate:{1,4})for(float yaw:{-3.1f,-1.57f,0.f,1.57f,3.1f})
        for(float y:{.34f,.84f,1.50f})for(float x:{-3.16f,-2.63f}){
            v.position={x,y,0};v.yaw=yaw;v.next(Visit::Recline);
            V prev=v.eye(),last=v.direction();
            for(auto stage:{Visit::Recline,Visit::Night,Visit::Dawn,Visit::Wake}){
                v.next(stage);
                const float duration=stage==Visit::Recline?Visit::LieTime:stage==Visit::Night?Visit::DarkTime:
                    stage==Visit::Dawn?Visit::DawnTime:Visit::WakeTime;
                const int frames=int(ceilf(duration*hz*rate));
                for(int i=0;i<=frames;i++){
                    v.elapsed=i*duration/frames;
                    const auto mix=v.atmosphere();
                    assert(mix.highWindow>0&&mix.exit>0&&mix.hearth<430&&mix.shelter>=.66f&&mix.shelter<=1);
                    const auto eye=v.eye(),look=v.direction();
                    assert(eye.z>.70f&&eye.z<1.61f&&eye.x>=-3.84f&&eye.y<2.03f);
                    assert(fabsf(look.len()-1)<.001f);
                    speed=fmaxf(speed,(eye-prev).len()*hz*rate);
                    turn=fmaxf(turn,(look-last).len()*hz*rate);
                    if(!i)assert((eye-prev).len()<.0001f&&(look-last).len()<.0001f);
                    if(stage==Visit::Recline){
                        v.stage=Visit::SitUp;
                        assert((eye-v.eye()).len()<.00001f&&(look-v.direction()).len()<.00001f);
                        v.stage=stage;
                    }
                    prev=eye;last=look;
                }
            }
        }
    std::printf("camera 30/60/120 Hz normal & quarter: %.3f m/s, %.3f rad/s, reversible cancel\n",speed,turn);
    std::fflush(stdout);
    assert(speed<4&&turn<13);
}
int main(){
    merchant();
    for(int hz:{30,60,120})journeys(hz);
    room();
}
