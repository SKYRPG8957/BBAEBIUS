#include "../Source/BBAEBIUS/BossEntrance.h"
#include "../Source/BBAEBIUS/FallingBlade.h"
#include "../Source/BBAEBIUS/StoryEpilogue.h"
#include <cassert>
#include <cstdio>
#include <limits>

using namespace Sand;
namespace {
using B=BossEntrance;
using ShopItem=Armorer;
struct Clip {
    float seconds=1;
    float GetPlayLength()const{return seconds;}
};
struct Rig {
    struct {
        Clip take[8]={{2.13f},{1.26f},{},{},{.93f},{1.16f},{1.77f},{.81f}};
        int missing=-1;
        bool IsValidIndex(int i)const{return i>=0&&i<8;}
        Clip* operator[](int i){return i==missing?nullptr:&take[i];}
    } Takes;
    int Current=0,Previous=0;
    float From=0,At=0,Mix=1,Weight=0,GuardLift=0,Stride=0;
    PerformanceCue Cue;
};
float visible(const B::View& v,V point,float aspect){
    const V front=(v.aim-v.eye).unit(),right=front.right().unit(),high=cross(front,right);
    const V delta=point-v.eye;
    const float width=dot(delta,front)*tanf(v.lens*Tau/720);
    assert(width>0);
    return 1-fmaxf(fabsf(dot(delta,right)),aspect*fabsf(dot(delta,high)))/width;
}
void binds(B& e,const B::View& v,Rig& rig){
    assert(e.bind(rig));
    assert(rig.At>=0&&rig.At<=rig.Takes[rig.Current]->seconds);
    assert(rig.From>=0&&rig.From<=rig.Takes[rig.Previous]->seconds);
    assert(rig.Mix>=0&&rig.Mix<=1&&rig.Weight>=0&&rig.Weight<=1);
    assert(rig.Cue.attack==AttackMotion::Line::None&&rig.Cue.guard.take<0);
    assert(!v.rival.swing&&!v.rival.charging&&v.rival.throwing==Throw::None);
    if(rig.Current==B::Walk){
        assert(rig.Previous==B::Idle&&rig.Cue.clip==7&&rig.Cue.loop&&!rig.Cue.mass);
    }else if(rig.Current==B::Idle){
        assert(!v.rival.block&&rig.Cue.clip<0&&rig.Previous==e.plan().action);
        assert(fabsf(rig.Stride-.85f*rig.Mix)<1.e-5f);
    }else{
        assert(rig.Previous==B::Walk&&rig.Current==e.plan().action);
        if(rig.Current==B::Guard){
            assert(v.rival.block&&rig.Cue.clip<0&&fabsf(rig.Stride-.85f*(1-rig.Weight))<1.e-5f);
            assert(fabsf(rig.GuardLift-rig.Weight*(e.plan().level==2?15.f:-8.f))<1.e-5f);
        }else{
            const int clip=rig.Current==B::Lunge?13:rig.Current==B::HeavyCut?12:e.plan().level==4?10:11;
            assert(!v.rival.block&&rig.Cue.clip==clip);
        }
    }
    // A missing asset must leave Rival.Update's presentation untouched.
    Rig invalid;
    invalid.Current=3;invalid.At=.321f;invalid.Takes.missing=rig.Current;
    assert(!e.bind(invalid)&&invalid.Current==3&&invalid.At==.321f);
    invalid.Takes.missing=-1;
    invalid.Takes[rig.Previous]->seconds=std::numeric_limits<float>::infinity();
    assert(!e.bind(invalid)&&invalid.Current==3&&invalid.At==.321f);
}
void camera(){
    int frames=0;
    float body=1,weapons=1,feet=1,rate=0,turn=0;
    V poses[8]{},views[8]{};
    for(const auto& plan:B::roster)for(int hz:{30,60,120})for(int slow:{1,4}){
        Game g;g.playerView=g.field=g.extendedStory=true;
        g.selectSeries(Series::Story);g.level=plan.level;g.round();
        B e;assert(e.begin(g,false));
        Rig rig;
        int calls=0,sounds=0;
        const auto origin=g.b.p;
        const auto dt=1.f/(hz*slow);
        float step=0,tip=-1;
        B::View last=e.frame(g);
        float skin=1,arm=1,base=1;
        while(e.active()){
            const auto v=e.frame(g);
            const auto& r=v.rival;
            binds(e,v,rig);
            if(rig.Current==B::Lunge&&rig.Cue.phase>=.32f&&tip<0)tip=float(e.time);
            assert(r.step>=step-1.e-5f&&fabsf(r.face.len()-1)<1.e-5f&&r.speed<2.9f);
            step=r.step;
            assert(g.b.p.x==origin.x&&g.b.face.x==-1&&g.roundTime==0);
            if(g.card.bridge()){
                assert(fabsf(v.eye.y)<DeckY&&fabsf(v.eye.x)<DeckX&&v.eye.z>DeckZ);
                assert(fabsf(r.p.y)<DeckY&&fabsf(r.p.x)<DeckX&&r.p.z==DeckZ);
            }
            if(e.time>=e.walkTime())assert((r.p-origin).len()<1.e-5f);
            rate=fmaxf(rate,(v.eye-last.eye).len()/dt);
            turn=fmaxf(turn,(r.face-last.rival.face).len()/dt);
            last=v;
            // Synthetic reach in the actor's frame. Use the real weapon
            // segments and the outer prongs, without a private animation.
            const V side=r.face.right(),hilt=r.p+r.face*.37f+side*.32f+Up*1.12f;
            FallingBlade::Frame frame;
            FallingBlade::weapon(frame,r.school,false);
            const bool pole=r.school==School::Retiarius||r.school==School::Hoplomachus;
            const V rest=pole?r.face*.75f+side*.30f+Up*.36f:
                r.face*.8f+side*.33f+Up*(-.47f+rig.Stride*.82f);
            for(float ratio:{16.f/9,21.f/9,2560.f/1080}){
                for(V p:{r.p+Up*2.04f,r.p+Up*1.62f,r.p+Up*1.25f-side*.5f,hilt})
                    skin=fminf(skin,visible(v,p,ratio));
                if(e.time<.5*e.walkTime())base=fminf(base,visible(v,r.p,ratio));
                for(V axis:{(r.face+side*.22f+Up*.12f).unit(),rest.unit()}){
                    const V across=cross(Up,axis).unit();
                    const V broad=cross(axis,across);
                    for(int j=0;j<=frame.extras;++j){
                        const V q=frame.edge(j).b;
                        arm=fminf(arm,visible(v,hilt+across*q.x+broad*q.y+axis*q.z,ratio));
                    }
                }
            }
            const double t=e.time;
            e.advance(dt,true,true);
            assert(e.active()&&!e.footfalls&&!e.call&&e.time==t);
            e.advance(dt,false);
            sounds+=e.footfalls;calls+=int(e.call);++frames;
        }
        body=fminf(body,skin);weapons=fminf(weapons,arm);feet=fminf(feet,base);
        assert(sounds==plan.steps&&calls==1&&(last.rival.face-g.b.face).len()<1.e-5f);
        assert((tip>0)==(plan.action==B::Lunge));
        assert(!e.begin(g,false)&&!e.bind(rig));
        if(hz==60&&slow==1){
            B display;assert(display.begin(g,false));
            display.time=display.displayAt();
            const auto v=display.frame(g);
            binds(display,v,rig);
            assert(fabsf(rig.At/rig.Takes[rig.Current]->seconds-plan.peak)<1.e-5f);
            for(int j=0;j<display.index;++j){
                assert((poses[j]-v.rival.face).len()>.005f);
                assert((views[j]-(v.eye-origin)).len()>.15f);
            }
            poses[display.index]=v.rival.face;views[display.index]=v.eye-origin;
            std::printf("%02d plant %.3f tip %.3f display %.3f exit %.3f end %.3f clip %d "
                "margin %.3f / %.3f / %.3f\n",plan.level,e.walkTime(),tip,e.displayAt(),
                e.walkTime()+plan.hold,e.duration(),rig.Cue.clip,skin,arm,base);
        }
    }
    std::printf("frames %d, margin body %.3f gear %.3f approach %.3f camera %.3f m/s yaw %.3f rad/s\n",
        frames,body,weapons,feet,rate,turn);
    std::fflush(stdout);
    assert(body>.10f&&weapons>.11f&&feet>.06f&&rate<3.5f&&turn<1.8f);
}
void finish(Game& g){
    // Resolve one rival per step, including all four changes of focus.
    const int n=g.card.teams()?5:1,prior=g.purse.gold;
    for(int i=0;i<n;++i){
        assert(g.standing(false)==n-i&&g.phase==Fight&&g.b.hp>0);
        g.b.finish(Condition::Incapacitated);
        g.tick(.01f,0);
        if(i+1<n)assert(g.purse.gold==prior&&g.phase==Fight);
    }
    assert(g.standing(false)==0&&g.purse.paidBout==g.boutId);
    const int after=g.purse.gold;
    for(int i=0;i<11;++i)g.tick(.1f,0);
    assert(g.purse.gold==after);
}
void finale(Game& g,int how,float dt){
    StoryEpilogue e;
    const int gold=g.purse.gold;
    const unsigned id=g.boutId;
    assert(g.phase==Champion&&e.begin(g,true));
    e.advance(g,dt,true,false);assert(e.active());
    e.advance(g,dt,false,false);
    int calls=0;
    while(e.active()){
        const bool skip=how==1&&e.time>=11;
        if(how==2){
            const double t=e.time;
            e.advance(g,.1f,true,true);assert(e.active()&&e.time==t&&!e.voiceStart);
        }
        e.advance(g,dt,skip,false);
        calls+=e.voiceStart;
        assert(g.purse.gold==gold&&g.phase==Champion&&g.boutId==id);
    }
    assert(calls==(how==1?0:1)&&!e.begin(g,false));
    if(how==1)assert(!e.continueRun(g,true));
    assert(!e.continueRun(g,false)&&e.continueRun(g,true));
    assert(!e.continueRun(g,true)&&!e.continueRun(g,false)&&!e.continueRun(g,true));
    assert(g.phase==Reward&&g.endless&&g.series==Series::Infinite&&g.purse.gold==gold);
    assert(g.boutId==id&&g.leaveArmory()&&!g.leaveArmory()&&g.level==19);
}
void campaign(int hz,int how,bool orders){
    Game g;g.playerView=g.field=g.extendedStory=true;
    g.selectSeries(Series::Story);
    const float dt=1.f/hz;
    int paid=0,spent=0,shown=0,selected=-1;
    const int buys[]={ShopItem::Sword,ShopItem::Cuirass,ShopItem::Shield,ShopItem::Pass,
        ShopItem::Mace,ShopItem::Spear,ShopItem::Sword};
    B e;
    for(int i=1;i<=NoonLength;++i){
        const auto card=storyFixture(i);
        assert(g.series==Series::Story&&g.level==i&&g.phase==Fight&&g.style()==storyStyle(i));
        assert(g.card.stage==card.stage&&g.card.bout==card.bout&&g.b.school==card.school);
        assert(g.b.rank==card.rank&&g.b.skill==rankRules(card.rank).skill);
        assert(g.card.teams()==(i==7)&&g.card.bridge()==(i==8));
        assert(g.standing(true)==(i==7?5:1)&&g.standing(false)==g.standing(true));
        assert(g.purse.weapon==selected&&g.a.weapon==(selected==ShopItem::Mace));
        if(i==8)assert(g.a.p.z==DeckZ&&g.b.p.z==DeckZ&&g.distance()==15);
        assert(e.begin(g,false)==storyBoss(i));
        if(e.active()){
            ++shown;int footfalls=0;
            while(e.active()){
                e.advance(dt,how==1,how==2&&e.time<dt);
                if(how==2&&e.time<dt){assert(!e.call&&!e.footfalls);e.advance(dt,false);}
                footfalls+=e.footfalls;
            }
            assert(footfalls==(how==1?0:e.plan().steps));
            assert(!e.begin(g,false)&&g.roundTime==0);
        }
        finish(g);
        paid+=100+(i>10?80:(i-1)*8)+(i==7?40:0);
        assert(g.purse.gold==paid-spent);
        if(i==NoonLength)break;
        assert(g.phase==Reward);
        if(orders&&i<=7){
            const int it=buys[i-1],tier=it==ShopItem::Pass?0:g.purse.tier(it)+1;
            assert(g.purse.order(g.boutId,it,tier,g.upgrades));
            assert(!g.purse.order(g.boutId,it,tier,g.upgrades));
            if(ShopItem::primary(it))selected=it;
            spent+=g.purse.price(it);
        }
        if(orders&&i==8){
            assert(g.purse.equip(ShopItem::Spear));selected=ShopItem::Spear;
        }
        assert(g.purse.gold==paid-spent&&g.leaveArmory()&&!g.leaveArmory());
    }
    assert(shown==8&&paid==2840&&spent==(orders?620:0));
    finale(g,how,dt);
    assert(!e.begin(g,false)&&g.purse.weapon==selected&&g.purse.gold==paid-spent);
    if(orders)assert(g.purse.tier(ShopItem::Sword)==2&&g.upgrades[0]==4&&g.upgrades[1]==1);
}
void legacy(){
    // The legacy ten-bout capture shares its bridge card with the new
    // campaign. Keep ArenaMode's opt-in gate outside BossEntrance::begin.
    Game g;g.field=true;g.selectSeries(Series::Story);
    for(int i=1;i<=StoryLength;++i){
        assert(!g.longStory()&&g.level==i&&g.card.school==StoryCard[i-1].school);
        B e;
        if(g.extendedStory)e.begin(g,false);
        assert(!e.active());
        finish(g);
        if(i<StoryLength)assert(g.leaveArmory());
    }
    assert(g.phase==Champion&&g.level==10);
    StoryEpilogue movie;assert(!movie.begin(g,false));
}
void restart(){
    for(int level:{1,7,8,18}){
        Game g;g.field=g.playerView=g.extendedStory=true;
        g.selectSeries(Series::Story);
        if(level>1){
            finish(g);
            assert(g.purse.order(g.boutId,ShopItem::Sword,1,g.upgrades));
            assert(g.leaveArmory()&&g.purse.gold==15);
            g.level=level;g.round();
        }
        B e;
        if(e.begin(g,false))e.advance(.01f,true);
        g.a.finish(Condition::Immediate);g.tick(.01f,0);
        assert(g.phase==Defeat&&!e.begin(g,false));
        const unsigned before=g.boutId;
        for(int i=0;i<10;++i)g.tick(.1f,0);
        StoryEpilogue film;
        assert(film.begin(g,false)&&!film.won);
        film.advance(g,.1f,true,false);
        assert(!film.active()&&!film.begin(g,false)&&!film.continueRun(g,true));
        g.tick(.01f,Restart);
        assert(g.boutId==before+1&&g.level==1&&g.phase==Fight&&g.purse.gold==0&&!g.endless);
        assert(g.purse.weapon==-1&&!g.purse.tier(ShopItem::Sword)&&g.upgrades[0]==0);
        finish(g);assert(g.leaveArmory()&&e.begin(g,false));
    }
}
}
int main(){
    static_assert(StoryLength==10&&NoonLength==18);
    camera();
    for(int hz:{30,60,120})for(int how:{0,1,2})for(bool orders:{false,true})campaign(hz,how,orders);
    restart();legacy();
    std::puts("18 campaigns, 4 restarts, 2840 / 2220 gold, Infinite 19");
}
