#include "../Source/BBAEBIUS/CuirassContact.inl"
#include "../Source/BBAEBIUS/Harness.h"
#include <cassert>
#include <cstdio>
#include <vector>

using namespace Sand;

int main(){
    int comparisons=0,merged=0;
    for(bool armored:{false,true}){
        Mesh rest,complete,partial;
        Harness::cuirass(rest,armored,0);
        std::vector<Tint> base(rest.size);
        for(int i=0;i<rest.size;++i)base[i]=rest.data[i].color;
        auto fullColor=base,nearColor=base;
        CuirassSurface full,nearby;
        full.damage.equip(14,2,ArmorPart::Cuirass);
        nearby.damage.equip(14,2,ArmorPart::Cuirass);
        for(unsigned i=0;i<32;++i){
            WoundMark w;
            w.kind=i%2?WoundKind::Puncture:WoundKind::Bruise;
            w.action=i%2?Thrust:Smash;w.serial=i+1;
            w.layer=armored?WoundLayer::Plate:WoundLayer::Leather;
            w.normal=dir(Tau*(i%4==3?i-1:i)/32);
            w.zone=Chest;w.bone=2;
            w.relative=w.normal*(-8);w.tangent=w.normal.right();
            w.point=w.normal*.15f+Up*.05f;w.severity=.92f;w.depth=.72f;
            assert(CuirassSurface::project(rest,w));
            if(i%4==3){
                // A near-edge merge changes vertices up to another 12 mm
                // away from the later hit. Both triangle fields must agree.
                w.point=w.point+w.tangent*.0119f;++merged;
            }
            assert(full.dent(rest,complete,w));
            assert(nearby.dent(rest,partial,w,true));
            assert(full.damage.count==nearby.damage.count&&partial.size==rest.size);
            assert(full.imprint(rest,complete,w,fullColor.data(),rest.size)>0);
            assert(nearby.imprint(rest,partial,w,nearColor.data(),rest.size)>0);
            assert(!nearby.dent(rest,partial,w,true));
            for(int k=0;k<rest.size;++k){
                const auto& a=complete.data[k];const auto& b=partial.data[k];
                assert((a.p-b.p).len()==0&&(a.n-b.n).len()==0&&a.color==b.color);
                assert(fullColor[k]==nearColor[k]&&base[k]==rest.data[k].color);
            }
            ++comparisons;
        }
        assert(!CuirassSurface::updateNear(rest,rest,nearby.damage,{}));
        partial.size-=3;
        assert(!CuirassSurface::updateNear(rest,partial,nearby.damage,{}));
    }
    std::printf("%d independent full/partial rebuilds including %d boundary merges: all positions, normals and colours identical\n",comparisons,merged);
}
