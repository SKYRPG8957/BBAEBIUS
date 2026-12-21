#pragma once
#include "Duel.h"
#include <cstdint>
#include <cstring>

namespace Sand {
// CC0 field recordings. All cursors are in frames, regardless of channel
// count. The owner of the immutable bank outlives the mixer.
struct StandSound {
    static constexpr int Rate=48000, Count=11, Loops=5;
    struct Audio {
        const std::uint8_t* data=nullptr;
        int length=0;
        float pcm(int i,int channel)const{
            std::int16_t sample;
            std::memcpy(&sample,data+4*i+channel*2,2);
            return float(sample)/32768.f;
        }
    } sound[Count];
    struct Loop {int at=0;float target=0,volume=0;} loops[Loops];
    struct OneShot {
        int sample=-1;
        float cursor=0,speed=1,left=0,right=0;
    } hits[14];
    int sequence=0,last=-1;
    bool loaded=false;
    float previousBolt=0,weather=0,heading=0;
    unsigned thunderCount=0,beats=0;
    Dice noise{1927};

    static std::uint32_t read(const std::uint8_t* p){
        std::uint32_t n;
        std::memcpy(&n,p,4);
        return n;
    }
    bool load(const std::uint8_t* bytes,int count){
        *this=StandSound{};
        if(!bytes||count<12||std::memcmp(bytes,"BSA2",4)!=0||read(bytes+4)!=Rate||read(bytes+8)!=Count)return false;
        int index=12;
        for(auto& a:sound){
            if(count-index<4)return false;
            auto len=read(bytes+index);
            index+=4;
            if(len<2||len>Rate*45||len>std::uint32_t((count-index)/4))return false;
            a={bytes+index,int(len)};
            index+=4*int(len);
        }
        loaded=index==count;
        return loaded;
    }

    void launch(int id,float speed,float volume,float pan,float delay){
        if(!loaded||id<Loops||id>=Count||volume<=.0001f)return;
        // Two dedicated slots allow the previous thunder to decay even
        // when all four feet are sounding at full gallop.
        int slot=id==Loops?int(thunderCount++%2):2+(sequence++%12);
        pan=cap(pan,-.94f,.94f);
        hits[slot]={id,-delay*Rate,speed,volume*sqrtf(1-pan),volume*sqrtf(1+pan)};
    }
    void observe(const Game& g,float boo,float cheer,bool title,bool paused){
        if(!loaded||paused)return;
        const auto& sky=g.climate;
        weather=title?0:cap(sky.rain);
        float crowd=cap(.60f*cheer+.55f*cap(g.cheer));
        float proximity=cap(g.a.p.len()*.008333f);
        float hush=title?.34f:1.f;
        loops[0].target=title?0:.49f*cap(boo*1.42f);
        loops[1].target=hush*(.019f+.053f*proximity+.27f*cap(cheer)+(g.phase==Champion?.16f:0));
        loops[2].target=hush*(.066f+.032f*proximity+.49f*crowd)*(1-.62f*cap(boo));
        loops[3].target=weather*1.22f;
        loops[4].target=.026f+.081f*weather+.18f*sky.snow;
        if(!title&&sky.bolt>previousBolt+.04f){
            V offset=sky.impact-g.a.p;
            float range=offset.len();
            launch(5,.97f+.06f*noise.roll(),.84f/(1+.0052f*range),
                dot(offset.unit(),g.forward().right())*.71f,range/343.f);
        }
        previousBolt=sky.bolt;
        if(title||!g.cues.hooves)return;
        const auto& rider=g.a;
        const V offset=rider.mounted?V{}:g.parked-rider.p;
        const float distance=offset.len(),pan=dot(offset.unit(),g.forward().right());
        const float pace=cap((rider.mounted?rider.speed:g.loose.speed)/Game::Gallop);
        const float gain=(.25f+pace*.19f)/(1+.21f*distance);
        for(int foot=0;foot<4;++foot){
            if(!(g.cues.hooves&(1<<foot)))continue;
            int selected=int(5*noise.roll())%5;
            if(selected==last)selected=(selected+2)%5;
            last=selected;
            const float variation=(foot<2?1.015f:.934f)+.069f*noise.roll()-.067f*weather;
            launch(6+selected,variation,gain,pan*.9f+((foot&1)?.19f:-.19f),distance/343.f);
            ++beats;
        }
    }
    void mix(float& left,float& right,bool paused){
        if(!loaded||paused)return;
        for(int i=0;i<Loops;++i){
            auto& p=loops[i];
            const auto& c=sound[i];
            p.volume+=(p.target-p.volume)*(p.target>p.volume?.00019f:.000044f);
            if(p.volume>.000018f){
                left+=c.pcm(p.at,0)*p.volume;
                right+=c.pcm(p.at,1)*p.volume;
            }
            p.at=p.at+1==c.length?0:p.at+1;
        }
        for(auto& shot:hits){
            if(shot.sample<0)continue;
            float t=shot.cursor;
            shot.cursor+=shot.speed;
            if(t<0)continue;
            const auto& c=sound[shot.sample];
            int i=int(t);
            if(i>=c.length-1){shot.sample=-1;continue;}
            float u=t-i;
            left+=shot.left*((1-u)*c.pcm(i,0)+u*c.pcm(i+1,0));
            right+=shot.right*((1-u)*c.pcm(i,1)+u*c.pcm(i+1,1));
        }
    }
};
}
