#include "../Source/BBAEBIUS/BattleScore.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
#include <vector>
#include <limits>

namespace {
using Score=Sand::BattleScore;
using Scene=Score::Scene;
using Input=Score::Input;
using Audio=std::vector<std::int16_t>;
constexpr int rate=Score::Rate;
Audio read(const std::string& path){
    std::ifstream file(path,std::ios::binary|std::ios::ate);
    assert(file&&file.tellg()>0&&file.tellg()%2==0);
    Audio pcm(std::size_t(file.tellg())/2);
    file.seekg(0);
    file.read(reinterpret_cast<char*>(pcm.data()),std::streamsize(pcm.size()*2));
    assert(file);return pcm;
}
void word(std::ofstream& file,int n,int bytes=4){
    while(bytes--){file.put(char(n&255));n>>=8;}
}
void wave(const std::string& path,const Audio& pcm){
    std::ofstream f(path,std::ios::binary);
    assert(f);
    const int bytes=int(2*pcm.size());
    f<<"RIFF";word(f,36+bytes);f<<"WAVEfmt ";word(f,16);
    word(f,1,2);word(f,2,2);word(f,rate);word(f,rate*4);
    word(f,4,2);word(f,16,2);f<<"data";word(f,bytes);
    for(auto x:pcm)word(f,std::uint16_t(x),2);
    assert(f);
}
// Optional offline packing only. Original recordings and the local
// bank never belong in source control. Input files are 48k mono s16le.
void pack(const std::string& folder,const std::string& path){
    constexpr int trimMs[Score::Tracks]={770,230,470,280,160,30,20,50,130,
        0,0,0,0,0,930,760,260,0,60,16,0,14,92};
    Audio bank{0x4242,0x3153,Score::Tracks,rate/1000};
    for(int i=0;i<Score::Tracks;++i){
        auto raw=read(folder+"/"+std::to_string(i)+".s16");
        int n=Score::trackFrames(i);
        const int start=trimMs[i]*48;
        assert(int(raw.size())>=start+n);
        int peak=0;
        double sum=0;
        for(int k=0;k<n;++k){
            const double x=raw[start+k];
            peak=std::max(peak,int(std::abs(x)));
            if(k<rate)sum+=x*x;
        }
        assert(peak>0&&sum>0);
        double target=i>=20?3350:i>=9&&i<=13?4600:5800;
        double gain=std::min(28800./peak,target/std::sqrt(sum/rate));
        for(int k=0;k<n;++k)bank.push_back(std::int16_t(std::lround(raw[start+k]*gain)));
    }
    assert(bank.size()==Score::BankWords);
    std::ofstream f(path,std::ios::binary);
    for(auto x:bank)word(f,std::uint16_t(x),2);
    assert(f);
}

void add(Score& s,Audio& pcm,int frames,Input input,int block=512){
    assert(block>0&&frames>=0);
    auto first=pcm.size();
    pcm.resize(first+2*frames);
    for(int i=0;i<frames;i+=block)
        s.render(pcm.data()+first+2*i,std::min(block,frames-i),input);
    assert(s.dropped==0);
}
double rms(const Audio& p,int from=0,int n=-1){
    n=n<0?int(p.size())/2-from:n;
    assert(n>0&&from>=0&&2*(from+n)<=int(p.size()));
    double total=0;
    for(int k=2*from;k<2*(from+n);++k)total+=double(p[k])*p[k];
    return std::sqrt(total/(2*n))/32768.;
}
void inspect(const Audio& p,const char* name){
    int peak=0,delta=0;
    double width=0;
    for(std::size_t i=0;i<p.size();++i){
        peak=std::max(peak,std::abs(int(p[i])));
        if(i>=2)delta=std::max(delta,std::abs(p[i]-p[i-2]));
        if(i%2)width+=std::abs(p[i]-p[i-1]);
    }
    const double level=rms(p);
    std::printf("%s %.2f s, peak %.2f dBFS, RMS %.2f dBFS, max step %d\n",name,
        double(p.size())/(rate*2),20*std::log10(peak/32768.),20*std::log10(level),delta);
    std::fflush(stdout);
    assert(peak<17500&&peak>1200&&level>.006&&level<.085&&delta<8500&&width>p.size());
}
void verify(Score s){
    const Input duel{Scene::Duel,2,0},boss{Scene::Boss,2,.7f};
    s.reset(17);
    assert(Score::length(0)==105000&&Score::length(1)==75000);
    Audio start,next;
    add(s,start,42000,duel,37);
    const auto cursor=s.cursor;
    auto paused=boss;paused.paused=true;
    Audio quiet;add(s,quiet,11017,paused);
    assert(s.cursor==cursor&&s.active==Scene::Duel&&rms(quiet)==0);
    add(s,start,Score::length(0)-cursor,boss);
    assert(s.bar==1&&s.active==Scene::Duel&&s.lead==0);
    add(s,next,22100,boss,1);
    assert(s.active==Scene::Boss&&s.lead==1&&s.pressure==2);
    s.reset(17);
    Audio first;add(s,first,Score::length(0),duel,4096);
    assert(first==start);
    auto mute=boss;mute.muted=true;
    Audio zero;add(s,zero,3000,mute,1024);assert(rms(zero)==0);
    Audio tail;add(s,tail,19100,boss,325);
    assert(std::equal(tail.begin(),tail.end(),next.begin()+6000));
    auto far=duel;far.distance=12;far.advantage=-.87f;
    Audio tmp;add(s,tmp,Score::length(1)-22100,far);
    assert(s.pressure==2&&s.lead==1);
    add(s,tmp,1,far);assert(s.pressure==0&&s.lead==-1);
    for(Scene outcome:{Scene::Victory,Scene::Defeat,Scene::Memory}){
        s.reset(19);Audio p;
        add(s,p,rate+451,boss);
        const int begin=int(p.size())/2;
        add(s,p,6*rate,{outcome});
        assert(rms(p,begin,rate/4)>.0005&&rms(p,begin+4*rate)==0&&s.finished);
        if(outcome==Scene::Memory)assert(rms(p,begin+rate/2)==0);
        add(s,p,12,{outcome});
        assert(s.finished);
    }
    for(Scene stop:{Scene::Silent,Scene::Ending}){
        s.reset(13);Audio p;add(s,p,rate,duel);
        Audio silent;add(s,silent,rate,{stop});assert(rms(silent)==0);
        Audio replay;add(s,replay,rate,duel,2037);assert(p==replay);
    }
    s.reset(9);
    std::int16_t guard[]={123,174,174,-123};
    s.render(nullptr,19,duel);s.render(guard,0,duel);s.render(guard,-1,boss);
    assert(!s.cursor&&guard[0]==123&&guard[3]==-123);
    s.render(guard+1,1,{Scene::Boss,std::numeric_limits<float>::infinity(),
        std::numeric_limits<float>::quiet_NaN()});
    assert(guard[0]==123&&guard[3]==-123&&s.cursor==1);
    for(int t:{1,7500,13024,48001,64917,95037,162401,421991}){
        Audio a,b;
        s.reset(17);add(s,a,t,boss,113);
        Score other=s;
        add(s,a,1,boss);
        add(other,b,1,{Scene::Defeat});
        assert(b[0]==a[2*t]&&b[1]==a[2*t+1]);
    }
    // Validate the written score itself. Microtiming alone should not
    // disguise two identical pairs of bars.
    for(int i=0;i<32;++i)for(int j=0;j<i;j++){
        auto a=Score::book[i],b=Score::book[j];
        assert(a.bass!=b.bass||a.a!=b.a||a.b!=b.b||a.c!=b.c||a.d!=b.d||
               a.e!=b.e||a.f!=b.f||a.g!=b.g||Score::contour[i]!=Score::contour[j]);
    }
    s.reset(9);
    Audio sample;
    for(int i=0;i<32;++i)add(s,sample,Score::length(i),{i%3==1?Scene::Boss:Scene::Duel,
        i%4==2?10.f:2.f,float(i%3-1)},617);
    inspect(sample,"Crossings");
    assert(s.peakVoices<Score::Limit);
}
void listen(Score s,const std::string& folder){
    const char* names[]={"Duel-Victory","Boss-Defeat","Endless"};
    for(int i=0;i<3;++i){
        s.reset(21);
        Audio p;
        if(i==0){
            add(s,p,360000,{Scene::Duel,10,0});
            add(s,p,360000,{Scene::Duel,6,-.6f});
            add(s,p,540000,{Scene::Duel,2,.7f});
            add(s,p,rate*5,{Scene::Victory});
            assert(rms(p,0,300000)<rms(p,780000,450000));
        }else if(i==1){
            add(s,p,540000,{Scene::Boss,6,.1f});
            add(s,p,540000,{Scene::Boss,2,-.65f});
            add(s,p,rate*3,{Scene::Defeat});
            add(s,p,rate,{Scene::Memory});
            add(s,p,rate,{Scene::Ending});
            assert(rms(p,0,rate*5)>rms(p,1080000,3*rate));
            assert(rms(p,int(p.size())/2-rate)==0);
        }else{
            add(s,p,120*rate,{Scene::Endless,2,.05f});
            // No identical 7+5 pairs, even at fixed distance and advantage.
            constexpr int cycle=2*12*Score::Eighth;
            for(int j=0;j<32;++j)for(int k=0;k<j;++k)
                assert(!std::equal(p.begin()+cycle*j,p.begin()+cycle*(j+1),p.begin()+cycle*k));
            assert(s.bar==64&&s.cursor==0);
        }
        inspect(p,names[i]);
        if(!folder.empty())wave(folder+"/"+names[i]+".wav",p);
    }
}
}
int main(int argc,char** argv){
    if(argc==4&&std::string(argv[1])=="--pack"){
        pack(argv[2],argv[3]);
        return 0;
    }
    Score s;
    assert(!s.bind(nullptr,0));
    Audio shortBank{0x4242,0x3153,23,48};
    assert(!s.bind(shortBank.data(),shortBank.size()));
    Audio bank;
    if(argc==4&&std::string(argv[1])=="--render"){
        bank=read(argv[3]);
        assert(s.bind(bank.data(),bank.size()));
    }
    verify(s);
    listen(s,argc>=3&&std::string(argv[1])=="--render"?argv[2]:"");
    std::puts("BattleScore: odd meter, rests, section holds, transitions, stereo, cues and restart OK");
}
