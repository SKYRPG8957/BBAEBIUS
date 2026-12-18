#include "../Source/BBAEBIUS/CuirassContact.inl"
#include "../Source/BBAEBIUS/Harness.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
#include <vector>

using namespace Sand;

static WoundMark mark(){
    WoundMark w;
    w.serial=1;w.action=Thrust;w.kind=WoundKind::Puncture;w.zone=Chest;
    w.normal={1,0,0};w.point={.145f,0,.10f};
    w.relative={-4,1,0};w.tangent={0,1,0};
    return w;
}
static void expectFallback(const Mesh& rest,WoundMark sample,Segment invalid){
    auto baseline=sample;
    assert(CuirassSurface::project(rest,baseline));
    assert(CuirassSurface::project(rest,sample,invalid));
    assert((sample.point-baseline.point).len()<1.e-6f);
}
static void outerShell(){
    // Position of a recorded entry transformed back to the unscaled shell.
    Mesh rest,bent;
    Harness::cuirass(rest,true,0);
    auto w=mark();
    w.point={.258f/1.04f,.024f/1.04f,(.043f-.012103f)/1.098f};
    w.normal=V{.844f*1.04f,-.534f*1.04f,-.042f*1.098f}.unit();
    w.relative={-1.73f,.12f,.55f};
    w.tangent=(w.relative-w.normal*dot(w.relative,w.normal)).unit();
    w.incidence=-dot(w.normal,w.relative.unit());
    w.severity=.43f;w.depth=.92f;w.layer=WoundLayer::Plate;
    CuirassSurface sheet;
    sheet.damage.equip(6,8,ArmorPart::Cuirass);
    assert(sheet.dent(rest,bent,w,true));
    std::vector<Tint> ink;
    for(int i=0;i<rest.size;++i)ink.push_back(rest.data[i].color);
    assert(sheet.imprint(rest,bent,w,ink.data(),rest.size)>0);
    int outer=0,inner=0;
    float surface=0,lining=0;
    for(int i=0;i<rest.size;++i){
        const auto& v=rest.data[i];
        const float depth=dot(v.p-bent.data[i].p,w.normal);
        if(dot(v.n,w.normal)<0){
            assert(ink[i]==v.color);
            if(depth>1.e-6f){++inner;lining=fmaxf(lining,depth);}
        }else if(depth>1.e-6f){++outer;surface=fmaxf(surface,depth);}
    }
    assert(outer>=3&&inner>0&&surface>lining&&surface<CuirassSurface::Travel);
    // A cleared history cannot retain a stale patch in a reused mesh.
    sheet.damage.equip(7,9,ArmorPart::Cuirass);
    auto back=w;back.point={-.15f,0,.12f};back.normal={-1,0,0};back.relative={8,0,0};
    assert(CuirassSurface::project(rest,back));
    assert(sheet.dent(rest,bent,back,true));
    for(int i=0;i<rest.size;++i)if(rest.data[i].p.x>.1f)
        assert((rest.data[i].p-bent.data[i].p).len()==0);
    std::printf("outer %d corners %.4f mm, inner %d %.4f mm\n",outer,surface*1000,inner,lining*1000);
}
int main(){
    outerShell();
    Mesh plane;
    for(float x:{.187f,.229f}){
        plane.quad({x,-.12f,0},{x,.12f,0},{x,.12f,.22f},{x,-.12f,.22f},Iron);
    }
    // A folded inner face can be farther along the backtracking ray.
    // Its winding alone must not promote it to the visible impact point.
    plane.quad({.238f,.12f,0},{.238f,-.12f,0},{.238f,-.12f,.22f},{.238f,.12f,.22f},Iron);
    const Segment spear{{.56f,.03f,.15f},{.13f,.025f,.118f},.042f};
    auto aimed=mark(),fallback=aimed;
    assert(CuirassSurface::project(plane,aimed,spear));
    assert(CuirassSurface::project(plane,fallback));
    assert(fabsf(aimed.point.x-.229f)<1.e-6f);
    assert(closest(spear,{aimed.point,aimed.point,0}).dist2<1.e-10f);
    assert((aimed.point-fallback.point).len()>.03f);
    assert((aimed.relative-fallback.relative).len()==0&&aimed.serial==fallback.serial);
    expectFallback(plane,mark(),{spear.b,spear.a,spear.radius});
    expectFallback(plane,mark(),{spear.a,{.245f,0,.11f},.042f});
    expectFallback(plane,mark(),{spear.a,{.14f,.16f,.11f},.042f});
    expectFallback(plane,mark(),{spear.b,spear.b,spear.radius});
    expectFallback(plane,mark(),{spear.a,spear.b,0});
    auto other=mark();other.kind=WoundKind::Bruise;other.action=Swing;
    expectFallback(plane,other,spear);
    int runs=0;
    for(bool plate:{false,true})for(int style=-1;style<=4;++style){
        Mesh rest;
        Harness::cuirass(rest,plate,style);
        for(float angle:{-.22f,0.f,.22f}){
            auto w=mark();
            const Segment shaft{{.55f,.021f+.4f*angle,.107f},{.136f,.021f,.107f},.042f};
            assert(CuirassSurface::project(rest,w,shaft));
            assert(closest(shaft,{w.point,w.point,0}).dist2<1.e-10f);
            assert(dot(w.normal,w.relative)<0&&fabsf(dot(w.tangent,w.normal))<.0001f);
            ++runs;
        }
    }
    std::printf("%d worn shell entries, finite spear, outer face, fallbacks OK\n",runs);
}
