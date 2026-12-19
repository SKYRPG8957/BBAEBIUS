#define BBAEBIUS_MERCHANT_FIT_ONLY
#include "../Source/BBAEBIUS/ArmoryScene.inl"
#include <cassert>
#include <cstdio>
using namespace Sand;
using namespace Sand::Shop;
int main(){
    Mesh m,pads;
    Merchant::wallRail(m);assert(m.size>=600);
    float previous=-4.3f;
    for(int id:Visit::slots){
        Merchant::wallPiece(m,pads,id);
        float x0=0,x1=-5,y1=-4,z0=4,z1=0;
        assert(m.size>200&&m.size%3==0);
        for(int j=0;j<m.size;++j){
            V p=m.data[j].p;
            assert(p.x>previous&&p.y>=-2.348f&&p.y< -1.98f);
            assert(p.z>=2.0f&&p.z<=2.90f&&p.x<-.96f);
            x0=fminf(p.x,x0);x1=fmaxf(p.x,x1);y1=fmaxf(p.y,y1);
            z0=fminf(p.z,z0);z1=fmaxf(p.z,z1);
        }
        if(id==Armorer::Shield)assert(z1-z0>.78f&&y1+2.346f<.26f);
        assert(fabsf((x1+x0)*.5f-Visit::peg(id))<.001f);
        printf("slot %d faces %d width %.3f depth %.3f height %.3f\n",id,m.size/3,x1-x0,2.346f+y1,z1-z0);
        previous=x1+.02f;
    }
    Merchant::wallPiece(m,pads,Armorer::Pass);assert(!m.size);
}
