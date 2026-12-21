#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include "../Source/BBAEBIUS/Signifer.h"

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

void design(const Mesh& m,bool farView){
    Bounds b=inspect(m,farView?800:7600);
    assert(near(b.lo.z,0)&&near(b.hi.z,3.18f)&&b.hi.z<=3.2f);
    int foliage=0,streamers[2]{},tips=0,centres[4]{},feet=0;
    const float height[]={1.342f,1.675f,1.999f,2.464f};
    double volume=0;
    V moment;
    float radius=0;
    for(int i=0;i<m.size;i+=3){
        V a=m.data[i].p,q=m.data[i+1].p,c=m.data[i+2].p;
        float weight=dot(a,cross(q,c))/6;
        volume+=weight;
        moment=moment+(a+q+c)*(.25f*weight);
        if(near(a.z,0)&&near(q.z,0)&&near(c.z,0)){
            ++feet;
            assert(m.data[i].n.z<-.999f);
        }
        if(near(a.x,0)&&near(q.x,0)&&a.z>2.10f&&q.z>2.10f&&
           ((near(c.x,.009f)&&m.data[i].color==Insignia::LeafGold)||
            (near(c.x,.008f)&&m.data[i].color==Gold)))++foliage;
        for(int k=i;k<i+3;++k){
            V p=m.data[k].p;
            radius=std::max(radius,std::hypot(p.x,p.y));
            if(near(p.z,3.18f)){assert(near(p.x,0)&&near(p.y,0));++tips;}
            if(p.z<2.10f&&p.z>1.f&&std::abs(p.y)>.16f&&m.data[k].color==Wine)
                ++streamers[p.y>0];
            for(int j=0;j<4;++j)
                if(near(p.z,height[j])&&near(p.y,0)&&near(p.x,.072f))++centres[j];
        }
    }
    assert(feet==8&&tips==4&&volume>.02);
    assert(foliage==2*(farView?10:44));
    for(int n:centres)assert(n==(farView?8:32));
    assert(streamers[0]>0&&streamers[1]>0);
    V centre=moment*(1.f/float(volume));
    assert(centre.z>0&&centre.z<1.6f);
    assert(radius<.320f);
    // Test all integer azimuths and also bound the unsampled ones by radius.
    float widest=0;
    for(int k=0;k<360;++k){
        V axis=dir(k*Tau/360);
        float lo=0,hi=0,contact=0;
        for(int i=0;i<m.size;++i){
            V p=m.data[i].p;
            float d=dot(axis,p);
            lo=std::min(lo,d);hi=std::max(hi,d);
            if(near(p.z,0))contact=std::max(contact,d);
        }
        assert(contact-dot(axis,centre)>.21f);
        widest=std::max(widest,hi-lo);
    }
    assert(widest>=.636f-.0001f&&widest<=radius*2+.00001f);
    std::printf("%d triangles, %d leaves, width %.5f m, support centre %.4f %.4f %.4f\n",
                m.size/3,foliage/2,widest,centre.x,centre.y,centre.z);
}

void sites(const Mesh& m){
    V base,facing;
    assert(!signiferSite(-1,true,base,facing)&&!signiferSite(132,false,base,facing));
    int count=0;
    for(int i=0;i<132;++i)for(bool right:{true,false}){
        bool usable=signiferSite(i,right,base,facing);
        assert(usable==(i%5==0));
        if(!usable)continue;
        ++count;
        V radial=dir(Tau*i/132),side=radial.right();
        assert(near(dot(facing,radial),-1)&&near(base.z,0));
        assert(near(dot(base,side),right?2.20f:-2.20f,.0001f));
        for(int j=0;j<m.size;++j){
            V p=m.data[j].p;
            float r=std::hypot(p.x,p.y);
            // Full yaw envelope between boundary stones and first-row seating.
            assert(base.len()-r>120.29f&&base.len()+r<122.2f);
            assert(std::abs(dot(base,side))-r>1.80f);
        }
    }
    assert(count==54);
}
} // namespace

int main(){
    Mesh close,distant;
    signifer(close,false);signifer(distant,true);
    design(close,false);design(distant,true);
    sites(close);sites(distant);
    float saving=1-float(distant.size)/close.size;
    assert(saving>.89f);
    std::printf("LOD saves %.2f%%\n",saving*100);
}
