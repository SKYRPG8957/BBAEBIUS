#include "../Source/BBAEBIUS/CuirassContact.inl"
#include "../Source/BBAEBIUS/Harness.h"
#include <cassert>
#include <cstdio>

using namespace Sand;

static WoundMark incoming(Move action,unsigned serial,V normal,float slope=0){
    Fighter before;
    WoundResponse trace;trace.reset(40);
    Contact c;
    c.time=.2f;c.zone=Chest;c.bone=2;c.normal=normal;
    c.point=normal*.15f+Up*.13f;
    c.relative=normal*(-10)+normal.right()*slope;
    const auto mark=trace.record(40,serial,before,c,action,.92f,.28f);
    assert(mark.kind==(action==Thrust?WoundKind::Puncture:WoundKind::Bruise));
    return mark;
}

int main(){
    Mesh rest,bent;
    int cases=0;
    for(bool plated:{false,true})for(int style=-1;style<=4;++style){
        rest.size=0;Harness::cuirass(rest,plated,style);
        assert(rest.size>0);
        for(int k=0;k<4;++k)for(Move action:{Smash,Thrust}){
            const V n=dir(k*Tau*.25f);
            CuirassSurface surface;
            surface.damage.equip(40,2,ArmorPart::Cuirass);
            WoundMark hit=incoming(action,1,n,action==Thrust?2.f:0);
            if(plated&&(k==1||k==3)){
                // The real shell has open armholes. Do not stamp a floating
                // plate across one. At waist height the side is solid.
                assert(!CuirassSurface::project(rest,hit));
                hit.point.z=.027f;
            }
            const V origin=hit.point;
            assert(CuirassSurface::project(rest,hit));
            assert(dot(hit.point-origin,n)>-.02f&&(hit.point-origin).len()<.181f);
            assert(dot(hit.normal,n)>.39f&&dot(hit.normal,hit.relative)<0);
            assert(fabsf(dot(hit.normal,hit.tangent))<.0001f);
            assert(surface.dent(rest,bent,hit)&&bent.size==rest.size);
            const float load=surface.damage.dents[0].load;
            assert(!surface.dent(rest,bent,hit)&&surface.damage.dents[0].load==load);
            int changed=0;
            for(int i=0;i<bent.size;++i){
                const auto& v=rest.data[i];
                const V delta=bent.data[i].p-v.p;
                assert(delta.len()<=CuirassSurface::Travel+.000001f);
                if((v.p-hit.point).len()>.056f)assert(delta.len()==0&&bent.data[i].color==v.color);
                if(delta.len()>.000001f){assert(dot(delta,hit.normal)<0);++changed;}
            }
            assert(changed>0&&changed<bent.size/2);
            hit.serial=2;
            assert(surface.dent(rest,bent,hit)&&surface.damage.count==1);
            assert(surface.damage.dents[0].load>load);
            hit.serial=3;hit.kind=WoundKind::Graze;
            assert(!surface.dent(rest,bent,hit));
            surface.damage.equip(41,3,ArmorPart::Cuirass);
            assert(!surface.damage.count);
            ++cases;
        }
        auto miss=incoming(Smash,1,{1,0,0});
        miss.point.z=2;assert(!CuirassSurface::project(rest,miss));
        miss.point.z=.15f;miss.zone=Head;assert(!CuirassSurface::project(rest,miss));
        miss.zone=Chest;miss.relative=miss.normal;assert(!CuirassSurface::project(rest,miss));
    }
    std::printf("%d live harness contacts, entry, wear, limited travel, duplicate and reset OK\n",cases);
}
