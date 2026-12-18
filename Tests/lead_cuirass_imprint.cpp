#include "../Source/BBAEBIUS/CuirassContact.inl"
#include "../Source/BBAEBIUS/Harness.h"
#include <cassert>
#include <cstdio>
#include <vector>

using namespace Sand;

// Read a strip through the actual impression. Exposed metal should
// turn with the projected velocity without a bright ring on the far lip.
static void directional(WoundKind kind,float sign){
    const Tint metal=0x282832;
    Mesh rest,bent;
    std::vector<Tint> ink;
    for(int y=-3;y<=3;++y)for(int x=-25;x<=25;++x){
        const V p{x*.002f,y*.002f,0};
        rest.put(p,Up,metal);bent.put(p,Up,metal);ink.push_back(metal);
    }
    WoundMark hit;
    hit.kind=kind;hit.bone=2;hit.zone=Chest;hit.serial=1;
    hit.normal=Up;hit.tangent={sign,0,0};hit.relative={sign*2,0,-8};
    hit.severity=.95f;hit.depth=.93f;hit.incidence=.97f;
    hit.layer=WoundLayer::Plate;
    assert(CuirassSurface::imprint(rest,bent,hit,ink.data(),rest.size)>0);
    int lead=0,trail=0;
    for(int i=0;i<rest.size;++i){
        const auto& p=rest.data[i].p;
        assert(ink[i]==bent.data[i].color);
        const int light=int((ink[i]>>8)&255);
        if(!p.len())assert(light<20);
        if(light>50)++(p.x*sign>0?lead:trail);
    }
    assert(lead>10&&lead>4*trail);
}

int main(){
    for(float sign:{-1.f,1.f})for(auto k:{WoundKind::Bruise,WoundKind::Puncture})
        directional(k,sign);
    Mesh rest,bent;
    int total=0;
    for(bool plated:{false,true}){
        rest.size=0;
        Harness::cuirass(rest,plated,0);
        std::vector<Tint> paint(rest.size);
        auto fresh=[&](){
            for(int i=0;i<rest.size;++i)paint[i]=rest.data[i].color;
        };
        for(float side:{0.f,.045f,.092f,-.07f})for(float z:{.072f,.141f,.194f}){
            int count[2]{};
            for(bool point:{false,true}){
                fresh();
                WoundMark hit;
                hit.zone=Chest;hit.bone=2;hit.serial=1;hit.action=point?Thrust:Smash;
                hit.kind=point?WoundKind::Puncture:WoundKind::Bruise;
                hit.layer=plated?WoundLayer::Plate:WoundLayer::Leather;
                hit.point={.15f,side,z};hit.normal={1,0,0};hit.relative={-8,0,0};
                hit.tangent={0,1,0};hit.severity=.93f;hit.depth=.93f;
                assert(CuirassSurface::project(rest,hit));
                CuirassSurface surface;
                surface.damage.equip(3,1,ArmorPart::Cuirass);
                assert(surface.dent(rest,bent,hit));
                assert(!surface.imprint(rest,bent,hit,paint.data(),rest.size-1));
                const int moved=surface.imprint(rest,bent,hit,paint.data(),rest.size);
                assert(moved>0&&moved<rest.size/4&&bent.size==rest.size);
                count[int(point)]=moved;
                int changed=0;
                for(int i=0;i<rest.size;++i){
                    const auto& original=rest.data[i];
                    const auto& v=bent.data[i];
                    assert((original.p-v.p).len()<.001801f);
                    if(paint[i]==original.color)continue;
                    ++changed;
                    assert(v.color==paint[i]&&(original.p-hit.point).len()<.07f);
                }
                assert(changed==moved);
                // A second, distant impression keeps the first in material
                // space. Restoring the source mesh removes both.
                const auto first=paint;
                auto back=hit;back.serial=2;back.point={-.15f,0,.12f};
                back.relative={8,0,0};back.normal={-1,0,0};
                assert(CuirassSurface::project(rest,back));
                assert(surface.dent(rest,bent,back));
                assert(surface.imprint(rest,bent,back,paint.data(),rest.size)>0);
                for(int i=0;i<rest.size;++i)if(first[i]!=rest.data[i].color)
                    assert(first[i]==bent.data[i].color);
                ++total;
            }
            assert(count[0]>count[1]);
        }
    }
    std::printf("%d crest, curve and leather impressions with no extra geometry, history OK\n",total);
}
