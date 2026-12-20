#include "../Source/BBAEBIUS/WeaponFracture.h"
#include "../Source/BBAEBIUS/GladiatorGear.h"
#include <cassert>
#include <cstdio>
#include <limits>

using namespace Sand;
using Fracture=WeaponFracture;
namespace {
void forge(Mesh& m,School kit,bool club,bool upgrade){
    primaryGear(m,kit,club);
    if(upgrade)for(float sign:{-1.f,1.f}){
        V x={sign*.009f,0,0};
        m.rod(Up*.153f+x,Up*.77f+x,.003f,.001f,Gilt,8);
        m.rod(Up*.11f,Up*.07f+V{0,sign*.133f,0},.017f,.006f,Gilt,12);
    }
}
double area(const Mesh& mesh,const Fracture::Piece* part=nullptr){
    double total=0;
    for(int i=0;i<mesh.size;i+=3){
        if(part&&part->source[i].a<0)continue;
        auto* t=mesh.data+i;
        total+=.5*cross(t[1].p-t->p,t[2].p-t->p).len();
    }
    return total;
}
float floorError(const Fracture::Piece& p){
    Dice rng{64921};
    float worst=0;
    for(int i=0;i<160;++i){
        const auto up=(dir(Tau*rng.roll())*(.025f+rng.roll())+Up*(2*rng.roll()-1)).unit();
        float low=3,body=3;
        for(int j=0;j<p.mesh.size;++j)low=fminf(low,dot(p.mesh.data[j].p,up));
        for(int j=0;j<p.groups;++j)body=fminf(body,p.hull[j].minHeight(up));
        assert(body-low>-.00001f);
        worst=fmaxf(worst,body-low);
    }
    return worst;
}

void inspect(School kit,bool club,bool upgrade,int form=-1){
    Mesh rest;
    if(form<0)forge(rest,kit,club,upgrade);
    else{
        primaryGear(rest,kit,club,CampaignKit{form,0,0}.flags()|int(upgrade),true);
        if(kit==School::Open&&!club&&!form)ArenaForge::straight(rest,upgrade);
        assert(rest.size%3==0&&rest.size>3000*3);
        for(int i=0;i<rest.size;i+=3){
            const auto* p=rest.data+i;
            const V n=cross(p[1].p-p[0].p,p[2].p-p[0].p);
            assert(n.len()>1.e-11f&&std::isfinite(n.len()));
            for(int j=0;j<3;++j)assert(fabsf(p[j].n.len()-1.f)<.001f);
        }
        if(kit==School::Hoplomachus&&form==2)kit=School::Retiarius;
    }
    const auto shape=WeaponRemnant::profile(kit,club);
    const double total=area(rest);
    Fracture::Pieces pair;
    assert(Fracture::split(rest,kit,club,pair));
    assert(!Fracture::split(pair.held.mesh,kit,club,pair));
    const auto& hand=pair.held;
    const auto& loose=pair.free;
    assert(hand.mass>0&&loose.mass>0&&fabsf(hand.mass+loose.mass-shape.mass)<.0001f);
    assert(hand.center.z<shape.length&&loose.center.z>shape.length);
    assert(area(rest)==total);
    assert(fabs(area(hand.mesh,&hand)+area(loose.mesh,&loose)-total)<.00001);
    std::vector<bool> found(rest.size,false);
    std::vector<V> cuts[2];
    int index=0;
    for(const auto* part:{&hand,&loose}){
        assert(part->mesh.size%3==0&&part->mesh.size==int(part->source.size()));
        assert(part->groups>0&&part->groups<=5);
        for(int k=0;k<part->groups;++k)assert(part->hull[k].points.size()>=4);
        for(int j=0;j<part->mesh.size;++j){
            const auto& v=part->mesh.data[j];const auto ref=part->source[j];
            assert(v.p.len()<2.5f&&std::isfinite(v.n.len()));
            if(index){assert(v.p.z>=shape.length-.015f&&v.color!=Leather);}
            else assert(v.p.z<=shape.length+.015f);
            if(ref.a<0){
                assert((index?-v.n.z:v.n.z)>0&&v.n.len()>.999f);
                cuts[index].push_back(v.p);continue;
            }
            assert(ref.a<rest.size&&ref.b>=0&&ref.b<rest.size&&ref.t>=0&&ref.t<=1);
            const auto& a=rest.data[ref.a];const auto& b=rest.data[ref.b];
            assert((mix(a.p,b.p,ref.t)-v.p).len()<.000001f);
            assert(a.color==v.color&&a.color==b.color);
            if(ref.a==ref.b){found[ref.a]=true;assert((a.n-v.n).len()==0);}
        }
        ++index;
    }
    for(bool present:found)assert(present);
    assert(!cuts[0].empty()&&cuts[0].size()==cuts[1].size());
    for(size_t j=0;j<cuts[0].size();j+=3)for(int k=0;k<3;++k){
        const auto a=cuts[0][j+k],b=cuts[1][j+(3-k)%3];
        assert((a-b).len()<.000001f);
    }
    if(kit==School::Retiarius)assert(loose.groups==5);
    if(kit==School::Thraex)assert(loose.groups==3);
    const float error=fmaxf(floorError(hand),floorError(loose));
    std::printf("kit=%d mace=%d inlay=%d caps=%zu hulls=%d/%d floor %.3fmm\n",
        int(kit),club,upgrade,cuts[0].size()/3,hand.groups,loose.groups,error*1000);
    std::fflush(stdout);assert(error<.002f);
}
}
int main(){
    for(auto kit:{School::Open,School::Thraex,School::Murmillo,School::Secutor,
                  School::Hoplomachus,School::Retiarius}){
        for(bool upgrade:{false,true})inspect(kit,false,upgrade);
    }
    inspect(School::Open,true,false);inspect(School::Open,true,true);
    for(int form=0;form<3;++form){
        inspect(form==2?School::Thraex:School::Open,false,true,form);
        inspect(School::Open,true,true,form);
        inspect(School::Hoplomachus,false,true,form);
    }
    Fracture::Pieces pieces;
    Mesh bad;
    assert(!Fracture::split(bad,School::Open,false,pieces));
    forge(bad,School::Slinger,false,false);
    assert(!Fracture::split(bad,School::Slinger,false,pieces));
    bad.size=0;forge(bad,School::Open,false,false);
    assert(!Fracture::split(bad,School::Open,true,pieces));
    bad.data[17].n.x=std::numeric_limits<float>::quiet_NaN();
    assert(!Fracture::split(bad,School::Open,false,pieces));
    assert(!pieces.free.mesh.size&&!pieces.held.mesh.size);
}
