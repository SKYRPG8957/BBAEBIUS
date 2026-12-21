#pragma once
#include "ArenaAudio.h"
#include <cstring>

namespace Sand {
// Immutable little-endian data owned by the HUD. No allocation, streaming or
// combat randomness in the mixer. All delays below count stereo frames.
struct CloseFoley {
    static constexpr int Rate=48000, Count=34, Capacity=28;
    struct Take {const uint8_t* start=nullptr; int frames=0;} takes[Count];
    struct Voice {
        int id=-1;
        float cursor=0,rate=0,ampL=0,ampR=0,filter=0,history=0;
    } voices[Capacity];
    float chamber[2][8192]={},previous=0,breathing[2]={},reverb=0,level=0;
    int write=0,links=0,stop=0,last[Count]={};
    unsigned issued=0;
    bool ready=false;
    Dice jitter;
    ArenaAudio bed;
    static uint32_t word(const uint8_t* at){
        uint32_t value;
        std::memcpy(&value,at,4);return value;
    }
    bool load(const uint8_t* data,int bytes){
        ready=false;
        if(!data||bytes<12||std::memcmp(data,"BFO1",4)||word(data+4)!=Rate||word(data+8)!=Count)return false;
        int offset=12;
        for(auto& t:takes){
            if(offset>bytes-4)return false;
            uint32_t n=word(data+offset);offset+=4;
            if(n<2||n>2*Rate||int(n)>(bytes-offset)/2)return false;
            t={data+offset,int(n)};offset+=2*int(n);
        }
        ready=offset==bytes;return ready;
    }
    void play(int base,int count,float gain,float pan,float speed=1,float delay=0,float clarity=.88f){
        if(!ready||gain<.002f)return;
        int id=base+int(jitter.roll()*count)%count;
        if(count>1&&last[base]==id)id=base+(id-base+1)%count;
        last[base]=id;
        Voice* use=voices;
        for(auto& v:voices){
            if(v.id<0){use=&v;break;}
            if(v.ampL+v.ampR<use->ampL+use->ampR)use=&v;
        }
        pan=cap(pan,-.95f,.95f);
        *use={id,-delay*Rate,speed*(.965f+.07f*jitter.roll()),
              gain*sqrtf(1-pan),gain*sqrtf(1+pan),clarity,0};
        ++issued;
    }
    void trigger(const Game& g,bool title,bool paused,bool transition){
        if(paused)return;
        const auto& story=g.entry;
        bed.shelter=story.enabled&&!title?1-story.outside:0;
        if(!ready){bed.trigger(g.sounds,g.impact,transition);return;}
        if(title){links=stop=0;return;}
        if(story.enabled&&story.links>links)play(26,2,.17f,0,.71f);
        if(story.enabled&&story.impacts>stop){play(31,1,.61f,0,.71f);play(21,3,.24f,0,.83f,.012f);}
        links=story.links;stop=story.impacts;
        V to=g.b.p-g.a.p;
        float d=to.len(),side=dot(to.unit(),g.forward().right());
        float falloff=1.f/(1.f+.32f*fmaxf(0,d-1));
        for(int i=0;i<2;i++){
            const auto& f=i?g.b:g.a;
            float pan=i?.88f*side:0,gain=i?falloff:1;
            float away=i?cap(d/18.f):0;
            float wait=i?d/343.f:0;
            if((g.steps&(1<<i))&&!f.mounted&&!f.prone()&&!f.knock){
                int foot=int(f.step*2/Tau)&1;
                bool stone=story.enabled&&f.p.x<ArenaStory::Entry::Front;
                float weight=.10f+.138f*cap(f.speed/5.f);
                play((stone?6:0)+3*foot,3,gain*weight,pan+(foot?.10f:-.10f),.91f,wait,.84f-away*.52f);
                play(12,4,gain*weight*.32f,pan,.88f,wait+.016f);
                if(f.speed>3.5f&&foot)play(32,2,.046f*gain,pan,.77f,wait+.044f);
            }
            if(g.swishes&(1<<i)){
                play(16,2,.177f*gain,pan,f.move==Thrust?1.24f:.95f,wait);
                play(12,4,.129f*gain,pan,.71f,wait+.005f);
            }
            if(g.contacts&(1<<i)){
                float hitPan=i?.56f*side:0;
                float weight=i?fmaxf(.55f,gain):1;
                if(g.blocks&(1<<i)){
                    bool hard=(g.deflections&(1<<i))!=0;
                    play(18,3,weight*(hard?.55f:.32f),hitPan,hard?1.05f:.79f);
                    play(21,3,weight*(hard?.30f:.18f),hitPan,.84f,.002f,.73f);
                    play(25,1,weight*.41f,hitPan,.77f,.004f);
                    play(26,2,weight*.13f,hitPan,.86f,.055f);
                }else{
                    play(24,1,weight*.41f,hitPan,.79f);
                    play(25,1,weight*.48f,hitPan,.65f,.005f);
                    play(12,4,weight*.18f,hitPan,.68f,.025f);
                    if(breathing[i]<.48f){
                        play(28,3,weight*.203f,pan,i?.94f:1.04f,.064f);
                        breathing[i]=1.31f;
                    }
                }
            }
            float exertion=cap((72.f-f.breath)/48.f+(f.lung?.77f:0));
            if(f.hp>0&&exertion>.05f&&breathing[i]<=0&&g.phase==Fight){
                play(28,3,gain*(.047f+.124f*exertion),pan,.94f+exertion*.17f,wait);
                breathing[i]=2.8f-1.47f*exertion+.24f*jitter.roll();
            }
        }
    }
    static float sample(const Take& t,int n){
        int16_t pcm;
        std::memcpy(&pcm,t.start+2*n,2);
        return pcm/32768.f;
    }
    static int16_t out(float value){
        return int16_t(31900*value/sqrtf(1+value*value));
    }
    void render(int16_t* pcm,int frames,float roar,bool title,int phase,bool paused,bool mute){
        int16_t ambient[256];
        for(int offset=0;offset<frames;){
            int n=frames-offset>512?512:frames-offset;
            bed.render(ambient,(n+1)/2,roar,title,phase,paused,mute);
            for(int s=0;s<n;s++){
                float mono=ambient[s/2]*(ready?.25f:1.f)/32768;
                float l=s%2?mono:(mono+previous)*.5f,r=l;
                previous=mono;
                if(!paused)for(auto& v:voices){
                    if(v.id<0)continue;
                    auto& t=takes[v.id];
                    float x=v.cursor;v.cursor+=v.rate;
                    if(x<0)continue;
                    int j=int(x);
                    if(j>=t.frames-1){v.id=-1;continue;}
                    float a=sample(t,j);
                    v.history+=v.filter*(a+(x-j)*(sample(t,j+1)-a)-v.history);
                    l+=v.history*v.ampL;r+=v.history*v.ampR;
                }
                // Early reflections at the stone passage and a longer, diffuse
                // cross-feed off the outer wall. Do not restart tails on impact.
                reverb+=(bed.shelter-reverb)*.00065f;
                float al=chamber[0][(write-619)&8191],ar=chamber[1][(write-873)&8191];
                float bl=chamber[1][(write-4769)&8191],br=chamber[0][(write-5381)&8191];
                chamber[0][write]=l+bl*.25f;
                chamber[1][write]=r+br*.24f;
                write=(write+1)&8191;
                float early=.032f+reverb*.21f,late=.125f-reverb*.071f;
                level+=((mute?0.f:paused?.12f:1.f)-level)*.006f;
                *pcm++=out((l+al*early+bl*late)*level);
                *pcm++=out((r+ar*early+br*late)*level);
            }
            offset+=n;
        }
        if(!paused)for(float& t:breathing)t=fmaxf(0,t-float(frames)/Rate);
    }
};
}
