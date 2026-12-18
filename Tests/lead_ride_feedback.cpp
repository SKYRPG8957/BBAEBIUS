#include "../Source/BBAEBIUS/ArenaAudio.h"
#include "../Source/BBAEBIUS/HorsePresentation.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

using namespace Sand;

int main(){
    for(int hz:{30,60,120}){
        const float dt=1.f/hz;
        Game g;
        g.level=4;g.field=true;g.climate.forced=Climate::Storm;g.round();
        g.a.p={};g.a.face={1,0};g.horseYaw=0;
        g.b.p={-4,0};
        g.a.speed=5;
        ArenaAudio bed;
        HorsePresentation rig;
        assert(g.audibleHorse()==g.a.speed);
        assert(g.mountHit(g.a,{0,1},false,Net)&&g.mount.snare>0&&!g.a.root);
        assert(g.mountHit(g.a,{0,1},false,Thrust)&&g.mount.hits==2&&g.a.hp==100);
        assert(g.mountHit(g.a,{0,1},false,Thrust)&&g.mount.fled&&!g.a.mounted);
        float peak=0,peakTail=0;
        bool dimmed=false;
        for(int i=0;i<4*hz;++i){
            g.advanceHorse(dt);
            rig.advance(g.climate,dir(g.horseYaw),g.horseSpeed(),dt);
            bed.atmosphere(0,0,g.climate.rain,0,g.audibleHorse());
            assert(bed.pace>=0&&bed.pace<=g.horseSpeed());
            if(bed.pace>0&&bed.pace<g.horseSpeed()-.1f)dimmed=true;
            peak=fmaxf(peak,bed.pace);
            peakTail=fmaxf(peakTail,rig.weather.state().tail.trail);
        }
        assert(!bed.pace&&peak>10&&dimmed&&g.horseSpeed()>10);
        assert(rig.weather.state().tail.wet>0&&peakTail>.1f);
        std::printf("Horse feedback %d Hz peak pace %.2f, tail %.2f, distant pace %.2f\n",hz,peak,peakTail,bed.pace);
    }
}
