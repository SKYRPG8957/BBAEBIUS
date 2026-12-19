#include "../Source/BBAEBIUS/StoryEntrance.h"
#include <cassert>
#include <cstdio>
using namespace Sand;
int main(){
    using S=StoryEntrance;
    for(int hz:{30,60,120})for(bool skip:{false,true}){
        Game g;g.field=g.playerView=g.extendedStory=true;g.series=Series::Story;
        S scene;
        for(g.level=1;g.level<=NoonLength;++g.level){
            g.round();const auto before=g;
            if(g.level==1){assert(!scene.revisit(g));continue;}
            assert(scene.revisit(g)&&!scene.revisit(g)&&scene.corridor()&&!scene.court());
            assert(g.entry.enabled&&!g.a.mounted&&g.a.face.x==1);
            scene.advance(g,1,true,true);assert(scene.active()&&scene.age()==S::Chamber);
            int count=0;
            while(scene.active()){
                assert(scene.corridor()&&!scene.seal&&scene.blackout()>=0&&scene.blackout()<=1);
                scene.advance(g,1.f/hz,skip&&count>hz/2);assert(++count<7*hz);
            }
            assert(scene.stamps==0&&scene.calls==int(!skip)&&scene.skipped==skip);
            assert(!g.entry.enabled&&g.a.mounted==before.a.mounted&&g.a.hp==before.a.hp);
            assert((g.a.face-before.a.face).len()==0&&(g.a.p-before.a.p).len()==0);
            assert((g.b.p-before.b.p).len()==0&&!g.roundTime&&!scene.revisit(g));
            assert(g.purse.gold==before.purse.gold&&g.boutId==before.boutId);
        }
        g.level=2;g.series=Series::Infinite;g.round();assert(!scene.revisit(g));
    }
    puts("17 dawns x 3 cadences x live/skip: horn, gate, rider, inputs and locations OK");
}
