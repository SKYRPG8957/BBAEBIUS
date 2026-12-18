#include "../Source/BBAEBIUS/CuirassContact.inl"
#include "../Source/BBAEBIUS/Harness.h"
#define BBAEBIUS_SURFACE_SCENARIO_ONLY
#include "../Source/BBAEBIUS/SurfaceCheck.inl"
#undef BBAEBIUS_SURFACE_SCENARIO_ONLY
#include <cassert>
#include <cstdio>
#include <vector>
#include <algorithm>

using namespace Sand;

static WoundMark tip(){
    WoundMark w;
    w.serial=2;w.zone=Chest;w.bone=2;w.severity=.7f;w.depth=.87f;
    w.action=Thrust;w.kind=WoundKind::Puncture;
    w.normal=Up;w.tangent={1,0,0};w.relative={1,0,-4};
    w.layer=WoundLayer::Leather;
    return w;
}

static void borders(){
    CuirassFinish patch;
    auto w=tip();
    assert(!patch.begin(w,WoundLayer::Plate)&&patch.begin(w,WoundLayer::Leather));
    // One mirrored pair shares an edge at y=0. The opposite face must
    // have the same samples even when its original normal points inward.
    const V a{-.047f,0,0},b{.056f,0,0};
    Vertex first[]={{a,Up,Leather},{b,Up,Leather},{{0,.064f,0},Up,Leather}};
    Vertex second[]={{b,Up*-1,Leather},{a,Up*-1,Leather},{{0,-.063f,0},Up*-1,Leather}};
    int n=patch.divisions(first);
    assert(n==6&&patch.divisions(second)==n);
    CuirassSurface surface;
    Mesh rest,bent;
    rest.tri(a,b,{0,.064f,0},Leather);
    surface.damage.equip(4,1,ArmorPart::Cuirass);
    assert(surface.dent(rest,bent,w));
    const auto& field=surface.damage;
    for(int i=0;i<=n;++i){
        const float t=float(i)/n;
        const V p=mix(a,b,t),q=mix(b,a,1-t);
        const V left=CuirassFinish::flex(field,p,p,patch.correction(p));
        const V right=CuirassFinish::flex(field,q,q,patch.correction(q));
        assert((left-right).len()<1.e-6f);
        if(i==n/2)assert(left.z<-.0001f);
    }
    for(float d:{-.05f,-.032f,.032f,.057f}){
        const V p{d,0,0},coarse{d,0,-.00003f};
        assert(patch.correction(p)==0);
        assert((CuirassFinish::flex(field,p,coarse,patch.correction(p))-coarse).len()==0);
    }
    auto bad=w;
    bad.kind=WoundKind::Bruise;
    assert(!patch.begin(bad,WoundLayer::Leather));
    bad.layer=WoundLayer::Plate;
    assert(patch.begin(bad,WoundLayer::Plate)&&patch.correction({})==0);
}
int main(){
    borders();
    Mesh rest,bent;
    std::vector<int> sizes;
    float minimum=1;
    int colored=0;
    for(int style=-1;style<5;++style){
        rest.size=0;
        Harness::cuirass(rest,false,style);
        assert(rest.size<50000&&rest.size%3==0);
        for(float front:{-1.f,1.f})for(float y:{-.08f,.021f,.08f})
            for(float z:{.05f,.11f,.17f})for(float slip:{-2.f,.1f,3.f}){
            auto w=tip();
            w.point={.14f*front,y,z};w.normal={front,0,0};
            w.relative={-4*front,slip,1};w.tangent={0,0,1};
            const Segment shaft{{.49f*front,y,z},{.095f*front,y,z},.042f};
            assert(CuirassSurface::project(rest,w,shaft));
            CuirassSurface shape;
            shape.damage.equip(11,4,ArmorPart::Cuirass);
            assert(shape.dent(rest,bent,w));
            CuirassFinish patch;
            assert(patch.begin(w,w.layer)&&patch.hide);
            const auto& hit=shape.damage.dents[0];
            FSurfaceScenario::Layers panel;
            int total=0,wear=0;
            for(int i=0;i<rest.size;i+=3){
                const auto* f=rest.data+i;
                const auto* b=bent.data+i;
                const int n=patch.divisions(f);
                if(!n)continue;
                assert(n==6);
                V samples[28]{};
                int ids[108]{},used=0,next=0;
                CuirassFinish::grid(n,[&](V t){
                    auto combine=[&](V a,V c,V d){return a*t.x+c*t.y+d*t.z;};
                    const V p=combine(f[0].p,f[1].p,f[2].p);
                    const V q=combine(b[0].p,b[1].p,b[2].p);
                    const V normal=combine(f[0].n,f[1].n,f[2].n).unit();
                    const V actual=CuirassFinish::flex(shape.damage,p,q,patch.correction(p));
                    assert((actual-p).len()<=.001801f);
                    if(t.x==1||t.y==1||t.z==1)assert((actual-q).len()<=1.e-6f);
                    CuirassFinish::Finish coat{0x20130c,normal,.031f};
                    patch.apply(p,coat);
                    assert(coat.metal==.031f);
                    wear+=coat.color!=0x20130c;
                    panel.see({p,normal,coat.color},actual,hit.outward,total++);
                    samples[used++]=actual;
                },[&](int a,int b0,int c){ids[next++]=a;ids[next++]=b0;ids[next++]=c;});
                assert(used==28&&next==108);
                const V original=cross(f[1].p-f[0].p,f[2].p-f[0].p);
                if(original.len()>1.e-8f)for(int j=0;j<next;j+=3){
                    const V a=samples[ids[j]],d=samples[ids[j+1]],e=samples[ids[j+2]];
                    assert(dot(original,cross(d-a,e-a))>0);
                }
            }
            assert(total>0&&total<=CuirassFinish::Limit&&panel.sites==3);
            assert(shape.damage.count==1&&shape.damage.lastContact==w.serial);
            const float ratio=panel.depth/(hit.load*CuirassSurface::Travel);
            assert(ratio>.80f&&ratio<1.0001f&&wear>0);
            minimum=fminf(minimum,ratio);
            sizes.push_back(total);colored+=wear;
        }
    }
    std::sort(sizes.begin(),sizes.end());
    std::printf("%d entries, idle %d, extra median %d max %d, min peak %.3f, worn %d\n",
        int(sizes.size()),rest.size,sizes[sizes.size()/2],sizes.back(),minimum,colored);
}
