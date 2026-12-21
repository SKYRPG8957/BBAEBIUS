#include "../Source/BBAEBIUS/Galea.h"
#include <cassert>
#include <cmath>
#include <cstdio>
using namespace Sand;
int main(){
    Mesh model;
    float top[5]={};
    for(int style=0;style<5;style++){
        Galea fit(style);
        for(bool scarf:{false,true}){
            model.size=0;
            if(scarf)fit.focale(model);
            else fit.helmet(model);
            int slivers=0,centre=0;
            float width=0;
            assert(model.size%3==0&&model.size>10000&&model.size<280000);
            for(int i=0;i<model.size;i++){
                const auto& v=model.data[i];
                assert(std::isfinite(v.p.len())&&std::isfinite(v.n.len()));
                assert(v.p.len()<.62f);
                width=std::fmax(width,std::fabs(v.p.y));
                if(i%3==0){
                    auto b=model.data[i+1].p-v.p,c=model.data[i+2].p-v.p;
                    slivers+=cross(b,c).len()<1.e-11f;
                }
                if(scarf){
                    if(v.p.len()<.1f)centre++;
                    assert(v.p.z<.109f);
                }else{
                    top[style]=std::fmax(top[style],v.p.z);
                    assert(v.p.z>-.095f);
                    // Keep the nose, both pupils and mouth visible from the front.
                    if(v.p.x>.08f&&v.p.z<.075f&&v.p.z>-.05f)assert(std::fabs(v.p.y)>.049f);
                }
            }
            assert(width>(scarf?.26f:.101f));
            if(scarf)assert(centre>50);
            assert(slivers==0);
            std::printf("Galea %d %s %d triangles, width %.3f m, slivers %d\n",style,scarf?"scarf":"helmet",model.size/3,width*2,slivers);
        }
        for(int j=0;j<style;j++)assert(std::fabs(top[j]-top[style])>.003f);
    }
}
