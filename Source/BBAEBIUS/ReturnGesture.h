#pragma once
#include "Performance.h"

namespace Sand {
// Viewport samples only. A gesture cannot span an old attack, the next
// opponent, a change of camera or a pause. Playback never invents a hit.
struct ReturnGesture {
    using L=BladeLine;
    static constexpr float MinTravel=18.f,Span=.102f,Opens=.424f,Closes=.052f;
    L chosen=L::Free;
    unsigned serial=0,stamp=0;
    int slot=-1;
    bool first=false,released=false,early=false,queued=false;
    float elapsed=0,x=0,y=0;
    static constexpr L opposite(L v){return DirectionInput::opposite(v);}
    void draw(const Game& g,L line){
        *this={};
        if(opposite(line)==L::Free)return;
        chosen=line;serial=g.a.swingSerial+1;stamp=g.a.touchSerial;
        slot=g.b.slot;first=g.firstView;
    }
    void clearTravel(){x=y=elapsed=0;}
    bool track(const Game& g,int keys,float dt,float dx,float dy,bool room){
        const auto& f=g.a;
        if(chosen==L::Free)return false;
        if(!std::isfinite(dt)||dt<=0||dt>.125f||!std::isfinite(dx)||!std::isfinite(dy)||
           (!room&&g.b.slot!=slot)||g.firstView!=first||g.freeLook||(g.trainingPell&&!g.trainingRack)||f.touchSerial!=stamp||
           (keys&(Guard|Shove|Dodge|Ride|Crouch|Jump|PassGrip|CycleRival))){
            *this={};return false;
        }
        if(f.held&&f.swingSerial+1==serial)return false;
        if(f.swingSerial!=serial||f.cut!=chosen||!f.returnable()||f.swing<Closes){
            *this={};return false;
        }
        if(keys&(Light|Heavy)){
            if(released)*this={};
            return false;
        }
        released=true;
        if(!first&&!(keys&Focus)){early=false;clearTravel();queued=false;return false;}
        const auto start=DirectionInput::startAxis(chosen);
        const float along=start.x*dx+start.y*dy;
        // A continuous pan begun during the wind-up is not a fresh return.
        if(f.swing>Opens){early=along>1.f;return false;}
        if(early&&along>1.f)return false;
        early=false;
        if(!queued){
            if(elapsed+dt>Span||along<-.5f)clearTravel();
            if(along>0||elapsed>0){
                x+=dx;y+=dy;elapsed+=dt;
                const float travel=std::hypot(x,y);
                queued=std::isfinite(travel)&&travel>=MinTravel&&
                    start.x*x+start.y*y>=.885f*travel&&travel>=190.f*elapsed;
            }
        }
        return queued||along>0;
    }
    // A peer asks for a specific swing once and never advances its local
    // fighter. The host owns timing, impact, fatigue and the grip transfer.
    unsigned request(const Game& g,int keys,float dt,float dx,float dy,bool& capture){
        if(g.a.swingSerial+1==serial&&!g.a.swing&&!g.a.held)return 0;
        capture|=track(g,keys,dt,dx,dy,true);
        if(!queued)return 0;
        const unsigned sent=serial;
        *this={};
        return sent;
    }
    bool sample(Game& g,int keys,float dt,float dx,float dy){
        const bool capture=track(g,keys,dt,dx,dy,false);
        auto& f=g.a;
        // The longest contact interval ends at remaining=.258. No early
        // gesture can truncate or rotate its swept edge. Wait past it.
        if(queued&&f.swing<=.225f){
            const auto end=AttackMotion::pose(f,0);
            if(end.line!=AttackMotion::Line::None){
                const auto next=opposite(chosen);
                // A miss belongs to the original serial and line, even if
                // the next swing starts in this same input frame.
                if(!f.edgeClosed&&f.canReturn(next))g.observeMelee(f,g.b,-1.f);
                if(f.returnStroke(next,end.axis)){
                    g.pendingAttack=0;g.bufferTime=0;
                }
            }
            *this={};return true;
        }
        return capture;
    }
};
} // namespace Sand
