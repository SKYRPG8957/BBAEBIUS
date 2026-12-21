#include "../Source/BBAEBIUS/ArenaBus.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <vector>
using namespace Sand;
using Place=ArenaBus::Space;
using Cue=ArenaBus::Cue;
using PCM=std::vector<std::int16_t>;
static PCM record(int block,int music,bool muted,bool pause=false){
    Game g;g.series=Series::Infinite;g.a.p={};g.b.p={1,0,0};g.boutId=5;
    ArenaBus bus;
    bus.context(g,Place::Fight,false,muted,music,100);
    assert(bus.input.scene==Cue::Endless);
    g.swishes=1;bus.context(g,Place::Fight,false,muted,music,100);
    assert(bus.depth<.3f);
    g.swishes=0;
    PCM pcm(2*96000);
    if(pause){
        bus.context(g,Place::Fight,true,muted,music,100);
        const int start=bus.score.cursor;
        const int frames=24000;
        for(int i=0;i<frames;i+=block)bus.mix(pcm.data()+i*2,std::min(block,frames-i),muted);
        assert(bus.duck==1&&bus.score.cursor!=start);
        assert(bus.menuLevel>.529f&&bus.menuLevel<.531f);
        int peak=0;
        for(int k=0;k<2*frames;++k)peak=std::max(peak,std::abs(int(pcm[k])));
        if(muted||!music)assert(!peak);else assert(peak>100);
        bus.context(g,Place::Fight,false,muted,music,100);
    }
    for(int i=0;i<96000;i+=block)bus.mix(pcm.data()+2*i,std::min(block,96000-i),muted);
    assert(bus.duck>.999f&&bus.remaining==0);
    return pcm;
}
int main(){
    auto pcm=record(512,100,false);
    assert(pcm==record(1600,100,false)&&pcm==record(103,100,false));
    const auto resumed=record(103,100,false,true);
    assert(resumed!=pcm&&resumed==record(512,100,false,true));
    assert(PCM(pcm.size())==record(512,100,true,true));
    int peak=0;
    for(auto s:pcm)peak=std::max(peak,std::abs(int(s)));
    assert(peak>300&&peak<32767);
    const PCM blank(pcm.size());
    assert(record(512,0,false)==blank&&record(133,100,true)==blank);
    Game g;ArenaBus a;g.boutId=14;g.series=Series::Story;g.extendedStory=true;
    auto go=[&](Place where){a.context(g,where,false,false,100,100);};
    for(auto place:{Place::Title,Place::Contract,Place::Arrival,Place::Gate,Place::Lodge,Place::Boss,Place::Epilogue}){
        go(place);assert(!a.ownsMusic());
        a.urge("wait");assert(!a.king());
        std::int16_t passthrough[2]={25000,-29000};
        a.mix(passthrough,1,false);assert(passthrough[0]==25000&&passthrough[1]==-29000);
    }
    g.level=1;go(Place::Fight);assert(a.input.scene==Cue::Duel);
    g.level=2;++g.boutId;go(Place::Fight);assert(a.input.scene==Cue::Boss);
    a.urge("fight");
    a.context(g,Place::Fight,true,false,100,100);a.mix(nullptr,480000,false);assert(a.king());
    go(Place::Fight);a.mix(nullptr,119999,true);assert(a.king());a.mix(nullptr,1,true);assert(!a.king());
    a.urge("fight");assert(a.king());++g.boutId;go(Place::Fight);assert(!a.king());
    g.phase=Defeat;go(Place::Result);assert(a.input.scene==Cue::Defeat);
    g.phase=Reward;go(Place::Result);assert(a.input.scene==Cue::Victory);
    go(Place::Lodge);assert(a.input.scene==Cue::Silent);
    for(int i=-65536;i<=65536;++i){
        int v=ArenaBus::limit(float(i));
        assert(std::abs(v)<=32512&&v==-ArenaBus::limit(float(-i)));
        if(std::abs(i)<=26112)assert(v==i);
    }
    std::printf("48 kHz bus: mouth/score clock, 103/512/1600 packets, pause, mute, context and overload pass. Peak %d\n",peak);
}
