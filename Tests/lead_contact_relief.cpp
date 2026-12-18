#include "../Source/BBAEBIUS/WoundPaint.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
#include <limits>

using namespace Sand;

struct Profile {
    float centre=1,forward=-1,back=-1,length=0,width=0;
    Tint inside=0;
    float rise() const { return fmaxf(forward,back)-centre; }
};

static Profile section(WoundKind kind,bool metal,float depth,float cosine,float direction,
                       WoundLayer layer=WoundLayer::Automatic){
    WoundMark mark;
    mark.layer=layer;
    mark.bone=2;mark.zone=Chest;mark.kind=kind;
    mark.severity=.85f;mark.depth=depth;mark.incidence=cosine;
    mark.swelling=kind==WoundKind::Bruise?.83f:0;
    const V p={-16,4,2};
    Mesh mesh;
    assert(WoundPaint::append(mesh,mark,p,Up,{direction,0,0},metal));
    assert(mesh.size==WoundPaint::Slices*WoundPaint::Strips*6);
    Profile result;
    for(int i=0;i<mesh.size;++i){
        const auto& v=mesh.data[i];
        const V d=v.p-p;
        assert(dot(v.n,Up)>0&&fabsf(v.n.len()-1)<.0001f&&d.len()<.105f);
        if(fabsf(d.x)<1.e-5f&&fabsf(d.y)<1.e-5f){
            result.centre=d.z;
            result.inside=v.color;
        }
        result.length=fmaxf(result.length,fabsf(d.x));
        result.width=fmaxf(result.width,fabsf(d.y));
        // Compare the two lips along the same line through the entry.
        if(i%3==1&&i/6%WoundPaint::Strips==WoundPaint::Strips/2){
            if(d.x>0)result.forward=fmaxf(result.forward,d.z);
            if(d.x<0)result.back=fmaxf(result.back,d.z);
        }
    }
    assert(result.centre>0&&result.centre<.001f);
    assert(result.rise()>.002f&&result.rise()<.024f);
    return result;
}

int main(){
    for(bool metal:{false,true}){
        const auto crush=section(WoundKind::Bruise,metal,.96f,1,1);
        const auto stab=section(WoundKind::Puncture,metal,.96f,1,1);
        assert(crush.width>2*stab.width&&crush.length>stab.length);
        for(WoundKind kind:{WoundKind::Bruise,WoundKind::Puncture}){
            const auto a=section(kind,metal,.96f,.46f,1);
            const auto b=section(kind,metal,.96f,.46f,-1);
            const auto c=section(kind,metal,.25f,.46f,1);
            const auto direct=section(kind,metal,.96f,1,1);
            assert(a.forward>a.back&&b.back>b.forward);
            assert(fabsf(a.forward-b.back)<1.e-5f&&a.width>c.width);
            if(kind==WoundKind::Puncture)assert(a.length>direct.length);
            std::printf("%s %s centre-to-rim %.2f mm, half-width %.2f mm\n",
                        metal?"metal":"skin",kind==WoundKind::Bruise?"blunt":"point",
                        direct.rise()*1000,direct.width*1000);
        }
    }
    const auto plate=section(WoundKind::Bruise,true,.96f,1,1);
    const auto skin=section(WoundKind::Bruise,false,.96f,1,1);
    assert(plate.inside!=skin.inside&&plate.rise()<skin.rise());
    const auto hide=section(WoundKind::Bruise,true,.96f,1,1,WoundLayer::Leather);
    const auto gap=section(WoundKind::Bruise,true,.96f,1,1,WoundLayer::Exposed);
    assert(hide.inside!=plate.inside&&hide.inside!=skin.inside&&gap.inside==skin.inside);
    WoundMark broken;broken.kind=WoundKind::Puncture;
    broken.depth=std::numeric_limits<float>::quiet_NaN();
    Mesh empty;
    assert(!WoundPaint::append(empty,broken,{},Up,{1,0,0},false)&&empty.size==0);
}
