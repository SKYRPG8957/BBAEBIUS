#pragma once
#include <initializer_list>
#include "../../BBAEBIUS/ArenaAudio.h"
#include <cstring>

namespace Sand {
// Immutable little-endian data owned by the HUD. No allocation, streaming or
// combat randomness in the mixer. All delays below count stereo frames.
struct CloseFoley {
    static constexpr int Rate=48000, Count=71, Capacity=28;
    // Forged takes follow the recordings. One family per struck material.
    struct Family {int first,count;};
    static constexpr Family Board{34,6},Steel{40,6},Plate{46,5},Cut{51,5},Maul{56,4},Light{60,4},Heavy{64,4},Fall{68,3};
    struct Take {const uint8_t* start=nullptr; int frames=0;} takes[Count];
    struct Voice {
        int id=-1;
        float cursor=0,rate=0,ampL=0,ampR=0,filter=0,history=0;
        int delay=0,elapsed=0;
        int mouth=-1;
        float release=1;
        int endFrame=0;
    } voices[Capacity];
    float chamber[2][8192]={},previous=0,breathing[2]={},reverb=0,level=0;
    int write=0,links=0,stop=0,last[Count]={};
    float takeLevel=1;
    bool dropping[2]{};
    unsigned issued=0;
    unsigned accents[2]{};
    bool ready=false;
    Dice jitter;
    ArenaAudio bed;
    ArenaSoundField field;
    ArenaSoundField::Stereo prior{};
    float exertion[2]{};
    void listen(const Game& g,const CrowdWave& wave,float dt,V ear,V facing,bool outsidePlay){
        const bool entering=!field.live&&!outsidePlay;
        const bool cut=entering||(field.live&&(outsidePlay||field.bout!=g.boutId));
        const bool newRival=field.live&&field.slot!=g.b.slot;
        if(cut){breathing[0]=breathing[1]=0;prior={};}
        else if(newRival)breathing[1]=0;
        field.listen(g,wave,dt,ear,facing,outsidePlay);
        bed.exhaling=field.live&&ready?0:-1;
        for(int i=0;i<2;++i){
            const auto& f=i?g.b:g.a;
            const auto& pose=field.breaths[i];
            const bool alive=f.hp>0&&!f.headLost&&(f.breath>0||!f.lung)&&f.trauma.ending==Condition::Active;
            if(cut||!alive||(i&&newRival))for(auto& voice:voices)
                if(voice.mouth==i){
                    if(voice.delay>0)voice.id=-1;
                    else voice.mouth=-2; // release an audible breath over 5 ms
                }
            const float sprint=f.mounted?0.f:cap((f.speed-3.6f)/3.f)*.55f;
            exertion[i]=fmaxf(sprint,cap((72.f-f.breath)/48.f+(f.lung?.77f:0)));
            if(bed.exhaling>=0&&alive&&g.phase==Fight&&breathing[i]<=0&&
               pose.exhales&&!pose.held&&!pose.interrupted&&exertion[i]>.05f)
                bed.exhaling|=1<<i;
        }
    }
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
    void play(int base,int count,float gain,float pan,float speed=1,float delay=0,float clarity=.88f,int mouth=-1,int endMs=0){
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
        // Align on the physical transient, not the leading handle noise.
        int trim=0;
        if(id==16||id==17)trim=(id==16?150:193)-(pan==0?0:65);
        if(id>=18&&id<=20)trim=id==20?62:82;
        if(id==24)trim=18;
        if(id==25)trim=104;
        if(id==27)trim=85;
        *use={id,float(trim*48),speed*(.965f+.07f*jitter.roll()),
              gain*sqrtf(1-pan),gain*sqrtf(1+pan),clarity,0,int(delay*Rate),0,mouth,1,endMs*(Rate/1000)};
        ++issued;
    }
    static bool blunt(int action){
        return action==Smash||action==Swing||action==Bash||action==Trip;
    }
    // A confirmed contact keeps three existing layers: attack, body and
    // fabric. Use each victim's own state rather than the last global hit:
    // two fighters can connect in opposite directions during one frame.
    void bodyHit(int victim,const Fighter& target,int move,float weight,float pan){
        constexpr float colour[]={1.f,.86f,1.13f,.94f};
        const float pitch=colour[accents[victim]++%4];
        const bool limb=target.lastZone==Arm||target.lastZone==Leg;
        if(blunt(move)){
            // 25 has a strong low fundamental. Use only the first muted
            // impulse of 31 to give the blow a mid-bass body on small speakers.
            // It replaces the bright edge of 24; no synthetic thud underneath.
            const float rate=(move==Smash?.69f:.83f)*(.6f+.4f*pitch);
            play(25,1,weight*(limb?.54f:.62f),pan,rate,0,.29f);
            play(31,1,weight*.38f,pan,rate*.89f,.002f,.115f,-1,166);
            play(12,4,weight*.125f,pan,.64f*pitch,.018f,.39f,-1,218);
        }else{
            const bool torn=target.trauma.kind==InjuryKind::Amputation;
            const bool point=move==Thrust;
            // Light limb contact leads with the edge. A body blow or an
            // equipment tear starts under it instead of repeating that attack.
            const float edge=(point?1.19f:limb?1.11f:.82f)*pitch;
            const float mass=torn?.41f:limb?.25f:.36f;
            const float offset=point?0.f:torn?.015f:limb?0.f:.006f;
            play(24,1,weight*(point?.44f:limb?.57f:.51f),pan,edge,offset,.94f,-1,point?108:145);
            play(25,1,weight*mass,pan,(limb?.99f:.87f)*pitch,offset>0?0.f:.009f,.76f);
            play(12,4,weight*(torn?.22f:limb?.16f:.20f),pan,.91f*pitch,point?.012f:.021f,.82f,-1,torn?235:180);
        }
    }
    template<class Snapshot>
    void trigger(const Snapshot& g,bool title,bool paused,bool transition){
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
            // The whole weight of a toppled fighter meets the sand.
            const bool drop=f.trauma.descending();
            if(dropping[i]&&!drop&&f.trauma.falling())
                play(Fall.first,Fall.count,gain*.62f,pan,.98f,wait,.86f-away*.4f);
            dropping[i]=drop;
            if((g.steps&(1<<i))&&!f.mounted&&!f.prone()&&!f.knock){
                int foot=(g.rightStep>>i)&1;
                bool stone=story.enabled&&f.p.x<ArenaStory::Entry::Front;
                float weight=.10f+.138f*cap(f.speed/5.f);
                play((stone?6:0)+3*foot,3,gain*weight,pan+(foot?.10f:-.10f),.91f,wait,.84f-away*.52f);
                play(12,4,gain*weight*.32f,pan,.88f,wait+.016f);
                if(f.speed>3.5f&&foot)play(32,2,.046f*gain,pan,.77f,wait+.044f);
            }
            if(g.swishes&(1<<i)){
                // The swish mask names the attacker; contacts names the
                // recipient. Keep the regular miss and shield cues intact.
                const bool heavy=blunt(f.move)&&(g.contacts&~g.blocks&(2>>i));
                play(16,2,(heavy?.115f:.177f)*gain,pan,heavy?.68f:f.move==Thrust?1.24f:.95f,
                    wait,heavy?.24f:.88f);
                play(12,4,(heavy?.10f:.129f)*gain,pan,heavy?.62f:.71f,wait+.005f);
            }
            if(g.contacts&(1<<i)){
                float hitPan=i?.56f*side:0;
                float weight=(i?fmaxf(.55f,gain):1)*(.44f+.61f*sqrtf(cap(g.strikeSpeed[i]/15.f)));
                if(g.blocks&(1<<i)){
                    bool hard=(g.deflections&(1<<i))!=0;
                    play(18,3,weight*(hard?.55f:.32f),hitPan,hard?1.05f:.79f);
                    play(21,3,weight*(hard?.30f:.18f),hitPan,.84f,.002f,.73f);
                    play(25,1,weight*.41f,hitPan,.77f,.004f);
                    play(26,2,weight*.13f,hitPan,.86f,.055f);
                }else{
                    const auto& attacker=i?g.a:g.b;
                    bodyHit(i,f,attacker.move,weight,hitPan);
                    if(breathing[i]<.48f&&f.hp>0&&!f.headLost&&f.trauma.ending==Condition::Active){
                        play(28,3,weight*.203f,pan,i?.94f:1.04f,.064f,.88f,i);
                        breathing[i]=1.31f;
                    }
                }
            }
            const bool synced=bed.exhaling>=0;
            const float effort=synced?exertion[i]:cap((72.f-f.breath)/48.f+(f.lung?.77f:0));
            const bool due=synced?(bed.exhaling&(1<<i))!=0:effort>.05f;
            if(f.hp>0&&!f.headLost&&due&&breathing[i]<=0&&g.phase==Fight){
                play(28,3,gain*(.047f+.124f*effort),pan,.94f+effort*.17f,wait,.88f,i);
                breathing[i]=synced?1.12f-.36f*f.exhaustion():2.8f-1.47f*effort+.24f*jitter.roll();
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
        ArenaSoundField::Stereo room[256];
        for(int offset=0;offset<frames;){
            int n=frames-offset>512?512:frames-offset;
            bed.render(ambient,(n+1)/2,roar,title,phase,paused,mute,field.live?&field:nullptr,room);
            for(int s=0;s<n;s++){
                float mono=ambient[s/2]*(ready?.25f:1.f)/32768;
                float l=s%2?mono:(mono+previous)*.5f,r=l;
                previous=mono;
                // Match the 24 kHz bed's gain ramp at 48 kHz.
                // Apply before the chamber, preserving tails and voice cursors.
                takeLevel+=(bed.effects-takeLevel)*.004f;
                if(!paused)for(auto& v:voices){
                    if(v.id<0)continue;
                    if(v.delay>0){--v.delay;continue;}
                    auto& t=takes[v.id];
                    float x=v.cursor;v.cursor+=v.rate;
                    if(x<0)continue;
                    int j=int(x);
                    if(j>=t.frames-1){v.id=-1;continue;}
                    float a=sample(t,j);
                    v.history+=v.filter*(a+(x-j)*(sample(t,j+1)-a)-v.history);
                    float env=cap(++v.elapsed/64.f);
                    if(v.id>=21&&v.id<=23)env*=cap((9600.f-v.elapsed)/3500.f);
                    if(v.endFrame){
                        if(v.elapsed>=v.endFrame){v.id=-1;continue;}
                        env*=cap(float(v.endFrame-v.elapsed)/(Rate*.04f));
                    }
                    if(v.mouth==-2){
                        v.release-=1.f/240;
                        if(v.release<=0){v.id=-1;continue;}
                        env*=v.release;
                    }
                    env*=takeLevel;
                    l+=v.history*v.ampL*env;r+=v.history*v.ampR*env;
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
                // Directional voices already have their own wall paths.
                // Add them after the chamber to avoid a second reflection.
                if(field.live){
                    const auto& value=room[s/2];
                    l+=s%2?value.l:(value.l+prior.l)*.5f;
                    r+=s%2?value.r:(value.r+prior.r)*.5f;
                    prior=value;
                }
                level+=((mute?0.f:paused?.70f:1.f)-level)*.006f;
                *pcm++=out((l+al*early+bl*late)*level);
                *pcm++=out((r+ar*early+br*late)*level);
            }
            offset+=n;
        }
        if(!paused)for(float& t:breathing)t=fmaxf(0,t-float(frames)/Rate);
    }
};
}
