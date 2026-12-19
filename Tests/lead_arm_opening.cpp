#define BBAEBIUS_NECK_GEOMETRY_ONLY
#include "../Source/BBAEBIUS/Performer.inl"
#undef BBAEBIUS_NECK_GEOMETRY_ONLY
#define BBAEBIUS_GRIP_TEST
#include "../Source/BBAEBIUS/Armory.inl"
#undef BBAEBIUS_GRIP_TEST
#include "../Source/BBAEBIUS/Harness.h"
#include <cassert>
#include <cstdio>
#include <limits>

namespace {
using namespace Sand;
// RIG 2,12,13,14 in spine_01 space. The desktop probe is geometric,
// not a claim about individual skinned pixels in an engine render.
constexpr V Joint{.004f,-.239f,.293f},Clavicle{.021f,-.032f,.336f},Elbow{-.033f,-.321f,-.004f};
constexpr V Side{0,-1,0};
const V Segment=(Elbow-Joint).unit();
const V Out=(Segment*.61f+(Joint-Clavicle).unit()*.52f).unit();
const V Along=cross(Up,Out).unit();
constexpr float R=WoundSurface::radius(Arm);
using Frame=ArmOpening::Frame;
struct Survey {
    int outfits=0,tests=0,visible=0;
    float least=1,most=0;
} results;

bool blocked(const Mesh& m,V p,V ray){
    for(int i=0;i<m.size;i+=3){
        const V a=m.data[i].p,e=m.data[i+1].p-a,f=m.data[i+2].p-a;
        const V h=cross(ray,f),q=p-a,k=cross(q,e);
        const float det=dot(e,h);
        if(fabsf(det)<1.e-11f)continue;
        const float u=dot(q,h)/det,v=dot(ray,k)/det;
        if(u>=-.0001f&&v>=-.0001f&&u+v<=1.0001f&&dot(f,k)/det>.00001f)return true;
    }
    return false;
}
ArmOpening sample(const Mesh& m){
    ArmOpening hole;
    for(int i=0;i<m.size;++i)hole.sample(m.data[i].p);
    return hole;
}

void inspect(int style,School kind,bool champion){
    Mesh metal;
    Harness::cuirass(metal,true,style);
    const auto cut=RivalDress::cut(kind,champion?RivalDress::Champion:0);
    const V scale=style<0?V{1,1,1}:V{cut.depth,cut.chest,1.098f};
    const V offset=style<0?V{}:Up*(.1235f*.098f);
    const auto hole=sample(metal);
    Frame seat;
    assert(hole.fit(scale,offset,Joint,Out,Along,seat));
    assert(dot(seat.normal,Side)>.94f&&fabsf(dot(seat.normal,seat.tangent))<.0001f);
    assert(fabsf(seat.tangent.len()-1)<.0001f&&fabsf(seat.normal.len()-1)<.0001f);
    assert(seat.point.z>.22f&&seat.point.z<.28f);
    const float depth=dot(seat.point-Joint,Side);
    results.least=fminf(results.least,depth);
    results.most=fmaxf(results.most,depth);
    assert(depth>.012f&&depth<.027f);
    const auto original=Joint-Out*LooseSleeve::Seat;
    assert(original.y>Joint.y&&original.z>seat.point.z+.04f);

    for(int i=0;i<metal.size;++i){
        auto& p=metal.data[i].p;
        p=offset+V{p.x*scale.x,p.y*scale.y,p.z*scale.z};
    }
    Mesh mantle,collar;
    if(style>=0){
        cut.mantle(mantle);
        for(int i=0;i<mantle.size;++i)mantle.data[i].p.z+=.356f;
        Mesh sleeve,detached;
        cut.shoulder(sleeve,-1);
        assert(LooseSleeve::open(sleeve,Out*(-1),Segment,cut,R,detached,collar,Along));
        for(int i=0;i<collar.size;++i)collar.data[i].p=collar.data[i].p+Joint;
    }
    Mesh patch;
    assert(WoundSurface::append(patch,seat.point,seat.normal,seat.tangent,Arm,3.85f,false,R,false,true));
    assert(patch.size==1920);
    // Check the actual socket, not an ideal disc. The existing backing
    // must enter the torso while the centre clears the bind-joint plane.
    const V centre=patch.data[0].p;
    assert(centre.y<Joint.y&&patch.data[patch.size-3].p.y>Joint.y);
    for(V view:{Side,V{.47f,-1,.16f},V{-.47f,-1,.16f}}){
        for(int i=0;i<32;i+=4){
            const V p=patch.data[i*33+4].p;
            const bool free=!blocked(metal,p,view)&&!blocked(mantle,p,view)&&!blocked(collar,p,view);
            ++results.tests;
            results.visible+=int(free);
            if(!free)std::printf("obstructed style=%d kind=%d champ=%d sample=%d m=%d yoke=%d collar=%d\n",
               style,int(kind),int(champion),i,int(blocked(metal,p,view)),int(blocked(mantle,p,view)),int(blocked(collar,p,view)));
        }
    }
    ++results.outfits;
}
void orientation(){
    Mesh m;
    Harness::cuirass(m,true,0);
    // Retain the measured seat even if a previous plate dent moved the
    // visible vertices by up to the existing 1.8 mm travel budget.
    for(int i=0;i<m.size;++i)m.data[i].p=m.data[i].p+m.data[i].n*.0018f;
    const auto hole=sample(m);
    for(int i=0;i<24;++i)for(int j=-6;j<=6;++j){
        const V direction=dir(i*Tau/24);
        const V n=direction*cosf(j*Tau/24)+Up*sinf(j*Tau/24);
        const V t=direction.right();
        Frame a,b;
        assert(hole.fit({1,1,1},{},Joint,n,t,a));
        assert(hole.fit({1,1,1},{},Joint,n,cross(t,n),b));
        assert((a.point-b.point).len()==0&&(a.normal-b.normal).len()==0);
        for(const auto& pose:{a,b}){
            assert(dot(pose.normal,Side)>.94f);
            assert(fabsf(dot(pose.normal,pose.tangent))<.0001f);
            assert(fabsf(pose.tangent.len()-1)<.0001f);
        }
    }
}
void guards(){
    const int slot=ImpactSite::select(Arm,false).slot;
    assert(ArmOpening::accepts(slot,true,false,true,65,0));
    for(const auto site:{ImpactSite::select(Arm,true),ImpactSite::select(Leg,false),ImpactSite::select(Leg,true),
                        ImpactSite::select(Head,false),ImpactSite::select(Chest,false)})
        assert(!ArmOpening::accepts(site.slot,true,false,true,65,0));
    assert(!ArmOpening::accepts(slot,false,false,true,65,0));
    assert(!ArmOpening::accepts(slot,true,true,true,65,0));
    assert(!ArmOpening::accepts(slot,true,false,false,65,0));
    assert(!ArmOpening::accepts(slot,true,false,true,19,0));
    assert(!ArmOpening::accepts(slot,true,false,true,65,1));
    Frame seat{{1,2,3},Side,Along};
    Mesh m;
    for(int style:{-1,0,2,4,5}){
        m.size=0;
        Harness::cuirass(m,style==5,style);
        assert(!sample(m).fit({1,1,1},{},Joint,Out,Along,seat));
    }
    m.size=0;Harness::cuirass(m,true,1);
    auto hole=sample(m);
    const float bad=std::numeric_limits<float>::quiet_NaN();
    assert(!hole.fit({1,bad,1},{},Joint,Out,Along,seat));
    assert(!hole.fit({1,1,1},{},Joint,Out,Out,seat));
    assert(!hole.fit({1,1,1},{},Joint,{0,bad,0},Along,seat));
    assert(!hole.fit({1,1,1},{},{0,.239f,.293f},Out,Along,seat));
    hole.rim[0]={};
    assert(!hole.fit({1,1,1},{},Joint,Out,Along,seat));
    assert(seat.point.x==1&&seat.point.y==2&&seat.point.z==3);
}
}
int main(){
    guards();orientation();
    inspect(-1,School::Open,false);
    for(int style=0;style<=4;++style){
        for(auto kit:{School::Open,School::Murmillo,School::Thraex,School::Hoplomachus,School::Secutor})
            inspect(style,kit,false);
        inspect(style,School::Murmillo,true);
    }
    std::printf("outfits=%d clear=%d/%d offset_cm=%.3f..%.3f\n",results.outfits,results.visible,results.tests,
        results.least*100,results.most*100);
    assert(results.outfits==31&&results.visible==results.tests);
}
