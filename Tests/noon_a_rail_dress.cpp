#define BBAEBIUS_NECK_GEOMETRY_ONLY
#include "../Source/BBAEBIUS/Performer.inl"
#undef BBAEBIUS_NECK_GEOMETRY_ONLY
#include "../Source/BBAEBIUS/RailDress.inl"
#include <cassert>
#include <cstdio>
#include <set>

using namespace Sand;
static void cloth(const Mesh& m,const RailDress::Palette& palette){
    assert(m.size>1200&&m.size%3==0&&m.size<8500);
    for(int i=0;i<m.size;++i){
        const auto& vert=m.data[i];
        assert(std::isfinite(vert.p.len())&&fabsf(vert.n.len()-1.f)<.001f);
        assert(fabsf(vert.p.y)<.39f&&fabsf(vert.p.x)<.36f&&fabsf(vert.p.z)<.669f);
        assert(palette.rgb(vert.color)>0x101010);
        if(i%3!=0)continue;
        const auto& a=m.data[i];const auto& b=m.data[i+1];const auto& c=m.data[i+2];
        const V n=cross(b.p-a.p,c.p-a.p);
        assert(n.len()>1.e-8f);
        assert(dot(n,a.n+b.n+c.n)>0);
    }
}
int main(){
    int maxTotal=0,wraps=0,caps=0,clasps=0;
    std::set<unsigned> dyePairs;
    float low=2,high=0,narrow=2,broad=0;
    for(int id=0;id<AudienceSeats::Front;id++){
        const auto d=RailDress::cut(id);
        const auto recycled=RailDress::cut(id+RailAct::Pool);
        assert(d.slot==recycled.slot&&d.build==recycled.build&&d.side==recycled.side);
        assert(RailAct::style(id)==RailAct::style(id+RailAct::Pool));
        const auto pal=RailDress::Palette(id);
        dyePairs.insert((pal.rgb(RailDress::Flax)*477u)^pal.rgb(RailDress::Wrap));
        if(id>=RailAct::Pool)continue;
        wraps+=d.drape;caps+=d.shawl;clasps+=d.clasp;
        low=fminf(low,d.drop);high=fmaxf(high,d.drop);
        narrow=fminf(narrow,d.build);broad=fmaxf(broad,d.build);
        Mesh upper,lower;
        d.upper(upper);d.lower(lower);
        cloth(upper,pal);cloth(lower,pal);
        if(upper.size+lower.size>maxTotal)maxTotal=upper.size+lower.size;
        for(int j=0;j<120;++j){
            const float a=Tau*j/120;
            assert(d.skirt(a,1).z<-.245f&&d.skirt(a,1).z>-.67f);
            assert(d.body(a,1).z+.174f<d.belt(a,0).z-.035f);
            assert(d.skirt(a,0).z>d.belt(a,0).z);
            assert((d.body(a,.25f-.0001f)-d.body(a,.25f+.0001f)).len()<.001f);
            assert((d.body(a,.50f-.0001f)-d.body(a,.50f+.0001f)).len()<.001f);
        }
    }
    assert(wraps>=10&&caps>=9&&clasps>=10&&dyePairs.size()>300);
    assert(high-low>.215f&&broad-narrow>.089f&&maxTotal<12000);
    std::printf("28 bodies, %d draped, %d mantles, %d clasps, %zu palettes, <=%d triangles per body\n",
        wraps,caps,clasps,dyePairs.size(),maxTotal/3);
}
