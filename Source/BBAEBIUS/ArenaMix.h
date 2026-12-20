#pragma once
#include "../Studio/Foley/CloseFoley.h"

namespace Sand {
// One persistent stereo mixer per output. The HUD owns the immutable bank.
// Missing or invalid data leaves the original synthesizer fully functional.
struct ArenaMix : CloseFoley {
    static constexpr int Channels=2;
    static constexpr int QueueBytes=Rate*Channels*sizeof(int16_t)*96/1000;
    // Keep reactions close to the picture on a fast machine. Let the buffer
    // grow during slow frames instead of repeatedly starving the crowd bed.
    float reserveSeconds=.074f;
    int targetBytes(float frame,int queued){
        if(!(frame>0&&frame<=.5f))frame=.05f;
        const float goal=cap(.012f+2.35f*frame,.038f,.096f);
        reserveSeconds=fmaxf(goal,reserveSeconds-frame*.024f);
        if(queued<=0)reserveSeconds=.096f;
        return std::min(QueueBytes,int(reserveSeconds*Rate)*Channels*int(sizeof(int16_t)));
    }

    void atmosphere(float boo,float acclaim,float rain,float boom,float gallop){
        bed.atmosphere(boo,acclaim,rain,boom,gallop);
    }
    void trigger(const Game& g,bool title,bool paused,bool transition){
        if(paused)return;
        if(ready)bed.unhandled(g,transition,breathing);
        else bed.portcullis(g.entry,title);
        CloseFoley::trigger(g,title,false,transition);
    }
    // -ArenaReel still consumes 24 kHz mono. Fold and low-pass pairs of
    // frames only in the recorder, leaving the live 48 kHz stereo path intact.
    void renderMono(int16_t* pcm,int count,float roar,bool title,int phase,bool paused,bool mute){
        static_assert(Rate==2*ArenaAudio::Rate,"Reel downsampling ratio");
        int16_t stereo[512*Channels];
        while(count>0){
            int n=count>256?256:count;
            render(stereo,2*n,roar,title,phase,paused,mute);
            for(int i=0;i<n;++i){
                const int16_t* p=stereo+4*i;
                *pcm++=int16_t((int(p[0])+p[1]+p[2]+p[3])/4);
            }
            count-=n;
        }
    }
};
}
