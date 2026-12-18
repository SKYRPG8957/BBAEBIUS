#include "../Source/BBAEBIUS/WoundSurface.h"
#include <cassert>
#include <cstdio>
#include <algorithm>
#include <map>
#include <tuple>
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
        constexpr int base=WoundSurface::Vertices-WoundSurface::Sides*9;
        assert(m.size==base+WoundSurface::Sides*27);
        using Point=std::tuple<float,float,float>;
        std::map<std::pair<Point,Point>,std::pair<int,int>> edges;
        for(int i=0;i<m.size;i+=3)for(int k=0;k<3;++k){
            const auto a=m.data[i+k].p,b=m.data[i+(k+1)%3].p;
            const Point x{a.x,a.y,a.z},y{b.x,b.y,b.z};
            auto& edge=edges[std::minmax(x,y)];
            ++edge.first;edge.second+=x<y?1:-1;
        }
        for(const auto& edge:edges)assert(edge.second.first==2&&edge.second.second==0);
        float rear=0;
        for(int i=base;i<m.size;i+=3){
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
