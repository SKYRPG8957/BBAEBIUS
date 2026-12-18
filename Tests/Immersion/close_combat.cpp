#include <initializer_list>
#include "CloseFoley.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <vector>
using namespace Sand;

static Game field(){
    Game g;
    g.field=g.playerView=true;g.round();
    g.focused=false;g.yaw=0;
    g.a.face={1,0};g.b.face={-1,0};
    g.a.p={0,0};g.b.p={3,0};g.think=100;
    return g;
}

void run(float dt){
    Game g=field();
    Fighter exhausted=g.a;
    float first=0,firstWind=0;
    for(int i=0;i<10;++i){
        exhausted.start(Slash,.08f,false);
        if(i==0){first=exhausted.breath;firstWind=exhausted.wind;}
        exhausted.swing=0;exhausted.decay(.08f);
    }
    assert(first<100&&exhausted.breath>0&&exhausted.breath<first);
    assert(exhausted.hp==100&&exhausted.fatigueAtRelease>.9f&&exhausted.wind>firstWind);
    for(int i=0;i<6/dt;i++)exhausted.decay(dt);
    assert(exhausted.breath>99);
    g.a.start(Slash,.02f,false);
    g.tick(dt,0);
    assert(g.swishes==1&&!g.contacts);
    for(int i=0;i<int(.3f/dt);++i){g.tick(dt,0);assert(g.swishes==0);}
    g=field();
    g.b.face={1,0};
    g.tick(dt,0);
    assert(g.b.face.x>.98f);
    g.b.start(Slash,.3f,true);g.b.swing=.485f;
    V saved=g.b.face;
    g.tick(dt,0);
    assert((g.b.face-saved).len()<.0001f);
    g=field();
    g.tick(dt,Light);
    assert(g.a.held);
    g.tick(dt,Light|Guard);
    assert(!g.a.held&&g.a.block&&g.a.parry>0&&!g.a.swing);
    g.tick(dt,0);
    assert(!g.a.swing);
    g=field();
    g.a.start(Slash,0,false);
    g.a.swing=.09f;
    g.tick(dt,Left|Dodge);
    assert(g.evadeBuffer>0&&!g.a.dodge);
    while(g.a.swing)g.tick(dt,Right);
    g.tick(dt,Right);
    assert(g.a.dodge>0&&g.a.dashDir.y<-.99f);
    assert(!g.evadeBuffer);
    g=field();
    g.a.start(Slash,0,false);g.a.swing=.09f;
    g.tick(dt,Left|Dodge);
    g.a.stun=.16f;
    for(int i=0;i<int(.3f/dt);++i)g.tick(dt,0);
    assert(!g.a.dodge&&!g.evadeBuffer);
    g=field();
    g.tick(dt,Forward);
    assert(g.a.speed>0);
    for(int i=0;i<int(.38f/dt);i++)g.tick(dt,Forward);
    float begin=g.a.p.x;
    for(int i=0;i<int(.24f/dt);i++)g.tick(dt,0);
    assert(g.a.speed<.01f);
    std::printf("%.0f Hz release travel %.3fm\n",1/dt,g.a.p.x-begin);
}
int main(int argc,char** argv){
    assert(argc==2);
    for(float hz:{30.f,60.f,120.f})run(1/hz);
    std::ifstream f(argv[1],std::ios::binary);
    std::vector<uint8_t> bytes(std::istreambuf_iterator<char>(f),{});
    assert(bytes.size()==1331202);
    for(float side:{-1.f,1.f}){
        CloseFoley mixer;
        assert(!mixer.load(bytes.data(),int(bytes.size())-1));
        assert(mixer.load(bytes.data(),int(bytes.size())));
        Game g=field();
        g.b.p={0,side*2};
        g.steps=2;g.b.speed=5;
        mixer.trigger(g,false,false,false);
        assert(mixer.issued==2);
        int16_t pcm[1600];double l=0,r=0;int peak=0;
        for(int i=0;i<20;i++){
            mixer.render(pcm,800,0,false,Fight,false,false);
            for(int j=0;j<1600;j+=2){
                l+=sq(float(pcm[j]));r+=sq(float(pcm[j+1]));
                peak=std::max(peak,std::max(abs(int(pcm[j])),abs(int(pcm[j+1]))));
            }
        }
        assert(peak>1000&&peak<32000);
        assert(side<0?l>r*3:r>l*3);
        std::printf("side %.0f left/right %.3f peak %d\n",side,l/r,peak);
    }
}
