#pragma once
#include "Audience.h"
#include <cmath>

namespace Sand {
// Metres, seconds and radians in a seat's frame. +X faces the sand and
// +Y is the thrower's right. Only the camera and mesh adapter use UE units.
struct RailAct {
    static constexpr float Lead=.96f,Follow=.62f;
    static constexpr int Pool=28;
    static float heightScale(int id){return .91f+.026f*(id%7);}
    static int style(int id){
        // The six team portraits are cast once per pooled actor. Break
        // the old 0..5 cycle, keeping neighbours distinct across the seam.
        constexpr int order[Pool]={2,5,0,4,1,3,5,2,4,0,3,1,2,5,0,1,4,3,0,5,2,3,1,4,2,5,0,3};
        return order[id%Pool];
    }
    static V inward(int id){return dir(AudienceSeats::angle(id))*(-1);}
    static V place(int id){return inward(id)*(-AudienceSeats::Rail)+Up*AudienceSeats::Floor;}
    static V point(int id,V local){
        const V f=inward(id);
        return place(id)+f*local.x+f.right()*local.y+Up*local.z;
    }
    static V release(int id){
        // Release just clear of the right cheek, within the shortest
        // actor's reach. The original radial offset and sand target stay fixed.
        return point(id,{.31f,.165f,1.69f*heightScale(id)});
    }
    static float smooth(float x){x=cap(x);return x*x*(3-2*x);}
    static V path(V a,V b,V start,V end,float age,float span){
        const float t=cap(age/span);
        return mix(a,b,smooth(t))+(start*(1-t)-end*t)*(span*t*(1-t));
    }
    struct Pose {
        V centre{},brace{}; // world grip centre and opposite wrist
        float influence=0,turn=0,lean=0,grip=0,cock=0;
    };
    static Pose pose(int id,float age,V departure){
        const float h=heightScale(id);
        const V start=point(id,V{.13f,.295f,.91f}*h);
        const V ready=point(id,V{.26f,.30f,1.32f}*h);
        const V back=point(id,V{-.24f,.32f,1.655f}*h);
        const V high=point(id,V{.035f,.275f,1.72f}*h);
        const V send=release(id);
        const V out=point(id,V{.53f,.068f,1.54f}*h);
        const V settle=point(id,V{.27f,.035f,1.16f}*h);
        const V sweep=(inward(id)*4.5f-inward(id).right()*.88f)*h;
        Pose p;
        if(age<-.62f)p.centre=mix(start,ready,smooth((age+Lead)/.34f));
        else if(age<-.19f)p.centre=mix(ready,back,smooth((age+.62f)/.43f));
        else if(age<-.057f)p.centre=path(back,high,{},sweep,age+.19f,.133f);
        else if(age<0)p.centre=path(high,send,sweep,departure,age+.057f,.057f);
        else if(age<.10f)p.centre=path(send,out,departure,Up*(-2.1f),age,.10f);
        else p.centre=mix(out,settle,smooth((age-.10f)/.28f));
        const float wind=smooth((age+.67f)/.49f)*(1-smooth((age+.18f)/.185f));
        const float finish=smooth((age+.16f)/.27f)*(1-smooth((age-.12f)/.48f));
        p.influence=smooth((age+Lead)/.16f)*(1-smooth((age-.24f)/(Follow-.24f)));
        p.turn=.36f*wind-.31f*finish;
        p.lean=-.086f*wind+.25f*finish;
        p.grip=.72f*p.influence*(1-smooth((age+.03f)/.077f));
        p.cock=wind;
        p.brace=point(id,V{.21f+.30f*wind-.12f*finish,-.27f+.085f*wind,
            1.06f+.35f*wind+.09f*finish}*h);
        return p;
    }
    struct Chain {V elbow{},wrist{};bool valid=false;};
    // Preserve the measured segment lengths, projecting the elbow pole
    // into the bend plane. A small residual bend avoids a straight-arm flip.
    static Chain reach(V shoulder,V elbow,V wrist,V goal,V pole,float weight){
        const float a=(elbow-shoulder).len(),b=(wrist-elbow).len();
        if(a<.02f||b<.02f)return {};
        const V offset=mix(wrist,goal,cap(weight))-shoulder;
        if(offset.len()<.001f)return {};
        const V u=offset.unit();
        const float d=cap(offset.len(),fabsf(a-b)+.001f,a+b-.002f);
        const float x=(d*d+a*a-b*b)/(2*d);
        V lateral=pole-u*dot(u,pole);
        if(lateral.len()<.001f)lateral=cross(u,fabsf(u.z)<.9f?Up:V{1,0,0});
        const V captured=elbow-shoulder-u*dot(elbow-shoulder,u);
        if(captured.len()>.001f&&weight<1){
            const V blended=mix(captured.unit(),lateral.unit(),cap(weight));
            if(blended.len()>.001f)lateral=blended;
        }
        const V joint=shoulder+u*x+lateral.unit()*sqrtf(fmaxf(0,a*a-x*x));
        return {joint,shoulder+u*d,true};
    }

    struct Response {
        int seat=-1;
        float wait=0,lift=0,boo=0;
        struct Action {float beat,joy,jeer,lean,glance,flinch;int clip;};
        Action step(int id,float time,float dt,float cheer,float jeer,int origin,float age){
            if(seat!=id){seat=id;wait=lift=boo=0;}
            Dice d{unsigned(id)*2654435761u+1873u};
            const float offset=d.roll(),speed=.72f+.46f*d.roll();
            const float start=.04f+.48f*d.roll(),temper=.38f+.62f*d.roll();
            const int type=int(d.roll()*5);
            const float t=time*speed+offset*7.7f;
            const float h=cap(dt,0,.1f);
            wait=jeer>.015f?wait+h:0;
            boo+=((wait>=start?jeer*temper:0)-boo)*(1-expf(-h*11));
            lift+=(cheer-lift)*(1-expf(-h*(4+8*offset)));
            const float idle=.5f+.5f*sinf(t*1.65f);
            const float accent=type==0?.56f*idle:type==1?.31f*(1-idle):.04f;
            int gap=id-origin;
            if(gap>AudienceSeats::Front/2)gap-=AudienceSeats::Front;
            if(gap< -AudienceSeats::Front/2)gap+=AudienceSeats::Front;
            const int n=gap<0?-gap:gap;
            const float local=age+.24f-.087f*n-.094f*offset;
            const float notice=origin>=0&&n>0&&n<=4?
                smooth(local/.14f)*(1-smooth((local-.26f)/.38f)):0;
            return {t,lift,boo,fmaxf(accent,lift*(.45f+.55f*idle)),
                notice*(gap>0?.58f:-.58f),notice*(.44f+.32f*temper),type};
        }
    };
};
} // namespace Sand
