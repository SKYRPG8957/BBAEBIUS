#include "../Source/BBAEBIUS/LastBlow.h"
#include <cassert>
#include <cmath>
#include <cstdio>

using namespace Sand;
using Style=LastBlow::Style;

static Game arena(){
    Game g;
    g.field=g.playerView=g.traceMelee=g.extendedStory=true;
    g.series=Series::Story;g.restart();
    g.a.p={};g.b.p={1.36f,0,0};g.b.block=false;
    g.b.hp=.1f;g.think=10;
    return g;
}
static void close(Game& g,LastBlow& end,int move,BladeLine line,int part=Chest){
    auto& a=g.a;
    a.weapon=move==Smash||move==Swing;
    if(move==Thrust)a.school=School::Hoplomachus;
    a.start(move,.66f,false,line);a.edgeDriven=true;a.swing=.397f;
    const auto before=g.b;
    Contact h;h.time=.44f;h.velocity=7;h.closing=6;h.zone=part;
    h.point={1.23f,.04f,1.24f};h.normal={-1,0,0};h.relative={6,.6f,-.2f};
    assert(g.measuredHit(a,g.b,g.boutId,a.swingSerial,h));
    assert(g.b.hp==0&&g.phase==Fight);
    end.record(g,before,1);
    assert(!g.measuredHit(a,g.b,g.boutId,a.swingSerial,h));
    g.tick(.016f,0);
    assert(g.phase==Reward&&!g.b.hp&&!g.a.swing&&g.hits==1);
    end.settle(g);
}
static void through(int hz,int move,BladeLine line,Style style){
    auto g=arena();
    LastBlow end;
    close(g,end,move,line);
    assert(end.style==style&&end.playing(g)&&end.defer(g));
    const auto gold=g.purse.gold;
    const auto id=g.boutId;
    const auto a=g.a.p;
    const auto b=g.b.p;
    float prior=1,maxReach=0,maxLook=0;
    VictoryLens cam;
    int edits=0;
    for(int frame=0;end.playing(g)&&frame<6*hz;frame++){
        auto shown=g.a;
        const auto p=end.pose(g,shown);
        if(p.reach>maxReach)maxReach=p.reach;
        if(p.gaze>maxLook)maxLook=p.gaze;
        assert(shown.swing<=prior&&shown.swing>=0);
        if(shown.swing>0){
            assert(shown.cut==line&&shown.move==move);
            const auto cue=PerformanceCue::actor(shown,0,false,0);
            assert(cue.attack!=AttackMotion::Line::None);
        }
        prior=shown.swing;
        const auto shot=cam.frame(g,end,b+Up*fmaxf(.14f,1.26f-g.wait*1.67f),
                                  1.f/hz,[](V,V){return 1.f;});
        edits+=int(shot.edit);
        assert(shot.eye.z>0&&shot.fov>30&&shot.fov<91);
        assert((shot.aim-shot.eye).len()>1.3f);
        assert(!g.a.held&&!g.a.swing&&g.a.cut==BladeLine::Free&&g.a.edgeClosed);
        assert((g.a.p-a).len()==0&&(g.b.p-b).len()==0);
        assert(g.b.hp==0&&g.hits==1&&g.purse.gold==gold&&gold>0&&g.boutId==id);
        end.speech(g,2.237f);
        assert(end.voiced==(g.wait>=end.call));
        g.tick(1.f/hz,0);
    }
    assert(edits==2&&maxReach>.93f&&maxLook>.28f&&prior==0);
    assert(end.span>=end.call+2.237f+LastBlow::Fade);
    assert(g.wait>=end.span&&g.wait<end.span+.101f&&g.leaveArmory());
    assert(!end.playing(g)&&!end.owns(g)&&g.boutId!=id&&!g.a.swing);
}
static void farewell(){
    auto g=arena();
    LastBlow end;
    close(g,end,Slash,BladeLine::FromLeft);
    int calls=0;
    auto say=[&](){++calls;return 2.74f;};
    assert(!end.parting(g,say)&&!calls);
    g.wait=.16f;
    auto decap=g;decap.b.headLost=true;
    auto quiet=end;
    assert(!quiet.parting(decap,say)&&!calls);
    quiet=end;
    const float call=quiet.call;
    assert(!quiet.parting(g,[](){return 0.f;})&&quiet.call==call);
    assert(end.parting(g,say)&&!end.parting(g,say)&&calls==1);
    assert(end.call>2.9f&&end.span>end.call+1);
    g.wait=.7f;
    assert(end.portrait(g)&&end.defer(g)&&end.gestureTime(g,.02f)<.02f);
    VictoryLens cam;
    auto shot=cam.frame(g,end,{1.36f,0,1.2f},.02f,[](V,V){return 1.f;},
                        {1.36f,0,1.66f},{-1,0,0});
    assert(cam.take==3&&shot.fov>33&&shot.eye.z>0);
    auto skip=end;
    assert(skip.skip(g)&&!skip.portrait(g)&&skip.gestureTime(g,.02f)==.02f);
    g.wait=end.call+.01f;
    assert(!end.portrait(g)&&!end.defer(g));
    end.speech(g,2.22f);
    assert(end.span>g.wait+2.22f);
    ++g.boutId;
    assert(!end.playing(g)&&!end.parting(g,say)&&calls==1);
}

