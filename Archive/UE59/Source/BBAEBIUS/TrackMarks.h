#pragma once
#include "Duel.h"
#include <array>
#include <cstdint>

namespace Sand {
struct TrackMarks {
    struct ContactState {
        bool down=false;
        float refractory=0;
        V last{};
        bool marked=false;
    };
    struct Impression {
        V p,forward;
        float weight=0;
        bool hoof=false,right=false;
    };
    static constexpr float PixelsPerMetre=48;
    static constexpr int Width=1024;
    static constexpr float Span=Width/PixelsPerMetre;
    static constexpr int Capacity=448;
    std::array<ContactState,8> feet{};
    std::array<Impression,Capacity> marks{};
    V center{};
    unsigned count=0,hooves=0,soles=0;
    int level=-1;
    float previous=0;
    void begin(int round,float clock,V focus,float dt,float rain,float ice){
        if(level!=round||previous>clock){
            *this=TrackMarks{};
            level=round;
        }
        previous=clock;
        center={floorf(focus.x*.25f+.5f)*4,floorf(focus.y*.25f+.5f)*4};
        for(auto& f:feet)f.refractory=fmaxf(0,f.refractory-dt);
        for(auto& m:marks){
            m.weight=fmaxf(0,m.weight-dt*(.053f+.144f*rain)*(1-.65f*ice));
        }
    }
    // Sole Z is the lower of heel and toe, relative to the field plane.
    // A broad release band avoids double stamps during a noisy contact.
    bool plant(ArenaSurface& field,unsigned leg,V sole,V facing,bool active){
        if(leg>=feet.size())return false;
        auto& state=feet[leg];
        if(!active||!std::isfinite(sole.z)){
            state={};
            return false;
        }
        const bool hoof=leg>=4;
        if(sole.z>(hoof?.102f:.078f)){
            state.down=false;
            return false;
        }
        if(state.down||sole.z>(hoof?.054f:.035f)||sole.z<-.29f)return false;
        sole.z=0;
        if(state.refractory>0)return false;
        if(!(sole.len()<=Game::FieldRadius))return false;
        facing.z=0;
        if(!(facing.len()>.2f))return false;
        state.down=true;
        if(state.marked&&(state.last-sole).len()<.089f)return false;
        state.last=sole;state.marked=true;
        state.refractory=hoof?.145f:.225f;
        field.stamp(sole.x,sole.y,hoof?ArenaSurface::Contact::Hoof:ArenaSurface::Contact::Foot);
        auto depth=field.sample(sole.x,sole.y);
        auto& mark=marks[count++%marks.size()];
        mark={sole,facing.unit(),cap(.48f+.04f*depth.depthMm()+.26f*depth.water-.22f*depth.ice),
              hoof,leg%2!=0};
        if(hoof)++hooves;else ++soles;
        return true;
    }
    static float circle(float x,float y,float a,float b){
        return cap((1.-sq(x/a)-sq(y/b))*2.7f);
    }
    static float depth(const Impression& m,float x,float y){
        if(m.hoof){
            // Open heel and the raised inner rim of the hoof.
            float body=circle(x,y,.084f,.071f);
            float gap=circle(x+.022f,y,.071f,.047f);
            return body*(1-.74f*gap)*cap((x+.079f)*55);
        }
        if(!m.right)y=-y;
        float ball=circle(x-.059f,y+.003f,.086f,.054f);
        float heel=circle(x+.084f,y,.053f,.047f);
        float bridge=circle(x+.021f,y-.016f,.066f,.03f);
        float print=fmaxf(ball,fmaxf(heel*.87f,bridge*.57f));
        // Three staggered rows of caliga hobnails.
        float ix=x/.037f;
        float row=roundf(y/.031f);
        float dotX=ix-.39f*row;
        float nail=circle((dotX-roundf(dotX))*.037f,y-row*.031f,.0108f,.0114f);
        return cap(print*(.73f+.5f*nail));
    }
    // One small, player-centred coverage texture. The persistent half-metre
    // wetness/traction grid remains in world space when this window moves.
    void raster(std::uint8_t* dst)const{
        std::fill_n(dst,Width*Width,std::uint8_t(0));
        for(const auto& m:marks){
            if(m.weight<.006f)continue;
            V pixel=(m.p-center)*PixelsPerMetre+V{Width*.5f-.5f,Width*.5f-.5f};
            const int x0=int(floorf(pixel.x)),y0=int(floorf(pixel.y));
            const int span=m.hoof?6:9;
            for(int y=std::max(0,y0-span);y<=std::min(Width-1,y0+span);++y){
                for(int x=std::max(0,x0-span);x<=std::min(Width-1,x0+span);++x){
                    V q=V{x-pixel.x,y-pixel.y}*(1.f/PixelsPerMetre);
                    auto& d=dst[x+y*Width];
                    float f=depth(m,dot(q,m.forward),dot(q,m.forward.right()));
                    d=std::max(d,std::uint8_t(f*m.weight*255));
                }
            }
        }
    }
};
}
