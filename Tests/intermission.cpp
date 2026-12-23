#include "../Source/BBAEBIUS/Interlude.h"
#include "../Source/BBAEBIUS/Intermission.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <memory>
#include <string>
using namespace Sand;

static void ready(Game& g,int level){
    g.series=Series::Story;g.extendedStory=true;g.level=level;g.round();
    g.field=g.playerView=true;g.entry.reset(false);
}
static void scripts(){
    // Every page shipped with the game must parse, and stay inside its scene.
    for(const auto& page:Intermission::pages)for(const auto& shot:page.shots){
        if(!shot.script)continue;
        const auto s=Interlude::parse(shot.script);
        if(!s.ok()){std::printf("%s\n",s.problem.c_str());assert(false);}
        assert(shot.from+shot.length<=s.length+1e-4f);
        assert(s.has("cam","eye")&&s.has("lead","play"));
    }
}
static void playing(){
    auto g=std::make_unique<Game>();
    for(int level=1;level<=NoonLength;++level){
        ready(*g,level);
        Intermission p;
        const bool due=level==4||level==11||level==18;
        assert(p.begin(*g)==due&&p.active()==due);
        if(!due)continue;
        assert(p.black()>.99f);
        const bool speaks=p.page().cue[0]!=0;
        int calls=0,last=0;const float hp=g->a.hp;
        for(int i=0;p.active()&&i<4000;++i){
            p.advance(1/60.f,false);calls+=p.call;
            if(p.active()){assert(p.shot()>=last);last=p.shot();assert(p.black()>=0&&p.black()<=1&&p.sceneTime()>=p.showing().from-1e-4f);}
        }
        assert(!p.active()&&calls==int(speaks)&&g->a.hp==hp&&g->roundTime==0);
        // Once per run: neither this bout nor a rematch shows it again.
        assert(!p.begin(*g));g->round();g->entry.reset(false);assert(!p.begin(*g));
    }
}
static void refuse(){
    auto g=std::make_unique<Game>();
    ready(*g,4);{Intermission p;assert(p.begin(*g));p.advance(.016f,true);assert(!p.active()&&!p.call);}
    ready(*g,4);{Intermission p;g->roundTime=1;assert(!p.begin(*g));}
    ready(*g,4);{Intermission p;g->phase=Reward;assert(!p.begin(*g));}
    ready(*g,4);{Intermission p;g->series=Series::Classic;assert(!p.begin(*g));}
    ready(*g,4);{Intermission p;assert(p.begin(*g));p.advance(NAN,false);p.advance(-1,false);p.advance(0,false);assert(p.active()&&p.time==0);}
}
int main(){scripts();playing();refuse();std::puts("intermission: scripts, one showing per run, skip and refusals");}
