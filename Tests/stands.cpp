#include <initializer_list>
#include "CloseFoley.h"
#include <cassert>
#include <fstream>
#include <cstdio>
#include <vector>
#include <iterator>
using namespace Sand;

std::vector<uint8_t> asset(const char* path){
    std::ifstream f(path,std::ios::binary);
    return {std::istreambuf_iterator<char>(f),{}};
}
int main(int argc,char** argv){
    assert(argc==4);
    const auto close=asset(argv[1]),field=asset(argv[2]);
    CloseFoley mixer;
    assert(mixer.load(close.data(),int(close.size())));
    auto& s=mixer.stands;
    assert(!s.load(field.data(),int(field.size())-1));
    assert(!s.load(nullptr,0));
    assert(s.load(field.data(),int(field.size())));
    Game g;
    g.field=g.playerView=true;g.round();
    g.a.p={};g.b.p={2,0};g.yaw=0;
    std::ofstream out(argv[3],std::ios::binary);
    double lr=0;
    int peak=0;
    for(int frame=0;frame<720;++frame){
        g.hoofBeats=0;
        g.a.mounted=frame>=420;
        g.a.speed=g.a.mounted?12:0;
        if(g.a.mounted&&(frame%30==0||frame%30==6||frame%30==11||frame%30==17))
            g.hoofBeats=1u<<(frame%30==0?2:frame%30==6?3:frame%30==11?0:1);
        g.contacts=g.blocks=g.deflections=0;
        if(frame==140||frame==188){
            g.contacts=g.blocks=1;
            if(frame==188)g.deflections=1;
            g.strikeSpeed[0]=11;
        }
        g.climate.rain=cap(float(frame-268)/83.f);
        g.climate.bolt=frame==350?1:0;g.climate.impact={0,46};
        mixer.world(g,0.f,(frame>=188&&frame<260)?.89f:0.f,false,false);
        mixer.trigger(g,false,false,false);
        int16_t pcm[1600];
        mixer.render(pcm,800,0,false,Fight,false,false);
        for(int i=0;i<1600;i+=2){
            peak=std::max(peak,std::max(abs(int(pcm[i])),abs(int(pcm[i+1]))));
            double d=(pcm[i]-pcm[i+1])/32768.;lr+=d*d;
        }
        out.write(reinterpret_cast<char*>(pcm),sizeof(pcm));
    }
    std::printf("bank %d, thunder %u, hooves %u, peak %d, stereo RMS %.4f\n",int(s.loaded),s.thunderCount,s.beats,peak,sqrt(lr/(720*800)));
    assert(s.thunderCount==1&&s.beats==40&&peak>1200&&peak<32200&&lr>4&&out.good());
    int pausedAt=s.loops[0].at;
    float left=0,right=0;s.mix(left,right,true);
    assert(s.loops[0].at==pausedAt&&left==0&&right==0);
}
