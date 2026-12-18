#include "../Source/BBAEBIUS/CuirassContact.inl"
#include "../Source/BBAEBIUS/Harness.h"
#include <cassert>
#include <cstdio>
#include <vector>
using namespace Sand;

static void verifyGrid(){
    for(int n=1;n<=14;++n){
        std::vector<V> uv;
        std::vector<int> triangles;
        CuirassFinish::grid(n,[&](V t){
            assert(t.x>=0&&t.y>=0&&t.z>=0&&fabsf(t.x+t.y+t.z-1)<1.e-6f);
            uv.push_back(t);
        },[&](int a,int b,int c){triangles.insert(triangles.end(),{a,b,c});});
        assert(int(uv.size())==CuirassFinish::samples(n)&&int(triangles.size())==3*n*n);
        float area=0;
        for(int i=0;i<int(triangles.size());i+=3){
            const V a=uv.at(triangles[i]),b=uv.at(triangles[i+1]),c=uv.at(triangles[i+2]);
            const float d=cross(b-a,c-a).x;
            assert(d>0);
            area+=d;
        }
        assert(fabsf(area-1)<1.e-5f);
    }
}
static WoundMark sample(bool tip,float sign=1){
    WoundMark w;
    w.serial=3;w.zone=Chest;w.layer=WoundLayer::Plate;
    w.kind=tip?WoundKind::Puncture:WoundKind::Bruise;
    w.action=tip?Thrust:Swing;w.bone=2;
    w.normal=Up;w.tangent={sign,0,0};w.relative={sign*2,0,-5};
    w.incidence=.85f;w.severity=tip?.38f:.85f;w.depth=.92f;
    return w;
}
static void crossSection(bool tip,float sign){
    CuirassFinish mark;
    auto w=sample(tip,sign);
    assert(mark.begin(w));
    int bare=0,dark=0,fore=0,aft=0;
    float reach=0;
    for(int x=-70;x<=70;++x)for(int y=-58;y<=58;++y){
        const V p{x*.001f,y*.001f,0};
        CuirassFinish::Finish coat{0x212329,Up,.23f};
        mark.apply(p,coat);
        assert(coat.metal>=.23f&&coat.metal<=.91f&&dot(coat.direction,Up)>.87f);
        if(p.len()>.069f)assert(coat.color==0x212329&&coat.metal==.23f);
        if((coat.color&255)<25)++dark;
        if(coat.metal>.315f){
            ++bare;
            if(x*sign>0)++fore;else ++aft;
            reach=fmaxf(reach,fabsf(p.y));
            assert((coat.color&255)>=(coat.color>>16));
        }
        if(!x&&!y)assert((coat.color&255)<24);
    }
    assert(dark>45&&bare>50&&fore>aft);
    assert(tip?reach<.015f:reach>.02f);
    CuirassFinish::Finish backing{0x212329,Up*-1.f,.23f};
    mark.apply({},backing);
    assert(backing.color==0x212329);
    w.layer=WoundLayer::Leather;assert(!mark.begin(w));
    w=sample(tip);w.tangent=Up;assert(!mark.begin(w));
    w=sample(tip);w.incidence=1.1f;assert(!mark.begin(w));
}
static void armor(const Mesh& rest,WoundMark hit){
    CuirassSurface plate;
    Mesh bent;
    plate.damage.equip(1,1,ArmorPart::Cuirass);
    assert(plate.dent(rest,bent,hit));
    CuirassFinish mark;
    assert(mark.begin(hit));
    int samples=0,faces=0,burnished=0,groove=0,indices=0;
    float maxDepth=0,peak=0;
    for(int i=0;i<rest.size;i+=3){
        const auto* f=rest.data+i;
        const auto* b=bent.data+i;
        const int n=mark.divisions(f);
        if(!n)continue;
        ++faces;
        for(int j=0;j<3;++j)maxDepth=fmaxf(maxDepth,(b[j].p-f[j].p).len());
        CuirassFinish::grid(n,[&](V w){
            auto blend=[&](V a,V c,V d){return a*w.x+c*w.y+d*w.z;};
            const V p=blend(f[0].p,f[1].p,f[2].p);
            const V q=blend(b[0].p,b[1].p,b[2].p);
            const V unit=blend(b[0].n,b[1].n,b[2].n).unit();
            CuirassFinish::Finish coat{0x212329,unit,.19f};
            mark.apply(p,coat);
            if(coat.metal>.3f)++burnished;
            if((coat.color&255)<25)++groove;
            assert(dot(unit,coat.direction)>.87f);
            peak=fmaxf(peak,(q-p).len());
            ++samples;
        },[&](int,int,int){indices+=3;});
    }
    std::printf("%s faces %d vertices %d indices %d bright %d deep %d peak %.4f mm\n",
        mark.point?"spear":"mace",faces,samples,indices,burnished,groove,peak*1000);
    assert(faces>0&&samples<=CuirassFinish::Limit&&burnished>8&&groove>8);
    assert(peak>0&&fabsf(peak-maxDepth)<1.e-6f);
}
int main(){
    verifyGrid();
    for(bool tip:{false,true})for(float sign:{-1.f,1.f})crossSection(tip,sign);
    Mesh rest;
    Harness::cuirass(rest,true,0);
    auto w=sample(true);
    w.point={.257f/1.04f,.025f/1.04f,(.043f-.012103f)/1.098f};
    w.normal=V{.844f*1.04f,-.534f*1.04f,-.042f*1.098f}.unit();
    w.relative={-1.73f,.12f,.55f};
    w.tangent=(w.relative-w.normal*dot(w.relative,w.normal)).unit();
    armor(rest,w);
    for(bool tip:{true,false})for(float y:{-.08f,0.f,.08f})for(float face:{1.f,-1.f}){
        w=sample(tip);
        w.point={.13f*face,y,.13f};
        w.normal={face,0,0};w.tangent={0,1,0};w.relative={-7*face,2.f,.43f};
        assert(CuirassSurface::project(rest,w));
        armor(rest,w);
    }
}
