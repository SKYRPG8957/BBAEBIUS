#pragma once
#include "Duel.h"

namespace Sand {
// Live duel only. The ledger and opponent are read-only. Damage echoes use
// game time so neither opening the menu nor a slow frame extends an old hit.
struct VitalsPaint {float r,g,b,a=1;};
struct DuelVitals {
    struct Track {
        unsigned bout=0;
        int slot=-999;
        float previous=0,echo=0,when=-5,clock=-1;
        float hp=0,breath=0,guard=0,integrity=0;
        bool shield=false,broken=false,lost=false;
        void read(const Fighter& f,unsigned id,float now){
            hp=f.maxHp>0?cap(f.hp/f.maxHp):0;
            const bool restart=id!=bout||slot!=f.slot||now<clock;
            if(restart){echo=previous=hp;when=-5;}
            else if(hp<previous-.003f){echo=fmaxf(previous,tail(now));when=now;}
            else if(hp>previous)echo=hp;
            previous=hp;clock=now;bout=id;slot=f.slot;
            breath=cap(f.breath*.01f);guard=cap(f.guard*.01f);
            shield=f.hasShield();broken=f.gear.shieldBroken;lost=f.severed;
            integrity=shield?cap(1-f.gear.shieldWear):0;
        }
        float tail(float now)const{
            const float k=cap((now-when-.13f)/.49f);
            return hp+fmaxf(0,echo-hp)*(1-k*k*(3-2*k));
        }
    } player,rival;
    // Work in the same 1440 x 810 reference canvas as the health, guard
    // and name. The projected marker and feet bound one distant opponent.
    struct Nameplate {
        int side=0;
        float shift=0;
        float center()const{return 720.f+side*440.f*shift;}
        float span(bool boss)const{return boss?478.f-152.f*shift:354.f-66.f*shift;}
        void avoid(bool boss,float x,float y,float feetX,float feetY){
            if(!std::isfinite(x)||!std::isfinite(y)||!std::isfinite(feetX)||!std::isfinite(feetY)){
                *this={};return;
            }
            const float reach=cap(fabsf(feetY-y)*.41f,26.f,148.f);
            const float l=fminf(x,feetX)-reach,r=fmaxf(x,feetX)+reach;
            const float top=fminf(y,feetY)-10.f,bottom=fmaxf(y,feetY)+4.f;
            // Ease out of the centre before the silhouette touches the
            // status line. Include metal tips and the champion ornament.
            const float edge=boss?316.f:228.f;
            const auto ease=[](float u){const float t=cap(u);return t*t*(3.f-2.f*t);};
            shift=ease((236.f-top)/120.f)*ease((bottom+48.f)/60.f)*
                  ease((r-720.f+edge+96.f)/96.f)*ease((720.f+edge-l+96.f)/96.f);
            if(shift<=0){*this={};return;}
            // A docked crest spans at most 474 units. Keep the chosen side
            // as the target crosses the middle or the camera swaps shoulders.
            if(!side)side=x<720.f?1:-1;
            if(side>0&&r>908.f)side=-1;
            else if(side<0&&l<532.f)side=1;
        }
    } plate;
    void read(const Game& g){
        if(rival.bout!=g.boutId||rival.slot!=g.b.slot||g.time<rival.clock)plate={};
        player.read(g.a,g.boutId,g.time);rival.read(g.b,g.boutId,g.time);
    }
    using Paint=VitalsPaint;
    static constexpr Paint Edge{.49f,.304f,.125f},LightEdge{.94f,.691f,.339f},
        Shade{.023f,.009f,.006f,.95f},Black{.002f,.001f,.001f,.82f},
        Ruby{.49f,.024f,.018f},Warm{.87f,.103f,.045f},Honey{.84f,.486f,.114f},
        Moss{.155f,.378f,.223f},Ivory{.97f,.88f,.65f},Iron{.21f,.18f,.15f};
    template<class Rect,class Stroke>
    static void metal(Rect box,Stroke line,float x,float y,float w,float h,float fill,float trail,
                      Paint main,Paint glint){
        const float a=h*.5f;
        // Sharpen the metal ends but keep the coloured part linear down to one pixel.
        box(x-1,y-a-2,w+2,h+5,Black);
        box(x,y-a-1,w,h+2,Edge);
        box(x,y-a,w,h,Shade);
        for(int d:{-1,1}){
            const float u=d<0?x:x+w,l=u+d*(a+3);
            line(u,y-a-1,l,y,Black,3.2f);line(l,y,u,y+a+1,Black,3.2f);
            line(u,y-a-1,l,y,LightEdge,1.4f);line(l,y,u,y+a+1,Edge,1.4f);
        }
        const float p=w*cap(fill),q=w*cap(trail);
        if(q>p)box(x+p,y-a,q-p,h,Ivory);
        if(p>0){
            box(x,y-a,p,h,main);
            box(x,y-a,p,1,glint);
            if(h>=8){
                box(x,y-a+1,p,2,{glint.r,glint.g,glint.b,.45f});
                box(x,y+a-2,p,2,{.022f,.003f,.001f,.46f});
            }
        }
    }
    template<class Rect,class Stroke>
    void draw(bool boss,Rect box,Stroke line)const{
        const float span=plate.span(boss),left=plate.center()-span*.5f;
        // A narrow value wash protects the lettering against bright sky.
        for(int j=0;j<12;++j){
            float t=1.f-j/12.f;
            box(-720,j*9.f,2880,9.05f,{.009f,.005f,.003f,.67f*t*t});
        }
        metal(box,line,left,66,span,boss?12.f:10.f,rival.hp,rival.tail(rival.clock),Ruby,Warm);
        if(rival.shield&&!rival.broken){
            box(left+4,75,span-8,4,Black);
            if(rival.guard>0)box(left+4,76,(span-8)*rival.guard,2,Honey);
        }
        for(int sign:{-1,1}){
            const float a=plate.center()+sign*span*.5f;
            const float x=a+sign*19;
            line(x+sign*6,66,x+sign*(boss?55.f:29.f),66,Black,3);
            line(x+sign*6,65,x+sign*(boss?55.f:29.f),65,LightEdge,1);
            for(int d:{-1,1}){
                line(x-sign*5,66,x,66+d*7,Edge,2);
                line(x,66+d*7,x+sign*5,66,LightEdge,1.5f);
                if(boss)line(a+sign*4,54,a+sign*29,45,Edge,1.3f);
            }
        }
        // The lower-left group is read from top to bottom: life, breath,
        // ability to brace. A damaged shield has its own small split badge.
        const float x=97;
        metal(box,line,x,730,264,12,player.hp,player.tail(player.clock),Ruby,Warm);
        const bool spent=player.breath<.22f;
        metal(box,line,x,746,216,6,player.breath,0,spent?Honey:Moss,spent?Ivory:Paint{.44f,.80f,.48f});
        if(player.shield)metal(box,line,x,758,177,4,player.guard,0,Honey,LightEdge);
        const float cx=65,cy=741;
        for(int k=0;k<15;++k){
            const float r=k<7?16.f:16.f-(k-7)*1.72f;
            box(cx-r,cy-19+2.7f*k,r*2,2.92f,k%2?Shade:Paint{.048f,.022f,.015f,.98f});
        }
        for(int s:{-1,1}){
            const float outer=cx+s*16;
            line(cx,cy-22,outer,cy-18,LightEdge,2);
            line(outer,cy-18,outer,cy+1,Edge,2);
            line(outer,cy+1,cx+s*9,cy+13,Edge,2);
            line(cx+s*9,cy+13,cx,cy+20,LightEdge,2);
        }
        if(player.shield){
            line(cx,cy-14,cx,cy+11,Iron,3);
            if(player.integrity>0)line(cx,cy+11,cx,cy+11-25*player.integrity,
                player.integrity>.34f?LightEdge:Warm,3);
            line(cx-8,cy-4,cx+8,cy-4,LightEdge,2);
        }else{
            line(cx+3,cy-15,cx-4,cy-1,Warm,2);
            line(cx-4,cy-1,cx+3,cy-1,Warm,2);
            line(cx+3,cy-1,cx-4,cy+13,Warm,2);
        }
    }
};
}
