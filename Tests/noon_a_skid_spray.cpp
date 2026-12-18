#include "../Source/BBAEBIUS/SkidSpray.h"
#include <cassert>
#include <cstdio>
#include <limits>
using namespace Sand;
int replay(int hz,int kind,bool stationary=false,bool bridge=false,bool air=false){
    Climate storm{};
    storm.water=kind==1;storm.rain=kind==1;storm.snow=kind==2;storm.ice=kind==3;
    SkidSpray s;
    Mesh mesh;
    const float dt=1.f/hz;
    int peak=0;
    for(int i=0;i<=hz;++i){
        float x=stationary?0:3.18f*i/hz;
        const V root{x,0,0};
        V soles[2]={{x+.5f,.14f,air?.13f:.012f},{x-.2f,-.19f,air?.24f:.037f}};
        float load[2]={.5f,.51f};
        s.begin(1,dt,bridge);
        s.sample(0,root,soles,load,storm,1,4);
        auto count=s.emitted[kind];
        s.sample(0,root,soles,load,storm,1,4);
        assert(count==s.emitted[kind]);
        mesh.size=0;s.append(mesh);
        assert(mesh.size==s.active*12&&mesh.size<=SkidSpray::Capacity*12);
        for(int j=0;j<mesh.size;++j){
            const auto& v=mesh.data[j];
            assert(std::isfinite(v.p.x)&&v.p.z>=0&&v.p.z<.4f&&v.n.len()>.90f);
        }
        if(s.active>peak)peak=s.active;
    }
    const int total=s.emitted[kind];
    for(int i=0;i<4;++i)if(i!=kind)assert(s.emitted[i]==0);
    for(int i=0;i<hz;++i)s.begin(1,dt,false);
    assert(!s.active);
    if(stationary||bridge||air)assert(!total);
    else assert(total>0&&peak>0);
    s.begin(2,dt,false);
    assert(!s.emitted[kind]);
    return total;
}
int main(){
    int baseline[4]{};
    for(int hz:{30,60,120}){
        for(int i=0;i<4;++i){
            const int count=replay(hz,i);
            if(hz==30)baseline[i]=count;
            assert(std::abs(count-baseline[i])<=6);
            std::printf("%d Hz material %d particles %d\n",hz,i,count);
        }
        assert(baseline[1]<baseline[0]);
        replay(hz,0,true);replay(hz,0,false,true);replay(hz,1,false,false,true);
    }
    Climate sky{};SkidSpray s;
    V p[2]={{},{}};
    float w[2]={1,1};
    for(int i=0;i<4;++i){
        s.begin(1,.016f,false);s.sample(0,{i*5.f,0,0},p,w,sky,1,0);
    }
    s.begin(1,std::numeric_limits<float>::infinity(),false);
    assert(s.active==0);
}
