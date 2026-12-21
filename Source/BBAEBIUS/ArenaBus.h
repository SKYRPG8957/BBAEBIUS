#pragma once
#include "Duel.h"
#include "BattleScore.h"
#include "DialogueBank.h"

namespace Sand {
// Runs after the 48 kHz field/foley render and before queuing to the device.
// The input buffer already contains both effects channels. Never touch the
// combat RNG or infer hit events from an audio sample.
struct ArenaBus {
    using Cue=BattleScore::Scene;
    enum class Space { Title, Contract, Arrival, Boss, Gate, Fight, Result, Lodge, Epilogue };
    static constexpr int Rate=BattleScore::Rate;
    static_assert(Rate==int(DialogueBank::Rate),"one device clock");
    BattleScore score;
    DialogueBank voices;
    BattleScore::Input input;
    unsigned bout=0;
    Space space=Space::Title;
    int remaining=0,step=-1;
    float depth=1,duck=1,music=1,dialogue=1,menuLevel=1;
    const char* prompt=nullptr;
    int promptFrames=0;
    bool initialized=false;

    // A short attack preserves a weak passing blade. Recovery is deliberately
    // longer and sample-based so a 30 Hz capture and a 120 Hz game match.
    void emphasize(float scale,int ms){
        depth=std::min(depth,scale);
        remaining=std::max(remaining,ms*48);
    }
    static float fraction(const Fighter& f){
        return f.maxHp>0?cap(f.hp/f.maxHp):0.f;
    }
    void context(const Game& g,Space now,bool paused,bool muted,int scorePercent,int talkPercent){
        const bool restart=!initialized||bout!=g.boutId;
        if(restart||space!=now){
            if(restart||now==Space::Title||now==Space::Epilogue){
                score.reset(g.boutId);
                voices.resetScene(initialized);
            }else voices.stop();
            prompt=nullptr;promptFrames=remaining=0;
            duck=depth=1.f;step=-1;
            space=now;bout=g.boutId;initialized=true;
        }
        Cue cue=Cue::Silent;
        if(now==Space::Fight){
            if(g.series==Series::Infinite)cue=Cue::Endless;
            else if(g.series==Series::Story&&storyBoss(g.level)&&(g.extendedStory||g.card.bout==2))cue=Cue::Boss;
            else cue=Cue::Duel;
        }else if(now==Space::Result)cue=g.phase==Defeat?Cue::Defeat:Cue::Victory;
        else if(now==Space::Epilogue)cue=Cue::Ending;
        music=cap(scorePercent*.01f);
        dialogue=cap(talkPercent*.01f);
        input={cue,g.distance(),fraction(g.a)-fraction(g.b),paused,muted||music<=0};
        if(!paused&&(now==Space::Fight||now==Space::Result)){
            if(g.swishes)emphasize(.22f,108);
            if(g.contacts)emphasize(g.blocks?.33f:.28f,122);
        }
    }
    bool ownsMusic()const{return input.scene!=Cue::Silent&&input.scene!=Cue::Ending;}
    bool line(std::string_view key,bool replace=false){
        return !input.paused&&voices.play(key,replace);
    }
    bool cut(int index,std::string_view key,unsigned take=0){
        if(input.paused||index==step)return false;
        step=index;
        voices.stop();
        return !key.empty()&&voices.play(key,false,take);
    }
    // The fallback subtitle must exist even without a recorded take, a device,
    // or dialogue volume. A recorded line can carry its own matching text.
    void urge(const char* fallback){
        if(space!=Space::Fight||input.paused)return;
        const bool found=line("king.urge",true);
        if(!found)voices.stop();
        prompt=fallback;
        promptFrames=found?std::max(1,int(voices.caption().duration*Rate+.5f)):Rate*5/2;
    }
    bool king()const{return promptFrames>0&&prompt&&space==Space::Fight;}
    static std::int16_t limit(float x){
        const float a=std::fabs(x);
        if(a<=26112)return std::int16_t(x);
        const float over=a-26112;
        return std::int16_t(std::copysign(26112.f+6400.f*over/(6400.f+over),x));
    }
    void mix(std::int16_t* stereo,int frames,bool muted){
        if(frames<=0)return;
        // Esc stops the story clock, not the orchestra. Do not restart a
        // movement, repeat a transient or run dialogue ahead of subtitles.
        auto clock=input;
        clock.paused=false;
        std::int16_t dry[1024];
        // A muted device still consumes time. This matters for -nosound and
        // for subtitle-only lines during automated UE playback.
        while(frames>0){
            const int n=std::min(frames,512);
            score.render(dry,n,clock);
            if(ownsMusic()){
                for(int i=0;i<n;++i){
                    menuLevel+=((input.paused?.53f:1.f)-menuLevel)*.00082f;
                    if(input.paused)duck+=(1.f-duck)*.00082f;
                    else{
                        if(remaining>0)--remaining;else depth=1.f;
                        duck+=(depth-duck)*(depth<duck?.009f:.000205f);
                    }
                    if(!stereo||input.muted||muted)continue;
                    const float scale=music*menuLevel*duck;
                    for(int ear=0;ear<2;++ear){
                        const int k=i*2+ear;
                        if(dry[k])stereo[k]=limit(stereo[k]+dry[k]*scale);
                    }
                }
            }
            if(!input.paused){
                voices.mix(stereo,n,dialogue,muted,false);
                promptFrames=std::max(0,promptFrames-n);
                if(!promptFrames)prompt=nullptr;
            }
            if(stereo)stereo+=n*2;
            frames-=n;
        }
    }
};
}
