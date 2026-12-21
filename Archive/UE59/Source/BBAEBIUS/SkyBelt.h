#pragma once
#include "StormPath.h"

namespace Sand {

// Live wind field in metres. A wet front crosses the fighting floor in
// 24 seconds, while a lower level of drizzle or snow can persist behind it.
// The substrate retains water and ice even after the sky starts clearing.
struct SkyBelt {
    StormPath band{72};
    V breeze{10,0,0};
    int prior=Climate::Clear;
    float wet[2]={};
    struct Flux {float rain,snow;};
    void reset(int level,const Climate& sky,V a,V b) {
        const V heading=dir(1.61f+.68f*level);
        band.reset(281+level*5,heading);
        band.centre(mix(a,b,.5f));
        breeze=heading*10.f;
        prior=sky.sky;
        wet[0]=wet[1]=sky.water;
    }
    Flux flux(V p,const Climate& sky,float rewind=0)const {
        if(sky.rain+sky.snow<=0)return {};
        // The outer galleries sit under canvas that covers just the
        // upper bowl. The shadow computation for the stands refines this.
        auto state=band.sample(p-breeze*rewind,sky,{136,136,30,46,1.8f});
        const float open=1-state.cover;
        return {.18f*open*sky.rain+.82f*(state.rain+.5f*state.sleet),
                .65f*open*sky.snow+.35f*(state.snow+.5f*state.sleet)};
    }
    Climate air(V p,const Climate& sky)const {
        auto f=flux(p,sky);
        Climate result=sky;
        result.rain=f.rain;
        result.snow=f.snow;
        return result;
    }
    void advance(float dt,const Climate& sky,V a,V b,ArenaSurface* map) {
        if(!(dt>0&&dt<=1))return;
        if(prior!=sky.sky && sky.sky!=Climate::Clear)
            band.centre(mix(a,b,.5f),37.f);
        prior=sky.sky;
        band.advance(dt,breeze);
        if(map){
            if(sky.rain+sky.snow<.0001f)map->advance(dt,0,0);
            else map->local(dt,[&](float x,float y,float rewind){return flux({x,y,0},sky,rewind);});
        }
        for(int i=0;i<2;i++){
            auto f=flux(i?b:a,sky);
            float rain=cap(f.rain+.13f*f.snow);
            // Textile and hair saturation lags behind the passing cloud.
            wet[i]=cap(wet[i]+dt*(.56f*rain*(1-wet[i])-.046f*(1-rain)*wet[i]));
        }
    }
};
}
