#pragma once
#include <cmath>

// All units are metres and seconds. The camera and player own their rotations.
// Only a walk across the threshold releases the rival. No wall-clock timeout.
namespace ArenaStory {
struct Entry {
    static constexpr float Start=-114.f, Back=-118.8f, Door=-108.f, Front=-105.8f;
    static constexpr float Width=3.35f, OpenTime=1.64f;
    bool enabled=false, moving=false, entered=false;
    float clock=0, lift=0, outside=0;
    int links=0, impacts=0;

    void reset(bool play){
        *this=Entry{};
        enabled=play;
    }
    bool holding()const{return enabled&&!entered;}
    static float clamp(float x,float lo,float hi){return x<lo?lo:x>hi?hi:x;}
    static float ease(float t){
        t=clamp(t,0,1);
        return t*t*(3-2*t);
    }
    // A worn groove in the stone catches the counterweight before its last turn.
    void tick(float x,float dt){
        if(!enabled||!(dt>0)||!std::isfinite(dt))return;
        if(!moving&&x>=Start+1.15f)moving=true;
        if(moving&&clock<OpenTime){
            clock=clamp(clock+dt,0,OpenTime);
            lift=4.54f*ease(clock/OpenTime);
            int next=int(lift/.265f);
            if(next>links)links=next;
            if(clock>=OpenTime)++impacts;
        }
        if(x>=Front+.5f&&lift>2.3f)entered=true;
        outside=ease((x-Door+3.4f)/7.f);
    }
    void collide(float oldX,float oldY,float& x,float& y)const{
        if(!enabled)return;
        constexpr float wall=Width+.98f;
        if(x>=Front+.42f)return;
        if(oldX>=Front+.42f&&std::abs(y)>=Width-.36f&&std::abs(y)<wall){
            x=Front+.42f;
            return;
        }
        if(std::abs(oldY)>=wall){
            if(std::abs(y)<wall)y=oldY<0?-wall:wall;
            return;
        }
        y=clamp(y,-Width+.36f,Width-.36f);
        x=clamp(x,Back+.46f,lift<2.30f?Door-.50f:120.f);
    }
    // Shorten a shoulder camera ray at the interior surfaces of the vault.
    float cameraFraction(float x,float y,float z,float dx,float dy,float dz)const{
        if(!enabled)return 1;
        float k=1.f;
        auto plane=[&](float gap,float speed){
            if(speed>.0001f)k=clamp(gap/speed,0,k);
        };
        if(x<=Front&&std::abs(y)<Width){
            plane(x-Back-.19f,-dx);
            plane(Width-.16f-y,dy);
            plane(Width-.16f+y,-dy);
            plane(4.55f-z,dz);
            if(lift<z+.18f&&x<Door)plane(Door-x-.18f,dx);
        }else if(x>Front&&std::abs(y)<Width+1.2f&&dx<0&&
                 (std::abs(y+dy)>Width-.2f||z+dz>4.55f)){
            plane(x-Front-.12f,-dx);
        }
        return k;
    }
};
}
