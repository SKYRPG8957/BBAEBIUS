#pragma once
#include "ArenaBus.h"
#include "CrowdAcoustics.h"
#include "Terraces.h"
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace Sand {

// A read-only consumer of spectator reactions. This layer precedes speech
// ducking. All updates and rendering run on the same thread as ArenaBus.
class StandSound {
public:
    using Space=ArenaBus::Space;
    enum Kind : unsigned { Rise, Jubilation, Protest, Boo, Whoop, Clap, Murmur, Kinds };
    static constexpr std::size_t MaxBytes=8*1024*1024;
    static constexpr int Rate=ArenaBus::Rate, Slots=10;
    static_assert(Rate==48000,"BSC1 playback uses the 48 kHz arena clock");
    struct Activity {
        std::array<unsigned,Kinds> starts{},variant{};
        unsigned playing=0;
    };
    const Activity& activity()const{return info;}
    bool ready()const{return valid;}
    void ambience(bool enabled){continuous=enabled;}

    // Borrow immutable bytes until the next bind or destruction. A failed
    // bind clears all prior pointers and returns to the ordinary arena mix.
    bool bind(const std::uint8_t* bytes,std::size_t size){
        *this=StandSound{};
        if(!bytes||size<16||size>MaxBytes||bytes[0]!='B'||bytes[1]!='S'||
           bytes[2]!='C'||bytes[3]!='1'||word(bytes+4)!=24000||wide(bytes+8)!=size-16)return false;
        const unsigned count=word(bytes+6);
        if(count<2*Kinds||count>4*Kinds)return false;
        std::uint32_t hash=2166136261u;
        for(std::size_t i=16;i<size;++i)hash=(hash^bytes[i])*16777619u;
        if(hash!=wide(bytes+12))return false;
        std::array<Group,Kinds> parsed{};
        std::size_t pos=16;
        unsigned previous=0;
        for(unsigned i=0;i<count;++i){
            if(size-pos<8)return false;
            const unsigned kind=word(bytes+pos),index=word(bytes+pos+2);
            const auto n=wide(bytes+pos+4);
            pos+=8;
            if(kind>=Kinds||kind<previous||index>=4||index!=parsed[kind].count||
               n<6000||n>144000||n>(size-pos)/2)return false;
            parsed[kind].clips[index]={bytes+pos,int(n)};
            ++parsed[kind].count;
            pos+=n*2;
            previous=kind;
        }
        if(pos!=size)return false;
        for(const auto& group:parsed)if(group.count<2)return false;
        groups=parsed;
        valid=true;
        return true;
    }
    void listen(V ear,V forward){
        if(!sane(ear)||!sane(forward))return;
        camera={ear,forward,Up};
    }
    void update(const Game& game,const Spectacle& crowd,Space where,bool paused,int effects){
        if(!valid)return;
        frozen=paused;
        volume=cap(float(effects)*.01f);
        const bool changed=!started||bout!=game.boutId;
        if(changed||space!=where){
            if(!changed&&space==Space::Fight&&where==Space::Result){
                // Keep the last exchange audible under the verdict.
                for(auto& group:groups)group.rest=0;
                strike=hush=0;
            }else leave();
            if(changed){
                seed=0x90cd418fu^(game.boutId*0x27d4eb2du);
                hero=rival=parry=0;
            }
            bout=game.boutId;space=where;started=true;
        }
        if(where!=Space::Fight&&where!=Space::Result){
            cursor=crowd.sequence;
            remember(game);
            return;
        }
        if(paused)return;
        using R=Spectacle::Reaction;
        Spectacle::Event e;
        bool answered=false;
        while(crowd.next(cursor,e)){
            if(e.bout!=bout)continue;
            if(where==Space::Result){
                if(e.kind==R::Victory||e.kind==R::Defeat)finish(e.point,e.kind==R::Victory);
                continue;
            }
            switch(e.kind){
            case R::Jeer:
                call(Boo,e.point,.70f,.03f);
                call(Protest,e.point,.68f,.21f);
                break;
            case R::Stone:
                // Anchor the voice to the actual hand. The existing stone
                // foley remains the only impact sound on the ground.
                call(Boo,e.point,.65f,.02f,true);
                call(Protest,e.point,.52f,.19f);
                break;
            case R::Landing:
                call(Murmur,e.point,.41f,.09f);
                call(Boo,e.point,.39f,.17f);
                break;
            case R::King:
                silence();
                hush=Rate*3;
                break;
            case R::Counter:
                answered=true;
                call(Whoop,e.point,.60f,.055f);
                call(Rise,e.point,.70f,.11f);
                break;
            case R::Streak:
                answered=true;
                call(Clap,e.point,.62f,.065f);
                call(Jubilation,e.point,.78f,.12f);
                break;
            default:break;
            }
        }
        if(where==Space::Fight){
            const bool hurt=game.hurtHero>hero,hit=game.hurtRival>rival;
            const bool guarded=game.roundParries>parry;
            if(hurt||hit||guarded)strike=Rate*75/1000;
            if(guarded){
                call(Clap,game.a.p,.56f,.05f);
                call(Rise,game.a.p,.62f,.14f);
            }
            if(hurt){
                const auto site=game.impactPoint(true,game.hurtHero);
                call(Protest,site.point,.40f+.22f*cap(site.strength),.115f);
                call(Boo,site.point,.40f,.16f);
            }
            if(hit&&!answered&&!guarded){
                const auto site=game.impactPoint(false,game.hurtRival);
                call(Rise,site.point,.44f+.20f*cap(site.strength),.12f);
                if(site.strength>.46f)call(Whoop,site.point,.33f,.12f);
            }
            // The procedural bed remains underneath. Scatter human detail
            // only during lulls, never on a permanently repeating loop.
            if(!continuous&&!info.playing&&!quiet&&!hush){
                call(Murmur,Sand::mix(game.a.p,game.b.p,.5f),.175f,.08f);
                quiet=int(Rate*(2.8f+random()*2.6f));
            }
        }
        remember(game);
        locate(crowd.frameDt);
    }

    // Let the stands breathe under Esc. No new calls are scheduled until
    // play resumes. A bank without a continuous bed holds its one-shots.
    void mix(std::int16_t* stereo,int frames,bool muted){
        if(!valid||(frozen&&!continuous)||frames<=0)return;
        for(auto& group:groups)group.rest=std::max(0,group.rest-frames);
        quiet=std::max(0,quiet-frames);
        for(int i=0;i<frames;++i){
            menuLevel+=((frozen?.48f:1.f)-menuLevel)*.00082f;
            if(hush)--hush;
            const float target=strike?.57f:1.f;
            focus+=((hush?.48f:1.f)-focus)*.00055f;
            duck+=(target-duck)*(strike?.002f:.00018f);
            if(strike)--strike;
            if(!info.playing&&!continuous)continue;
            float l=0,r=0;
            if(continuous)surround(l,r);
            for(auto& voice:voices){
                if(!voice.clip.data)continue;
                const float gain=voice.fade?float(voice.fade)/Fade:1.f;
                const bool direct=voice.front.read(voice.clip,voice.step,gain,l,r);
                const bool echo=voice.echo.read(voice.clip,voice.step,gain,l,r);
                if((voice.fade&&!--voice.fade)||(!direct&&!echo))drop(voice);
            }
            if(!stereo||muted||volume<=0)continue;
            const float gain=1.19f*volume*duck*focus*menuLevel;
            stereo[2*i]=combine(stereo[2*i],l*gain);
            stereo[2*i+1]=combine(stereo[2*i+1],r*gain);
        }
    }

private:
    static constexpr int Fade=Rate*36/1000;
    static unsigned word(const std::uint8_t* p){return unsigned(p[0])|(unsigned(p[1])<<8);}
    static std::uint32_t wide(const std::uint8_t* p){return word(p)|(std::uint32_t(word(p+2))<<16);}
    static bool sane(V v){return std::isfinite(v.len())&&v.len()<100000.f;}
    static std::int16_t combine(std::int16_t dry,float wet){
        // Only the added crowd spends the remaining headroom. A full-scale
        // sword strike or an unchanged dry channel is never re-compressed.
        const float headroom=std::min(12800.f,wet>0?32767.f-dry:32768.f+dry);
        if(headroom<=0||wet==0)return dry;
        const float knee=.59f*headroom,over=std::fabs(wet)-knee;
        if(over>0)wet=std::copysign(knee+(headroom-knee)*over/(headroom-knee+over),wet);
        return std::int16_t(dry+wet);
    }
    struct Clip {
        const std::uint8_t* data=nullptr;
        int count=0;
        float sample(int index)const{
            const int v=int(word(data+2*index));
            return float(v>=32768?v-65536:v);
        }
    };
    struct Group {
        std::array<Clip,4> clips{};
        unsigned count=0;
        int rest=0;
    };
    // Two distant sections run independently of the reaction voice pool.
    // Blend the next piece before the recorded fade. Vary the in point and
    // rate without consuming game or one-shot RNG. Positions use 24 kHz PCM.
    struct Section {
        unsigned seed,index=0,next=0;
        float pos=0,start=0,rate=.5f,blend=0,end=0;
        explicit Section(unsigned id):seed(id),index(id%2){}
        float noise(){
            seed=seed*1664525u+1013904223u;
            return float(seed>>8)*(1.f/16777216.f);
        }
        void queue(const Group& g){
            next=(index+1+unsigned(noise()*(g.count-1)))%g.count;
            const int n=g.clips[index].count,m=g.clips[next].count;
            rate=.447f+.088f*noise();
            end=n*(.85f+.07f*noise());
            start=m*(.05f+.12f*noise());
            blend=std::min(10800.f,.34f*std::min(n,m));
        }
        static float read(const Clip& c,float at){
            const int n=int(at);
            const float a=c.sample(n);
            return a+(c.sample(n+1)-a)*(at-n);
        }
        float play(const Group& g){
            if(!end){pos=g.clips[index].count*(.06f+.31f*noise());queue(g);}
            const float overlap=pos-end+blend;
            float out=read(g.clips[index],pos);
            if(overlap>0){
                const float t=overlap/blend;
                const float u=t*t*(3.f-2.f*t);
                // Approximate equal power without per-sample trigonometry.
                out=((1.f-u)*out+u*read(g.clips[next],start+overlap))*(1.f+1.58f*u*(1.f-u));
            }
            pos+=rate;
            if(pos>=end){pos=start+blend+(pos-end);index=next;queue(g);}
            return out;
        }
    };
    Section west{70439},east{11702};
    bool continuous=false;
    float distant=0,focus=1;
    void surround(float& l,float& r){
        const bool inStands=space==Space::Fight||space==Space::Result;
        distant=std::clamp(distant+(inStands?1.f/(.28f*Rate):-1.f/(.18f*Rate)),0.f,1.f);
        if(distant<=0)return;
        const float x=west.play(groups[Murmur]),y=east.play(groups[Murmur]);
        l+=(x*.105f+y*.047f)*distant;
        r+=(y*.105f+x*.047f)*distant;
    }
    struct Tap {
        float position=0,sample=0,left=0,right=0;
        CrowdAcoustics::Tap target{};
        int delay=0;
        void set(CrowdAcoustics::Tap path,float gain,int offset,bool start){
            path.left*=gain;path.right*=gain;
            target=path;
            if(start)delay=offset+int(path.seconds*Rate+.5f);
        }
        bool read(const Clip& clip,float step,float gain,float& l,float& r){
            if(delay){--delay;return true;}
            const int n=int(position);
            if(n>=clip.count-1)return false;
            const float a=clip.sample(n),b=clip.sample(n+1);
            sample+=target.alpha*(a+(b-a)*(position-n)-sample);
            left+=(target.left-left)*.0035f;
            right+=(target.right-right)*.0035f;
            gain*=std::min(1.f,(clip.count-1-position)/480.f);
            l+=sample*left*gain;r+=sample*right*gain;
            position+=step;
            return true;
        }
    };
    struct Voice {
        Clip clip{};
        V base{};
        float step=0,gain=0;
        int fade=0,delay=0;
        bool wide=false,fresh=false;
        Tap front{},echo{};
    };
    bool valid=false,frozen=false,started=false,awarded=false;
    Space space=Space::Title;
    unsigned seed=1,bout=0,cursor=0,hero=0,rival=0,parry=0;
    float volume=1,duck=1,menuLevel=1;
    int strike=0,quiet=0,hush=0;
    CrowdAcoustics::Listener camera{};
    CrowdAcoustics room{};
    std::array<Group,Kinds> groups{};
    std::array<Voice,Slots> voices{};
    Activity info{};
    float random(){
        seed=1664525u*seed+1013904223u;
        return float(seed>>8)*(1.f/16777216.f);
    }
    void remember(const Game& game){
        hero=game.hurtHero;rival=game.hurtRival;parry=game.roundParries;
    }
    void drop(Voice& v){v={};--info.playing;}
    void silence(){
        for(auto& v:voices)if(v.clip.data&&!v.fade){
            if(v.fresh||v.front.delay)drop(v);
            else v.fade=Fade;
        }
    }
    void leave(){
        silence();
        for(auto& group:groups)group.rest=0;
        room.reset();
        strike=hush=0;quiet=Rate/6;duck=1;awarded=false;
    }
    void finish(V point,bool victory){
        if(awarded)return;
        awarded=true;
        if(victory){
            call(Whoop,point,.72f,.025f);
            call(Clap,point,.67f,.10f);
            call(Jubilation,point,.90f,.045f);
            call(Rise,point,.54f,.37f);
        }else{
            call(Boo,point,.77f,.035f);
            call(Protest,point,.79f,.14f);
        }
    }
    void call(Kind kind,V point,float level,float offset,bool exact=false){
        auto& group=groups[kind];
        if(group.rest||!sane(point))return;
        // Reserve space for a four-part victory while the outgoing action fades.
        if(space==Space::Fight&&info.playing>=Slots-4)return;
        Voice* slot=nullptr;
        for(auto& v:voices)if(!v.clip.data){slot=&v;break;}
        if(!slot)return;
        auto& v=*slot;
        unsigned index=unsigned(random()*group.count);
        if(info.starts[kind]&&index==info.variant[kind])index=(index+1)%group.count;
        info.variant[kind]=index;
        ++info.starts[kind];++info.playing;
        v.clip=group.clips[index];
        const bool high=kind==Whoop&&index==0;
        v.step=.5f*((high?.795f:.925f)+.11f*random());
        v.gain=level*(.95f+.1f*random())*(high?.74f:1.f);
        v.delay=int(Rate*(offset+.034f*random()));
        v.wide=kind==Rise||kind==Jubilation||kind==Protest||kind==Murmur;
        const float angle=atan2f(point.y,point.x);
        const float side=((info.starts[kind]+unsigned(kind))&1)?1.f:-1.f;
        const float shift=side*(v.wide?.08f+.13f*random():.026f+.045f*random());
        using Seats=Spectacle::Seats;
        v.base=exact?point:dir(angle+shift)*Seats::Rail+Up*(Seats::Floor+1.45f);
        v.fresh=true;
        group.rest=int(Rate*(v.wide?.93f:.69f));
    }
    void locate(float dt){
        if(!info.playing){room.reset();return;}
        // Keep the same stable seat indices as CrowdAcoustics. Low probe
        // levels avoid double budgeting. Only a distributed section has
        // extended reach; individual voices retain the 18 m falloff.
        constexpr float probe=.02f;
        CrowdAcoustics::Zone areas[Slots]{};
        for(int i=0;i<Slots;++i)if(voices[i].clip.data&&!voices[i].fade)
            areas[i]={voices[i].base,0,probe,0,2};
        const auto paths=room.evaluate(areas,Slots,camera,dt,Slots,float(Rate));
        for(std::size_t n=0;n<paths.count;++n){
            const auto& path=paths.voices[n];
            auto& v=voices[path.zone];
            const float distance=path.direct.seconds*343;
            const float spread=v.wide?sqrtf((1+sq(distance/18))/(1+sq(distance/103))):1.f;
            const float gain=v.gain*spread/probe;
            v.front.set(path.direct,gain,v.delay,v.fresh);
            v.echo.set(path.reflection,gain,v.delay,v.fresh);
            v.fresh=false;
        }
    }
};

} // namespace Sand
