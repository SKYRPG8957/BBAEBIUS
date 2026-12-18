#pragma once
#include "ArenaAudio.h"
#include "StandSound.h"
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
    float chamber[2][8192]={},previous=0,current=0,breathing[2]={},reverb=0,level=0,shelter=0;
    int write=0,last[Count]={};
    bool half=false;
    unsigned issued=0;
    bool ready=false;
    Dice jitter;
    ArenaAudio bed;
    StandSound stands;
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
        if(!ready||gain<.002f||count<1||base<0||base>Count-count)return;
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
    void trigger(const Game& g,float boo,float cheer,bool title,bool paused,bool transition,float entrance){
        stands.observe(g,boo,cheer,title,paused);
        if(paused)return;
        shelter=title?0.f:cap(entrance*.65f);
        if(!stands.loaded)
            bed.atmosphere(boo,cheer,g.climate.rain,g.climate.thunder,g.a.mounted?g.a.speed:0);
        bed.trigger(ready?0:g.sounds,g.impact,transition);
        if(!ready||title)return;
        if(transition&&g.phase==Fight){
            play(26,2,.17f,0,.71f);
            play(31,1,.38f,0,.71f,.06f);
        }
        V to=g.b.p-g.a.p;
        float d=to.len(),side=dot(to.unit(),g.forward().right());
        float falloff=1.f/(1.f+.32f*fmaxf(0,d-1));
        for(int i=0;i<2;i++){
            const auto& f=i?g.b:g.a;
            float pan=i?.88f*side:0,gain=i?falloff:1;
            float away=i?cap(d/18.f):0;
            float wait=i?d/343.f:0;
            for(int foot=0;foot<2;++foot){
                if(!(g.cues.feet&(1u<<(2*i+foot))))continue;
                const auto ground=g.underfoot(f.p);
                float weight=.14f+.191f*cap(f.speed/5.f);
                float wet=cap(ground.water);
                float cold=cap(ground.ice);
                float balance=pan+(foot?.10f:-.10f);
                play(3*foot,3,gain*weight*(1-.5f*cold),balance,.91f-.19f*wet,wait,.84f-away*.52f);
                if(cold>.1f)play(6+3*foot,3,gain*weight*cold*.86f,balance,1.04f,wait+.003f);
                play(12,4,gain*weight*.32f,pan,.88f,wait+.016f);
                if(f.speed>3.5f&&foot)play(32,2,.046f*gain,pan,.77f,wait+.044f);
            }
            if(g.cues.swishes&(1<<i)){
                play(16,2,.177f*gain,pan,f.move==Thrust?1.24f:.95f,wait);
                play(12,4,.129f*gain,pan,.71f,wait+.005f);
            }
            if(g.cues.contacts&(1<<i)){
                float hitPan=i?.56f*side:0;
                float weight=i?fmaxf(.55f,gain):1;
                const auto& response=g.cues.metal[i];
                float ring=response.onset?.31f+.84f*response.hitSound:1.f;
                if(response.scrapeSound>.09f)
                    play(21,3,weight*.215f*response.scrapeSound,hitPan,.72f+response.slide*.32f,.029f,.64f);
                if(g.cues.blocks&(1<<i)){
                    bool hard=(g.cues.deflections&(1<<i))!=0;
                    play(18,3,ring*weight*(hard?.55f:.32f),hitPan,hard?1.05f:.79f);
                    play(21,3,weight*(hard?.30f:.18f),hitPan,.84f,.002f,.73f);
                    play(25,1,weight*.41f,hitPan,.77f,.004f);
                    play(26,2,weight*.13f,hitPan,.86f,.055f);
                }else{
                    if(response.onset)play(18,3,weight*.193f*response.hitSound,hitPan,.83f+.25f*response.bounce);
                    play(24,1,weight*.41f,hitPan,.79f);
                    play(25,1,weight*.48f,hitPan,.65f,.005f);
                    play(12,4,weight*.18f,hitPan,.68f,.025f);
                    int victim=1-i;
                    if(breathing[victim]<.48f && !(victim?g.b:g.a).headLost){
                        play(28,3,(victim?falloff:1.f)*.203f,victim?.88f*side:0.f,victim?.94f:1.04f,.064f);
                        breathing[victim]=.69f;
                    }
                }
            }
            const auto& air=g.respiration[i];
            float exertion=cap((72.f-f.breath)/48.f+(f.lung?.77f:0)+cap((air.frequency-.37f)*1.33f));
            if(f.hp>0&&!f.headLost&&air.exhales&&exertion>.05f&&breathing[i]<=0&&g.phase==Fight){
                play(28,3,gain*(.047f+.124f*exertion),pan,.94f+exertion*.17f,wait);
                breathing[i]=.68f;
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
            // The fallback synthesis runs at half rate. Preserve its
            // interpolation phase across odd-length Wave buffer requests.
            int count=(n+int(!half))/2;
            int index=0;
            bed.render(ambient,count,stands.loaded?0.f:roar,title,phase,paused,false);
            for(int s=0;s<n;s++){
                if(!half){
                    previous=current;
                    current=ambient[index++]*(ready?.31f:1.f)/32768.f;
                }
                float l=half?current:.5f*(current+previous),r=l;
                half=!half;
                stands.mix(l,r,paused);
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
                reverb+=(shelter-reverb)*.00065f;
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
