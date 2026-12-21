#include "../Source/BBAEBIUS/SurfaceHit.h"
#include "../Source/BBAEBIUS/ImpactRoute.h"
#include "../Source/BBAEBIUS/WetEdge.h"
#include <cstdio>
#include <cassert>
#include <initializer_list>

using namespace Sand;
using Cover=Contact::Cover;
static void ray(){
    SurfaceHit hit;
    const V a={0,0,0},b={1,0,0},c={0,1,0},from={.27f,.20f,1},to={.27f,.20f,-1};
    assert(hit.intersect(a,b,c,from,to,0)&&hit.at==.5f&&hit.normal.z>.99f);
    assert(!hit.intersect(a,c,b,from,to,1));
    assert(!hit.intersect(a,b,c,{1,1,1},{1,1,-1},1));
    assert(!hit.intersect(a,a,c,from,to,1));
    assert(!hit.intersect(a,c,b,from,{.3f,.2f,.2f},1));
    const auto lift=Up*.6f;
    assert(hit.intersect(c+lift,b+lift,a+lift,from,to,2)&&hit.normal.z>.99f&&hit.face==2);
    assert(fabsf(hit.at-.2f)<1.e-5f&&(hit.point-V{.27f,.20f,.6f}).len()<1.e-5f);
    hit={};assert(hit.intersect(a,b,c,to,from,0)&&hit.normal.z<-.99f);
}
static void check(int z,bool right,int move,float force,float square){
    Game g;g.field=g.traceMelee=g.playerView=true;g.round();
    auto& f=g.a;auto& t=g.b;
    f.p={};f.face={1,0};t.p={1.49f,0,0};t.face={-1,0};
    t.bareHead=false;t.armor=.33f;
    const float hp=t.hp;
    Contact edge;edge.zone=z;edge.right=right;edge.time=.4f;
    edge.velocity=6;edge.closing=square*edge.velocity;edge.cover=Cover::Plate;edge.blade=.7f;
    int n=0;
    while(!t.armorBroken(z,right)){
        const float previous=t.armorWear(z,right);
        f.start(move,force,false);f.edgeDriven=true;
        assert(g.measuredHit(f,t,g.boutId,f.swingSerial,edge));
        assert(!g.measuredHit(f,t,g.boutId,f.swingSerial,edge));
        assert(t.hp==hp&&!t.bleed&&!t.injury[z]&&!t.stun&&!t.severed&&!t.legLost&&!t.headLost);
        assert(t.armorWear(z,right)>previous&&!t.gear.shieldWear&&!g.blocks&&!g.hits);
        const auto& h=t.touch(t.touchSerial);
        assert(!h.depth&&!h.guarded&&!h.parried&&h.protection==1&&!WetEdge::cut(h));
        assert(ImpactRoute::surface(t,h,{})==ImpactRoute::Surface::Armor);
        for(int i=0;i<6;++i)if(i!=t.armorIndex(z,right))assert(!t.armorDamage[i]);
        ++n;assert(n<=32);
    }
    assert(n>=2);
    f.start(move,force,false);f.edgeDriven=true;
    assert(g.measuredHit(f,t,g.boutId,f.swingSerial,edge));
    assert(t.hp<hp&&t.touch(t.touchSerial).depth>0&&g.hits==1&&t.armorBroken(z,right));
    std::printf("%d %d %d charge %.2f angle factor %.2f breach %d then injury\n",z,int(right),move,force,square,n);
}
int main(){
    ray();
    for(int zone:{Head,Chest,Arm,Leg})for(int action:{Slash,Thrust}){
        check(zone,false,action,1,1);check(zone,true,action,.03f,.45f);
        Fighter f;
        assert(f.receive(action,zone,1,.54f,false,0,false,1,Cover::Skin)>0&&f.hp<100&&!f.armorWear(zone));
        Fighter blunt;
        assert(blunt.receive(Smash,zone,1,.52f,false,0,false,1,Cover::Plate)>0&&blunt.hp<100&&blunt.armorWear(zone)>0);
    }
    Fighter bare;bare.bareHead=true;
    assert(bare.receive(Thrust,Head,1,.3f,false,0,false,1,Cover::Plate)>0&&!bare.armorWear(Head));
    Fighter guarded;guarded.block=true;
    assert(!guarded.receive(Slash,Head,1,.44f,true,0,false,1,Cover::Plate)&&!guarded.armorWear(Head));
    assert(guarded.touch(1).guarded);
    Fighter ankle;
    assert(ankle.receive(Slash,Leg,1,.42f,false,1,true,1,Cover::Plate)>0&&!ankle.armorWear(Leg,true));
}
