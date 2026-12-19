#include "../Source/BBAEBIUS/FieldCuirass.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>

namespace {
using namespace Sand;
using Plates=FieldCuirass;
using Face=std::array<unsigned,21>;
using Geometry=std::vector<Face>;
// Compare oriented triangles including repeated faces, exact positions,
// per-vertex normals and colours. The section order alone may differ.
void add(Geometry& out,const Mesh& m){
    static_assert(sizeof(float)==sizeof(unsigned));
    assert(m.size%3==0);
    for(int i=0;i<m.size;i+=3){
        Face face{};
        for(int j=0;j<3;++j){
            const auto& v=m.data[i+j];
            const float values[]={v.p.x,v.p.y,v.p.z,v.n.x,v.n.y,v.n.z};
            std::memcpy(&face[j*7],values,sizeof(values));
            face[j*7+6]=v.color;
        }
        out.push_back(face);
    }
}
void check(int hero,int variant){
    const int gear=ArenaKit::pack(hero,0,variant);
    const int style=hero==ArenaKit::Minwoo?-1:hero;
    Plates sections;
    Mesh clean;
    ArenaWear::chest(clean,style,gear,true,0);
    assert(!sections.prepare(clean,style,0,true));
    assert(sections.prepare(clean,style,gear,true));
    int stored=0,whole=0;
    for(const auto& part:sections.parts)stored+=part.size;
    for(int stage=0;stage<4;++stage){
        Mesh direct;
        ArenaWear::chest(direct,style,gear,true,stage);
        whole+=direct.size;
        Geometry expected,actual;
        add(expected,direct);
        for(int i=0;i<Plates::Count;++i)
            if(Plates::visible(i,stage))add(actual,sections.parts[i]);
        std::sort(expected.begin(),expected.end());
        std::sort(actual.begin(),actual.end());
        assert(expected==actual);
    }
    assert(stored<whole*.60f&&sections.parts[Plates::Common].size>.75f*clean.size);
    std::printf("field shell %d/%d: %d of %d vertices, all 4 stages identical\n",hero,variant,stored,whole);
}
}
int main(){
    for(int hero=0;hero<Sand::ArenaKit::Count;++hero)
        for(int variant=0;variant<Sand::ArenaKit::Variants;++variant)check(hero,variant);
}
