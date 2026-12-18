#include "../Source/BBAEBIUS/Terraces.h"
#include <cassert>
#include <cstdio>

// Simulate the native fixture's exact inputs and clocks. Caption visibility,
// loaded component count and PCM lengths are doubles here; the UE fixture
// receives them from the actual HUD, mesh view and voice mixer.
struct Trial {
    Sand::Game Duel;
    Sand::Spectacle Spectators;
    int CheckFrame=0;
    bool Title=true;
    float Intro=0,Entrance=0,FrameStep=0;
    struct {bool Fresh=false;} Director;
#define BBAEBIUS_STAND_CHECK_NATIVE
#include "../Source/BBAEBIUS/StandCheck.inl"
#undef BBAEBIUS_STAND_CHECK_NATIVE
    void run(bool film){
        Sand::V poles[172]{};
        Sand::Mesh arena;
        Sand::battlefield(arena,poles);
        Duel.posts=poles;
        StandFilm=film;
        unsigned cursor=0,visibleBout=0;
        float remaining=0;
        int frames=0;
        for(int step=1;step<=StandLast;++step){
            const int keys=StandKeys();
            assert(CheckFrame==step&&FrameStep==1.f/60);
            Duel.tick(1.f/60,keys);
            Spectators.step(Duel,1.f/60,Title,true);
            Sand::Spectacle::Event e;
            if(visibleBout!=Duel.boutId)remaining=0;
            remaining=std::fmax(remaining-1.f/60,0.f);
            while(Spectators.next(cursor,e)){
                if(e.kind==Sand::Spectacle::Reaction::King){
                    visibleBout=e.bout;remaining=3;
                }
            }
            StandObserve(remaining>0,Spectators.activeStones);
            if(film&&StandWindow(CheckFrame)){
                StandSamples+=800;
                ++frames;
            }
        }
        std::printf("Stand fixture %s: checks=%d shots=%d samples=%d parry=%u hits=%d counter=%d streak=%d win=%d failures=%d\n",
            film?"film":"stills",CheckFrame,StandPictures,StandSamples,Duel.roundParries,Duel.hits,
            StandStats.Counters,StandStats.Streaks,StandStats.Wins,StandFaults);
        assert(!StandFaults&&StandPictures==(film?525:32));
        assert(StandSamples==(film?840000:0)&&frames==(film?1050:0));
        assert(StandStats.PeakFlowers>0&&StandStats.Turned&&StandStats.Settled);
    }
};

int main(){
    Trial stills,film;
    stills.run(false);
    film.run(true);
}
