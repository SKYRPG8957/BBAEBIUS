#include "../Source/BBAEBIUS/SceneVoices.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
using namespace Sand;
int main(){
    Game g;g.round();SceneVoices bus;
    using S=SceneVoices::Space;using C=BattleScore::Scene;
    auto check=[&](S room,C cue){
        bus.begin(g,room,false,false,60,85);
        assert(bus.ownsMusic()&&bus.input.scene==cue&&bus.music>.59f&&bus.music<.61f);
        assert(bus.dialogue>.84f&&bus.dialogue<.86f);
        std::int16_t samples[1024]={};
        bus.mix(samples,512,false);assert(bus.score.active==cue);
        const int pos=bus.score.cursor;
        bus.begin(g,room,true,false,60,85);
        bus.mix(samples,512,false);assert(bus.score.cursor!=pos&&bus.menuLevel<1);
        bus.begin(g,room,false,true,60,85);
        std::int16_t mute[1024]={};
        bus.mix(mute,512,true);
        for(auto v:mute)assert(!v);
        bus.begin(g,room,false,false,0,85);
        bus.mix(mute,512,false);for(auto v:mute)assert(!v);
        bus.mix(nullptr,48000,false);
    };
    check(S::Title,C::TitlePage);
    check(S::Contract,C::Court);
    check(S::Arrival,C::Procession);
    check(S::Gate,C::Procession);
    check(S::Boss,C::Challenge);
    g.series=Series::Infinite;check(S::Fight,C::Endless);
    g.phase=Reward;check(S::Result,C::Victory);
    check(S::Lodge,C::Armory);
    g.phase=Champion;check(S::Epilogue,C::Summit);
    g.phase=Defeat;check(S::Epilogue,C::Lament);
    check(S::Title,C::TitlePage);
    printf("all rooms, music level, mute, pause, endings and restart OK\n");
}
