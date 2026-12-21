#include "../Source/BBAEBIUS/GraphicsProfile.h"
#include "../Source/BBAEBIUS/Cavea.h"
#include "../Source/BBAEBIUS/GalleryDistance.h"
#include <fstream>
#include <iterator>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>

int main(){
    using P=Sand::DisplayProfile;
    static_assert(P::Fast==0&&P::Balanced==1&&P::High==2&&P::Cinema==3);
    static_assert(P::Caps[0]==60&&P::Caps[1]==100&&P::Caps[2]==120&&P::Caps[3]==144&&P::Caps[4]==0);
    P p;
    assert(!p.IsLite()&&p.LimitFPS()==120&&p.PoolMB()==2800);
    p.StepQuality(-1);
    assert(p.Preset==P::Fast&&p.PoolMB()==2000);
    p.Requested=P::Native;
    p.StepQuality(-1);p.StepQuality(-1);
    assert(p.IsLite()&&p.PoolMB()==512&&p.LimitFPS()==30);
    assert(p.Percentage(1280,720)==62.5f);
    assert(p.Percentage(0,0)==100.f);
    assert(p.Percentage(480,270)==100.f);
    assert(p.AutoScale());
    for(int i=0;i<3;++i)assert(!p.Sample(18));
    p.PauseSampling();
    for(int i=0;i<3;++i)assert(!p.Sample(19));
    assert(!p.Sample(30)&&p.AutoHeight==450);
    for(int target:{360,288}){
        for(int i=0;i<3;++i)assert(!p.Sample(21));
        assert(p.Sample(22)&&p.AutoHeight==target);
    }
    assert(p.Percentage(1280,720)==40);
    for(int i=0;i<8;++i)assert(!p.Sample(10));
    for(int target:{360,450}){
        for(int i=0;i<39;++i)assert(!p.Sample(29.8f));
        assert(p.Sample(30)&&p.AutoHeight==target);
    }
    p.StepSize(-1);
    for(int i=0;i<50;++i)assert(!p.Sample(19));
    assert(!p.AutoScale()&&p.Percentage(1280,720)==50.f);
    p.StepLimit(1);
    assert(p.LimitFPS()==60);
    p.StepQuality(1);
    assert(p.Preset==P::Fast&&p.Requested==P::Native&&p.LimitFPS()==120);
    p.StepQuality(-1);
    assert(p.IsLite()&&p.LimitFPS()==60&&p.LiteSize==0);
    p.StepLimit(-1);
    for(int cap:{30,60,100,120,144,0}){
        assert(p.LimitFPS()==cap);
        p.StepLimit(1);
    }
    assert(p.LimitFPS()==30);
    for(int height:{360,450,450,540,720}){
        for(int w:{800,1024,1280,1920,3440,3840}){
            for(int h:{600,720,768,1080,1440,2160}){
                float factor=p.Percentage(w,h)*.01f;
                assert(factor<=1.f&&factor>=.1f);
                assert(std::round(w*factor)<=height*16/9&&std::round(h*factor)<=height);
            }
        }
        p.StepSize(1);
    }
    assert(p.LiteSize==0);
    p.StepSize(-1);
    assert(p.LiteSize==4&&p.Percentage(1280,720)==100.f);
    for(int i=0;i<6;++i)p.StepQuality(1);
    assert(p.Preset==P::Cinema&&p.PoolMB()==3600);

    int total=0,shown=0;
    for(int s=0;s<Sand::Sectors;++s){
        int visible=0;
        for(int b=0;b<3;++b){
            auto& tier=Sand::Cavea[b];
            int band=0;
            for(int r=0;r<tier.rows;++r)for(int j=0;j<tier.seats;++j){
                if(Sand::passage(b,r,j))continue;
                ++total;
                const bool detail=P::Foreground(b,s,r,j);
                if(b==0&&r<4)assert(detail);
                if(detail){++shown;++band;++visible;}
            }
            assert(b==0?band>=152:band==0);
        }
        assert(visible>=152&&visible<300);
    }
    assert(11*shown>total&&6*shown<total);
    using Crowd=Sand::CrowdFile;
    using Far=Sand::DistantSpectator;
    std::ifstream input("Content/Field/Crowd.bin",std::ios::binary);
    if(input){
        std::vector<Crowd::Byte> data((std::istreambuf_iterator<char>(input)),{});
        Crowd file;
        assert(file.parse(data.data(),data.size()));
        for(auto& body:file.bodies[Crowd::Levels-1]){
            const Far actor(body);
            for(auto& corner:actor.points){
                assert(corner.track<body.points);
                assert(corner.vertex.position[2]>0&&corner.vertex.position[2]<200);
            }
            for(unsigned i=0;i<std::size(Far::indices);i+=3){
                const auto* a=actor.points.at(Far::indices[i]).vertex.position;
                const auto* b=actor.points.at(Far::indices[i+1]).vertex.position;
                const auto* c=actor.points.at(Far::indices[i+2]).vertex.position;
                assert((b[1]-a[1])*(c[2]-a[2])-(c[1]-a[1])*(b[2]-a[2])<0);
            }
        }
        std::puts("All six low-cost spectator silhouettes, atlas indices and winding OK");
    }
    std::printf("Display presets, independent limits and resolution, crowd subset %d/%d OK\n",shown,total);
}
