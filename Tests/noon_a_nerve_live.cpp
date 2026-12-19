#include "../Source/BBAEBIUS/RivalRhythm.h"
#include <cassert>
#include <cstdio>
using namespace Sand;
using M=DuelNerve::Move;
static Game duel(int level,float separation=1.92f){
    Game g;
    g.field=g.playerView=g.extendedStory=true;
    g.series=Series::Story;g.level=level;g.climate.forced=Climate::Clear;
    g.round();g.a.p={0,0,g.a.p.z};g.b.p={separation,0,g.b.p.z};
    return g;
}
static void run(int hz){
    const float dt=1.f/hz;
    {
        auto g=duel(1);
        g.b.block=true;
        assert(g.b.receive(Slash,Chest,1,.98f)==0);
        float back=0;
        for(int k=0;k<hz;++k){
            g.tick(dt,0);
            if(g.nerve.move==M::GiveGround){
                assert(dot(g.b.face,(g.a.p-g.b.p).unit())>.97f);
                assert(!g.b.swing);back=fmaxf(back,g.distance()-1.92f);
            }
        }
        assert(back>.35f&&back<1.6f);
        printf("%d Hz shield step back %.3f m\n",hz,back);
    }
    {
        auto g=duel(1);
        assert(g.b.receive(Slash,Chest,1,.99f)>.7f);
        float maxRange=0,turned=1;bool left=false,returned=false;
        V old=g.b.face;
        for(int k=0;k<4*hz;++k){
            g.tick(dt,0);maxRange=fmaxf(maxRange,g.distance());
            if(g.nerve.move==M::Flee){
                left=true;assert(!g.b.block&&!g.b.swing);
                turned=fminf(turned,dot(g.b.face,(g.a.p-g.b.p).unit()));
                assert(dot(old,g.b.face)>.94f);
            }
            if(left&&g.nerve.move==M::Watch&&dot(g.b.face,(g.a.p-g.b.p).unit())>.98f)returned=true;
            old=g.b.face;
        }
        assert(left&&returned&&turned<-.75f&&maxRange>4.3f&&g.distance()<maxRange-.35f);
        printf("%d Hz fled to %.3f m, turned, returned to %.3f m\n",hz,maxRange,g.distance());
    }
    {
        auto g=duel(1);
        g.b.hp=g.b.maxHp*.30f;
        g.b.receive(Slash,Chest,.90f,.67f);
        const int gold=g.purse.gold;
        int crouched=0;
        for(int k=0;k<6*hz;++k){
            g.tick(dt,0);
            if(g.nerve.move==M::Fold){
                assert(g.b.hp>0&&!g.b.swing&&!g.b.block&&g.b.parry==0);
                assert(g.phase==Fight&&g.purse.gold==gold&&!g.b.prone());
                if(g.b.posture.pose.duck>.95f)++crouched;
            }
        }
        assert(crouched>hz*2&&g.b.posture.pose.duck==0);
        g.round();assert(!g.nerve.folded&&!g.nerve.changes);
        printf("%d Hz hands down %.3f s, no extra payment\n",hz,crouched*dt);
    }
    {
        auto g=duel(4);g.a.hp=g.a.maxHp=500;
        g.a.armor=.52f;
        int starts=0;unsigned old=g.b.swingSerial;
        float prevCool=0;bool pressed=false;
        for(int k=0;k<9*hz;++k){
            const bool chasing=g.nerve.pushing();
            g.tick(dt,0);
            pressed|=g.nerve.pushing();
            if(g.b.swingSerial!=old){
                assert(prevCool<=dt+.0002f);
                if(chasing||g.nerve.pushing())++starts;
                old=g.b.swingSerial;
            }
            prevCool=g.b.cool;
        }
        printf("%d Hz aggressive attacks %d\n",hz,starts);
        assert(pressed&&starts>=2);
    }
    {
        auto g=duel(18,2.1f);
        g.think=1;
        bool lure=false,counter=false;
        for(int k=0;k<2*hz;++k){
            if(lure&&g.nerve.age>.22f){g.a.cool=.55f;g.a.block=false;}
            g.tick(dt,0);
            if(g.nerve.move==M::Bait)lure=true;
            if(g.b.swing){counter=g.b.finisher&&g.hasOpening(g.a);break;}
        }
        assert(lure&&counter);
    }
    {
        auto g=duel(8);g.b.p.x=DeckX-.23f;g.a.p.x=g.b.p.x-1.7f;
        g.b.receive(Slash,Chest,1,.87f);
        for(int k=0;k<2*hz;++k){
            g.tick(dt,0);assert(g.nerve.move!=M::Flee&&g.nerve.move!=M::GiveGround);
            assert(g.b.p.x<=DeckX&&fabsf(g.b.p.y)<=DeckY);
        }
    }
}
int main(){setbuf(stdout,nullptr);for(int hz=30;hz<=120;hz*=2)run(hz);}
