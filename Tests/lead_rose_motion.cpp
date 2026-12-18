#include "../Source/BBAEBIUS/RoseGarland.h"
#include <cassert>
#include <cmath>
#include <cstdio>

using namespace Sand;
int main(){
    float minWreath=10,minSpray=10,minColor=1;
    int maxTriangles=0;
    for(int lod=0;lod<3;++lod)for(unsigned dye=0;dye<5;++dye)for(bool ring:{false,true}){
        Mesh mesh;
        const auto anchor=VictoryFlowers::bind(mesh,ring,lod,dye);
        assert(mesh.size%3==0&&mesh.size/3<8200);
        if(mesh.size/3>maxTriangles)maxTriangles=mesh.size/3;
        float span=0;
        int light=0;
        for(int i=0;i<mesh.size;++i){
            const auto& v=mesh.data[i];
            assert(std::isfinite(v.p.len())&&fabsf(v.n.len()-1)<.0002f);
            assert(v.color!=Gold&&v.color!=Brass&&v.color!=Silver&&v.color!=Iron);
            if(i%3==0){
                const auto area=cross(mesh.data[i+1].p-v.p,mesh.data[i+2].p-v.p);
                assert(area.len()>1.e-9f&&dot(area,v.n)>0);
            }
            span=fmaxf(span,std::hypot(v.p.x,v.p.y));
            light+=int((v.color>>16)>=210&&((v.color>>8)&255)>80);
        }
        const float fraction=float(light)/mesh.size;
        minColor=fminf(minColor,fraction);
        if(ring)minWreath=fminf(minWreath,span);
        else minSpray=fminf(minSpray,span);
        const auto axis=V{3,4,-.2f};
        for(int k=0;k<=36;++k){
            const float angle=k*Tau/36;
            const auto pose=VictoryFlowers::pose(ring,axis,angle,3,0);
            assert(fabsf(pose.x.len()-1)<.0001f&&fabsf(pose.y.len()-1)<.0001f);
            assert((cross(pose.x,pose.y)-pose.z).len()<.0002f);
            assert(fabsf(dot(pose.x,pose.y))<.0002f);
            if(ring)assert(pose.z.z<.76f&&pose.z.z>.25f);
            const float support=-roseLowest(mesh,anchor.pivot,pose.vertical());
            for(int i=0;i<mesh.size;i+=11){
                const V p=pose.turn(mesh.data[i].p-anchor.pivot);
                assert(std::abs((mesh.data[i].p-anchor.pivot).len()-p.len())<.00001f);
                assert(p.z+support>=-.00001f);
            }
            const auto rest=VictoryFlowers::pose(ring,axis,angle,0,1);
            const auto late=VictoryFlowers::pose(ring,axis,angle,0,2);
            assert((rest.x-late.x).len()<.00001f&&(rest.z-late.z).len()<.00001f);
            if(ring)assert(rest.z.z==1);
        }
    }
    std::printf("Victory W1 radius spray %.3fm wreath %.3fm min warm vertices %.3f peak triangles %d\n",
        minSpray,minWreath,minColor,maxTriangles);
    std::fflush(stdout);
    assert(minSpray>.123f&&minWreath>.185f&&minColor>.07f);
}
