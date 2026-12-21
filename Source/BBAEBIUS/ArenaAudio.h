#pragma once
#include "Duel.h"

namespace Sand {
// Sample-clocked percussion and physical event voices. No files or mixers on the render thread.
struct ArenaAudio {
    static constexpr int Rate=24000;
    Dice noise{7209};
    unsigned clock=0;
    float mid=0,low=0,bass=0,roar=0,step=0,clang=0,ring=0,thud=0,gasp=0,swish=0;
    // Two diffuse formant bands and short stone-wall reflections. The
    // close weapon sound stays dry so the parry remains easy to time.
    struct Band {
        float y=0,z=0;
        float apply(float x,float frequency,float damping){
            z+=frequency*(x-y-damping*z);
            y+=frequency*z;
            return z;
        }
    } chest,mouth;
    float response=0,reflections[4096]={};
    unsigned echoHead=0;
    float stands(const Game& g,float source){
        float weight=cap(g.cheer)*cap((g.reactionAge-.075f)*4.8f);
        response+=(g.approval*weight-response)*.00024f;
        float cheers=cap(response),boos=cap(-response);
        float vowel=chest.apply(source,.104f+.066f*cheers-.032f*boos,.31f);
        vowel+=mouth.apply(source,.26f+.122f*cheers-.053f*boos,.39f)*(.52f+.31f*cheers);
        float flutter=1+.13f*sine(3.2f,float(clock)/Rate)+.08f*sine(7.7f,float(clock)/Rate);
        float dry=vowel*(cheers*.147f+boos*.165f)*flutter;
        float back=reflections[(echoHead+4096-1741)&4095]*.35f+reflections[(echoHead+4096-3089)&4095]*.24f;
        reflections[echoHead]=dry+back;
        echoHead=(echoHead+1)&4095;
        return dry+back;
    }
    float chime=0,fade=0;
    int bellAge=0,ringAge=0,hitAge=0;
    bool victory=false,defeat=false;
    void cue(float volume=1){
        bellAge=0;chime=volume;
    }
    void trigger(const Game& g){
        int events=g.sounds;
        if(events&StepDust)step=1;
        if(events&Whoosh)swish=1;
        if(events&Gasp)gasp=1;
        if(events&(Clash|Deflect|ShieldLand)){
            ringAge=0;clang=events&ShieldLand?.6f:1;
            ring=events&Deflect?1.f:.44f;
        }
        if(events&(Hit|ShieldLand)){
            hitAge=0;thud=events&Hit?1.f:.67f;
        }
        if(events&(Roar|Rally|Equip)){
            victory=g.phase==Reward || g.phase==Champion;
            defeat=g.phase==Defeat;
            cue();
        }
    }
    static float sine(float hz,float t){return sinf(Tau*hz*t);}
    static float drum(float t,float pitch){
        return (sine(pitch+32*expf(-t*32),t)+.33f*sine(pitch*1.59f,t))*expf(-t*10);
    }
    // A 4-bar pattern at 96 bpm, looped on an integer sample boundary.
    float score(bool fast,bool menu)const{
        constexpr unsigned quarter=Rate*5/8;
        unsigned pulse=clock%quarter,beat=clock/quarter;
        float t=float(pulse)/Rate;
        float accent=beat%4==0?.125f:beat%4==2?.077f:.031f;
        float song=drum(t,beat%2?89.f:58.f)*accent;
        if((fast || beat%4==3) && pulse>quarter/2)
            song+=.065f*drum(t-.3125f,102.f);
        if(menu || fast){
            const float notes[]={146.83f,110.f,130.81f,98.f};
            float pitch=notes[beat/4];
            float u=(beat%4)*.625f+t;
            float env=cap(u*2)*cap((2.5f-u)*2);
            song+=env*(sine(pitch,u)+.5f*sine(pitch*1.5f,u)+.3f*sine(pitch*2.003f,u))*.032f;
        }
        return song;
    }
    short sample(const Game& g,int volume,bool muted,bool menu,bool pause){
        float white=noise.roll()*2-1;
        mid+=.39f*(white-mid);low+=.088f*(white-low);bass+=.022f*(low-bass);
        roar+=.00037f*(g.cheer-roar);
        float mix=(low-bass)*(.086f+.24f*roar)+score(g.enraged,menu);
        mix+=stands(g,white);
        mix+=thud*(1.8f*low+.35f*drum(hitAge/float(Rate),72));
        mix+=step*(.41f*low+.06f*white);
        mix+=clang*white*.31f+mid*gasp*.32f+white*swish*.12f;
        if(chime>0){
            float t=bellAge/float(Rate);
            float f=defeat?110.f:victory?293.66f:220.f;
            mix+=chime*.095f*(sine(f,t)+sine(f*1.5f,t)+.4f*sine(f*2,t));
            if(t>.16f && victory)mix+=chime*.13f*sine(f*2,t-.16f);
            chime=cap(chime-1.f/Rate);
            ++bellAge;
        }
        if(ring>.001f){
            float t=ringAge/float(Rate);
            mix+=ring*(.17f*sine(1180,t)+.08f*sine(3197.8f,t)+.052f*sine(1925,t));
            ++ringAge;ring*=.99955f;
        }
        fade+=.004f*((muted?0:volume*.1f)*(pause?.32f:1.f)-fade);
        if(muted && fade<.00001f)fade=0;
        if(hitAge<Rate)++hitAge;
        step*=.9986f;clang*=.9993f;thud*=.9991f;gasp*=.9996f;swish*=.998f;
        clock=(clock+1)%(10*Rate);
        return short(tanhf(mix)*fade*31000);
    }
};
}
