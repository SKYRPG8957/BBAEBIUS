#include "../Source/BBAEBIUS/SplashStrand.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
using namespace Sand;
using S=SplashStrand;
int main(){
    int active=0;
    for(int hz:{30,60,120})for(float base:{0.f,DeckZ})for(int k=0;k<32;++k){
        ImpactFlow flow;
        Mesh m;
        const V origin={1,.3f,base+.355f};
        const V speed=dir(k*.19634954f)*2.4f+Up*.65f;
        assert(flow.drop(1,origin,speed,base,.0077f,.041f));
        assert(flow.drop(1,origin,speed*.83f,base,.0062f,.016f));
        assert(flow.drop(1,origin,speed,base,.0091f,.023f));
        int wide=0,fine=0;
        for(int i=0;i<hz;++i){
            for(int j=0;j<3;++j)flow.advance(flow.arcs[j],1.f/hz,.5f);
            m.size=0;
            const auto n=S::draw(m,flow);
            assert(n<=2&&m.size==n*S::Vertices);
            assert(flow.emitted==3);
            S::Sample path[S::Rings];
            assert(!S::path(flow.arcs[2],path));
            for(int j=0;j<2;++j){
                const auto& a=flow.arcs[j];
                if(!S::path(a,path))continue;
                ++active;
                for(auto& row:path){
                    const float t=dot(row.p-origin,dir(k*.19634954f))/(2.4f*(j?.83f:1.f));
                    assert(t>0&&t<=a.age+.00001f);
                    assert((row.p-a.point(t)).len()<.0001f);
                    assert(row.radius>0&&row.radius<=(j?.0074f:.019f));
                    if(!j&&row.radius>.01f)++wide;
                    if(j&&row.radius>.003f)++fine;
                }
            }
            for(int j=0;j<m.size;++j)assert(m.data[j].p.z>base&&fabsf(m.data[j].n.len()-1)<.001f);
        }
        assert(wide&&fine&&flow.landed==3&&!m.size);
    }
    printf("%d frames of ballistic sheet and spray, no duplicate drips\n",active);
}
