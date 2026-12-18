#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include "../Source/BBAEBIUS/RoseGarland.h"

using namespace Sand;

namespace {
bool near(float a,float b,float eps=1.e-5f){return std::abs(a-b)<eps;}

struct Bounds {
    V lo{1e6f,1e6f,1e6f},hi{-1e6f,-1e6f,-1e6f};
    void add(V p){
        lo={std::min(lo.x,p.x),std::min(lo.y,p.y),std::min(lo.z,p.z)};
        hi={std::max(hi.x,p.x),std::max(hi.y,p.y),std::max(hi.z,p.z)};
    }
};

Bounds inspect(const Mesh& m,int budget){
    assert(m.size>0&&m.size%3==0&&m.size<=3*budget);
    Bounds box;
    for(int i=0;i<m.size;i+=3){
        const Vertex* t=m.data+i;
        V n=cross(t[1].p-t[0].p,t[2].p-t[0].p);
        float area2=n.len();
        assert(std::isfinite(area2)&&area2>1.e-9f);
        for(int j=0;j<3;++j){
            const Vertex& v=t[j];
            assert(std::isfinite(v.p.len())&&near(v.n.len(),1.f,.0002f));
            assert(dot(v.n,n)>.999f*area2);
            box.add(v.p);
        }
    }
    return box;
}

int countPoint(const Mesh& m,V p){
    int count=0;
    for(int i=0;i<m.size;++i)count+=int((m.data[i].p-p).len()<2.e-6f);
    return count;
}

void rotatedGround(const Mesh& m,V pivot){
    for(int i=0;i<=32;++i){
        V normal=dir(i*Tau/32)*sinf(i*Tau/32)+Up*cosf(i*Tau/32);
        float height=-roseLowest(m,pivot,normal*3);
        int touches=0;
        for(int j=0;j<m.size;++j){
            float z=dot(m.data[j].p-pivot,normal)+height;
            assert(z>=-1.e-6f);
            touches+=int(fabsf(z)<1.e-6f);
        }
        assert(touches>0);
    }
}
} // namespace

int main(){
    Mesh empty;
    assert(roseLowest(empty,{},Up)==0);
    constexpr int budget[][3]={{3652,1140,148},{8096,1216,992}};
    for(bool wreath:{false,true}){
        for(int lod=0;lod<=2;++lod){
            int maxCount=budget[wreath][lod];
            Tint colors[5]{};
            for(unsigned v=0;v<85;++v){
                Mesh m;
                auto mount=roseGarland(m,wreath,lod,v);
                auto b=inspect(m,maxCount);
                assert(m.size==3*maxCount&&roseLowest(m,mount.pivot,{})==0);
                if(!wreath){
                    assert(near(mount.pivot.z,-.1415f)&&mount.calyx.len()==0);
                    assert(countPoint(m,mount.pivot)>=8);
                    // Both closed ends meet at the calyx, even at the coarsest LOD.
                    assert(countPoint(m,mount.calyx-Up*.013f)==2*(8-2*lod));
                    assert(b.lo.z<-.269f&&b.lo.z>-.273f&&b.hi.z<.082f&&b.hi.z>.036f);
                    assert(b.lo.x>-.12f&&b.hi.x<.12f&&b.lo.y>-.12f&&b.hi.y<.12f);
                }else{
                    assert(mount.pivot.len()==0&&near(mount.calyx.x,.109f));
                    assert(b.lo.z>-.011f&&b.hi.z<.060f);
                    assert(b.lo.x<-.135f&&b.hi.x>.135f&&b.lo.y<-.135f&&b.hi.y>.135f);
                    for(int k=0;k<8;++k){
                        V foot=dir(Tau*k/8)*.109f+Up*(.009f-.70f*.013f);
                        assert(countPoint(m,foot)>=4&&fabsf(foot.z)<.009f);
                    }
                }
                if(v<5){
                    rotatedGround(m,mount.pivot);
                    for(int i=0;i<m.size;++i)if(m.data[i].p.z>.025f){
                        colors[v]=m.data[i].color;
                        break;
                    }
                    assert(colors[v]!=0);
                    for(unsigned k=0;k<v;++k)assert(colors[v]!=colors[k]);
                }
            }
            std::printf("%s LOD %d per model %d triangles, 160 flowers %d\n",
                        wreath?"wreath":"rose",lod,maxCount,maxCount*(wreath?20:160));
        }
    }
}
