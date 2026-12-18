#include "../Source/BBAEBIUS/ArmorResponse.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

using namespace Sand;
using Shape = ArmorResponse::Profile;

static Contact contact(V velocity, bool shield=false){
    Contact c;
    c.time=.25f;c.bone=2;c.zone=Chest;c.normal=Up;c.relative=velocity;
    c.shield=shield;c.point=shield?V{.24f,0,.08f}:V{};
    return c;
}

static ArmorResponse strike(V v, Shape shape, bool shield=false){
    ArmorResponse a;
    a.equip(13,2,shield?ArmorPart::Shield:ArmorPart::Cuirass);
    const auto c=contact(v,shield);
    assert(a.strike(13,2,1,c,.95f,shape));
    assert(!a.strike(13,2,1,c,.95f,shape));
    return a;
}

static int rebuild(const ArmorResponse& a,const Mesh& rest,Mesh& result){
    assert(a.rebuild(rest,result,.0018f));
    int changed=0;
    for(int i=0;i<result.size;++i){
        const auto& v=result.data[i];
        const auto& p=rest.data[i].p;
        assert(v.p.x==p.x&&v.p.y==p.y&&v.p.z<=0&&v.p.z>=-.001801f);
        assert(v.n.unit().z>.99f);
        if(v.p.z<-.000001f)++changed;
    }
    return changed;
}

int main(){
    const V slope={9,0,-7},reverse={-9,0,-7};
    const auto broad=strike(slope,Shape::Broad);
    const auto round=strike({0,0,-7},Shape::Point);
    auto point=strike(slope,Shape::Point);
    const auto mirror=strike(reverse,Shape::Point);
    Mesh grid,crush,hole,rake,back;
    for(int y=-15;y<15;++y)for(int x=-15;x<15;++x){
        const V p{x*.004f,y*.004f,0};
        const V i{.004f,0,0},j{0,.004f,0};
        grid.quad(p,p+i,p+i+j,p+j,Iron);
    }
    const int wide=rebuild(broad,grid,crush);
    const int slim=rebuild(round,grid,hole);
    const int drawn=rebuild(point,grid,rake);
    assert(rebuild(mirror,grid,back)==drawn);
    assert(slim>0&&slim<drawn&&drawn*3<wide);
    int ahead=0,behind=0;
    for(int i=0;i<grid.size;++i){
        const V p=grid.data[i].p;
        const auto& d=rake.data[i];
        const float expected=mirror.sample({-p.x,p.y,0},.0018f).offset.z;
        assert(fabsf(d.p.z-expected)<1.e-8f);
        if(fabsf(p.y)>.019f)assert(d.p.z==0);
        if(d.p.z<-.000001f)++(p.x>0?ahead:behind);
        if(p.len()==0)assert(hole.data[i].p.z<d.p.z&&d.p.z<crush.data[i].p.z);
    }
    assert(ahead>behind);
    // Keep the original broad response and 1.8 mm clearance. A point
    // concentrates the same blow without widening its contact patch.
    const float fixed=.0018f;
    const float broadLoad=.55f*.95f;
    assert(fabsf(broad.sample({},fixed).offset.len()-fixed*broadLoad)<1.e-8f);
    assert(round.sample({.020f,0,0},fixed).offset.len()==0);
    const auto gentle=strike({0,0,-1},Shape::Point);
    assert(gentle.sample({},fixed).offset.len()<round.sample({},fixed).offset.len());
    assert(point.sample({},fixed).offset.len()<fixed);
    for(const auto* field:{&round,&mirror,&gentle}){
        const float outside=field->sample({},fixed).offset.len();
        const float inside=field->sample({0,0,-.006f},fixed).offset.len();
        assert(inside>0&&inside<outside*.5f);
        assert(field->sample({},0).offset.len()==0);
    }
    // A polished dome is smooth through an entry, including the shared
    // corners where two adjacent triangles could have different normals.
    for(int i=0;i<grid.size;++i){
        const V p=grid.data[i].p;
        grid.data[i].n=V{p.x,p.y+.32f,1}.unit();
    }
    assert(point.rebuild(grid,rake,.0018f));
    int slopes=0;
    for(int i=0;i<grid.size;i+=6){
        assert((rake.data[i].n-rake.data[i+3].n).len()==0);
        assert((rake.data[i+2].n-rake.data[i+4].n).len()==0);
        const auto& v=rake.data[i];
        assert(v.n.y>.19f&&dot(v.n,grid.data[i].n)>.985f);
        if((v.n-grid.data[i].n).len()>.001f)++slopes;
    }
    assert(slopes>12);
    assert(point.strike(13,2,2,contact(slope),.95f,Shape::Point)&&point.count==1);
    assert(point.strike(13,2,3,contact(reverse),.95f,Shape::Point)&&point.count==2);
    assert(point.strike(13,2,4,contact(reverse),.95f)&&point.count==3);
    assert(point.sample({},.0018f).offset.len()<=.001801f);
    point.equip(14,3,ArmorPart::Cuirass);
    assert(!point.count&&!point.sample({},.0018f).wear);
    // A weapon hint must never change the original shield response.
    const auto shield=strike(slope,Shape::Broad,true);
    const auto hinted=strike(slope,Shape::Point,true);
    for(int i=0;i<grid.size;++i){
        const V p=grid.data[i].p+V{.24f,0,.08f};
        const auto a=shield.sample(p,.005f),b=hinted.sample(p,.005f);
        assert(a.wear==b.wear&&(a.offset-b.offset).len()==0);
    }
    std::printf("Moved corners broad %d, normal point %d, oblique %d, leading %d, trailing %d, shield unchanged %d\n",
                wide,slim,drawn,ahead,behind,grid.size);
}
