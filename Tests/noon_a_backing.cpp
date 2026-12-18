#include "../Source/BBAEBIUS/WoundSurface.h"
#include <cassert>
#include <cstdio>
using namespace Sand;
int main(){
    Mesh m;
    int total=0;
    for(int zone : {Arm,Head,Leg})for(bool foot:{true,false})for(bool loose:{false,true}){
        const float r=WoundSurface::radius(zone,foot);if(!r)continue;
        const auto dir=V{.3f,.72f,loose?-.53f:.55f}.unit();
        const V joint={55.4f,-33.7f,1.5f};
        m.size=0;
        assert(WoundSurface::append(m,joint,dir,Up,zone,.32f,foot,r,loose,true));
        assert(m.size==WoundSurface::Vertices+WoundSurface::Sides*27);
        float rear=0;
        for(int i=WoundSurface::Vertices;i<m.size;i+=3){
            auto& a=m.data[i];auto& b=m.data[i+1];auto& c=m.data[i+2];
            const V n=cross(b.p-a.p,c.p-a.p);
            assert(n.len()>1.e-9f && dot(n,a.n+b.n+c.n)>0);
            const V d=a.p-joint;
            rear=fmaxf(rear,-dot(d,dir));
            assert(dot(d,dir)<0 && d.len()<1.82f*r);
        }
        assert(rear>r*.58f);
        ++total;
    }
    std::printf("Supported cut frames %d, finite and facing out on either side\n",total);
}
