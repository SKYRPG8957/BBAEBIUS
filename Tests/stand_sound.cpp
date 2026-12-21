#include "../Source/BBAEBIUS/StandSound.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <vector>

using Sound=Sand::StandSound;
using Space=Sound::Space;
using Bytes=std::vector<std::uint8_t>;
using PCM=std::vector<std::int16_t>;
static void put16(Bytes& dest,int v){
    dest.push_back(std::uint8_t(v));dest.push_back(std::uint8_t(unsigned(v)>>8));
}
static void put32(Bytes& dest,int v){
    put16(dest,v);put16(dest,int(unsigned(v)>>16));
}

static void seal(Bytes& bank){
    std::uint32_t hash=2166136261u;
    for(std::size_t i=16;i<bank.size();++i)hash=(hash^bank[i])*16777619u;
    for(int i=0;i<4;++i){
        bank[8+i]=std::uint8_t((bank.size()-16)>>(8*i));
        bank[12+i]=std::uint8_t(hash>>(8*i));
    }
}
static Bytes synthetic(){
    Bytes bytes={'B','S','C','1'};
    put16(bytes,24000);put16(bytes,14);put32(bytes,0);put32(bytes,0);
    for(int group=0;group<7;++group)for(int variant=0;variant<2;++variant){
        put16(bytes,group);put16(bytes,variant);put32(bytes,14400);
        for(int n=0;n<14400;++n)put16(bytes,int(19000*sinf((.081f+.02f*variant+.006f*group)*n)));
    }
    seal(bytes);
    return bytes;
}
static void invalid(const Bytes& bank){
    Sound s;
    assert(!s.bind(nullptr,0)&&!s.bind(bank.data(),Sound::MaxBytes+1));
    for(int k:{0,4,6,8,12,16,18,20,29291}){
        auto damaged=bank;
        damaged[k]^=0xff;
        if(k>=16&&k<24){
            if(k==20)damaged[23]=0x40;
            seal(damaged);
        }
        assert(s.bind(bank.data(),bank.size())&&s.ready());
        assert(!s.bind(damaged.data(),damaged.size())&&!s.ready());
    }
    auto truncated=bank;
    truncated.pop_back();seal(truncated);
    assert(!s.bind(truncated.data(),truncated.size()));
    auto extra=bank;
    extra.push_back(0);seal(extra);
    assert(!s.bind(extra.data(),extra.size()));
    auto duplicate=bank;
    duplicate[16+8+14400*2+2]=0;seal(duplicate);
    assert(!s.bind(duplicate.data(),duplicate.size()));
    std::int16_t dry[]={23000,-14000};
    s.mix(dry,1,false);
    assert(dry[0]==23000&&dry[1]==-14000);
}
static double energy(const PCM& data,int side){
    double result=0;
    for(std::size_t n=side;n<data.size();n+=2)result+=double(data[n])*data[n];
    return result;
}
static int onset(const PCM& data){
    for(std::size_t n=0;n<data.size();++n)if(data[n])return int(n/2);
    return -1;
}
struct SoundTrial {
    Sand::Game game;
    Sand::Spectacle crowd;
    Sound s;
    SoundTrial(const Bytes& bank){
        assert(s.bind(bank.data(),bank.size()));
        game.boutId=crowd.bout=2;
        game.a.p={114,0,0};game.b.p={115,0,0};game.impact=0;
        crowd.frameDt=1.f/60;
    }
    void tick(Space where=Space::Fight,bool paused=false,int level=100){
        s.update(game,crowd,where,paused,level);
    }
    void trigger(Sand::V ear={114,0,2},Sand::V face={1,0,0}){
        s.listen(ear,face);
        tick();
        ++game.hurtRival;
        tick();
        tick();
        assert(s.activity().starts[Sound::Rise]==1&&s.activity().playing==1);
    }
    void send(Sand::Spectacle::Reaction kind,Space where){
        const unsigned seq=++crowd.sequence;
        ++crowd.available;
        auto& e=crowd.events[seq%Sand::Spectacle::History];
        e.serial=seq;e.kind=kind;e.bout=game.boutId;e.point=game.a.p;
        tick(where);
    }
    PCM read(int n,bool mute=false){
        PCM result(2*n);
        s.mix(result.data(),n,mute);
        return result;
    }
};
static void pan(const Bytes& bank){
    SoundTrial right(bank),left(bank),farther(bank);
    right.trigger();left.trigger({114,0,2},{-1,0,0});farther.trigger({0,0,2});
    const auto a=right.read(48000),b=left.read(48000),c=farther.read(48000);
    assert(onset(a)>4800&&onset(a)==onset(b)&&onset(c)>onset(a)+10000);
    assert(energy(a,1)>2*energy(a,0)&&energy(b,0)>2*energy(b,1));
    assert(energy(a,0)+energy(a,1)>energy(c,0)+energy(c,1));
    for(std::size_t i=0;i<a.size();++i)assert(a[i]==b[i^1]);
    SoundTrial orbit(bank);
    orbit.trigger();
    const auto start=orbit.read(18000);
    assert(energy(start,1)>energy(start,0));
    orbit.s.listen({114,0,2},{-1,0,0});
    for(int i=0;i<15;++i){orbit.tick();orbit.s.mix(nullptr,800,false);}
    const auto after=orbit.read(4800);
    assert(energy(after,0)>energy(after,1));
}
static void clocks(const Bytes& bank){
    SoundTrial fixture(bank);
    fixture.trigger();
    auto paused=fixture.s,muted=fixture.s,split=fixture.s,zero=fixture.s;
    PCM temp(44000);
    paused.update(fixture.game,fixture.crowd,Space::Fight,true,100);
    paused.mix(temp.data(),22000,false);
    muted.mix(temp.data(),22000,true);
    zero.update(fixture.game,fixture.crowd,Space::Fight,false,0);
    zero.mix(temp.data(),22000,false);
    assert(onset(temp)==-1);
    paused.update(fixture.game,fixture.crowd,Space::Fight,false,100);
    paused.mix(temp.data(),22000,false);
    const auto normal=fixture.read(22000);
    assert(temp==normal&&onset(normal)>0);
    std::fill(temp.begin(),temp.end(),0);
    for(int i=0;i<22000;i+=100)split.mix(temp.data()+i*2,100,false);
    assert(temp==normal);
    const auto tail=fixture.read(22000);
    std::fill(temp.begin(),temp.end(),0);
    muted.mix(temp.data(),22000,false);
    assert(temp==tail);
    zero.update(fixture.game,fixture.crowd,Space::Fight,false,100);
    std::fill(temp.begin(),temp.end(),0);
    zero.mix(temp.data(),22000,false);
    assert(temp==tail);
}
static void continuous(const Bytes& bank){
    SoundTrial f(bank),g(bank);
    for(auto* test:{&f,&g}){test->s.ambience(true);test->tick();}
    for(int n=0;n<320;++n){
        if(n==175){f.tick(Space::Result);g.tick(Space::Result);}
        auto stereo=f.read(2400);
        auto a=g.read(1793),b=g.read(607);
        a.insert(a.end(),b.begin(),b.end());
        assert(stereo==a);
        if(n>6)assert(energy(stereo,0)>1.e6&&energy(stereo,1)>1.e6);
    }
    f.tick(Space::Result,true);g.tick(Space::Result,true);
    const auto menu=f.read(1536);
    assert(onset(menu)>=0&&menu==g.read(1536));
    const auto low=f.read(22000);
    assert(energy(low,0)>1.e6&&low==g.read(22000));
    f.tick(Space::Result);g.tick(Space::Result);
    assert(f.read(100)==g.read(100));
    assert(onset(f.read(2048,true))==-1);
    g.s.mix(nullptr,2048,false);
    assert(f.read(256)==g.read(256));
    f.tick(Space::Result,false,0);
    assert(onset(f.read(2048))==-1);
    f.tick(Space::Lodge);
    assert(onset(f.read(12000))>=0);
    assert(onset(f.read(4800))==-1);
}
static void transitions(const Bytes& bank){
    SoundTrial f(bank);
    f.trigger();
    const auto index=f.s.activity().variant[Sound::Rise];
    f.s.mix(nullptr,16000,false);
    f.tick(Space::Lodge);
    const auto fade=f.read(4096);
    assert(onset(fade)>=0&&f.s.activity().playing==0);
    for(std::size_t i=2*1800;i<fade.size();++i)assert(fade[i]==0);
    ++f.game.boutId;f.crowd.bout=f.game.boutId;
    f.game.hurtRival=0;
    f.tick();
    ++f.game.hurtRival;
    f.tick();
    assert(f.s.activity().variant[Sound::Rise]!=index);
    f.tick(Space::Gate);
    assert(onset(f.read(48000))==-1);
    f.tick();
    ++f.game.hurtHero;
    f.tick();
    assert(f.s.activity().starts[Sound::Boo]==1&&f.s.activity().starts[Sound::Protest]==1);
    using R=Sand::Spectacle::Reaction;
    f.send(R::Defeat,Space::Result);f.tick(Space::Result);
    assert(f.s.activity().starts[Sound::Boo]==2&&f.s.activity().starts[Sound::Protest]==2);
    f.send(R::Defeat,Space::Result);
    assert(f.s.activity().starts[Sound::Boo]==2);
    f.tick(Space::Title);
    assert(onset(f.read(48000))==-1);
}
static void safety(const Bytes& bank){
    SoundTrial f(bank);
    f.trigger();
    for(int i=0;i<180;++i){
        ++f.game.hurtHero;++f.game.hurtRival;++f.game.roundParries;
        f.tick();
        assert(f.s.activity().playing<=Sound::Slots);
        std::int16_t pcm[1600]{};
        for(int j=0;j<1600;j+=2){pcm[j]=32767;pcm[j+1]=-32768;}
        f.s.mix(pcm,800,false);
        for(int j=0;j<1600;j+=2)assert(pcm[j]>19000&&pcm[j+1]<-19000);
    }
    assert(f.s.activity().starts[Sound::Rise]<=5&&f.s.activity().starts[Sound::Clap]<=5);
    f.send(Sand::Spectacle::Reaction::Victory,Space::Result);
    assert(f.s.activity().playing<=Sound::Slots&&f.s.activity().starts[Sound::Jubilation]==1);
}

