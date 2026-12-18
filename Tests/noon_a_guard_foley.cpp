#include "../Source/BBAEBIUS/ImpactAcoustics.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <memory>
#include <vector>

using namespace Sand;
namespace {
using Effects=ImpactAcoustics;
using Material=ImpactRoute::Surface;
constexpr int ms=Effects::Hz/1000;
using PCM=std::vector<int16_t>;

Effects::Pulse contact(Material material,bool heavy=false){
    Effects::Pulse p;
    p.guarded=true;p.surface=material;p.force=heavy?.95f:.68f;
    p.gear.ring=material==Material::Metal?.9f:.13f;
    p.action=heavy?Smash:Slash;p.heavy=heavy;
    p.point={1.372f,0,1.2f};
    return p;
}
Effects::Plan plan(Effects::Pulse p,bool speech=false){
    Effects effects;
    return effects.plan(p,{0,0,1.2f},{0,1,0},speech,1);
}
const Effects::Layer* find(const Effects::Plan& a,int id){
    for(int i=0;i<a.count;++i)if(a.layers[i].take==id)return a.layers+i;
    return nullptr;
}
void layers(){
    for(auto type:{Material::Metal,Material::Wood}){
        auto p=contact(type);
        auto square=plan(p);
        assert(square.count<=7&&!find(square,20));
        assert(square.layers[0].delay==0&&fabsf(square.delay-.004f)<.00001f);
        const auto heavy=plan(contact(type,true));
        assert(find(heavy,25)->pitch<find(square,25)->pitch&&find(heavy,25)->amp>find(square,25)->amp);
        assert(plan(p,true).gain<square.gain);
        p.slide=.85f;
        const auto sliding=plan(p);
        const auto* scrape=find(sliding,20);
        assert(scrape&&scrape->delay>=.004f&&scrape->delay<=.008f);
        if(type==Material::Metal){
            const auto* rebound=find(square,26);
            assert(rebound&&find(sliding,26)->amp<rebound->amp);
            assert(rebound->delay>.030f&&rebound->delay<.035f);
            assert(find(heavy,26)->delay>rebound->delay);
            const auto* resonance=find(square,22);
            assert(resonance&&resonance->start>10&&resonance->delay>rebound->delay);
            p.parry=true;
            assert(find(plan(p),26)->delay<rebound->delay);
        }
    }
    auto broken=contact(Material::Wood,true);
    broken.gear.weaponBroke=broken.gear.shieldBroke=true;
    const auto both=plan(broken);
    assert(both.count==7&&find(both,6)&&find(both,13)&&find(both,22)&&find(both,27));
}
double rms(const PCM& a,int from,int to){
    double sum=0;
    for(int i=from*2;i<to*2;++i)sum+=double(a[i])*a[i];
    return sqrt(sum/((to-from)*2));
}
void mix(const std::vector<unsigned char>& bank,const char* destination){
    auto channel=[&](){
        auto m=std::make_unique<ArenaMix>();
        assert(m->load(bank.data(),int(bank.size())));
        m->bed.scene(true,-1);m->bed.channels(0,100);
        return m;
    };
    auto reference=channel(),m=channel();
    auto render=[](ArenaMix& mixer,int n){
        PCM pcm(n*2);mixer.render(pcm.data(),n,0,false,Fight,false,false);return pcm;
    };
    render(*m,4800);render(*reference,4800);
    Effects sfx;
    std::ofstream out;
    if(destination){out.open(destination,std::ios::binary);assert(out);}
    int peak=0;
    double minAttack=1e6;
    for(int i=0;i<24;++i){
        auto p=contact(i%2?Material::Metal:Material::Wood,(i/2)%3==1);
        p.parry=i%6==5;p.slide=i%6>=4?.8f:0;
        Effects::Batch batch;batch.add(p);
        sfx.post(*m,batch,{0,0,1.2f},{0,1,0},false);
        assert(sfx.stats.dropped==0);
        const auto sample=render(*m,620*ms),bed=render(*reference,620*ms);
        PCM isolated(sample.size());
        for(unsigned j=0;j<sample.size();++j){
            const int level=std::abs(int(sample[j]));if(level>peak)peak=level;
            isolated[j]=int16_t(int(sample[j])-int(bed[j]));
        }
        const double attack=rms(isolated,4*ms,8*ms);
        if(attack<minAttack)minAttack=attack;
        assert(rms(isolated,0,4*ms)<10&&attack>900);
        assert(rms(isolated,35*ms,60*ms)>250);
        if(destination&&i<6)out.write(reinterpret_cast<const char*>(sample.data()),2*sample.size());
    }
    assert(peak<30000);
    std::printf("24 shield cues: minimum 4 ms attack %.0f RMS, peak %d, no channel loss\n",minAttack,peak);
}
}
int main(int argc,char** argv){
    layers();
    std::ifstream src(argc>1?argv[1]:"Source/Studio/Foley/Close.fol",std::ios::binary);
    assert(src);
    const std::vector<unsigned char> bank(std::istreambuf_iterator<char>(src),{});
    mix(bank,argc>2?argv[2]:nullptr);
}
