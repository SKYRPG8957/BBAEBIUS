#include "../Source/BBAEBIUS/SplashStrand.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
#include <limits>
using namespace Sand;
using S=SplashStrand;
int main(){
    Mesh m;
    int samples=0;
    for(int hz:{30,60,120})for(float base:{0.f,DeckZ})for(int h=0;h<16;++h){
        ImpactFlow flow;
        const V v=dir(.392699f*h)*2.5f+Up*.7f;
        const V start{-.4f,.1f,base+.34f};
        assert(flow.drop(1,start,v,base,.0075f,.050f,.008f));
        auto& arc=flow.arcs[0];
        assert(!S::draw(m,flow));
        float arrival=arc.land;
        for(int i=0;i<hz;++i){
            const unsigned emitted=flow.emitted;
            m.size=0;
            flow.advance(arc,1.f/hz,.5f);
            const int n=S::draw(m,flow);
            assert(arc.land==arrival&&flow.emitted==emitted&&n<=1&&m.size==n*S::Vertices);
            if(n){
                ++samples;
                S::Sample path[S::Rings];
                assert(S::path(arc,path));
                assert((path[0].p-arc.point(arc.age)).len()<.21f);
                for(int j=0;j<m.size;++j){
                    auto& vert=m.data[j];
                    assert(vert.p.z>base&&fabsf(vert.n.len()-1)<.001f);
                }
                for(int j=0;j<S::Rings;++j){
                    const V p=path[j].p;
                    const float t=dot(p-start,dir(.392699f*h))/2.5f;
                    assert(t>=0&&t<=arc.age&&(p-arc.point(t)).len()<.0001f);
                }
            }else if(arc.age>.025f&&arc.age<.099f&&arc.width>0)assert(false);
        }
        assert(!m.size&&flow.landed==1);
    }
    ImpactFlow busy;
    for(int i=0;i<390;++i)assert(busy.drop(1,Up,{2,0,1},0,.009f,.044f,-.05f));
    assert(S::draw(m,busy)==S::Limit&&m.size==S::Limit*S::Vertices);
    auto broken=busy.arcs[0];
    broken.width=0;assert(!S::append(m,broken));
    broken=busy.arcs[0];broken.tail=.023f;assert(!S::append(m,broken));
    broken=busy.arcs[0];broken.age=broken.land;assert(!S::append(m,broken));
    broken=busy.arcs[0];broken.speed.z=std::numeric_limits<float>::quiet_NaN();
    assert(!S::append(m,broken));
    printf("%d arc sections, no extra drops, %d vertex cap\n",samples,m.size);
}
