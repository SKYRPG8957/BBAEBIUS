#include "../../BBAEBIUS/Duel.h"
#include "../../BBAEBIUS/ArenaAudio.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

int main(){
    for(int hz:{30,60,120}){
        Sand::Game game;
        game.playerView=game.field=game.requestEntry=true;
        game.climate.forced=Sand::Climate::Clear;
        game.round();
        const float dt=1.f/hz;
        float start=game.b.p.x;
        Sand::ArenaAudio audio;
        for(int i=0;i<4*hz;++i)game.tick(dt,0);
        assert(game.elapsed==0&&game.b.p.x==start);
        for(int i=0;i<hz*2;++i)game.tick(dt,Sand::Back|Sand::Left);
        assert(game.a.p.x>=ArenaStory::Entry::Back+.45f);
        assert(game.a.p.y>-ArenaStory::Entry::Width);
        assert(!game.entry.moving);
        for(int i=0;i<hz*5;++i){
            game.tick(dt,Sand::Forward);
            auto& e=game.entry;
            if(e.holding())assert(game.b.p.x==start);
            if(e.lift<2.3f)assert(game.a.p.x<=ArenaStory::Entry::Door-.49f);
            audio.portcullis(e,false);
        }
        assert(game.entry.entered&&game.entry.impacts==1&&game.elapsed>0);
        assert(game.b.p.x<start&&audio.notches==17&&audio.stopCount==1);
        assert(audio.shelter==0);
        game.restart();
        assert(game.entry.holding()&&!game.entry.moving&&game.entry.lift==0);
        game.level=2;
        game.round();
        assert(!game.entry.enabled);
        std::printf("Entry controls, exit, audio events and restart passed at %d Hz\n",hz);
    }
}