// Re-run the development fixture's actual controls, over the existing stereo
// capture if provided. The default third-person views are approximated. The
// seat, stone and close-combat shots follow the recorded StandView positions.
struct Replay {
    Sand::Game Duel;
    Sand::Spectacle Spectators;
    int CheckFrame=0;
    bool Title=true;
    float Intro=0,Entrance=0,FrameStep=0;
    struct {bool Fresh=false;} Director;
#define BBAEBIUS_STAND_CHECK_NATIVE
#include "../Source/BBAEBIUS/StandCheck.inl"
#undef BBAEBIUS_STAND_CHECK_NATIVE

    void camera(Sound& sound)const{
        using namespace Sand;
        const int n=CheckFrame;
        const auto out=StandOut(),side=out.right();
        auto eye=Duel.a.p-Duel.forward()*3.4f+Up*1.7f;
        auto aim=Duel.b.p+Up*1.4f;
        if(n>=484&&n<686){
            eye=out*115.3f-side*3.4f+Up*2.18f;
            aim=out*122.5f+Up*4.42f;
        }else if(n>=686&&n<780){
            eye=out*114-side*8+Up*3.6f;
            aim=out*118+Up*3.14f;
        }else if(((n>=780&&n<910)||(n>=1184&&n<1244))&&Spectators.activeStones){
            const auto& rock=Spectators.stones.shots[0].rock;
            const V base{rock.p.x,rock.p.y,0};
            eye=base-out*.73f-side*1.9f+Up*.53f;
            aim=base+Up*cap(.09f+rock.p.z*.74f,.11f,1.65f);
        }else if(n>=StandBout+32){
            const auto centre=Sand::mix(Duel.a.p,Duel.b.p,.5f);
            eye=centre-out*4.1f-side*.52f+Up*1.22f;
            aim=centre+Up*1.35f;
        }
        sound.listen(eye,aim-eye);
    }
    void render(const Bytes& bank,const char* dryPath=nullptr,const char* outPath=nullptr){
        Sound sound;
        assert(sound.bind(bank.data(),bank.size()));
        std::ifstream input;
        Bytes wav;
        if(dryPath){
            input.open(dryPath,std::ios::binary|std::ios::ate);
            assert(input.good()&&input.tellg()==840000*4);
            input.seekg(0);
            wav={'R','I','F','F'};
            put32(wav,36+840000*4);
            for(char c:std::string("WAVEfmt "))wav.push_back(std::uint8_t(c));
            put32(wav,16);put16(wav,1);put16(wav,2);
            put32(wav,48000);put32(wav,48000*4);put16(wav,4);put16(wav,16);
            for(char c:std::string("data"))wav.push_back(std::uint8_t(c));
            put32(wav,840000*4);
        }
        Sand::V poles[172]{};
        Sand::Mesh arena;
        Sand::battlefield(arena,poles);
        Duel.posts=poles;
        StandFilm=true;
        unsigned cursor=0,peak=0;
        for(int n=1;n<=StandLast;++n){
            const int keys=StandKeys();
            Duel.tick(1.f/60,keys);
            Spectators.step(Duel,1.f/60,Title,true);
            camera(sound);
            const auto where=Duel.phase!=Sand::Fight?Space::Result:Duel.entry.holding()?Space::Gate:Space::Fight;
            sound.update(Duel,Spectators,where,false,100);
            const auto& counts=sound.activity();
            peak=std::max(peak,counts.playing);
            Sand::Spectacle::Event event;
            while(Spectators.next(cursor,event))if(dryPath)
                std::printf("Frame %d, reaction %d, output sample %d%s\n",n,int(event.kind),StandSamples,
                    StandWindow(n)?"":" (cut)");
            if(StandWindow(n)){
                std::int16_t stereo[1600]{};
                if(dryPath){
                    input.read(reinterpret_cast<char*>(stereo),sizeof(stereo));
                    assert(input.good());
                }
                sound.mix(stereo,512,false);
                sound.mix(stereo+1024,288,false);
                if(dryPath){
                    // This cut spans discontinuous simulation intervals.
                    // A tiny edge fade belongs only to the exported edit.
                    for(int i=0;i<800;++i){
                        float gain=1;
                        if(!StandWindow(n-1))gain=Sand::cap(i/384.f);
                        if(!StandWindow(n+1))gain=Sand::cap((799-i)/384.f);
                        put16(wav,int(stereo[2*i]*gain));put16(wav,int(stereo[2*i+1]*gain));
                    }
                }
                StandSamples+=800;
            }else sound.mix(nullptr,800,false);
        }
        assert(StandSamples==840000&&Duel.roundParries==1&&Duel.hits==4&&Duel.phase==Sand::Reward);
        const auto& counts=sound.activity().starts;
        for(unsigned i=0;i<Sound::Kinds;++i)assert(counts[i]>0);
        assert(counts[Sound::Jubilation]==2&&counts[Sound::Boo]>=3&&peak<=Sound::Slots);
        std::printf("BSC1 replay frames=%d peak voices=%u starts",StandSamples,peak);
        for(unsigned n:counts)std::printf(" %u",n);
        std::puts("");
        if(outPath){
            assert(wav.size()==44+840000*4);
            std::ofstream output(outPath,std::ios::binary);
            output.write(reinterpret_cast<const char*>(wav.data()),std::streamsize(wav.size()));
            assert(output.good());
        }
    }
};
int main(int argc,char** argv){
    const auto bank=synthetic();
    invalid(bank);
    pan(bank);
    clocks(bank);
    transitions(bank);
    continuous(bank);
    safety(bank);
    Replay{}.render(bank);
    if(argc==4||argc==2){
        std::ifstream source(argv[1],std::ios::binary);
        const Bytes real{std::istreambuf_iterator<char>(source),{}};
        continuous(real);
        if(argc==4)Replay{}.render(real,argv[2],argv[3]);
    }else assert(argc==1);
}
