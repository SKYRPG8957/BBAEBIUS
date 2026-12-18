#include <initializer_list>
#include "CloseFoley.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <vector>
using namespace Sand;
static Game blocked(bool wood,bool enemy,float speed){
    Game g;
    g.field=g.playerView=true;
    g.round();g.a.p={0,0};g.b.p={1.25f,0};
    auto& f=enemy?g.a:g.b;
    auto& t=enemy?g.b:g.a;
    t.block=true;t.parry=.1f;
    f.start(Slash,.08f,false);f.swing=.35f;
    Contact c;
    c.time=.3f;c.shield=true;c.wood=wood;c.velocity=speed;c.zone=Arm;
    c.slide={0,speed*.8f,0};c.normal={1,0,0};c.closing=speed*.6f;
    g.count=351;g.resolve(f,t,&c);
    assert(g.blocks==(enemy?2:1)&&g.deflections==g.blocks);
    assert(g.woodBlocks==(wood?g.blocks:0));
    int sparks=0;
    for(int i=0;i<27;i++){
        const auto& p=g.dust[(351+i)%360];
        if(p.life>0){
            assert(p.life<.21f&&p.size<=.00521f&&std::isfinite(p.v.len()));
            if(speed>10)assert(p.v.y>1);
            sparks++;
        }
    }
    assert(sparks==(wood?0:speed>12?11:1));
    return g;
}
int main(int argc,char** argv){
    assert(argc==3);
    for(int i=0;i<8;++i){
        V ray=dir(i*Tau/8),paint=dir((i+.5f)*Tau/8);
        assert(metalOnBuckler(ray.x*.19f,ray.y*.19f));
        assert(!metalOnBuckler(paint.x*.19f,paint.y*.19f));
        for(float r:{.085f,.325f})assert(metalOnBuckler(paint.x*r,paint.y*r));
        assert(!metalOnBuckler(ray.x*.41f,ray.y*.41f));
    }
    Segment before{{-.35f,-.1f},{-.35f,-.1f},.02f},after{{.35f,.1f},{.35f,.1f},.02f};
    Segment shield{{0,-1},{0,1},.05f};
    Contact c; assert(sweepPair(before,after,shield,shield,.05f,c));
    assert(fabsf(dot(c.normal,c.slide))<.001f&&fabsf(c.slide.len()-4.f)<.001f);
    std::ifstream bank(argv[1],std::ios::binary);
    std::vector<uint8_t> data{std::istreambuf_iterator<char>(bank),{}};
    std::ofstream file(argv[2],std::ios::binary);
    for(bool enemy:{false,true}){
        for(float velocity:{1.f,14.f}){
            auto wood=blocked(true,enemy,velocity),metal=blocked(false,enemy,velocity);
            assert(wood.rng.seed==metal.rng.seed);
            std::vector<int16_t> baseline;
            for(auto g:{wood,metal}){
                CloseFoley mix;
                assert(mix.load(data.data(),int(data.size())));
                mix.trigger(g,false,false,false);
                std::vector<int16_t> pcm(96000);
                for(int i=0;i<60;++i)mix.render(pcm.data()+i*1600,800,0,false,Fight,false,false);
                int peak=0;
                for(auto s:pcm)peak=std::max(peak,abs(int(s)));
                printf("wood %d target %d %.1f m/s peak %d\n",!!g.woodBlocks,enemy,velocity,peak);
                assert(peak>400&&peak<31500&&pcm!=baseline);
                file.write(reinterpret_cast<char*>(pcm.data()),pcm.size()*2);
                baseline=pcm;
                g.tick(.016f,0);assert(!g.woodBlocks);
            }
        }
    }
    return file.good()?0:1;
}
