#include "../Source/BBAEBIUS/ImpactFlow.h"
#include <cassert>
#include <cstdio>
using namespace Sand;
int main(){
    ImpactFlow::Filament stream;
    Mesh m;
    V from={1.1f,.3f,1.3f};
    for(int i=0;i<7;++i)stream.add(from,{2.f,-.5f,.7f},i*.018f,.011f,0);
    stream.draw(m,from,.117f);
    assert(m.size>=6*7*6 && m.size%3==0);
    for(int i=0;i<m.size;i+=3){
        auto& a=m.data[i];auto& b=m.data[i+1];auto& c=m.data[i+2];
        const V n=cross(b.p-a.p,c.p-a.p);
        assert(n.len()>1e-10f&&dot(n,a.n+b.n+c.n)>0);
        assert(a.p.z>1.23f&&a.p.z<1.44f);
    }
    const int count=m.size;
    stream.draw(m,from,.4f);
    stream.draw(m,from+V{1.2f,0,0},.117f);
    stream.draw(m,from-Up*1.3f,.117f);
    assert(m.size==count);
    ImpactFlow::Filament back, forward;
    back.add(from,{-2,0,0},.01f,.011f,0);
    for(auto* s:{&back,&forward})s->add(from,{2,0,0},.028f,.011f,0);
    back.draw(m,from,.044f);
    int n=m.size-count;
    forward.draw(m,from,.044f);
    assert(n>0&&m.size-count==n*2);
    m.size=count;
    ImpactFlow::Filament dry;
    dry.add(from,{2,0,0},0,.003f,0);
    dry.draw(m,from,.02f);
    assert(m.size==count);
    // Pooled samples, no link from a new burst to a disconnected predecessor.
    for(int i=0;i<32;i++)dry.add(from,{1,1,1},i*.11f,.011f,0);
    dry.draw(m,from,3.425f);
    assert(m.size-count>0&&m.size-count<=7*12);
    std::printf("Filament: %d verts, no stale, dried, teleport or through-floor bridge\n",count);
}
