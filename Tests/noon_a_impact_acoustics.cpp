#include "../Source/BBAEBIUS/ImpactAcoustics.h"
#include "../Source/BBAEBIUS/SceneVoices.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <memory>
#include <vector>

using namespace Sand;
using PCM=std::vector<int16_t>;
using Bank=std::vector<unsigned char>;
using R=ImpactRoute;
using S=R::Surface;
constexpr int rate=ArenaMix::Rate;
static Bank bank;
static auto channel(){
    auto m=std::make_unique<ArenaMix>();
    assert(m->load(bank.data(),int(bank.size())));
    m->bed.scene(true,-1);m->bed.channels(0,100);
    return m;
}
static PCM render(ArenaMix& m,int samples,bool mute=false){
    PCM result(2*samples);
    m.render(result.data(),samples,0,false,Fight,false,mute);
    return result;
}
static double rms(const PCM& pcm,int begin,int end,int ear=-1){
    double power=0;int n=0;
    for(int i=2*begin;i<2*end;++i)if(ear<0||(i%2)==ear){
        power+=double(pcm[i])*pcm[i];++n;
    }
    return sqrt(power/n);
}
static int maxSample(const PCM& pcm){
    int peak=0;
    for(auto s:pcm)peak=std::max(peak,std::abs(int(s)));
    return peak;
}
static R::Pulse cue(S source,bool heavy=false){
    R::Pulse e;
    e.surface=source;e.force=heavy?.99f:.69f;e.heavy=heavy;
    e.guarded=source==S::Wood||source==S::Metal;
    e.gear.ring=source==S::Metal?.86f:.13f;e.gear.crack=.64f;
    e.action=heavy?Smash:Slash;
    e.point={1.2f,.70f,1.2f};
    return e;
}
static void timing(){
    const auto reference=channel();
    render(*reference,4800);
    auto quiet=render(*reference,rate/2);
    for(auto surface:{S::Air,S::Wood,S::Metal,S::Armor,S::Flesh}){
        auto m=channel();render(*m,4800);
        R::Batch b;b.add(cue(surface));
        ImpactAcoustics effects;
        effects.post(*m,b,{0,0,1.2f},{0,1,0},false);
        assert(effects.stats.submitted==1&&effects.stats.split==2);
        const auto& left=m->voices[0];const auto& right=m->voices[1];
        assert(right.id==left.id&&right.delay<left.delay&&left.delay-right.delay<26);
        assert(left.ampR==0&&right.ampL==0&&right.ampR>left.ampL);
        const int arrival=right.delay;
        const auto signal=render(*m,rate/2);
        PCM diff(signal.size());
        for(unsigned i=0;i<signal.size();++i)diff[i]=signal[i]-quiet[i];
        assert(!rms(diff,0,arrival));
        const double first=rms(diff,arrival,arrival+576),tail=rms(diff,arrival+9600,arrival+14400);
        const double near=rms(diff,arrival,arrival+2400,1),far=rms(diff,arrival,arrival+2400,0);
        std::printf("material %d first 12ms %.1f echo %.1f R/L %.2f peak %d\n",
            int(surface),first,tail,near/far,maxSample(signal));
        assert(near>far*1.22&&far>40&&tail>.3&&maxSample(signal)<30000);
        if(surface!=S::Air)assert(first>900);
        const auto muted=render(*m,rate/4,true);
        assert(rms(muted,rate/5,rate/4)<=1);
    }
}
static void ownership(){
    auto m=channel();
    Game g;g.restart();g.a.p={};g.b.p={1.6f,-.7f,0};
    ImpactAcoustics effects;
    const auto head=g.a.p+Up*1.6f;
    effects.trigger(*m,g,false,false,false);
    g.a.block=g.b.block=true;
    g.a.receive(Thrust,Chest,1,.56f,true);
    g.b.receive(Slash,Arm,1,.72f,true);
    g.swishes=g.contacts=g.blocks=3;g.sounds=Whoosh|Clash;
    const unsigned before=m->issued;
    effects.trigger(*m,g,false,true,false);
    assert(m->issued==before);
    effects.trigger(*m,g,false,false,false);
    assert(effects.stats.submitted==2&&effects.stats.layers>=6&&g.contacts==3);
    const unsigned issued=m->issued;
    effects.trigger(*m,g,false,false,false);
    assert(!effects.stats.submitted&&issued==m->issued);
    g.clearAudioEvents();
    g.b.note(Chest,Slash,false,false,.78f);
    g.contacts=2;g.sounds=Hit|Gasp;
    effects.trigger(*m,g,false,false,false);
    assert(!m->breathing[1]);
    for(const auto& v:m->voices)assert(v.id<28||v.id>30);
    const int peak=maxSample(render(*m,rate/2));
    assert(peak>900&&peak<30000);
    effects.trigger(*m,g,true,false,true);
    assert(!effects.route.live);
    auto full=channel();
    for(int i=0;i<22;++i)full->play(28,1,.09f,.1f,1,0,.7f,0);
    R::Batch heavy;
    for(int i=0;i<8;++i)heavy.add(cue(S::Metal));
    effects.stats={};effects.post(*full,heavy,head,{0,1,0},false);
    assert(effects.stats.dropped>0&&effects.freeChannels(*full)>=effects.Reserve);
    for(int i=0;i<22;++i)assert(full->voices[i].id==28&&full->voices[i].mouth==0);
    auto missing=std::make_unique<ArenaMix>();
    missing->bed.scene(false,-1);
    effects.trigger(*missing,g,false,false,false);
    assert(!missing->ready&&!effects.route.live&&missing->bed.thud>0);
}
static void dialogue(){
    // Synthetic BVO1 reference only. No recorded dialogue is bundled here.
    Bank blob={'B','V','O','1',128,187,0,0,1,0,0,0,0,0,0,0};
    blob.resize(38);
    auto put=[&](int i,int x){for(int j=0;j<4;++j)blob[i+j]=(x>>(8*j))&255;};
    put(12,9600);put(16,1);put(20,60);put(28,9600);put(32,12);
    for(char c:std::string_view("combat.parry"))blob.push_back(c);
    for(int i=0;i<9600;++i){
        const int value=int(5400*sinf(Tau*i/150.f));
        blob.push_back(value&255);blob.push_back((value>>8)&255);
    }
    auto m=channel();
    auto dialogue=std::make_unique<SceneVoices>();
    assert(dialogue->voices.load(blob.data(),blob.size()));
    Game g;g.restart();g.deflections=1;
    dialogue->begin(g,SceneVoices::Space::Fight,false,false,0,100);
    dialogue->contact(g);
    assert(dialogue->voices.active());
    ImpactAcoustics effects;
    R::Batch b;b.add(cue(S::Metal));b.add(cue(S::Armor));
    effects.post(*m,b,{},V{0,1,0},dialogue->voices.active());
    auto pcm=render(*m,4800);const auto original=pcm;
    dialogue->mix(pcm.data(),4800,false);
    assert(dialogue->voices.active()&&dialogue->voices.caption().remaining>.099f);
    assert(dialogue->voices.caption().remaining<.101f&&pcm!=original&&maxSample(pcm)<32000);
    dialogue->mix(nullptr,4800,false);
    assert(!dialogue->voices.active());
}
static void audition(const char* path){
    auto m=channel();
    ImpactAcoustics effects;
    std::ofstream out;
    if(path){out.open(path,std::ios::binary);assert(out);}
    PCM previous;
    int peak=0;
    for(int n=0;n<14;++n){
        const S type[]={S::Air,S::Wood,S::Metal,S::Armor,S::Flesh,S::Flesh,S::Wood,S::Metal};
        auto e=cue(n<8?type[n]:S::Flesh,n==5||n==6||n==7);
        e.gear.shieldBroke=n==6;e.gear.weaponBroke=n==7;
        e.point.y=n%2?.72f:-.72f;
        R::Batch b;b.add(e);
        effects.post(*m,b,{0,0,1.2f},{0,1,0},false);
        auto pcm=render(*m,n<8?38400:24000);
        peak=std::max(peak,maxSample(pcm));
        assert(pcm!=previous&&maxSample(pcm)>1500);
        previous=pcm;
        if(path)out.write(reinterpret_cast<const char*>(pcm.data()),2*pcm.size());
    }
    assert(peak<30000);
    std::printf("14 CC0 impulses, peak %d, mixer 48 kHz stereo\n",peak);
}
int main(int argc,char** argv){
    std::ifstream src(argc>1?argv[1]:"Source/Studio/Foley/Close.fol",std::ios::binary);
    assert(src);
    bank.assign(std::istreambuf_iterator<char>(src),{});
    timing();ownership();dialogue();audition(argc>2?argv[2]:nullptr);
}
