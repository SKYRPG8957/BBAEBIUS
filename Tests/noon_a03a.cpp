#include "../Source/BBAEBIUS/ArenaAudio.h"
#include <cassert>
#include <cmath>
#include <cstdio>
using namespace Sand;

static double energy(int score,int fx,bool title) {
    ArenaAudio a;
    a.scene(true,-1);
    a.channels(score,fx);
    int16_t data[24000];
    // Score keeps its place and plays a quieter bed under the menu.
    a.render(data,20000,0,false,Fight,true,false);
    const int advanced=score?20000:0;
    assert(a.clock==advanced);
    if(!title)a.signal();
    a.render(data,24000,.4f,title,Fight,false,false);
    assert(a.clock==advanced+24000);
    if(!title)assert(a.hornSamples>0);
    double total=0;
    for(int i=2000;i<24000;++i)total+=double(data[i])*double(data[i]);
    return std::sqrt(total/22000);
}
int main(){
    const double silent=energy(0,0,true),silentHorn=energy(0,0,false);
    const double theme=energy(100,0,true),horn=energy(0,100,false);
    assert(silent<1&&silentHorn<1&&theme>50&&horn>50);
    assert(energy(20,0,true)<theme*.6&&energy(0,20,false)<horn*.6);
    ArenaAudio a;
    a.channels(120,-4);
    assert(a.music==1&&a.effects==0);
    int16_t s=0;
    a.render(&s,1,0,false,Fight,false,false);
    assert(a.fxLevel>.98f&&a.fxLevel<1.f);
    std::printf("A03A RMS theme %.2f horn %.2f both off %.3f %.3f\n",theme,horn,silent,silentHorn);
}
