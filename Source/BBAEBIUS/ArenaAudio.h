#pragma once
#include "Duel.h"
#include <stdint.h>
#include <initializer_list>

namespace Sand {
// Event-driven 24 kHz mono mix. No file access or gameplay RNG in the audio path.
struct ArenaAudio {
    static constexpr int Rate=24000;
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
        if(flags&Hit){thud=.6f+.4f*force;impactPhase=0;}
        if(flags&Gasp)breath=1;
        if(flags&Whoosh)sweep=1;
        if(transition){clock=0;bell=.75f;pitch=220;beat=1;drumPhase=0;}
    }
    static float advance(float& phase,float hz){
        phase+=hz*(Tau/Rate);
        if(phase>Tau)phase-=Tau;
        return sinf(phase);
    }
    void render(int16_t* samples,int count,float roar,bool title,int phase,bool paused,bool mute){
        const float gain=mute?0:paused?.15f:.84f;
        for(int i=0;i<count;++i){
            if(!paused){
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
                }
                clock=(clock+1)%(pulse*4096);
            }
            float white=noise.roll()*2-1;
            mid+=.36f*(white-mid);low+=.085f*(white-low);deep+=.026f*(white-deep);
            cheer+=(cap(roar,0,1.7f)-cheer)*.00044f;
            float crowd=voices[0].step(white)*.011f+voices[1].step(white)*.017f+
                        voices[2].step(white)*.024f;
            float mix=(crowd+mid*.42f)*(.036f+cheer*.126f);
            if(jeer>0){
                for(int k=0;k<8;k++){
                    float x=advance(mouths[k],133+9*k+jeer*(32-k*2)+deep*4);
                    mix+=jeer*.013f*(x+.41f*sinf(mouths[k]*2)+.22f*sinf(mouths[k]*3));
                }
            }
            rainBed+=.058f*(white-rainBed);
            mix+=weather*(.023f*white+.19f*rainBed)+ovation*(crowd*.091f+mid*.11f);
            mix+=thunder*deep*1.9f;
            mix*=1-.78f*shelter;
            if(pace>.1f){
                rhythm+=pace/(Rate*7.25f);
                float at=fmodf(rhythm,1.f);
                for(float h:{.02f,.17f,.37f,.54f})if(at>=h&&at<h+pace/(Rate*7.25f))hoof=.84f;
                if(rhythm>100)rhythm-=100;
            }
            mix+=hoof*(.16f*advance(bass,67+hoof*54)+.27f*low+.12f*mid);
            hoof*=.9986f;
            float excite=white*metal*metal;
            mix+=.012f*steel[0].step(excite)+.018f*steel[1].step(excite)
                +.032f*steel[2].step(excite)+.039f*steel[3].step(excite);
            mix+=metal*.15f*white+thud*(low*.71f+.39f*advance(impactPhase,68+thud*95));
            mix+=(mid-deep)*(.22f*breath+.25f*sweep)+feet*(.38f*low+.14f*mid);
            mix+=beat*(advance(drumPhase,47+beat*52)*.29f+.18f*deep);
            mix+=bell*(.17f*advance(melodyPhase,pitch)+.074f*sinf(2*melodyPhase)
                       +.046f*sinf(3*melodyPhase)+.023f*sinf(5*melodyPhase));
            mix+=delay[cursor]*((.19f+.19f*shelter)/32768);
            mix=mix/(1+.65f*fabsf(mix));
            delay[cursor]=int16_t(31000*cap(mix,-1,1));
            cursor=(cursor+1)%4111;
            volume+=(gain-volume)*.004f;
            samples[i]=int16_t(32000*volume*cap(mix,-1,1));
            metal*=.9983f;thud*=.9991f;breath*=.99972f;sweep*=.9987f;
            feet*=.99865f;beat*=.99959f;bell*=.99985f;
        }
    }
};
}
