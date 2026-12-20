#pragma once
#include "Dubbing.h"
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <string_view>

namespace Sand {

// BVO1 borrows immutable storage. Keep the owner's bytes at a stable address
// through clear() or the next successful load(). Call on the mixer's thread.
class DialogueBank {
public:
    static constexpr std::uint32_t Rate=48000;
    static constexpr std::size_t MaxRows=2048, MaxBytes=192u*1024u*1024u;
    struct Caption {
        std::uint32_t id=0;
        // UTF-8 spans point into the bank. No terminating NUL is stored.
        std::string_view event{},speaker{},text{};
        float duration=0,remaining=0;
    };

    bool load(const void* bytes,std::size_t size) noexcept {
        static_assert(sizeof(float)==4&&std::numeric_limits<float>::is_iec559,"BVO1 needs binary32");
        if(!bytes||size<16||size>MaxBytes)return fail("size");
        const auto* data=static_cast<const Byte*>(bytes);
        if(std::memcmp(data,"BVO1",4)!=0||word(data+4)!=Rate)return fail("header");
        const auto entries=word(data+8),declared=word(data+12);
        if(entries>MaxRows||declared>(size-16)/2)return fail("limits");

        // Validate the entire candidate before replacing any active cue.
        // These two fixed scratch tables are needed only while loading.
        std::uint64_t ids[1024]={};
        std::uint32_t offsets[MaxRows];
        std::size_t offset=16,total=0;
        for(std::uint32_t i=0;i<entries;++i){
            if(size-offset<Prefix)return fail("truncated-row");
            offsets[i]=static_cast<std::uint32_t>(offset);
            const Byte* row=data+offset;
            const auto id=word(row),priority=word(row+4),frames=word(row+12);
            if(id==0||id>65535)return fail("id");
            const auto bit=std::uint64_t(1)<<(id%64);
            if(ids[id/64]&bit)return fail("duplicate-id");
            ids[id/64]|=bit;
            if(!priority||priority>100)return fail("priority");
            const float delay=seconds(row+8);
            if(!finite(delay)||delay<0||delay>600)return fail("cooldown");
            const auto eventSize=half(row+16),speakerSize=half(row+18),textSize=half(row+20);
            if(!eventSize||eventSize>47||speakerSize>63||textSize>511)return fail("length");
            offset+=Prefix;
            const std::size_t names=eventSize+speakerSize+textSize;
            if(names>size-offset)return fail("truncated-text");
            const Byte* event=data+offset;
            for(unsigned j=0;j<eventSize;++j){
                const Byte c=event[j];
                if(!((c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='.'||c=='_'||c=='-'))
                    return fail("event");
            }
            if(!utf8(event+eventSize,speakerSize,false)||
               !utf8(event+eventSize+speakerSize,textSize,frames==0))return fail("utf8-or-empty");
            offset+=names;
            if(frames>(size-offset)/2)return fail("truncated-pcm");
            offset+=frames*2;
            total+=frames;
        }
        if(total!=declared||offset!=size)return fail("totals");
        storage=data;used=entries;reason="";
        for(std::size_t i=0;i<used;++i)rows[i].offset=offsets[i];
        resetScene();
        return true;
    }

    // Failed loads leave the previous storage, timers and voice untouched.
    const char* error()const noexcept{return reason;}
    std::size_t count()const noexcept{return used;}
    bool active()const noexcept{return current.id!=0;}
    // A read-only, gain-independent envelope at picture time. The device
    // queue can run ahead of a frame and subtitles can outlive their audio.
    float articulation(float secondsInLine)const noexcept {
        if(!active()||!pcm||!spoken||!finite(secondsInLine)||secondsInLine<0||
           secondsInLine>=float(spoken)/Rate)return 0;
        const unsigned middle=unsigned(secondsInLine*Rate);
        const unsigned past=Rate/25,future=Rate/32;
        float energy=0,weight=0;
        for(unsigned i=middle>past?middle-past:0;i<spoken&&i<middle+future;i+=8){
            const float w=i<middle?1.f-float(middle-i)/past:1.f-float(i-middle)/future;
            const int code=half(pcm+2*i);
            const float amplitude=float(code>=32768?code-65536:code)/32768.f;
            energy+=amplitude*amplitude*w;
            weight+=w;
        }
        if(weight<=0)return 0;
        const float rms=std::sqrt(energy/weight);
        return rms<.006f?0.f:(rms-.006f)/(rms+.093f);
    }
    Caption caption()const noexcept {
        auto out=current;
        out.remaining=float(duration-cursor)/Rate;
        return out;
    }
    void stop() noexcept {
        current={};pcm=nullptr;cursor=duration=spoken=priorityNow=0;
    }
    // Keep the least recently used take order across bouts in a session.
    // Never carry a playback position or cooldown into a different scene.
    void resetScene(bool keepOrder=false) noexcept {
        stop();clock=0;
        if(!keepOrder)order=0;
        for(std::size_t i=0;i<used;++i){
            rows[i].ready=0;
            if(!keepOrder)rows[i].last=0;
        }
    }
    void clear() noexcept {
        used=0;storage=nullptr;reason="";resetScene();
    }

    // The caller may explicitly cut to the next scripted line. Even a
    // scripted cue respects its own cooldown and cannot restart mid-word.
    bool play(std::string_view event,bool interrupt=false,std::uint32_t take=0) noexcept {
        if(event.empty()||event.size()>47)return false;
        std::size_t best=used,other=used,latest=used;
        for(std::size_t i=0;i<used;++i){
            const auto& r=rows[i];
            const Byte* data=storage+r.offset;
            if(view(data+Prefix,half(data+16))!=event)continue;
            if(r.last&&(latest==used||r.last>rows[latest].last))latest=i;
            if(r.ready>clock||current.id==word(data))continue;
            if(active()&&!interrupt&&word(data+4)<=priorityNow)continue;
            // A picture-locked line can prefer one recording, but it must
            // still match the event, cooldown and interrupt rules. A bank
            // without that take falls back to the normal rotation.
            if(take&&word(data)==take){best=i;other=latest=used;break;}
            if(prefer(i,best)){other=best;best=i;}
            else if(prefer(i,other))other=i;
        }
        if(best==used)return false;
        if(best==latest&&other!=used)best=other;
        auto& row=rows[best];
        const Byte* data=storage+row.offset;
        row.ready=clock+std::uint64_t(double(seconds(data+8))*Rate+.5);
        row.last=++order;
        priorityNow=word(data+4);spoken=word(data+12);cursor=0;
        const auto eventSize=half(data+16),speakerSize=half(data+18),textSize=half(data+20);
        const Byte* first=data+Prefix;
        current.id=word(data);
        current.event=view(first,eventSize);
        current.speaker=view(first+eventSize,speakerSize);
        current.text=view(first+eventSize+speakerSize,textSize);
        pcm=first+eventSize+speakerSize+textSize;
        duration=spoken;
        if(!current.text.empty()){
            // Count Unicode scalars, not bytes. Short spoken lines can hold
            // their captions after the last sample without ducking the bed.
            unsigned letters=0;
            for(const unsigned char c:current.text)letters+=(c&0xc0)!=0x80;
            const auto read=Rate+letters*3600u;
            const auto hold=read<76800u?76800u:read>Rate*12?Rate*12:read;
            if(hold>duration)duration=hold;
        }
        current.duration=float(duration)/Rate;
        return true;
    }

    // In-place, interleaved stereo, 48 kHz. A null buffer advances the same
    // clock without output. Muting affects only this layer. Pausing freezes it.
    void mix(std::int16_t* stereo,int frames,float volume=1.f,bool muted=false,bool paused=false) noexcept {
        if(paused||frames<=0)return;
        const auto n=static_cast<std::uint32_t>(frames);
        clock+=n;
        if(!active())return;
        if(stereo&&!muted&&finite(volume)&&volume>0&&cursor<spoken){
            const float gain=volume>1?1:volume;
            const auto render=n<spoken-cursor?n:spoken-cursor;
            const auto quarter=1u+spoken/4;
            const float attack=float(quarter<192?quarter:192);
            const float release=float(quarter<480?quarter:480);
            const float duckOut=float(quarter<1920?quarter:1920);
            for(std::uint32_t i=0;i<render;++i){
                const auto index=cursor+i;
                const float fadeIn=limit(float(index+1)/attack);
                const float fadeOut=limit(float(spoken-index)/release);
                const float amount=gain*fadeIn;
                const float bed=1.f-.51f*amount*limit(float(spoken-index)/duckOut);
                const int code=half(pcm+2*index);
                // Keep ducking tied to the user's slider. Boost the spoken lane once,
                // before the existing linked stereo peak protection.
                const float voice=Dubbing::level(float(code<32768?code:code-65536)*amount*fadeOut);
                const float left=stereo[2*i]*bed+voice,right=stereo[2*i+1]*bed+voice;
                // One gain on both channels preserves the stereo image on peaks.
                const float peak=std::fmax(std::fabs(left),std::fabs(right));
                const float scale=peak>32766.f?32766.f/peak:1.f;
                stereo[2*i]=quantize(left*scale);stereo[2*i+1]=quantize(right*scale);
            }
        }
        if(n>=duration-cursor)stop();
        else cursor+=n;
    }

private:
    using Byte=std::uint8_t;
    static constexpr std::size_t Prefix=22;
    struct Row {
        std::uint64_t ready=0;
        std::uint32_t offset=0,last=0;
    } rows[MaxRows]{};
    const Byte* storage=nullptr;
    const Byte* pcm=nullptr;
    const char* reason="";
    std::size_t used=0;
    std::uint64_t clock=0;
    std::uint32_t order=0,priorityNow=0,spoken=0,cursor=0,duration=0;
    Caption current{};

    bool fail(const char* message) noexcept {reason=message;return false;}
    bool prefer(std::size_t candidate,std::size_t previous)const noexcept {
        if(previous==used)return true;
        const auto a=word(storage+rows[candidate].offset+4),b=word(storage+rows[previous].offset+4);
        return a!=b?a>b:rows[candidate].last<rows[previous].last;
    }
    static std::int16_t quantize(float value) noexcept {
        return static_cast<std::int16_t>(value+(value<0?-.5f:.5f));
    }
    static float limit(float ratio) noexcept{return ratio<1?ratio:1;}
    // Text has no alignment guarantee. Assemble little-endian values bytewise.
    static std::uint16_t half(const Byte* p) noexcept {
        return std::uint16_t(p[0]|(unsigned(p[1])<<8));
    }
    static std::uint32_t word(const Byte* p) noexcept {
        return std::uint32_t(half(p))|(std::uint32_t(half(p+2))<<16);
    }
    static bool finite(float value) noexcept {
        std::uint32_t bits;
        std::memcpy(&bits,&value,4);
        return (bits&0x7f800000u)!=0x7f800000u;
    }
    static float seconds(const Byte* data) noexcept {
        const auto bits=word(data);
        float value;
        std::memcpy(&value,&bits,4);
        return value;
    }
    static std::string_view view(const Byte* data,std::size_t length) noexcept {
        return {reinterpret_cast<const char*>(data),length};
    }
    static bool utf8(const Byte* data,std::size_t length,bool requireContent) noexcept {
        bool content=false;
        for(std::size_t i=0;i<length;){
            const Byte c=data[i++];
            if(!c||c>=0xf5||(c>=0x80&&c<0xc2))return false;
            const unsigned extra=c<0x80?0:c<0xe0?1:c<0xf0?2:3;
            if(extra>length-i)return false;
            std::uint32_t value=extra?c&(0x7fu>>(extra+1)):c;
            for(unsigned j=0;j<extra;++j){
                const Byte tail=data[i++];
                if((tail&0xc0)!=0x80)return false;
                value=(value<<6)|(tail&0x3f);
            }
            if((extra==2&&value<0x800)||(extra==3&&value<0x10000)||
               (value>=0xd800&&value<=0xdfff)||value>0x10ffff)return false;
            const bool space=(value>=9&&value<=13)||(value>=28&&value<=32)||value==0x85||
                value==0xa0||value==0x1680||(value>=0x2000&&value<=0x200a)||
                value==0x2028||value==0x2029||value==0x202f||value==0x205f||value==0x3000;
            if(!space)content=true;
        }
        return !requireContent||content;
    }
};

} // namespace Sand
