#define BBAEBIUS_GRIP_TEST
#include "../Source/BBAEBIUS/Armory.inl"
#include <cassert>
#include <cstdio>
using namespace Sand;

int main(){
    int cases=0;
    for(auto kit:{School::Open,School::Thraex,School::Murmillo,School::Secutor,
                 School::Hoplomachus,School::Retiarius,School::Slinger})
    for(int style:{0,1,2,4})for(int gear:{0,1,2,3,16,17}){
        Mesh mesh;
        const bool club=BladeMount::mace(gear,style);
        primaryGear(mesh,kit,club);
        const int before=mesh.size;
        BladeMount::inlay(mesh,kit,gear,style);
        const bool hasLongBlade=kit==School::Murmillo||kit==School::Secutor||
            (kit==School::Open&&!club);
        assert((mesh.size>before)==(hasLongBlade&&(gear&1)));
        for(int i=before;i<mesh.size;++i){
            const auto& p=mesh.data[i].p;
            assert(fabsf(p.y)<.15f&&p.z<.78f);
        }
        ++cases;
    }
    std::printf("%d weapon/variant/upgrade combinations, straight inlays only\n",cases);
}
