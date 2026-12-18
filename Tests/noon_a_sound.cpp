#include "../Source/BBAEBIUS/SceneVoices.h"
#include "../Source/BBAEBIUS/ArenaMix.h"
#include <cstdio>
#include <cassert>
#include <vector>
#include <fstream>
#include <iterator>

struct Concert {
    Sand::Game Duel;
    Sand::Spectacle Spectators;
    Sand::SceneVoices Sound;
    Sand::ArenaMix Mixer;
    int CheckFrame=0;
    bool Title=true;
    float Intro=0,Entrance=0,FrameStep=0;
    struct {bool Fresh=false;} Director;
#define BBAEBIUS_STAND_CHECK_NATIVE
#include "../Source/BBAEBIUS/StandCheck.inl"
#undef BBAEBIUS_STAND_CHECK_NATIVE
    void run(){
        Sand::V poles[172]{};
        Sand::Mesh arena;
        Sand::battlefield(arena,poles);
        Duel.posts=poles;StandFilm=true;
        int peak=0,land=0,king=0,limit=0,heard=0;
        Sand::StoryEntrance entrance;
        for(int step=1;step<=StandLast;++step){
            int keys=StandKeys();
            Duel.tick(FrameStep,keys);
            Spectators.step(Duel,FrameStep,Title,true);
            auto mode=Sound.classify(Duel,Title,entrance,false,false,false);
            Sound.begin(Duel,mode,false,false,100,100);
            Sound.audience(Spectators,[&](const auto&){++land;});
            Sound.contact(Duel);
            king+=Sound.king();
            StandObserve(Sound.king(),Spectators.activeStones);
            Mixer.bed.music=Sound.ownsMusic()?0:1;
            Mixer.atmosphere(Spectators.waveBoo,Spectators.waveCheer,0,0,0);
            Mixer.trigger(Duel,Title,false,false);
            for(int r=800;r>0;r-=512){
                std::int16_t samples[1024]{};
                const int n=std::min(r,512);
                Mixer.render(samples,n,Duel.cheer,Title,Duel.phase,false,false);
                Sound.mix(samples,n,false);
                if(StandWindow(CheckFrame)){
                    StandSamples+=n;
                    for(int i=0;i<2*n;++i){
                        const int level=std::abs(int(samples[i]));
                        peak=std::max(peak,level);limit+=level>=32767;heard+=level>64;
                    }
                }
            }
        }
        assert(StandFaults==0&&land==1&&king>=162&&king<=200&&StandSamples==840000);
        assert(heard>50000&&peak>1400&&!limit);
        std::printf("Actual cue mix %d frames, %d audience landings, %d king ticks, peak %d, hard clipping %d\n",
                    StandSamples,land,king,peak,limit);
    }
};
int main(int argc,char** argv){
    static Concert concert;
    std::vector<std::int16_t> samples;
    std::vector<unsigned char> foley;
    if(argc>1){
        std::ifstream file(argv[1],std::ios::binary);
        assert(file);samples.resize(Sand::BattleScore::BankWords);
        file.read(reinterpret_cast<char*>(samples.data()),samples.size()*2);
        assert(file&&file.peek()==EOF&&concert.Sound.score.bind(samples.data(),samples.size()));
    }
    if(argc>2){
        std::ifstream file(argv[2],std::ios::binary);
        assert(file);
        foley.assign(std::istreambuf_iterator<char>(file),std::istreambuf_iterator<char>());
        assert(concert.Mixer.load(foley.data(),foley.size()));
    }
    concert.run();
}
