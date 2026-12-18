#define BBAEBIUS_NECK_GEOMETRY_ONLY
#include "../Source/BBAEBIUS/Performer.inl"
#undef BBAEBIUS_NECK_GEOMETRY_ONLY
#define BBAEBIUS_GRIP_TEST
#include "../Source/BBAEBIUS/Armory.inl"
#undef BBAEBIUS_GRIP_TEST
#include "../Source/BBAEBIUS/WoundSurface.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

using namespace Sand;
namespace {
bool blocked(const Mesh& m,V p,V ray){
    for(int i=0;i<m.size;i+=3){
        const V a=m.data[i].p,b=m.data[i+1].p-a,c=m.data[i+2].p-a;
        const V h=cross(ray,c),r=p-a,q=cross(r,b);
        const float det=dot(b,h);
        if(fabsf(det)<1.e-10f)continue;
        const float u=dot(r,h)/det,v=dot(ray,q)/det;
        if(u>=-.0001f&&v>=-.0001f&&u+v<=1.0001f&&dot(c,q)/det>.00001f)return true;
    }
    return false;
}
void inspect(School school,bool champion){
    const V upper{-.037f,-.082f,-.297f};
    const V axis=upper.unit(),socket=V{-.017f,-.207f,-.043f}.unit();
    const auto cut=RivalDress::cut(school,champion?RivalDress::Champion:0);
    Mesh intact,reference;
    cut.shoulder(intact,-1);cut.shoulder(reference,-1);
    const auto shape=LooseFit::fit({},upper,{{.21f,0,-.45f}},true,false,false);
    int prior=0,after=0,tested=0,largest=0;
    float before=0,over=0;
    auto excess=[&](V p){
        const V v=shape.box.point(p);
        return fmaxf(fabsf(v.x)-shape.half.x,fmaxf(fabsf(v.y)-shape.half.y,fabsf(v.z)-shape.half.z));
    };
    for(int i=0;i<intact.size;++i)before=fmaxf(before,excess(intact.data[i].p));
    for(V parent:{socket,V{.21f,-.91f,.27f}.unit(),V{-.58f,-.77f,-.25f}.unit(),axis}){
        const V n=(axis*.61f+parent*.52f).unit()*(-1);
        const V x=cross(n,V{1,0,0}).unit();
        const float radius=WoundSurface::radius(Arm);
        Mesh opened,patch,collar;
        assert(LooseSleeve::open(intact,n,axis,cut,radius,opened,collar));
        assert(WoundSurface::append(patch,{},n,x,Arm,.4f,false,radius,true,true));
        assert(opened.size>500&&opened.size%3==0&&opened.size<32768);
        if(opened.size>largest)largest=opened.size;
        int oldCloth=0,folds=0,oldPlate=0;
        for(int i=0;i<opened.size;i+=3){
            auto* v=opened.data+i;
            const V face=cross(v[1].p-v[0].p,v[2].p-v[0].p);
            assert(face.len()>1.e-10f&&dot(face,v[0].n+v[1].n+v[2].n)>=0);
            for(int k=0;k<3;++k){
                assert(fabsf(v[k].n.len()-1)<.0005f&&v[k].p.len()<.38f);
                over=fmaxf(over,excess(v[k].p));
                oldCloth+=v[k].color==cut.cloth;
                folds+=v[k].color==shade(cut.cloth,.54f);
                oldPlate+=v[k].color==cut.plate;
            }
        }
        assert(oldCloth>0&&folds>0);
        assert(oldPlate==0);
        assert(cut.left?(collar.size>0):!collar.size);
        int retained=0;
        for(int i=0;i<collar.size;i+=3){
            auto* v=collar.data+i;
            const V face=cross(v[1].p-v[0].p,v[2].p-v[0].p);
            assert(face.len()>1.e-10f&&dot(face,v[0].n+v[1].n+v[2].n)>=0);
            for(int k=0;k<3;++k){
                assert(fabsf(v[k].n.len()-1)<.0005f&&v[k].p.len()<.38f);
                assert(dot(v[k].p,n)>LooseSleeve::Seat);
                retained+=v[k].color==cut.plate;
            }
        }
        if(cut.left)assert(retained>0);
        for(int i=0;i<patch.size;i+=11){
            const V here=patch.data[i].p;
            if(dot(here,n)<-.007f)continue;
            for(float k:{-.64f,0.f,.64f}){
                const V eye=(n+x*k).unit();
                ++tested;
                prior+=blocked(intact,here,eye);
                after+=blocked(opened,here+n*LooseSleeve::Seat,eye);
                assert(!blocked(collar,n*LooseSleeve::Seat-here,eye*(-1)));
            }
        }
    }
    assert(intact.size==reference.size);
    for(int i=0;i<intact.size;++i){
        const auto& a=intact.data[i];const auto& b=reference.data[i];
        assert(a.color==b.color&&(a.p-b.p).len()==0&&(a.n-b.n).len()==0);
    }
    std::printf("profile %d/%d vertices %d -> %d, occluded %d -> %d / %d, outside %.1f -> %.1f mm\n",
        int(school),int(champion),intact.size,largest,prior,after,tested,before*1000,over*1000);
    assert(prior>tested*9/10&&after==0);
    assert(over<.007f);
}
}
int main(){
    for(School school:{School::Open,School::Thraex,School::Slinger,School::Retiarius,
                        School::Hoplomachus,School::Secutor,School::Murmillo})inspect(school,false);
    inspect(School::Murmillo,true);
    Mesh m,f,c;
    const auto cut=RivalDress::cut(School::Open,0);
    cut.shoulder(m,-1.f);
    assert(!LooseSleeve::open(m,{},Up,cut,.06f,f,c)&&!f.size);
    assert(!LooseSleeve::open(m,Up,{},cut,.06f,f,c)&&!f.size);
    assert(!LooseSleeve::open(m,Up,Up,cut,0,f,c)&&!f.size);
    assert(!LooseSleeve::open(m,Up,Up,cut,.06f,m,c));
}
