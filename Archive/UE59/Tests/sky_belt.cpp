#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../Source/BBAEBIUS/Duel.h"
#include <cassert>
#include <cstdio>
#include <cmath>
using namespace Sand;
struct Pass { float trail,front,downwind,rise,freeze,melt; };
static Pass move(int hz){
    Climate c;
    c.forced=Climate::Storm;c.season(2);c.rain=1;
    SkyBelt weather;
    ArenaSurface surface;
    surface.reset(0,0);
    const V start={-100,0},end={98,0};
    weather.reset(2,c,start,end);
    weather.band.reset(901,{1,0,0});
    weather.breeze={10,0,0};
    weather.band.centre(start);
    assert(weather.air(start,c).rain>.97f&&weather.air(end,c).rain<.21f);
    assert(weather.air({141,0,5},c).rain<.001f);
    assert(weather.air({141,0,55},c).rain>.17f);
    auto update=[&](float seconds){
        for(int i=0;i<int(seconds*hz);++i)weather.advance(1.f/hz,c,start,end,&surface);
    };
    update(6);
    const auto then=surface.sample(start.x,0),ahead=surface.sample(end.x,0);
    assert(then.water>ahead.water+.35f);
    assert(then.traction<ahead.traction);
    assert(weather.wet[0]>weather.wet[1]);
    update(15);
    const auto passed=surface.sample(start.x,0),next=surface.sample(end.x,0);
    assert(weather.air(end,c).rain>.95f && weather.air(start,c).rain<=.19f);
    assert(next.water>ahead.water+.32f);
    assert(passed.water>0);
    float root=weather.wet[1];
    assert(root>0);
    weather.advance(0,c,start,end,&surface);
    assert(weather.wet[1]==root);
    c.rain=0;c.snow=1;c.sky=Climate::Winter;
    update(6);
    const float ice=surface.sample(0,0).ice;
    assert(ice>.23f);
    c.rain=c.snow=0;c.sky=Climate::Clear;
    update(12);
    assert(surface.sample(0,0).ice<ice);
    assert(weather.wet[1]<root);
    assert(surface.sample(120,0).ice>0);
    printf("Weather %d Hz 6s wet %.4f ahead %.4f, 21s wet %.4f, coat %.4f ice %.4f -> %.4f\n",
           hz,then.water,ahead.water,next.water,root,ice,surface.sample(0,0).ice);
    return {then.water,ahead.water,next.water,root,ice,surface.sample(0,0).ice};
}
int main(){
    Pass at30=move(30);
    for(int hz:{60,120}){
        Pass t=move(hz);
        assert(fabsf(at30.trail-t.trail)<.0003f);
        assert(fabsf(at30.front-t.front)<.0003f);
        assert(fabsf(at30.downwind-t.downwind)<.0003f);
        assert(fabsf(at30.rise-t.rise)<.002f);
        assert(fabsf(at30.freeze-t.freeze)<.0003f);
        assert(fabsf(at30.melt-t.melt)<.0003f);
    }
    ArenaSurface flat,local;
    flat.reset(.27f,.15f);local.reset(.27f,.15f);
    for(auto* g:{&flat,&local})g->stamp(120,0,ArenaSurface::Contact::Hoof);
    for(int k=0;k<140;k++){
        flat.advance(.1,.54f,.65f);
        local.local(.1,[](float,float,float){return SkyBelt::Flux{.54f,.65f};});
    }
    for(V p:{V{120,0},V{0,120},V{-120,0},V{0,-120},V{0,0},V{91.3f,33.8f}}){
        auto l=local.sample(p.x,p.y),r=flat.sample(p.x,p.y);
        assert(l.water==r.water&&l.ice==r.ice&&l.traction==r.traction&&l.depthMm()==r.depthMm());
    }
}
