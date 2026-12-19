#include "../Source/BBAEBIUS/BattleScore.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <vector>
using Score=Sand::BattleScore;
using Cue=Score::Scene;
using PCM=std::vector<std::int16_t>;
constexpr int Rate=Score::Rate,Bar=12*Score::Step;
static PCM render(Score& score,Cue cue,int frames,int block,bool mute=false){
    PCM out(frames*2);
    for(int i=0;i<frames;i+=block)
        score.render(out.data()+i*2,std::min(block,frames-i),{cue,3,0,false,mute});
    return out;
}
static int peak(const PCM& pcm){
    int p=0;
    for(int v:pcm)p=std::max(p,std::abs(v));
    return p;
}
int main(int argc,char** argv){
    Score a,b;PCM bank;
    if(argc>1){
        FILE* f=std::fopen(argv[1],"rb");assert(f);
        bank.resize(Score::BankWords);
        assert(std::fread(bank.data(),sizeof(bank[0]),bank.size(),f)==bank.size());
        std::fclose(f);
        assert(a.bind(bank.data(),bank.size())&&b.bind(bank.data(),bank.size()));
    }
    FILE* demo=argc>2?std::fopen(argv[2],"wb"):nullptr;
    if(argc>2)assert(demo);
    for(auto cue:{Cue::TitlePage,Cue::Court,Cue::Procession,Cue::Armory,Cue::Challenge,Cue::Summit,Cue::Lament}){
        a.reset(3);b.reset(3);
        const auto pcm=render(a,cue,4*Bar,173);
        assert(a.cursor==0&&a.bar==4&&pcm==render(b,cue,4*Bar,512));
        const int loud=peak(pcm);
        assert(loud>275&&loud<31456&&a.dropped==0);
        assert(peak(render(a,cue,Rate,97,true))==0);
        const int pos=a.cursor;
        std::int16_t paused[42]{};
        a.render(paused,21,{cue,0,0,true,false});
        assert(pos==a.cursor);
        for(auto v:paused)assert(v==0);
        if(demo)assert(std::fwrite(pcm.data(),sizeof(pcm[0]),pcm.size(),demo)==pcm.size());
        if(cue==Cue::Lament||cue==Cue::Summit){
            render(a,cue,10*Bar,311);
            assert(peak(render(a,cue,Bar,512))==0);
        }else{
            render(a,cue,15*Bar,512);
            assert(a.peakVoices<=Score::Limit&&a.dropped==0);
        }
        printf("suite=%d peak=%d voices=%d\n",int(cue),loud,a.peakVoices);
    }
    if(demo)std::fclose(demo);
    a.reset(3);b.reset(3);
    assert(render(a,Cue::Challenge,2*Bar,241)!=render(b,Cue::Boss,2*Bar,241));
    for(auto cue:{Cue::TitlePage,Cue::Court,Cue::Procession,Cue::Challenge,Cue::Duel,Cue::Victory,
                  Cue::Armory,Cue::Procession,Cue::Boss,Cue::Lament,Cue::TitlePage}){
        render(a,cue,Bar+511,512);
        assert(a.active==cue&&a.dropped==0);
    }
}
