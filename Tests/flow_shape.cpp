#include "../Source/BBAEBIUS/ImpactFlow.h"
#include <cassert>
#include <cstdio>
#include <algorithm>
using namespace Sand;
int main(){
    Mesh m;
    for(V speed:{V{0,0,-3},V{0,1,0},V{9,0,1},V{1,.1f,4},V{0,0,0}}){
        for(int frame=0;frame<=90;++frame){
            ImpactFlow::Arc a;
            a.origin=Up*1.4f;
            a.speed=speed;a.age=frame/120.f;
            a.width=.009f;a.tail=.08f;a.tint=0x930a19;
            m.size=0;ImpactFlow::bead(m,a);
            assert(m.size==108);
            float extent=0;
            for(int i=0;i<m.size;++i){
                auto& vert=m.data[i];
                assert(std::isfinite(vert.n.len())&&fabsf(vert.n.len()-1)<.001f);
                extent=fmaxf(extent,(vert.p-a.point(a.age)).len());
                if(i%3==0){
                    V n=cross(m.data[i+1].p-vert.p,m.data[i+2].p-vert.p);
                    assert(n.len()>1e-9f);
                    assert(dot(n,vert.n+m.data[i+1].n+m.data[i+2].n)>0);
                }
            }
            assert(extent<a.width*11.5f);
        }
    }
    puts("Impact flow shape PASS: finite, outward round ends, bounded tails");
}
