#include "../Source/BBAEBIUS/CloseFoley.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <vector>

using namespace Sand;
using Bytes=std::vector<std::uint8_t>;

static void word(Bytes& out,unsigned n){
    for(int k:{0,8,16,24})out.push_back(std::uint8_t(n>>k));
}
static Bytes fixture(bool stereo){
    Bytes result=stereo?Bytes{'B','S','A','2'}:Bytes{'B','F','O','1'};
    auto n=stereo?StandSound::Count:CloseFoley::Count;
    word(result,48000);word(result,n);
    for(int i=0;i<n;++i){
        word(result,1000);
        for(int j=0;j<1000;++j){
            int s=int(16384*sinf(j*.25f));
            result.push_back(s&255);result.push_back((s>>8)&255);
            if(stereo){result.push_back(s&255);result.push_back((s>>8)&255);}
        }
    }
    return result;
}
static Bytes file(const char* path){
    std::ifstream data(path,std::ios::binary);
    assert(data);
    return {std::istreambuf_iterator<char>(data),{}};
}
static void testBank(const Bytes& close,const Bytes& stands){
    CloseFoley fx;
    assert(!fx.stands.load(nullptr,0)&&!fx.load(nullptr,0));
    assert(!fx.load(close.data(),int(close.size())-1));
    assert(!fx.stands.load(stands.data(),int(stands.size())-2));
    assert(fx.load(close.data(),int(close.size())));
    assert(fx.stands.load(stands.data(),int(stands.size())));
    std::array<int16_t,4096> whole{},split{};
    Game game;
    game.a.p={};game.b.p={1,1};game.yaw=0;
    game.cues.feet=1;game.cues.swishes=1;
    game.cues.contact(1,true,true);
    fx.trigger(game,0,.4f,false,false,false,0);
    assert(fx.issued==8);
    auto alternate=fx;
    fx.render(whole.data(),2048,0,false,Fight,false,false);
    int cursor=0;
    for(int n:{1,50,331,219,513,134,800}){
        alternate.render(split.data()+cursor,n,0,false,Fight,false,false);
        cursor+=2*n;
    }
    assert(cursor==4096&&whole==split);
    // Pause must not create new voices. Restart uses the original sample.
    int n=fx.stands.loops[0].at;
    fx.trigger(game,0,0,false,true,false,0);
    fx.render(whole.data(),256,0,false,Fight,true,false);
    assert(fx.issued==8&&fx.stands.loops[0].at==n);
    for(int i=0;i<4;i++)fx.render(whole.data(),2048,0,false,Fight,false,true);
    for(auto v:whole)assert(v==0);
    game.cues={};game.a.mounted=true;game.cues.hooves=9;
    game.climate.flash(game.a,game.b,{0,34.3f});
    fx.trigger(game,0,0,false,false,false,0);
    assert(fx.stands.beats==2&&fx.stands.thunderCount==1);
    assert(std::abs(fx.stands.hits[0].cursor+4800.f)<.1f);
    game.cues={};fx.trigger(game,0,0,false,false,false,0);
    assert(fx.stands.thunderCount==1&&fx.stands.beats==2);
    // A held swing must have exactly one crossing, independent of substeps.
    Game test;
    test.field=true;test.round();test.think=100;test.b.root=90;
    test.a.swing=.395f;test.a.wind=.12f;
    test.tick(.07f,0);
    assert(test.cues.swishes==1);
    test.tick(.02f,0);
    assert(test.cues.swishes==0);
}
static void render(const Bytes& close,const Bytes& stands,const char* output){
    CloseFoley engine;
    assert(engine.load(close.data(),int(close.size())));
    assert(engine.stands.load(stands.data(),int(stands.size())));
    std::ofstream pcm(output,std::ios::binary);
    Game g;
    g.a.p={};g.b.p={2,1};g.yaw=0;
    g.a.speed=3;g.b.speed=2;
    std::array<int16_t,1600> block{};
    double sum=0,side=0;
    int peak=0;
    for(int i=0;i<60*17;++i){
        g.cues={};
        g.a.mounted=i>=720;
        if(i%104==12&&i<640)g.cues.swishes=1;
        if(i%104==19&&i<640)g.cues.contact(0,(i/104)%2==0,i<200);
        if(i<610&&i%22==0)g.cues.feet=1<<((i/22)%2);
        if(i<370&&i%25==8)g.cues.feet|=4<<((i/25)%2);
        if(i==576)g.climate.flash(g.a,g.b,{17,17});
        g.climate.bolt=fmaxf(0,g.climate.bolt-1.f/60);
        g.climate.rain=cap((i-434.f)/126.f)*cap((950.f-i)/149.f);
        if(g.a.mounted){
            g.a.speed=12;
            for(int j=0;j<4;++j)if(i%33==j*6)g.cues.hooves|=1<<j;
        }
        engine.trigger(g,i>=300&&i<463?.73f:0,i>=130&&i<271?.81f:0,false,false,false,0);
        engine.render(block.data(),800,0,false,Fight,false,false);
        pcm.write((char*)block.data(),sizeof(block));
        for(int k=0;k<1600;k+=2){
            sum+=sq(block[k]/32768.f)+sq(block[k+1]/32768.f);
            side+=sq((block[k]-block[k+1])/32768.f);
            peak=std::max(peak,std::max(std::abs(int(block[k])),std::abs(int(block[k+1]))));
        }
    }
    assert(pcm&&sum>10&&side>2&&peak<32000);
    std::printf("17 s stereo, peak %d, RMS %.2f dBFS, side ratio %.3f, voices %u, hooves %u, thunder %u\n",
        peak,10.*std::log10(sum/(48000.*2*17)),side/sum,engine.issued,engine.stands.beats,engine.stands.thunderCount);
}
int main(int argc,char** argv){
    testBank(fixture(false),fixture(true));
    std::puts("Sound bank, odd-length blocks, substeps, pause, mute, hoof and distance checks passed.");
    if(argc==4){
        auto close=file(argv[1]),stands=file(argv[2]);
        testBank(close,stands);
        render(close,stands,argv[3]);
    }
}
