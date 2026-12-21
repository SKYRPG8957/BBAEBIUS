#pragma once
#include "Duel.h"
#include "EntryMusic.h"
#include "ArenaSoundField.h"
#include <stdint.h>
#include <initializer_list>

namespace Sand {
// Event-driven 24 kHz mono mix. No file access or gameplay RNG in the audio path.
struct ArenaAudio {
    static constexpr int Rate=EntryMusic::Rate;
    EntryMusic score;
    float sceneGain=1,roarFloor=0;
    // Keep time running when a channel is inaudible. Smooth at sample rate,
    // including during pause, so slider changes don't click on resume.
    float music=1,effects=1,musicLevel=1,fxLevel=1;
    void channels(int scorePercent,int effectPercent){
        music=cap(scorePercent*.01f);
        effects=cap(effectPercent*.01f);
    }
    bool liveMix=false;
    int exhaling=-1; // Negative for legacy callers without a listener snapshot.
    // The stereo mixer attenuates the bed by 12 dB only when its sample
    // bank is loaded. Match the level of that path when the bank is missing.
    void scene(bool hasBank,float storySeconds){
        liveMix=true;
        sceneGain=hasBank?1.f:.25f;
        if(score.sync(storySeconds)){
            bell=beat=0; // A paused title must not trail into the throne room.
            if(callFrame<0){hornSamples=0;hornPeak=0;}
        }
    }
    // The original bank already owns these transients. Clear only the exact
    // event family covered, even when different events share one game tick.
    void unhandled(const Game& g,bool transition,const float* breathing=nullptr){
        int flags=g.sounds;
        const int blocked=g.contacts&g.blocks&3;
        const int hurt=g.contacts&~g.blocks&3;
        if(hurt)flags&=~Hit;
        if(blocked)flags&=~Clash;
        if(g.swishes&3)flags&=~Whoosh;
        if(g.steps&3)flags&=~StepDust;
        if((flags&Roar)&&(g.cheer>0||ovation>0||jeer>0))flags&=~Roar;
        if(flags&Gasp){
            for(int i=0;i<2;++i){
                const auto& fighter=i?g.b:g.a;
                const float wait=breathing?breathing[i]:0.f;
                const bool impactBreath=(hurt&(1<<i))&&wait<.48f;
                const bool effort=exhaling<0?fighter.hp>0&&g.phase==Fight&&wait<=0&&
                    (72.f-fighter.breath)/48.f+(fighter.lung?.77f:0)>.05f:(exhaling&(1<<i))!=0;
                // The lung timer also emits a legacy Gasp every half second.
                // A live, sampled breath cycle already owns that cue.
                const bool cycle=exhaling>=0&&fighter.lung>0&&!(g.sounds&Hit);
                if(impactBreath||effort||cycle)flags&=~Gasp;
            }
        }
        trigger(flags,g.impact,transition);
    }
    struct Resonator {
        float a=0,b=0,coeff=0,decay=0;
        void set(float hz,float damping){
            coeff=2*damping*cosf(Tau*hz/Rate);
            decay=damping*damping;
        }
        float step(float energy){
            float v=coeff*a-decay*b+energy;
            b=a;a=v;
            return v;
        }
    };
    Dice noise;
    Resonator steel[4],voices[3];
    float low=0,mid=0,deep=0,metal=0,thud=0,breath=0,sweep=0,feet=0;
    float bell=0,beat=0,drumPhase=0,impactPhase=0,melodyPhase=0,pitch=0;
    float cheer=0,volume=0,shelter=0;
    int notches=0,stopCount=0;
    void portcullis(const ArenaStory::Entry& story,bool title){
        if(!story.enabled||title){shelter=0;notches=stopCount=0;return;}
        shelter=1-story.outside;
        if(story.links>notches){metal=.32f+(story.links%3)*.075f;thud=.17f;impactPhase=0;}
        if(story.impacts>stopCount){metal=.59f;thud=.68f;impactPhase=0;}
        notches=story.links;stopCount=story.impacts;
    }
    float jeer=0,ovation=0,weather=0,thunder=0,hoof=0,pace=0;
    float tap=0,scrape=0,grain=0;
    int callFrame=-1;
    float callPhase=0;
    // Probe the horn before crowd, gate, delay and final gain. A loud gate
    // alone must never satisfy the horn test.
    int hornSamples=0;
    float hornPeak=0;
    void signal(){callFrame=0;callPhase=0;hornSamples=0;hornPeak=0;}
    float brass(float air){
        if(callFrame<0)return 0;
        const float t=callFrame++/float(Rate);
        if(t>=2.06f){callFrame=-1;return 0;}
        const float note=cap((t-.53f)/.045f);
        const float pressure=cap(t*26)*cap((2.06f-t)*2.85f)*
            (.84f+.15f*sinf(7*t))*(1.f-.72f*cap(1-fabsf(t-.536f)*20));
        const float hz=(196.f+97.66f*note)*(1-.044f*expf(-t*29)+.0027f*sinf(31*t)+.0016f*air);
        const float base=advance(callPhase,hz);
        const float upper=.66f*sinf(2*callPhase)+.44f*sinf(3*callPhase)+.32f*sinf(4*callPhase)+
            .19f*sinf(5*callPhase)+.17f*sinf(6*callPhase)+.12f*sinf(7*callPhase);
        const float sample=.49f*pressure*(base+pressure*upper+.058f*air);
        ++hornSamples;
        hornPeak=fmaxf(hornPeak,fabsf(sample));
        return sample;
    }
    void gravel(float impact,float roll){
        tap=fmaxf(tap,cap(impact));scrape=cap(roll);
    }
    float mouths[8]={},bass=0,rhythm=0,rainBed=0;
    void atmosphere(float boo,float acclaim,float rain,float boom,float gallop){
        jeer=boo;ovation=acclaim;weather=rain;thunder=boom;pace=gallop;
    }
    int clock=0;
    int16_t delay[4111]={};
    int cursor=0;
    ArenaAudio(){
        steel[0].set(827,.99964f);steel[1].set(1391,.99955f);
        steel[2].set(2238,.99942f);steel[3].set(3513,.99906f);
        voices[0].set(386,.981f);voices[1].set(684,.973f);voices[2].set(1150,.967f);
    }
    void trigger(int flags,float force,bool transition){
        if(flags&StepDust)feet=1;
        if(flags&Clash)metal=1;
        if(flags&Hit){thud=.6f+.4f*cap(force);impactPhase=0;}
        if(flags&Roar)roarFloor=1.45f;
        if(flags&Gasp)breath=1;
        if(flags&Whoosh)sweep=1;
        if(transition){clock=0;bell=.75f;pitch=220;beat=1;drumPhase=0;}
    }
    static float advance(float& phase,float hz){
        phase+=hz*(Tau/Rate);
        if(phase>Tau)phase-=Tau;
        return sinf(phase);
    }
    void render(int16_t* samples,int count,float roar,bool title,int phase,bool paused,bool mute,
                ArenaSoundField* venue=nullptr,ArenaSoundField::Stereo* returns=nullptr){
        // Spectacle's first visual wave starts 100 ms after a confirmed hit.
        // Do not leak an immediate mono preview while waiting for that cell.
        // Explicit stand-alone Roar events still own the fallback envelope.
        const bool directional=venue&&returns&&(venue->count||(roar>0&&roarFloor==0));
        const float gain=(mute?0:paused?.63f:.84f)*sceneGain;
        const float themeGain=liveMix?3.25f:1.f;
        for(int i=0;i<count;++i){
            if(!paused||music>0){
                constexpr int pulse=Rate*3/8;
                int step=(clock/pulse)%16;
                if(clock%pulse==0){
                    if(title || (phase==Champion && clock<16*pulse)){
                        constexpr float theme[]={146.83f,0,220,0,293.66f,329.63f,349.23f,0,
                                                 329.63f,0,220,0,174.61f,196,146.83f,0};
                        if(theme[step]>0){
                            pitch=theme[step]*(title?1:1.5f);bell=.63f;
                        }
                        if(step==0||step==6||step==8||step==11||step==12){
                            beat=step%4?.48f:.85f;drumPhase=0;
                        }
                    }else if(phase==Defeat)pitch=110;
                    else if(liveMix&&phase==Reward&&clock==pulse){pitch=329.63f;bell=.60f;}
                }
                clock=(clock+1)%(pulse*4096);
            }
            float white=noise.roll()*2-1;
            mid+=.36f*(white-mid);low+=.085f*(white-low);deep+=.026f*(white-deep);
            // A lone Roar drives the existing crowd, never a second voice.
            cheer+=(cap(fmaxf(roar,roarFloor),0,1.7f)-cheer)*.00044f;
            if(!paused)roarFloor=roarFloor>.0001f?roarFloor*.99992f:0;
            float crowd=voices[0].step(white)*.011f+voices[1].step(white)*.017f+
                        voices[2].step(white)*.024f;
            // Keep the quiet room tone. Move the reaction to the seat paths
            // only if actual emitting cells exist. There is no second dry copy.
            const float murmur=crowd+mid*.42f;
            float mix=murmur*(.048f+(directional?0:cheer*.154f));
            float stands=directional?murmur*(cheer*.154f):0;
            float& reaction=directional?stands:mix;
            if(jeer>0){
                for(int k=0;k<8;k++){
                    float x=advance(mouths[k],133+9*k+jeer*(32-k*2)+deep*4);
                    reaction+=jeer*.013f*(x+.41f*sinf(mouths[k]*2)+.22f*sinf(mouths[k]*3));
                }
            }
            rainBed+=.058f*(white-rainBed);
            const float applause=ovation*(crowd*.091f+mid*.11f);
            mix+=weather*(.023f*white+.19f*rainBed)+(directional?0:applause);
            if(directional)stands+=applause;
            const float rumble=venue?(paused?0:venue->thunder()):cap(thunder,0,.64f);
            mix+=rumble*deep*1.9f;
            mix*=1-.78f*shelter;
            if(!paused&&pace>.1f){
                rhythm+=pace/(Rate*7.25f);
                float at=fmodf(rhythm,1.f);
                for(float h:{.02f,.17f,.37f,.54f})if(at>=h&&at<h+pace/(Rate*7.25f))hoof=.84f;
                if(rhythm>100)rhythm-=100;
            }
            mix+=hoof*(.16f*advance(bass,67+hoof*54)+.27f*low+.12f*mid);
            hoof*=.9986f;
            if(!paused&&(tap>.0001f||scrape>0)){
                grain+=(scrape-grain)*.0034f;
                mix+=tap*(.24f*(mid-low)+.12f*white)+grain*(.23f*low+.045f*mid)*(.63f+.37f*white);
                tap*=.9946f;
            }
            float excite=white*metal*metal;
            mix+=.012f*steel[0].step(excite)+.018f*steel[1].step(excite)
                +.032f*steel[2].step(excite)+.039f*steel[3].step(excite);
            mix+=metal*.15f*white+thud*(low*.71f+.39f*advance(impactPhase,68+thud*95));
            mix+=(mid-deep)*(.22f*breath+.25f*sweep)*(liveMix?2.f:1.f)+feet*(.38f*low+.14f*mid);
            fxLevel+=(effects-fxLevel)*.008f;
            musicLevel+=(music-musicLevel)*.008f;
            mix*=fxLevel;
            mix+=musicLevel*themeGain*beat*(advance(drumPhase,47+beat*52)*.29f+.18f*deep);
            mix+=musicLevel*themeGain*bell*(.17f*advance(melodyPhase,pitch)+.074f*sinf(2*melodyPhase)
                       +.046f*sinf(3*melodyPhase)+.023f*sinf(5*melodyPhase));
            // Entrance brass and its fallback score belong to the gated
            // shot. The continuous in-game orchestra lives in ArenaBus.
            if(!paused){
                mix+=musicLevel*score.sample(mid-low,callFrame>=0);
                mix+=fxLevel*brass(mid-low);
            }
            mix+=delay[cursor]*((.19f+.19f*shelter)/32768);
            mix=mix/(1+.65f*fabsf(mix));
            // Avoid flat-topped peaks when steel, brass and weather coincide.
            const float excess=fabsf(mix)-.75f;
            if(excess>0)mix=copysignf(.75f+excess/(1.f+4.f*excess),mix);
            delay[cursor]=int16_t(31000*cap(mix,-1,1));
            cursor=(cursor+1)%4111;
            volume+=(gain-volume)*.004f;
            samples[i]=int16_t(32000*volume*cap(mix,-1,1));
            if(venue&&returns){
                // De-correlated seat paths sum below a mono source. Bounded
                // send gain still follows the same pause, mute and shelter.
                float source=fxLevel*stands*volume*(1-.78f*shelter)/sceneGain;
                source=source/(1+fabsf(source));
                returns[i]=paused?ArenaSoundField::Stereo{}:venue->propagate(source);
            }
            metal*=.9983f;thud*=.9991f;breath*=liveMix?.99985f:.99972f;sweep*=liveMix?.9993f:.9987f;
            feet*=.99865f;beat*=.99959f;bell*=.99985f;
        }
    }
};
}
