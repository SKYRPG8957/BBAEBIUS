#include "../Source/BBAEBIUS/BoutDialogue.h"
#include <cassert>
#include <cstdio>
#include <string_view>
using namespace Sand;
using Cue=BoutDialogue;
int main(){
    Game g;g.series=Series::Story;g.extendedStory=true;
    auto is=[](std::string_view a,std::string_view b){assert(a==b);};
    for(int i=1;i<=18;i++){
        g.level=i;g.round();
        const int boss=Cue::boss(g);
        assert((boss!=0)==storyBoss(i));
        assert(bool(*Cue::herald(boss))==storyBoss(i));
        assert(*Cue::meet(g,false));
        is(Cue::meet(g,true),"hero.retry");
    }
    g.level=4;g.round();
    g.b.lastZone=Head;is(Cue::wound(g,false),"show.head");
    g.b.start(Thrust,.6f,true);is(Cue::swing(g,false),"show.thrust");
    g.b.hp=0;is(Cue::wound(g,false),"");is(Cue::swing(g,false),"");
    g.level=11;g.round();
    is(Cue::guard(g,true,1),"hammer.crack");
    is(Cue::guard(g,true,2),"hammer.two");is(Cue::guard(g,true,3),"hammer.three");
    is(Cue::guard(g,true,4),"hero.guard");
    g.level=1;g.round();
    g.nerve.enter(DuelNerve::Move::Fold,3);is(Cue::nerves(g),"rival.plead");
    g.nerve.enter(DuelNerve::Move::Flee,1);is(Cue::nerves(g),"rival.fear");
    g.b.headLost=true;is(Cue::nerves(g),"");
    g.a.start(Slash,.1f,false);g.a.target=Leg;is(Cue::swing(g,true),"hero.low");
    g.a.target=Head;is(Cue::swing(g,true),"hero.high");
    g.a.lastZone=Leg;g.a.lastSide=1;is(Cue::wound(g,true),"hero.rightfoot");
    g.a.legLost=true;is(Cue::wound(g,true),"");
    g.series=Series::Infinite;g.level=18;g.round();
    assert(!Cue::boss(g));is(Cue::meet(g,false),"round.start");
    g.series=Series::Classic;g.level=1;g.round();is(Cue::meet(g,false),"classic.goal");
    puts("18 bouts, roles, impact sides, shield sequence, surrender, death and alternate modes OK");
}
