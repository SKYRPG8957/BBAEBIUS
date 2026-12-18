#include "../Source/BBAEBIUS/BleedTrace.h"
#include <cassert>
#include <cstdio>
using namespace Sand;
int main(){
    BleedTrace trace;Game g;g.series=Series::Story;g.field=true;g.level=7;g.round();
    trace.reset(g.boutId);g.a.mounted=false;
    auto record=[&](Fighter& f,bool right,int joint,unsigned serial){
        const auto before=f;
        Contact c;c.time=.6f;c.zone=Arm;c.right=right;c.bone=joint;
        c.point={.07f,0,.013f};c.normal={1,0,0};c.relative={-7,3,0};
        return trace.record(g,g.boutId,serial,before,f,c,Slash,.78f,.81f,.02f);
    };
    auto count=[&](const Fighter& f){
        int value=0;trace.visible(g,f,[&](const WoundMark& mark){assert(mark.valid());++value;});
        return value;
    };
    assert(record(g.b,false,13,1).valid());assert(count(g.a)==0&&count(g.b)==1);
    assert(record(g.b,true,7,2).valid());assert(count(g.b)==2);
    assert(record(g.b,true,7,3).reopened);assert(count(g.b)==2);
    assert(!record(g.b,false,13,3).valid());assert(count(g.b)==2);
    g.b.severed=true;
    assert(count(g.b)==1);
    g.swapFocus(g.lanes[0]);assert(count(g.b)==0);
    g.swapFocus(g.lanes[0]);assert(count(g.b)==1);
    g.b.hp=0;assert(count(g.b)==1);
    g.round();assert(count(g.b)==0);
    std::puts("Mark history: re-hit, severance, target change, KO, next bout OK");
}
