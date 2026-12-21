#include "../Source/BBAEBIUS/SandTrace.h"
#include "../Source/BBAEBIUS/SandBed.h"
#include <array>
#include <utility>
#include <cassert>
#include <cstdio>

using Sand::SandTrace;
static void watertight(bool low){
    using Bed=Sand::SandBed;
    using Point=std::pair<int,int>;
    using Edge=std::pair<Point,Point>;
    const int outer=low?36864:Bed::Radius*(2<<(Bed::Levels-1));
    std::vector<Point> points;
    std::vector<Edge> edges;
    long long area=0;
    Bed::mesh([&](int x,int y){points.emplace_back(x,y);return int(points.size()-1);},
        [&](int i,int j,int k){
            Point a=points.at(i),b=points.at(j),c=points.at(k);
            int cross=(b.first-a.first)*(c.second-a.second)-(c.first-a.first)*(b.second-a.second);
            assert(cross>0);
            area+=cross;
            for(auto e:{Edge(a,b),Edge(b,c),Edge(c,a)}){
                if(e.second<e.first)std::swap(e.first,e.second);
                edges.push_back(e);
            }
        },low);
    assert(area==8LL*outer*outer);
    assert(outer>32000&&points.size()<(low?12000u:160000u));
    std::sort(edges.begin(),edges.end());
    for(std::size_t i=0;i<edges.size();){
        auto [a,b]=edges[i];
        bool border=(std::abs(a.first)==outer&&a.first==b.first)||
                    (std::abs(a.second)==outer&&a.second==b.second);
        auto end=i+1;
        while(end<edges.size()&&edges[i]==edges[end])++end;
        assert(end-i==(border?1u:2u));
        i=end;
    }
    std::printf("Sand bed %d points %d triangles fully stitched\n",int(points.size()),int(edges.size()/3));
}
int main(){
    watertight(false);
    watertight(true);
    static_assert(sizeof(SandTrace::Pixel)==4,"Runtime texture is BGRA8");
    SandTrace page;
    page.window(0,0,true);
    assert(page.full&&page.known==0&&page.map.size()==2048*2048);
    page.full=false;
    auto pixel=[&](int x,int y){
        int j=y-page.cy+SandTrace::Side/2,i=x-page.cx+SandTrace::Side/2;
        assert(i>=0&&j>=0&&i<SandTrace::Side&&j<SandTrace::Side);
        return page.map[j*SandTrace::Side+i];
    };
    SandTrace::Print sole{SandTrace::Sole,0,0,1,0,1,5,1};
    page.stamp(sole);
    assert(page.dirty.size()==1&&page.known==1);
    assert(pixel(0,0).depth>120&&pixel(16,0).depth==0);
    assert(pixel(0,5).y!=128&&pixel(8,3).depth!=pixel(8,0).depth);
    assert(sole.height(0,2.7f)!=sole.height(0,-2.7f));
    bool lip=false;
    for(int x=0;x<=16;++x)for(int y=0;y<=8;++y)lip|=pixel(x,y).a<230;
    assert(lip&&pixel(0,0).a==255&&pixel(20,0).a==255);
    auto right=pixel(4,2);
    SandTrace::Print left=sole;left.side=-1;
    assert(left.height(1,-3)==sole.height(1,3));
    page.window(566,0,false);
    assert(page.full&&page.cx==512&&page.dirty.empty());
    assert(right.depth==pixel(4,2).depth&&right.x==pixel(4,2).x&&right.y==pixel(4,2).y);
    page.window(-9940,3100,false);
    assert(page.known==1&&pixel(-9940,3100).depth==0);
    page.window(0,0,false);assert(pixel(4,2).depth==right.depth);
    page.window(0,0,true);assert(pixel(4,2).depth==0&&page.known==0);
    page.full=false;
    page.stamp({SandTrace::Hoof,8,0,1,0,1});
    assert(pixel(8,0).depth>0&&pixel(8,4).depth>pixel(8,0).depth);
    page.stamp({SandTrace::Roll,0,17,1,0,.4f,5});
    assert(pixel(0,17).depth>15&&pixel(6,17).depth==0);
    page.stamp({SandTrace::Skid,1023,1023,0,1,1});
    auto r=page.dirty.back();assert(r.x+r.w==2048&&r.y+r.h==2048);
    for(int i=0;i<700;++i)page.stamp({SandTrace::Roll,float(i),0,1,0,.2f,4});
    assert(page.known==SandTrace::Max);
    page.window(670,0,false);assert(pixel(696,0).depth>10);
    puts("sand trace ok");
}
