#include "../Source/BBAEBIUS/Terraces.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

using namespace Sand;
int main(){
    for(int fps:{30,60,120}){
        const float dt=1.f/fps;
        Game g{};g.field=true;g.round();
        g.a.p={112,-1,0};g.b.p={111,-1,0};
        Spectacle s;
        auto advance=[&](){
            g.roundTime+=dt;s.step(g,dt,false);
            g.sounds=0;
        };
        advance();
        assert(Spectacle::sector(g.a.p)==21);
        g.sounds=Hit;g.impact=.6f;
        for(int i=0;i<fps/3;++i)advance();
        assert(s.cheer>0&&s.wave.at(0,0).level[CrowdWave::Cheer]>0);
        assert(!s.thrown&&s.wave.at(11,0).level[CrowdWave::Cheer]==0);
        assert(s.wave.at(21,0).level[CrowdWave::Rise]>0);
        g.phase=Reward;
        for(int i=0;i<fps*4;++i)advance();
        assert(s.thrown>65&&s.thrown<=132);
        const auto n=s.thrown;
        for(auto& f:s.flowers){
            if(!f.c)continue;
            assert(f.start.z>1.6f&&f.start.z<2.3f);
            assert(f.start.len()>122&&f.end.len()<120&&f.end.len()>100);
            assert((f.end-f.start).len()<=17);
        }
        for(int i=0;i<fps*2;++i)advance();
        assert(n==s.thrown&&!s.cheer&&!s.boo);
        g.round();
        s.step(g,dt,false);
        assert(!s.cheer&&!s.boo&&s.flowers[0].t>6);
        g.climate.flash(g.a,g.b,{115,0,0});
        for(int i=0;i<fps/4;++i)advance();
        assert(s.wave.at(0,0).level[CrowdWave::Rise]>.7f);
        s.step(g,dt,true);
        assert(!s.wave.at(0,0).level[CrowdWave::Rise]);
        std::printf("%d Hz event routing, wrap, single victory wave, %d podium throws and reset OK\n",fps,n);
    }
}