int main(){
    farewell();
    for(int hz:{24,30,60,120}){
        through(hz,Slash,BladeLine::ChopRight,Style::Cut);
        through(hz,Thrust,BladeLine::Point,Style::Draw);
        through(hz,Swing,BladeLine::FromLeft,Style::Hammer);
        through(hz,Smash,BladeLine::High,Style::Hammer);
    }
    {
        auto g=arena();
        g.a.leftGrip=true;g.a.rightArmLost=true;
        LastBlow end;close(g,end,Swing,BladeLine::FromLeft);
        assert(end.style==Style::Hammer);
        auto shown=g.a;g.wait=.077f;
        end.pose(g,shown);
        assert(shown.swing&&shown.leftGrip&&shown.rightArmLost&&shown.armed());
        g.a.topple(1);end.settle(g);
        assert(end.style==Style::Fall);
        const auto& fall=g.a.trauma;
        assert(end.call>=fall.contact+fall.settle+fall.rise-.001f);
    }
    {
        // The stroke hangs, never stops, and is back at full speed before
        // the first cut away. Every other ending and a skip stay in real time.
        auto g=arena();LastBlow end;
        assert(end.pace(g)==1);
        close(g,end,Slash,BladeLine::FromLeft);
        g.wait=0;assert(end.pace(g)>.2f&&end.pace(g)<.35f);
        float last=0,real=0;
        for(;g.wait<.27f;g.wait+=end.pace(g)/240,real+=1.f/240){
            assert(end.pace(g)>=last);last=end.pace(g);
        }
        assert(real>.45f&&real<.9f&&end.pace(g)==1);
        g.wait=.05f;end.skipped=true;assert(end.pace(g)==1);
        end.skipped=false;end.style=Style::Fall;assert(end.pace(g)==1);
    }
    {
        auto g=arena();LastBlow end;
        close(g,end,Slash,BladeLine::FromLeft);
        g.a.legLost=true;g.a.hop=.4f;
        end.settle(g);g.wait=.56f;
        auto shown=g.a;end.pose(g,shown);
        assert(!shown.hop&&!shown.swing&&shown.trauma.falling()&&g.a.hop==.4f);
    }
    for(int scenario=0;scenario<13;scenario++){
        auto g=arena();
        LastBlow end;
        close(g,end,Slash,BladeLine::FromLeft);
        assert(end.style==Style::Cut);
        switch(scenario){
            case 0:g.b.trauma.ending=Condition::Delayed;break;
            case 1:g.b.p.x=7;break;
            case 2:g.a.mounted=true;break;
            case 3:g.a.gear.weaponBroken=true;break;
            case 4:++g.b.slot;break;
            case 5:++g.a.swingSerial;break;
            case 6:g.a.legLost=true;break;
            case 7:g.a.ankle=true;break;
            case 8:g.b.p.x=-1;break;
            case 9:g.b.touchSerial++;break;
            case 10:g.a.stun=.5f;break;
            case 11:g.a.rightArmLost=true;break;
            case 12:g.a.passing=true;break;
        }
        end.settle(g);
        assert(end.style==Style::Fall&&end.playing(g));
        auto shown=g.a;
        const auto p=end.pose(g,shown);
        assert(!shown.swing&&!p.reach&&!p.turn);
    }
    {
        auto g=arena();
        g.b.bleed=8;g.b.hp=.001f;g.tick(.08f,0);
        assert(g.phase==Reward&&g.b.trauma.ending==Condition::Delayed);
        LastBlow end;
        end.settle(g);
        assert(end.style==Style::Fall&&!end.skip(g));
        g.wait=.62f;assert(end.skip(g)&&end.defer(g));
        const float shorter=end.span;
        g.wait+=.01f;
        assert(!end.skip(g)&&end.span==shorter);
        end.speech(g,4);
        assert(!end.voiced&&end.span<1);
        g.phase=Defeat;end.settle(g);assert(!end.owns(g));
        g.trainingPell=true;g.phase=Reward;end.settle(g);assert(!end.owns(g));
        g.trainingPell=false;g.extendedStory=false;end.settle(g);assert(!end.owns(g));
    }
    {
        auto g=arena();
        LastBlow end;close(g,end,Slash,BladeLine::High);
        g.phase=Champion;end.settle(g);
        g.wait=1;assert(end.playing(g)&&end.defer(g));
        g.wait=end.call;end.speech(g,3.505f);
        assert(end.span>=g.wait+3.505f+LastBlow::Fade);
        g.wait=end.call+LastBlow::Relief;assert(end.joy(g)==0);
        g.wait+=.5f;assert(fabsf(end.joy(g)-.5f)<.001f);
        g.a.mounted=true;assert(end.joy(g)==0);g.a.mounted=false;
        // Neither a skipped scene nor a rival with last words gets a hop.
        end.farewell=1;assert(end.joy(g)==0);end.farewell=0;
        end.skipped=true;assert(end.joy(g)==0);end.skipped=false;
        g.wait=end.span;assert(!end.playing(g));
        g.phase=Reward;assert(!end.owns(g));
    }
    {
        auto g=arena();
        LastBlow end;close(g,end,Slash,BladeLine::High);
        VictoryLens lens;
        const auto blocked=[](V,V to){return to.y>0?.1f:1.f;};
        const auto shot=lens.frame(g,end,g.b.p+Up,.016f,blocked);
        assert(shot.eye.y<-1&&shot.edit);
        g.wait=.27f;
        const auto same=lens.frame(g,end,{NAN,0,0},.016f,[](V,V){return 1.f;});
        assert(!same.edit&&same.eye.y<-1&&std::isfinite(same.aim.x));
    }
    std::puts("Last blow: cut, thrust and mace; fall, skip, wall and result ownership passed");
}
