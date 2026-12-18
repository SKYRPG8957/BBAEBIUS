#include "../Source/BBAEBIUS/ArmorerRoom.h"
#include <cassert>
#include <cstdio>

using namespace Sand;
namespace {
using Room=Shop::Interior::ShopRoom;
struct Hit {float t=100;Tint color=0;};
Hit first(const Mesh& mesh,V eye,V mark){
    const V ray=(mark-eye).unit();
    Hit result;
    for(int i=0;i<mesh.size;i+=3){
        const auto* v=mesh.data+i;
        const V a=v[0].p,b=v[1].p-a,c=v[2].p-a;
        const V h=cross(ray,c),d=eye-a;
        const float det=dot(b,h);
        if(fabsf(det)<1.e-9f)continue;
        const float x=dot(d,h)/det;
        if(x<0||x>1)continue;
        const V n=cross(d,b);
        const float y=dot(ray,n)/det;
        if(y<0||x+y>1)continue;
        const float t=dot(c,n)/det;
        if(t>.01f&&t<result.t)result={t,v[0].color};
    }
    return result;
}
float segment(V a,V b,V p){
    const V axis=b-a;
    return (p-a-axis*cap(dot(p-a,axis)/dot(axis,axis))).len();
}
float distance(V a,V b,V c,V p){
    const V ab=b-a,bc=c-b,ca=a-c;
    const V n=cross(ab,c-a);
    if(dot(cross(ab,p-a),n)>=0&&dot(cross(bc,p-b),n)>=0&&dot(cross(ca,p-c),n)>=0)
        return fabsf(dot(p-a,n))/n.len();
    return fminf(segment(a,b,p),fminf(segment(b,c,p),segment(c,a,p)));
}
}
int main(){
    Mesh m;Shop::buildRoom(m);
    // Sightlines from the pillow through the full room, not the
    // opening in isolation. Count the first visible face of each pane.
    int clear=0,total=0,glare=0;
    for(int x=-1;x<=1;++x)for(int y=-1;y<=1;++y){
        const V pillow={-3.83f+.032f*x,2.01f+.065f*y,.735f};
        for(int slot=0;slot<8;slot++)for(int row=0;row<5;++row){
            auto h=first(m,pillow,{-4.375f,.655f+.19f*slot,2.725f+.059f*row});
            clear+=h.color==0xcad7dc;++total;
        }
    }
    const auto pillow=first(m,{-3.29f,1.138f,1.25f},{-3.83f,2.02f,.58f});
    const auto latch=first(m,{-2.891f,1.982f,1.605f},{-3,2.405f,1.142f});
    const auto goods=first(m,{-1.525f,0,1.655f},{0,0,1.235f});
    float near[2]={9,9};
    for(int i=0;i<m.size;i+=3){
        const auto* t=m.data+i;
        const V a=t[0].p,b=t[1].p,c=t[2].p;
        assert(cross(b-a,c-a).len()>1.e-10f);
        for(int j=0;j<2;++j){
            const float d=distance(a,b,c,Shop::Light[j]);
            near[j]=fminf(near[j],d);
            if(d<.18f)++glare;
        }
    }
    Mesh work;
    Room top{work};top.counter();
    int pores=0,up=0,down=0;
    for(int i=0;i<work.size;i+=3){
        const auto* v=work.data+i;
        if(fabsf(v[0].p.z-Shop::Interior::Sill)>.00001f||v[0].p.x>0||
           fabsf(v[1].p.z-v[0].p.z)>.00001f||fabsf(v[2].p.z-v[0].p.z)>.00001f)continue;
        ++pores;
        up+=v[0].n.z>.999f;
        down+=v[0].n.z<-.999f;
    }
    std::printf("window %d/%d, nearest surfaces %.4f / %.4f m, inside emitter %d, worktop %d (%d up %d down), "
        "pillow %.3f, latch %.3f (%06x), window slot %.3f, %d triangles\n",
        clear,total,near[0],near[1],glare,pores,up,down,pillow.t,latch.t,latch.color,goods.t,m.size/3);
    std::fflush(stdout);
    assert(clear>=total*8/10&&glare==0&&near[0]>.20f&&near[1]>.20f);
    assert(pillow.t<1.35f&&latch.t<.71f&&latch.color==Brass&&goods.t>2.30f);
    assert(pores>210&&pores<1060&&up==pores&&!down);
}
