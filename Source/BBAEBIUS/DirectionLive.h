#pragma once
#include "DirectionInput.h"
#include "Performance.h"
#include "SteelContact.h"
#include "ReturnGesture.h"
#include <cstdint>

namespace Sand {
// One game-thread bridge per arena. The input is evaluated once per viewport
// sample, the contacts once per evaluated pose, never once per 90 Hz substep.
struct DirectionLive {
    DirectionInput mouse;
    ReturnGesture back;
    DirectionInput::Result cursor{};
    std::uint64_t poseTick=0;
    unsigned bout=0;
    int piece[2]={0,0}; // section of the last accepted edge, per direction
    StrikeFeedback::Event response[6]{}; // player, then five opposing slots

    void cancel(){
        mouse.reset();cursor={};back={};++poseTick; // break C09 sample adjacency
    }
    bool input(Game& g,int& keys,float dt,float dx,float dy,bool live){
        if(bout!=g.boutId){
            cancel();bout=g.boutId;
            for(auto& event:response)event={};
        }
        g.requestedCut=BladeLine::Free;
        g.traceMelee=live&&g.playerView&&g.field&&g.phase==Fight;
        if(!g.traceMelee){cancel();return false;}
        // Aim also selects shelves in the shop. Never discard it there.
        keys&=~Aim;
        if(g.entry.holding()||!g.a.hp||!g.b.hp){cancel();return false;}
        for(auto& event:response)event.age+=dt;
        const bool preparing=g.a.held||((keys&(Light|Heavy))&&g.a.cool<=.16f&&!(keys&Guard));
        cursor=mouse.drag(dt,dx,dy,g.firstView,(keys&Focus)!=0,preparing);
        const bool returning=back.sample(g,keys,dt,dx,dy);
        if(preparing&&!g.a.swing&&(g.firstView||(keys&Focus)))back.draw(g,mouse.strokeLine());
        if(returning){cursor.capture=true;cursor.recenter=false;}
        keys&=~Focus;
        if(cursor.recenter)keys|=Focus;
        if(cursor.capture)keys&=~(TurnLeft|TurnRight);
        g.requestedCut=cursor.line;
        return cursor.capture;
    }
    BladeLine display(const Fighter& f)const{
        return f.held||f.swing?f.cut:cursor.line;
    }
    static unsigned id(const Game& g,const Fighter& f){return &f==&g.a?1u:2u+unsigned(f.slot);}
    float kick(const Game& g,const Fighter& f)const{
        const unsigned owner=id(g,f);
        if(owner<1||owner>6||!f.swing)return 0;
        const auto& e=response[owner-1];
        return e.id.bout==g.boutId&&e.id.swing==f.swingSerial?
            AttackMotion::rebound(e.age,e.hand,e.blocked()):0;
    }
    V shift(const Game& g)const{
        V offset{};
        if(!g.traceMelee||g.phase!=Fight)return offset;
        for(const auto& event:response)
            if(event.id.bout==g.boutId)offset=offset+event.cameraShift(event.age,1,0);
        return offset;
    }

    // C08a and C09a have already checked palm offset, edge orientation,
    // opponent anatomy, moving guard, floor and the clipped active window.
    template<class Edge,class Actor>
    unsigned sample(Game& game,Edge& first,Edge& second,Actor& hero,Actor& other,float dt){
        ++poseTick;
        if(!game.traceMelee||game.phase!=Fight||game.b.slot<0||game.b.slot>=5||
           !(dt>0&&dt<=.125f))return 0;
        StrikePath::Hit hits[2]{};
        auto sweep=[&](Edge& edge,Actor& owner,Actor& victim,Fighter& f,Fighter& t,StrikePath::Hit& hit){
            if(!f.edgeDriven||f.edgeClosed||!f.swing||!game.edgePair(f,t))return false;
            StrikePath::Action a;
            a.bout=game.boutId;a.swing=f.swingSerial;a.owner=id(game,f);a.victim=id(game,t);
            a.active=true;a.power=cap(f.force);
            return edge.Strike(game,owner,victim,f,t,a,poseTick,dt,game.card.bridge()?DeckZ:0.f,hit);
        };
        const bool found[2]={
            sweep(first,hero,other,game.a,game.b,hits[0]),
            sweep(second,other,hero,game.b,game.a,hits[1])
        };
        const int earlier=found[1]&&(!found[0]||hits[1].seconds<hits[0].seconds)?1:0;
        unsigned accepted=0;
        for(int i=0;i<2;++i){
            const int index=earlier^i;
            if(!found[index])continue;
            const auto& h=hits[index];
            Fighter& f=index?game.b:game.a;
            Fighter& t=index?game.a:game.b;
            if(h.owner!=id(game,f)||h.victim!=id(game,t)||
               !game.measuredHit(f,t,h.bout,h.swing,h.touch,h.haft&&f.intactPole()))continue;
            piece[index]=h.piece;
            accepted|=1u<<index;
            // Game::resolveMelee owns the sound and damage. C07 supplies
            // the wrist impulse and a tiny translation, never another hit.
            StrikeFeedback feedback;
            feedback.begin({h.bout,h.owner,h.swing});
            if(feedback.contact(h))
                feedback.take(StrikeFeedback::Channel::Hand,response[h.owner-1]);
        }
        return accepted;
    }
};
} // namespace Sand
