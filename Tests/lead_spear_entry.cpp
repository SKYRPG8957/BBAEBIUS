#include "../Source/BBAEBIUS/CuirassContact.inl"
#include "../Source/BBAEBIUS/Harness.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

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
int main(){
    Mesh plane;
    for(float x:{.187f,.229f}){
        plane.quad({x,-.12f,0},{x,.12f,0},{x,.12f,.22f},{x,-.12f,.22f},Iron);
    }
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
