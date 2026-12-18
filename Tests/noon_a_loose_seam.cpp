#define BBAEBIUS_NECK_GEOMETRY_ONLY
#include "../Source/BBAEBIUS/Performer.inl"
#undef BBAEBIUS_NECK_GEOMETRY_ONLY
#define BBAEBIUS_GRIP_TEST
#include "../Source/BBAEBIUS/Armory.inl"
#undef BBAEBIUS_GRIP_TEST
#include <cassert>
#include <cstdio>
#include <initializer_list>

using namespace Sand;
namespace {
// Direct triangle rays, independent of the sleeve's section extraction.
float hit(const Mesh& m,V origin,V dir){
    float best=1.f;
    for(int i=0;i<m.size;i+=3){
        const auto* v=m.data+i;
        const V e=v[1].p-v[0].p,f=v[2].p-v[0].p;
        const V h=cross(dir,f),q=origin-v[0].p,k=cross(q,e);
        const float det=dot(e,h);
        if(fabsf(det)<1.e-11f)continue;
        const float a=dot(q,h)/det,b=dot(dir,k)/det,t=dot(f,k)/det;
        if(a>=-.0001f&&b>=-.0001f&&a+b<=1.0001f&&t>=0.f)best=fminf(t,best);
    }
    return best;
}
void inspect(School school,V socket){
    constexpr float radius=.060f;
    const V arm=V{-.037f,-.082f,-.297f}.unit();
    const V n=(arm*.61f+socket*.52f).unit()*(-1);
    const V x=cross(n,V{1,0,0}).unit(),y=cross(n,x);
    const auto cut=RivalDress::cut(school,0);
    Mesh base;
    cut.shoulder(base,-1.f);
    for(float angle:{0.f,.77f,1.8f,3.24f}){
        const V tangent=x*cosf(angle)+y*sinf(angle);
        LooseSleeve::Mouth mouth;
        assert(mouth.sample(n,tangent,radius));
        Mesh patch,loose,collar;
        assert(WoundSurface::append(patch,n*LooseSleeve::Seat,n,tangent,Arm,.9f,false,radius,true,true));
        assert(LooseSleeve::open(base,n,arm,cut,radius,loose,collar,tangent));
        int outside=0,inside=0;
        for(int k=0;k<loose.size;++k){
            const Vertex v=loose.data[k];
            if(v.color!=shade(cut.cloth,.54f))continue;
            const V radial=v.p-n*dot(v.p,n);
            const float r=hit(patch,n*dot(v.p,n),radial.unit());
            const float overlap=r-radial.len();
            assert(fabsf(overlap)<.003f);
            inside+=overlap>.0015f;outside+=overlap<-.0015f;
        }
        assert(inside>64&&outside>64);
        float low=1.f,high=0.f;
        for(int j=0;j<128;++j){
            const float a=Tau*(j+.31f)/128.f;
            const V u=x*cosf(a)+y*sinf(a);
            const float r=hit(patch,n*mouth.depth,u);
            assert(r>.040f&&r<.064f&&fabsf(r-mouth.reach(u))<.00001f);
            low=fminf(low,r);high=fmaxf(high,r);
            // Check for open daylight just outside the exposed wall.
            for(float delta:{.0005f,.004f}){
                const float depth=hit(loose,n*.030f+u*(r+delta),n*(-1));
                assert(depth>.014f&&depth<.034f);
            }
        }
        assert(high-low>.010f);
    }
    Mesh bad,other;
    assert(!LooseSleeve::open(base,n,arm,cut,radius,bad,other,n)&&!bad.size&&!other.size);
}
}
int main(){
    // Aggregate upper-arm envelope in metres, without a character asset.
    constexpr float width[]={.0726f,.0769f,.0808f,.0838f,.0868f,.0884f,.0892f};
    constexpr float z[]={.070f,.080f,.090f,.100f,.110f,.120f,.125f};
    for(int i=0;i<7;++i){
        Vertex v{{.078f,0,z[i]},{1,0,0},0};
        const auto cloth=LooseSleeve::drape(v,Up);
        const auto trim=LooseSleeve::drape(v,Up,true);
        assert(cloth.p.x>width[i]+.001f&&trim.p.x>=cloth.p.x&&trim.p.x<.093f);
        assert(fabsf(cloth.p.z-z[i])<1.e-6f&&fabsf(cloth.n.len()-1)<.0001f);
    }
    for(School school:{School::Open,School::Retiarius,School::Murmillo}){
        inspect(school,V{-.017f,-.207f,-.043f}.unit());
        inspect(school,V{.21f,-.91f,.27f}.unit());
        inspect(school,V{-.58f,-.77f,-.25f}.unit());
        inspect(school,V{-.037f,-.082f,-.297f}.unit());
        std::printf("school %d, 16 orientations with continuous lining\n",int(school));
    }
}
