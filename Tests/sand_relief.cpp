#include "../Source/BBAEBIUS/Fieldstone.h"
#include <cassert>
#include <cstdio>
#include <algorithm>
int main(){
    using namespace Sand;
    Footing::Terrain terrain;
    assert(terrain.sand(455,214)==0);
    terrain.shapeSand();
    Gravel::Surface floor;
    floor.fixed=&terrain;
    float low=0,high=0,maxSlope=0;
    V normal;
    for(int j=-1050;j<=1050;j+=23)for(int i=-1450;i<=1450;i+=19){
        float h=Harena::bed(float(i),float(j));
        assert(std::isfinite(h));
        low=std::min(h,low);high=std::max(h,high);
        auto patch=terrain.nearby(float(i),float(j));
        assert(patch.shaped&&std::abs(patch.height(float(i),float(j))-h)<.0001f);
        auto g=Harena::slope(float(i),float(j));
        maxSlope=std::max(maxSlope,std::sqrt(g.x*g.x+g.y*g.y));
        float rest=floor.support({i*.01f,j*.01f,0},normal,.032f);
        assert(std::abs(100*rest-h)<.001f&&normal.z>.98f);
    }
    assert(low<-1&&high>1&&maxSlope>.015f&&maxSlope<.15f);
    assert(Harena::bed(12300,0)==0);
    terrain.add({300,280,1,0,4,4,1.23f});
    float h=terrain.sand(300,280);
    assert(std::abs(terrain.nearby(300,280).height(300,280)-(h+1.23f))<.0001f);
    assert(std::abs(floor.support({3,2.8f,0},normal,.032f)*100-(h+1.23f))<.001f);
    floor.bridge=true;
    assert(floor.support({-1,0,DeckZ},normal,.032f)==DeckZ);
    for(bool loose:{false,true}){
        Dice random;random.seed=57163;
        int inside=0,wall=0,count=0;
        Harena::fragments([&](){return random.roll();},loose,[&](const Harena::Fragment& piece){
            float r=std::hypot(piece.x,piece.y);
            assert(r>365&&r<11900&&piece.width>1.5f&&piece.width<=10.81f);
            if(r<1200)++inside;
            if(r>10500)++wall;
            if(r<1250)assert(fabsf(piece.y)>160);
            ++count;
        });
        assert(wall*2>count&&inside<=(loose?5:28));
        std::printf("loose=%d count=%d wall=%d centre=%d\n",int(loose),count,wall,inside);
    }
    std::printf("sand %.3f..%.3f cm peak grade %.3f\n",low,high,maxSlope);
}
