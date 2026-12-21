#include "../Source/BBAEBIUS/BloodReceiver.h"
#include <cstdio>
#include <cassert>
using namespace Sand;
static BloodReceiver panel(float x){
    BloodReceiver s;
    for(int i=0;i<64;++i)for(int j=0;j<41;++j){
        V a{x,i*.02f-.55f,j*.02f-.37f},b=a+V{0,.02f,0};
        V c=b+Up*.02f,d=a+Up*.02f;
        s.tris.push_back({a,b,c});s.tris.push_back({a,c,d});
    }
    s.seal();return s;
}
int main(){
    auto skin=panel(0),armour=panel(.014f),shield=panel(.35f);
    for(int hz:{30,60,120}){
        const float dt=1.f/hz;
        V a={1.f,.011f,.1f};
        int hit=0;
        while(a.x>=0){
            const V b=a+V{-7.f,.08f,.21f}*dt;
            SurfaceHit h;
            if(skin.cast(h,a,b))hit=1;
            if(armour.cast(h,a,b))hit=2;
            if(shield.cast(h,a,b))hit=3;
            if(hit){
                assert(hit==3&&fabsf(h.point.x-.35f)<.0001f&&h.normal.x>.99f);
                BloodReceiver::Mark spot;
                shield.stamp(spot,h,b-a,Up*-1,.024f,8551);
                assert(spot.strength>0);
                spot.ageBy(.15f,0);
                V offset{.24f,.45f,.9f};Mesh m;
                spot.draw(m,[&](V p){return offset+p;});assert(m.size>=24);
                for(int i=0;i<m.size;++i){
                    const float lift=m.data[i].p.x-offset.x-.35f;
                    assert(lift>.0008f&&lift<.001f);
                    assert(m.data[i].n.x>.99f);
                }
                for(int i=0;i<hz*50;++i)spot.ageBy(dt,0);
                assert(spot.strength>0);
                for(int i=0;i<hz*12;++i)spot.ageBy(dt,.97f);
                assert(!spot.strength);
                break;
            }
            a=b;
        }
        assert(hit);
    }
    SurfaceHit h;
    assert(!skin.cast(h,{3,1.5f,2},{0,0,.72f}));
    assert(!skin.cast(h,{.5f,0,0},{1,0,0}));
    assert(skin.cast(h,{1,.12f,0},{-.1f,0,0}));
    assert(armour.cast(h,{1,.12f,0},{-.1f,0,0}));
    assert(!skin.cast(h,{1,.12f,0},{-.1f,0,0}));
    puts("Spatter: nearest of 15,744 triangles, backfaces, moving print and rain at 30/60/120 Hz OK");
}
