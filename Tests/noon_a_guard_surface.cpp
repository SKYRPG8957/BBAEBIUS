#include "../Source/BBAEBIUS/GladiatorGear.h"
#include "../Source/BBAEBIUS/GuardSurface.h"
#include <cassert>
#include <cstdio>
using namespace Sand;
static float coat(unsigned c){
    return c==Gilt||c==Steel||c==Brass||c==Iron||c==Edge||c==Gold||c==Silver||
        c==0x4c6657||c==0xdca14b||c==0xd9a65c||c==0x556274||c==0x9d6737?.79f:.03f;
}
static GuardSurface at(const Mesh& mesh,float x,float y){
    GuardSurface h({x,y,.16f});
    for(int i=0;i+2<mesh.size;i+=3){
        const auto* p=&mesh.data[i];
        h.face(p[0].p,p[1].p,p[2].p,coat(p[0].color),coat(p[1].color),coat(p[2].color));
    }
    return h;
}
int main(){
    Mesh mesh;
    secondaryGear(mesh,School::Open,-1);
    const auto hub=at(mesh,.01050f,.00226f),wood=at(mesh,.31349f,.00226f),edge=at(mesh,.32735f,.00226f);
    for(const auto& hit:{hub,wood,edge}){
        assert(hit.found&&hit.normal.z>0&&fabsf(hit.normal.len()-1)<.0001f);
        std::printf("x %.1f mm z %.2f mm metal %d\n",hit.point.x*1000,hit.point.z*1000,hit.metal);
    }
    assert(hub.metal&&!wood.metal&&edge.metal);
    assert(fabsf(hub.point.z-.193f)<.002f&&fabsf(wood.point.z-.08283f)<.002f);
    assert(!at(mesh,.5f,.6f).found);
    int checked=0;
    for(auto k:{School::Open,School::Thraex,School::Murmillo,School::Secutor}){
        for(int style=-1;style<5;++style){
            mesh.size=0;
            secondaryGear(mesh,k,style);
            for(int x=-4;x<=4;x++)for(int y=-1;y<=1;++y){
                auto h=at(mesh,.048f*x+.001f,.052f*y+.004f);
                assert(h.found&&h.normal.z>0);
                ++checked;
            }
        }
    }
    std::printf("%d painted front hits on authored shields\n",checked);
}
