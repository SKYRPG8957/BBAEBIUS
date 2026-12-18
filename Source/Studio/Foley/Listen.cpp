// Isolated mixer audition. No UE assets, gameplay writes or microphone input.
#include "CloseFoley.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <vector>

struct Scene : Sand::Game {
    int steps=0,rightStep=0,swishes=0,contacts=0,blocks=0,deflections=0;
    float strikeSpeed[2]={9,15};
};

int main(int argc,char** argv){
    if(argc!=3){std::fprintf(stderr,"Listen Close.fol Preview.s16\n");return 2;}
    std::ifstream source(argv[1],std::ios::binary);
    std::vector<uint8_t> bytes(std::istreambuf_iterator<char>(source),{});
    Sand::CloseFoley mixer;
    if(bytes.empty()||mixer.load(bytes.data(),int(bytes.size())-1)||
        !mixer.load(bytes.data(),int(bytes.size())))return 3;
    std::ofstream out(argv[2],std::ios::binary|std::ios::trunc);
    if(!out)return 4;
    Scene g;
    g.a.p={-113,0};g.b.p={-112,-3};g.yaw=0;
    g.a.speed=3.1f;g.b.speed=3.4f;
    g.entry.reset(true);
    double L[2]={},R[2]={};
    int peak=0;
    for(int frame=0;frame<540;frame++){
        g.steps=g.swishes=g.contacts=g.blocks=g.deflections=0;
        if(frame<120&&frame%24==0){g.steps=1;g.rightStep^=1;}
        if(frame==120){g.entry.reset(false);g.a.p={0,0};g.b.p={1,-2};}
        if(frame==210)g.b.p={1,2};
        if(frame>=120&&frame<300&&frame%18==0){g.steps=2;g.rightStep^=2;}
        if(frame==302||frame==368)g.swishes=2;
        if(frame==311)g.contacts=g.blocks=1;
        if(frame==377)g.contacts=g.blocks=g.deflections=1;
        if(frame==425)g.swishes=1;
        if(frame==430)g.contacts=2;
        if(frame==442)g.a.breath=23;
        mixer.trigger(g,false,false,false);
        int16_t pcm[1600];
        mixer.render(pcm,800,.17f,false,Sand::Fight,false,false);
        for(int i=0;i<1600;i+=2){
            peak=std::max(peak,std::max(std::abs(int(pcm[i])),std::abs(int(pcm[i+1]))));
            if((frame>=130&&frame<205)||(frame>=222&&frame<295)){
                int k=int(frame>=210);
                L[k]+=double(pcm[i])*pcm[i];R[k]+=double(pcm[i+1])*pcm[i+1];
            }
        }
        out.write(reinterpret_cast<const char*>(pcm),sizeof(pcm));
    }
    out.close();
    std::printf("48k stereo 9s, peak %d, L/R %.3f then %.3f, voices %u\n",
        peak,L[0]/R[0],L[1]/R[1],mixer.issued);
    return !out||L[0]<=R[0]*2||R[1]<=L[1]*2||peak<3000||peak>=31900;
}
