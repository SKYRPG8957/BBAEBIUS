#include "../Source/BBAEBIUS/ShieldFracture.h"
#include "../Source/BBAEBIUS/GladiatorGear.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <limits>

using namespace Sand;
using Fracture=ShieldFracture;
using Result=GearStress::Result;

namespace {
double projected(const Mesh& m,Tint only=0){
    double area=0;
    for(int i=0;i<m.size;i+=3){
        auto* v=m.data+i;
        if(!only||v->color==only)area+=.5*fabsf(cross(v[1].p-v->p,v[2].p-v->p).z);
    }
    return area;
}
int count(const Mesh& m,Tint color){
    int n=0;for(int i=0;i<m.size;++i)n+=m.data[i].color==color;
    return n;
}
bool same(const Mesh& a,const Mesh& b){
    return a.size==b.size&&!std::memcmp(a.data,b.data,sizeof(Vertex)*a.size);
}
float checkSupport(const Fracture::Piece& piece,Dice& rng,int poses){
    assert(piece.hull.points.size()>=4);
    const Mesh& m=piece.mesh;
    float gap=0;
    for(int i=0;i<poses;++i){
        const auto axis=(dir(Tau*rng.roll())*(rng.roll()+.01f)+Up*(2*rng.roll()-1)).unit();
        float low=2;
        for(int j=0;j<m.size;++j)low=fminf(low,dot(m.data[j].p,axis));
        const float error=piece.hull.minHeight(axis)-low;
        assert(error>=-.000002f);
        gap=fmaxf(gap,error);
    }
    return gap;
}
struct Fixture {
    GearStress attacker{},defender{};
    GearStress::Input hit{};
    Fracture view;
    Fixture(School kit,V point,float speed){
        view.equip(1,12,kit);
        attacker.equip(1,0,11,1);defender.equip(1,1,0,12);
        hit.bout=1;hit.owner=0;hit.victim=1;hit.weaponId=11;hit.shieldId=12;
        hit.weapon=GearStress::Weapon::Mace;hit.kit=kit;
        hit.touch.time=.5f;hit.touch.shield=true;hit.touch.point=point;
        hit.touch.normal=Up;hit.touch.relative=Up*(-speed);
        hit.hand=point+V{-.81f,0,.09f};hit.tip=hit.hand+V{.94f,0,0};
    }
    Result contact(){
        ++hit.swing;
        const auto r=attacker.strike(defender,hit);
        assert(r.accepted&&hit.swing<16);
        assert(!view.record(2,12,hit.swing,r)&&!view.record(1,99,hit.swing,r));
        assert(view.record(1,12,hit.swing,r)&&!view.record(1,12,hit.swing,r));
        view.equip(1,12,hit.kit);
        return r;
    }
};

V exercise(School kit,int style,V point,float speed,int expected,bool distant=false,bool ally=false){
    Mesh rest,original,paint,damaged;
    secondaryGear(rest,kit,style,distant);secondaryGear(original,kit,style,distant);
    if(ally)for(auto* mesh:{&rest,&original})for(int i=0;i<mesh->size;++i){
        auto& c=mesh->data[i].color;if(c==Wine||c==0x16434b)c=0x175365;
    }
    Fixture f(kit,point,speed);
    auto& view=f.view;
    Fracture::Pieces parts;
    assert(!view.split(rest,parts,.004f)&&!parts.count);
    assert(!view.rebuild(rest,rest,.004f));
    assert(view.rebuild(rest,paint,.004f)&&same(rest,paint));
    auto r=f.contact();
    assert(!r.shieldBroke&&!view.split(rest,parts,.004f));
    while(!r.shieldBroke)r=f.contact();
    assert(!view.record(1,12,42,r));
    assert(view.rebuild(rest,paint,0)&&view.rebuild(rest,damaged,.004f));
    assert(paint.size==damaged.size&&damaged.size>=rest.size);
    float maxDepth=0;
    int chips=0;
    for(int i=0;i<paint.size;++i){
        const auto& a=paint.data[i];const auto& b=damaged.data[i];
        const float depth=(a.p-b.p).len();
        assert(depth<=.00401f&&a.color==b.color&&a.p.z>=b.p.z);
        maxDepth=fmaxf(maxDepth,depth);
        if(a.p.z<=.025f||sq(a.p.x)+sq(a.p.y)<=sq(.135f))assert(!depth);
        chips+=a.color==0x754224||a.color==0xa26d41;
    }
    if(point.len()>.17f)assert(maxDepth>.0001f);
    if(r.crack>.2f&&point.len()>.17f)assert(chips>0);
    assert(view.split(rest,parts,.004f)&&parts.count==expected);
    assert(!view.split(parts.piece[0].mesh,parts,.004f)&&parts.count==expected);
    float shares=0,gap=0;
    double xy=0,trim=0;
    int caps=0,vertices=0;
    for(int j=0;j<parts.count;++j){
        const auto& part=parts.piece[j];const auto& m=part.mesh;
        assert(part.center.len()<1&&fabsf(part.away.len()-1)<.0001f);
        assert(part.share>0&&part.share<1&&m.size>0&&m.size%3==0);
        assert(count(m,Leather)==(j?0:count(rest,Leather)));
        for(int i=0;i<m.size;++i){
            const auto& v=m.data[i];
            assert(v.p.len()<1.f&&std::isfinite(v.n.len()));
            if(j)assert(sq(v.p.x)+sq(v.p.y)>sq(.145f));
            if(v.color==0x9b653b){assert(fabsf(v.n.z)<.00001f);++caps;}
        }
        shares+=part.share;xy+=projected(m);trim+=projected(m,Gilt);
        Dice rng{127711};
        gap=fmaxf(gap,checkSupport(part,rng,200));
        vertices+=m.size;
    }
    const float back=kit==School::Murmillo?4*.56f*.33f:kit==School::Secutor?4*.49f*.295f:0;
    std::printf("kit=%d shards=%d vertices=%d clearance=%gmm caps=%d error=%gmm XY=%g\n",
        int(kit),parts.count,vertices,1000*maxDepth,caps,1000*gap,xy-projected(damaged)-back);
    std::fflush(stdout);
    assert(fabsf(shares-1)<.00001f&&fabs(xy-projected(damaged)-back)<.00008);
    assert(fabs(trim-projected(damaged,Gilt))<.00005);
    assert(caps>0&&gap<.002f);
    Fracture::Pieces copy;
    assert(view.split(rest,copy,.004f)&&copy.count==parts.count);
    for(int j=0;j<parts.count;++j)assert(same(parts.piece[j].mesh,copy.piece[j].mesh));
    assert(same(rest,original));
    view.equip(2,12,kit);
    assert(view.rebuild(rest,paint,.004f)&&same(rest,paint));
    assert(!view.split(rest,copy,.004f)&&!copy.count&&copy.piece[0].hull.points.empty());
    return parts.piece[1].center;
}

// Exercise the cutter independently of weapon wear, including slender
// pieces near the two rails and between ShieldHull's original sample axes.
void oblique(){
    int shots=0,shards=0;
    float worst=0;
    for(auto kit:{School::Open,School::Murmillo,School::Secutor,School::Thraex,School::Hoplomachus}){
        const float h=kit==School::Murmillo?.56f:kit==School::Secutor?.49f:kit==School::Open?.35f:.252f;
        const float w=kit==School::Murmillo?.33f:kit==School::Secutor?.295f:h;
        for(int k=0;k<28;++k){
            Mesh rest;
            secondaryGear(rest,kit,k%6-1,k%5==0);
            const V d=dir(k*.98761f),o=d*(.7f+.25f*cosf(k*1.278f));
            Fracture view;view.equip(1,12,kit);
            Result r;
            r.local.time=.15f;r.local.shield=true;r.local.point={o.x*h,o.y*w,.093f};
            r.local.normal=(Up+d*.23f).unit();r.local.relative=Up*(-10)+d.right()*1.45f;
            r.accepted=r.shieldBroke=true;r.energy=k%7?130:51;r.dent=.95f;r.crack=.8f;
            assert(view.record(1,12,1,r));
            Fracture::Pieces parts;
            assert(view.split(rest,parts,.005f)&&parts.count>=2&&parts.count<=3);
            ++shots;shards+=parts.count;
            Dice rng{unsigned(127711+17*k)};
            for(int j=0;j<parts.count;++j)worst=fmaxf(worst,checkSupport(parts.piece[j],rng,53));
        }
    }
    std::printf("%d strikes, %d shards, %d poses, max error %.3f mm\n",shots,shards,53*shards,1000*worst);
    assert(worst<.002f);
}

void invalid(){
    Fixture f(School::Open,{.2f,.04f,.118f},12);
    auto r=f.contact();
    Fracture fx;
    fx.equip(1,12,School::Retiarius);assert(!fx.record(1,12,1,r));
    fx.equip(1,12,School::Slinger);assert(!fx.record(1,12,1,r));
    fx.equip(1,12,School::Open);
    const float nan=std::numeric_limits<float>::quiet_NaN();
    auto bad=r;bad.local.point.y=nan;assert(!fx.record(1,12,1,bad));
    bad=r;bad.accepted=false;assert(!fx.record(1,12,1,bad));
    bad=r;bad.local.shield=false;assert(!fx.record(1,12,1,bad));
    bad=r;bad.local.relative=Up;assert(!fx.record(1,12,1,bad));
    bad=r;bad.dent=nan;assert(!fx.record(1,12,1,bad));
    bad=r;bad.energy=nan;assert(!fx.record(1,12,1,bad));
    assert(fx.record(1,12,1,r));
    Mesh rest,out,other;
    assert(!fx.rebuild(rest,out,.005f));
    rest.put({},Up,Iron);assert(!fx.rebuild(rest,out,.005f));
    rest.size=0;secondaryGear(rest,School::Open,0);
    assert(fx.rebuild(rest,out,nan)&&fx.rebuild(rest,other,0)&&same(out,other));
    rest.data[0].n.x=nan;assert(!fx.rebuild(rest,out,.005f)&&!out.size);
}
} // namespace

int main(){
    invalid();
    const auto right=exercise(School::Open,-1,{.2f,.04f,.118f},12,3);
    const auto left=exercise(School::Open,0,{-.2f,-.04f,.118f},12,3);
    assert(right.x>.14f&&left.x<-.14f);
    exercise(School::Murmillo,-1,{.2f,.04f,.118f},12,3);
    exercise(School::Secutor,2,{-.26f,.12f,.13f},12,3,false,true);
    exercise(School::Thraex,1,{.2f,.04f,.09f},12,2);
    exercise(School::Hoplomachus,3,{-.045f,-.19f,.105f},12,2);
    exercise(School::Open,4,{.24f,.025f,.109f},8,2,true);
    exercise(School::Murmillo,1,{0,0,.18f},12,3);
    oblique();
    std::puts("shield fracture OK");
}
