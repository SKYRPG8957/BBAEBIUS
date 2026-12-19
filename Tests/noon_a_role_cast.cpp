#include "../Source/BBAEBIUS/SceneVoices.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <set>
#include <vector>
using namespace Sand;
int main(int argc,char** argv){
    using Room=ArenaBus::Space;
    if(argc<2){
        assert(BoutDialogue::role(6)==BoutDialogue::role(16));
        assert(BoutDialogue::role(8)==BoutDialogue::role(13));
        puts("named roles OK, supply Arena.vox to audition every card");return 0;
    }
    std::ifstream f(argv[1],std::ios::binary);assert(f);
    std::vector<unsigned char> data(std::istreambuf_iterator<char>(f),{});
    SceneVoices s;assert(s.voices.load(data.data(),data.size()));
    Game g;g.series=Series::Story;g.field=g.playerView=g.extendedStory=true;
    std::set<unsigned> names[NoonLength+1],common,gate;
    for(int pass=0;pass<6;++pass)for(int i=1;i<=NoonLength;++i){
        g.level=i;g.round();s.begin(g,Room::Arrival,false,false,90,100);
        s.entrance(StoryEntrance::Shot::Prepare);const auto call=s.voices.caption();
        assert(call.id&&call.duration<StoryEntrance::Walk-StoryEntrance::Chamber);
        gate.insert(call.id);
        s.voices.mix(nullptr,136320);s.entrance(StoryEntrance::Shot::Horn);
        if(call.duration>2.84f)assert(s.voices.caption().id==call.id);
        else assert(!s.voices.active());
        s.begin(g,Room::Boss,false,false,90,100);s.introduce(i);
        const auto cue=s.voices.caption();assert(cue.id&&cue.duration<6);
        if(storyBoss(i)){
            if(pass==0)assert(cue.event.substr(0,5)=="boss.");
            if(pass==1)assert(cue.event==BoutDialogue::herald(i));
            names[i].insert(cue.id);
        }else if(i==7)assert(cue.event=="rival.rider");
        else {assert(cue.event=="rival.dare");common.insert(cue.id);}
        s.voices.mix(nullptr,2400);s.introduce(i);
        assert(s.voices.caption().remaining<cue.duration);
    }
    for(int i=1;i<=NoonLength;++i)if(storyBoss(i))assert(names[i].size()>=3);
    assert(common.size()>=4&&gate.size()==3);
    g.series=Series::Infinite;g.restart();
    for(int i:{2,4,6,8,11,13,16,18,44556}){
        g.level=i;g.round();s.begin(g,Room::Boss,false,false,90,100);s.introduce(i);
        assert(s.voices.caption().event.substr(0,6)=="rival.");
    }
    printf("108 gate + rival cues, 8 named bouts with >=3 variants, %d common takes\n",int(common.size()));
}
