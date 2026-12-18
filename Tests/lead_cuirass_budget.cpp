#include "../Source/BBAEBIUS/CuirassContact.inl"
#include "../Source/BBAEBIUS/Harness.h"
#include <cassert>
#include <cstdio>
#include <vector>

using namespace Sand;

static void widths(const Mesh& rest,bool plated){
    WoundMark mark;
    mark.kind=WoundKind::Puncture;mark.serial=1;
    mark.action=Thrust;mark.zone=Chest;mark.bone=2;
    mark.layer=plated?WoundLayer::Plate:WoundLayer::Leather;
    mark.point={-.15f,.059f,.123f};
    mark.normal={-1,0,0};mark.tangent={0,1,0};mark.relative={8,0,0};
    mark.severity=.93f;mark.depth=.9f;
    assert(CuirassSurface::project(rest,mark));
    Mesh forward,reverse,blunt;
    auto run=[&](Mesh& result,float sign,bool mace){
        auto w=mark;
        w.kind=mace?WoundKind::Bruise:WoundKind::Puncture;
        w.action=mace?Swing:Thrust;
        w.relative=w.normal*(-8)+w.tangent*(sign*8);
        w.incidence=-dot(w.normal,w.relative.unit());
        CuirassSurface shape;shape.damage.equip(18,2,ArmorPart::Cuirass);
        assert(shape.dent(rest,result,w,true));
        assert(shape.damage.count==1);
        int changed=0;
        for(int i=0;i<rest.size;++i){
            const auto& src=rest.data[i];
            const auto delta=result.data[i].p-src.p;
            if(delta.len()<=1.e-6f)continue;
            ++changed;
            assert(dot(delta,w.normal)<0&&delta.len()<.001801f);
            assert((src.p-w.point).len()<(mace?.0551f:.0421f));
        }
        return changed;
    };
    const int wide=run(blunt,1,true),first=run(forward,1,false),second=run(reverse,-1,false);
    assert(first&&second&&first<wide&&second<wide);
    int plus=0,minus=0;
    for(int i=0;i<rest.size;++i){
        const V p=rest.data[i].p;
        const float gain=(forward.data[i].p-p).len()-(reverse.data[i].p-p).len();
        if(fabsf(gain)<1.e-6f)continue;
        assert(gain*dot(p-mark.point,mark.tangent)>0);
        ++(gain>0?plus:minus);
    }
    assert(plus&&minus);
    std::printf("%s moved corners: broad %d, point %d/%d, changed side %d/%d\n",
        plated?"plate":"hide",wide,first,second,plus,minus);
}

int main(){
    int comparisons=0,merged=0;
    for(bool armored:{false,true}){
        Mesh rest,complete,partial;
        Harness::cuirass(rest,armored,0);
        widths(rest,armored);
        std::vector<Tint> base(rest.size);
        for(int i=0;i<rest.size;++i)base[i]=rest.data[i].color;
        auto fullColor=base,nearColor=base;
        CuirassSurface full,nearby;
        full.damage.equip(14,2,ArmorPart::Cuirass);
        nearby.damage.equip(14,2,ArmorPart::Cuirass);
        for(unsigned i=0;i<32;++i){
            WoundMark w;
            const bool point=((i/4)%2==0)^(i%4==1);
            w.kind=point?WoundKind::Puncture:WoundKind::Bruise;
            w.action=point?Thrust:Smash;w.serial=i+1;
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
            const int prior=full.damage.count;
            assert(full.dent(rest,complete,w));
            if(i%4==3)assert(full.damage.count==prior);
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
