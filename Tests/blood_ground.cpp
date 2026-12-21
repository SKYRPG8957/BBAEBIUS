#include "../Source/BBAEBIUS/BloodPrint.h"
#include "../Source/BBAEBIUS/RunSave.h"
#include <cassert>
#include <cstdio>

using namespace Sand;
using Floor=BloodGround;
static float total(const Floor& g){
    float a=0;
    for(auto& s:g.stains)a+=s.area;
    return a;
}
static void pool(int hz){
    Game g;g.extendedStory=true;g.selectSeries(Series::Story);
    auto& b=g.b;
    const int i=b.slot+1;
    const float dt=1.f/hz;
    b.receive(Slash,Chest,1,1,true,-1,false,1,Contact::Cover::Plate);
    g.runoff(dt);
    assert(!total(g.ground)&&g.ground.runoff[i].area==0);
    b.receive(Thrust,Arm,.91f,.7f,true,-1,false,1,Contact::Cover::Skin);
    g.runoff(dt);
    assert(!total(g.ground)&&g.ground.runoff[i].area>0);
    for(int k=1;k<3*hz;++k)g.runoff(dt);
    assert(total(g.ground)>.006f&&g.ground.count<=4&&g.ground.feet[i].seen==b.touchSerial);
    const float saved=total(g.ground);
    for(int k=0;k<90*hz;++k)g.ground.advance(dt,0);
    assert(total(g.ground)==saved);
    for(auto& s:g.ground.stains)assert(!s.slippery());
    Mesh m;
    for(const auto& t:g.ground.stains)if(t.area>0)BloodPrint::drawPool(m,t,0.f);
    assert(m.size>50);
    for(int j=0;j<m.size;j+=3){
        const auto& a=m.data[j];
        assert(a.p.z>ImpactFlow::sandHeight(a.p.x,a.p.y,0));
        assert(std::abs(a.n.len()-1.f)<.001f);
        assert(cross(m.data[j+1].p-a.p,m.data[j+2].p-a.p).z>0);
    }
    Shop::Visit v;Game r;RunSave::Info info;
    auto bytes=RunSave::encode(g,v,421);assert(!bytes.empty()&&bytes[4]==4);
    assert(RunSave::decode(bytes.data(),bytes.size(),r,v,info));
    assert(total(r.ground)==saved&&r.ground.die.seed==g.ground.die.seed);
    r.ground.feet[0].rest=1800;assert(RunSave::encode(r,v,422).empty());
    for(int k=0;k<70*hz;++k)g.ground.advance(dt,.96f);
    assert(!total(g.ground));
    g.round();assert(!total(g.ground)&&!g.ground.count);
    std::printf("Ground %d Hz, after 90 s %.4f retained, rain washed, %d vertices\n",hz,saved,m.size);
}
static unsigned dash(int hz){
    const float dt=1.f/hz;
    unsigned slipped=0;
    for(unsigned id=0;id<4096;++id){
        Floor b;b.reset(803+id);
        Fighter runner;runner.face=runner.stride={1,0,0};runner.speed=4.8f;
        b.add({},runner.face,.10f);b.add({},runner.face,.016f);
        assert(b.count==1);
        for(auto& s:b.stains)if(s.area)s.age=1;
        for(int k=0;k<hz;++k){
            b.advance(dt,0);
            runner.p={-1.f+k*4.8f*dt,0,0};
            V proposed={4.8f,0,0};
            if(b.skate(0,runner,proposed))++slipped;
        }
        assert(b.entries==1&&b.slips<=1&&runner.hp==100);
    }
    std::printf("Ground %d Hz: %u skids / 4096 fast entries\n",hz,slipped);
    assert(slipped>70&&slipped<196);return slipped;
}
int main(){
    const auto n=dash(30);
    for(int hz:{30,60,120}){pool(hz);assert(dash(hz)==n);}
    Floor b;b.reset(3);
    b.add({},{1,0,0},.19f);
    Fighter f;f.speed=1;f.stride={1,0,0};
    V v={0,1,0};
    for(int k=0;k<510;++k){
        b.advance(.01f,0);assert(!b.skate(0,f,v));
        f.speed=k<130?1:5;
    }
    assert(b.entries==0);
    b.reset(4);f.mounted=true;
    for(int j=0;j<200;++j)b.add({float(j),0,0},f.stride,.10f);
    assert(!b.skate(0,f,v)&&b.slips==0);
    BloodPrint prints;Mesh m;Game g;g.round();
    ImpactFlow stream,mist;
    mist.marks[0]={{0,0,ImpactFlow::MarkOffset},f.stride,0,.031f,.2f,.4f,5,{}};
    mist.landed=1;
    prints.paint(m,g,.02f,mist,stream);
    assert(m.size>0);
    mist.marks[0].width=0;
    for(int i=0;i<250;++i){m.size=0;prints.paint(m,g,.1f,mist,stream);}
    assert(m.size>0);
    g.climate.rain=1;
    for(int i=0;i<200;++i){m.size=0;prints.paint(m,g,.1f,mist,stream);}
    assert(!m.size);
}
