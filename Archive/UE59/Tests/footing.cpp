#include "../Source/BBAEBIUS/TrackMarks.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
#include <vector>
using namespace Sand;

static void trace(int hz){
    ArenaSurface sand;
    TrackMarks trail;
    const float dt=1.f/hz;
    for(int i=0;i<2*hz;++i){
        const float t=float(i)/hz;
        trail.begin(4,t,{0,0},dt,0,0);
        for(unsigned j=0;j<8;++j){
            const float phase=(t*2.f-floorf(t*2.f));
            const int beat=int(t*2);
            const float height=phase<.55f?.18f:.011f;
            trail.plant(sand,j,{float(beat),float(j),height},{1,0},true);
        }
    }
    assert(trail.soles==16&&trail.hooves==16);
    assert(!trail.plant(sand,1,{18,0,0},{1,0},false));
    assert(!trail.plant(sand,0,{121,0,0},{1,0},true));
    assert(sand.sample(1,3).footMm==8&&sand.sample(1,6).hoofMm==16);
    assert(sand.sample(1,3).hoofMm==0&&sand.sample(1,6).footMm==0);
    std::vector<std::uint8_t> map(trail.Width*trail.Width);
    trail.raster(map.data());
    int n=0;
    for(auto x:map)n+=x>0;
    assert(n>32*13);
    trail.begin(4,2.1f,{60,0},dt,0,0);
    trail.raster(map.data());
    for(auto x:map)assert(!x);
    trail.begin(4,2.2f,{1,0},dt,0,0);
    trail.raster(map.data());
    assert(*std::max_element(map.begin(),map.end())>120);
    trail.begin(5,0,{},dt,0,0);
    assert(!trail.soles&&!trail.hooves);
    std::printf("%d Hz: 16 sandal marks, 16 hoof marks, sliding window and reset OK\n",hz);
}

int main(){
    for(int hz:{30,60,120})trace(hz);
    ArenaSurface terrain;
    Game dry{},wet{};
    wet.field=true;wet.ground=&terrain;wet.round();
    dry=wet;dry.ground=nullptr;
    wet.a.p=dry.a.p={0,0};wet.b.p=dry.b.p={10,0};
    wet.b.root=dry.b.root=60;
    terrain.stamp(0,0,ArenaSurface::Contact::Hoof);
    for(int i=0;i<4;++i)terrain.advance(1,1,0);
    assert(terrain.sample(0,0).traction<terrain.sample(10,0).traction);
    assert(wet.underfoot(wet.a.p).traction<wet.underfoot(wet.b.p).traction);
    wet.tick(1.f/60,Forward);dry.tick(1.f/60,Forward);
    assert(wet.travel.len()<dry.travel.len());
    wet.level=3;wet.round();
    auto winter=terrain.sample(0,0);
    assert(winter.depthMm()==0&&winter.ice==wet.climate.ice);
    int cells=0;
    terrain.raster([&](int i,float water,float ice,float a,float b){
        assert(i==cells++&&water==0&&ice==winter.ice&&a==0&&b==0);
    });
    assert(cells==481*481);
    puts("Local traction affects acceleration. Winter carries initial ice without old footprints.");
}
