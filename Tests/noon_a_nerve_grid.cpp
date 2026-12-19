#include "../Source/BBAEBIUS/Duel.h"
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>

using Brain=Sand::DuelNerve;
using M=Brain::Move;

// Compare ordered decisions, not their frame numbers. The controller sees
// one hit, a fixed distance and an optional opening from t=0.7 s onward.
struct Trace {
    std::array<M,8> moves{};
    unsigned n=0;
    void add(M m){assert(n<moves.size());moves[n++]=m;}
    bool operator==(const Trace& rhs)const{return n==rhs.n&&moves==rhs.moves;}
    M first()const{return n?moves[0]:M::Watch;}
    M last()const{return n?moves[n-1]:M::Watch;}
};

static Trace replay(int hz,int rank,unsigned variant,Brain::View v,bool opening){
    Brain b;b.reset(rank,variant);
    Trace history;
    for(int step=0;step<6*hz/5;++step){
        v.opening=opening&&step*10>=hz*7;
        const auto before=b.move;
        b.step(1.f/hz,v);
        v.hit=0;
        if(b.move!=before)history.add(b.move);
        assert(b.fear>=0&&b.fear<=1&&b.heat>=0&&b.heat<=1);
        assert(v.room||!b.retreat());
        if(rank>=4)assert(b.move!=M::Fold&&b.move!=M::Flee);
        if(rank==1)assert(b.move!=M::Bait&&b.move!=M::Riposte);
        assert(opening||b.move!=M::Riposte);
    }
    return history;
}

// A delayed response must not pause the real fear clock, start early,
// override a new deflection or persist while the fighter cannot react.
static void crossing(int hz){
    for(int mode=0;mode<5;++mode){
        const float dt=1.f/hz;
        Brain b;b.reset(1,0);
        Brain::View v;v.health=.8f;v.breath=.65f;v.range=2;v.hit=.8f;
        b.step(dt,v);v.hit=0;
        int ticks=0;
        while(b.delay>0){
            assert(b.move==M::Watch);
            const bool due=b.delay<=dt;
            v.ready=mode!=1;v.mobile=mode!=2;v.deflected=due&&mode==3;
            if(due&&mode==4)v.hit=.4f;
            b.step(dt,v);++ticks;
            assert(ticks<=hz/3);
            if(due)break;
        }
        assert(ticks*dt>=.19f-.00001f&&ticks*dt<.19f+dt+.00001f);
        if(mode==4){assert(b.delay>0&&b.move==M::Watch);continue;}
        if(mode==3){assert(b.move==M::GiveGround);continue;}
        assert(std::fabs(b.fear-(.742f-.052f*ticks*dt))<.00001f);
        if(mode==0){assert(b.move==M::Flee);continue;}
        assert(b.move==M::Watch);
        v.ready=v.mobile=true;b.step(.05f,v);
        assert(b.move==M::GiveGround);
    }
}

// The gameplay loop subdivides long frames. Use its actual touch reader and
// movement rules as a separate check, with one controlled contact record.
static bool fieldReaction(int hz){
    using namespace Sand;
    Game g;
    g.field=g.playerView=g.extendedStory=true;
    g.series=Series::Story;g.level=1;g.climate.forced=Climate::Clear;
    g.round();g.a.p={0,0,g.a.p.z};g.b.p={2,0,g.b.p.z};
    g.think=5;g.b.hp=.8f*g.b.maxHp;g.b.breath=65;
    g.b.note(Chest,Slash,false,false,.8f).depth=.8f;
    for(int i=0;i<hz&&g.nerve.move==M::Watch;++i)g.tick(1.f/hz,0);
    std::printf("%d Hz field escape=%d, first reaction frame ends at %.6f s\n",
                hz,int(g.nerve.move==M::Flee),g.roundTime);
    return g.nerve.move==M::Flee;
}

int main(){
    unsigned cases=0,different=0,first=0,final=0,run=0,step=0,turn=0;
    for(int rank=1;rank<=5;++rank)for(unsigned variant=0;variant<4;++variant)
    for(int hp=1;hp<=10;++hp)for(float breath:{.10f,.25f,.40f,.65f,.95f})
    for(float range:{1.5f,2.f,2.5f,3.f,4.f})for(float hit:{0.f,.2f,.4f,.6f,.8f})
    for(bool room:{false,true})for(bool opening:{false,true}){
        Brain::View v;v.health=.1f*hp;v.breath=breath;v.range=range;v.hit=hit;v.room=room;
        const auto a=replay(30,rank,variant,v,opening);
        const auto b=replay(60,rank,variant,v,opening);
        const auto c=replay(120,rank,variant,v,opening);
        ++cases;
        if(!(a==b&&b==c))++different;
        if(a.first()!=b.first()||b.first()!=c.first()){
            ++first;
            if(c.first()==M::Flee)++run;
            if(c.first()==M::GiveGround)++step;
            if(c.first()==M::Turn)++turn;
        }
        if(a.last()!=b.last()||b.last()!=c.last())++final;
    }
    std::printf("30/60/120 Hz, %u conditions, %u runs, %u matching sequences. "
                "Different first=%u (120 Hz fled=%u stepped=%u turned=%u), last=%u\n",
                cases,cases*3,cases-different,first,run,step,turn,final);
    bool field=true;
    for(int hz:{30,60,120,144,240})if(!fieldReaction(hz))field=false;
    if(cases!=100000||different||first||final||!field)return 1;
    for(int hz:{30,60,120,144,240})crossing(hz);
    std::puts("Reaction boundary, deflection, new hit, mobility and readiness passed");
}
