#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include "../Source/BBAEBIUS/Velarium.h"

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
            assert(dot(v.n,n)>.72f*area2);
            box.add(v.p);
        }
    }
    return box;
}

using Panel=VelariumPanel;
void seam(const Panel& a,const Panel& b){
    for(int j=0;j<=Panel::Depth;++j)assert((a.edge(true,j)-b.edge(false,j)).len()==0);
}

int verify(float clock,float wind,float rain){
    Panel first,prev,p,rest;
    Mesh m,dry;
    int vertices=0;
    float movement=0;
    for(int s=0;s<22;++s){
        m.size=dry.size=0;
        assert(velarium(m,p,s,clock,wind,rain)&&velarium(dry,rest,s,0,0,0));
        if(s==0)first=p;
        else seam(prev,p);
        prev=p;
        Bounds b=inspect(m,5500);
        assert(b.lo.z>17.80f&&b.hi.z<25.1f);
        if(!s)vertices=m.size;
        assert(m.size==vertices&&m.size==dry.size);
        for(int i=0;i<m.size;++i){
            Vertex v=m.data[i];
            float r=std::hypot(v.p.x,v.p.y);
            assert(r>135.9999f&&r<166.0001f);
            assert(v.color==dry.data[i].color);
            assert((v.p-dry.data[i].p).len()<1.01f);
        }
        // Recover the logical grid from the actual unindexed triangle stream.
        int base=0;
        for(int j=0;j<Panel::Depth;++j)for(int i=0;i<Panel::Across;++i){
            const Vertex* t=m.data+base;
            const V node[]={p.cloth[j][i],p.cloth[j+1][i],p.cloth[j+1][i+1],p.cloth[j][i+1]};
            constexpr int order[]={0,1,2,0,2,3,0,2,1,0,3,2};
            for(int k=0;k<12;++k){
                V expected=node[order[k]]-Up*(k>=6?.018f:0);
                assert((t[k].p-expected).len()<.00001f);
                assert((k>=6?-1:1)*t[k].n.z>.65f);
            }
            base+=12+((j==0||j==Panel::Depth-1)?6:0);
        }
        for(int j=0;j<=Panel::Depth;++j)for(int i=0;i<=Panel::Across;++i){
            V delta=p.cloth[j][i]-rest.cloth[j][i];
            assert(delta.x==0&&delta.y==0&&delta.z>=-.9601f&&delta.z<=.4201f);
            if(wind==0)assert(delta.z<=0);
            if(!rain)assert(std::abs(delta.z)<.4201f);
            movement=std::max(movement,std::abs(delta.z));
            int index=Panel::index(s,j,i);
            assert(index==j*704+(s*32+i)%704);
            if(i==32)assert(index==Panel::index((s+1)%22,j,0));
        }
        for(bool outer:{false,true})for(int i=0;i<=4;++i){
            V a=p.anchor(outer,i);
            assert((a-rest.anchor(outer,i)).len()==0);
            assert(near(std::hypot(a.x,a.y),outer?166:136,.0001f)&&near(a.z,outer?24.9f:20.4f));
        }
    }
    seam(prev,first);
    if(wind||rain)assert(movement>.12f);
    return vertices/3;
}
} // namespace

int main(){
    int cost=verify(0,0,0);
    assert(verify(1,0,1)==cost&&verify(3,1,0)==cost);
    for(int i=0;i<12;++i)assert(verify(i*.57f,i%2?1.f:-1.f,1)==cost);
    assert(cost*22<=121000);
    Mesh m;Panel p,other;
    assert(!velarium(m,p,-1,0,0,0)&&!velarium(m,p,22,0,0,0));
    assert(!velarium(m,p,0,0,NAN,1)&&!m.size);
    assert(velarium(m,p,21,2,1,0));
    assert(velarium(m,other,21,2,9,-2));
    assert(m.size==6*cost);
    for(int i=0;i<3*cost;++i)assert((m.data[i].p-m.data[i+3*cost].p).len()==0);
    std::printf("Velarium: %d triangles per sector, %d total, 22 closed seams\n",cost,cost*22);
}
