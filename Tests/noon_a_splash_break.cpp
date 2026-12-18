#include "../Source/BBAEBIUS/SplashStrand.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
using namespace Sand;
using S=SplashStrand;
int main(){
    Mesh m;
    int before=0,after=0,triangles=0;
    float earliest=1.f,latest=0.f,longest=0;
    for(int hz:{30,60,120,160})for(float base:{0.f,DeckZ})
    for(int i=0;i<40;++i)for(int size=0;size<2;++size){
        ImpactFlow flow;
        const auto launch=dir(i*Tau/40.f)*(2.3f+.07f*i)+Up*(.13f+.17f*(i%6));
        assert(flow.drop(i&1,{-.5f,.2f,base+.42f},launch,base,
                         size?.014f:.006f,size?.036f+.00065f*i:.009f+.00025f*i));
        auto& a=flow.arcs[0];
        bool opened=false;
        for(int frame=1;frame<=hz;++frame){
            flow.advance(a,1.f/hz,.22f);
            m.size=0;
            S::Sample p[S::Rings];
            const bool active=S::path(a,p);
            const auto count=flow.emitted;
            const auto drawn=S::draw(m,flow);
            assert(drawn==int(active)&&count==flow.emitted&&m.size==S::Vertices*drawn);
            if(!drawn)continue;
            const auto split=S::strain(a,S::shape(a));
            assert(split>=0&&split<=1&&(!opened||split>=.5f));
            const float length=(p[0].p-a.point(a.age)).len();
            longest=fmaxf(longest,length);
            assert(length<(size?.116f:.062f));
            for(int j=0;j<m.size;j+=3){
                const auto &x=m.data[j],&y=m.data[j+1],&z=m.data[j+2];
                assert(x.p.z>base&&y.p.z>base&&z.p.z>base);
                assert(fabsf(x.n.len()-1)<.001f&&fabsf(y.n.len()-1)<.001f&&fabsf(z.n.len()-1)<.001f);
                const V normal=cross(y.p-x.p,z.p-x.p);
                assert(normal.len()>0&&dot(normal,x.n+y.n+z.n)>0);
                ++triangles;
            }
            constexpr int seam=S::Sides*(3+2*6);
            if(split>=.5f){
                if(!opened&&size&&hz>=120){
                    earliest=fminf(earliest,a.age);latest=fmaxf(latest,a.age);
                }
                opened=true;
                const V gap=p[3].p-p[2].p;
                assert(gap.len()>0);
                for(int side=0;side<S::Sides;++side){
                    const auto& cap0=m.data[seam+side*6+2];
                    const auto& cap1=m.data[seam+side*6+3];
                    assert(dot(cap1.p-cap0.p,gap)>.56f*dot(gap,gap));
                    assert(dot(cap0.n,gap)>0&&dot(cap1.n,gap)<0);
                }
                ++after;
            }else ++before;
        }
        assert(opened&&flow.emitted==1&&flow.landed==1);
    }
    assert(before>0&&after>0&&latest-earliest>.012f);
    printf("single %d separated %d outward triangles %d tear %.1f..%.1fms longest %.1fmm\n",
        before,after,triangles,earliest*1000,latest*1000,longest*1000);
}
