#pragma once
#include <cmath>

namespace Sand {
// One state per fighter. Game-world metres, seconds and m/s, Z up. Supply
// the authoritative foot position on every call, including after a push.
struct ActionTravel {
    struct Point {
        float x=0,y=0,z=0;
        Point operator+(Point b)const{return {x+b.x,y+b.y,z+b.z};}
        Point operator-(Point b)const{return {x-b.x,y-b.y,z-b.z};}
        Point operator*(float k)const{return {x*k,y*k,z*k};}
        float dot(Point b)const{return x*b.x+y*b.y+z*b.z;}
        float planar()const{return std::hypot(x,y);}
        bool finite()const{return std::isfinite(x)&&std::isfinite(y)&&std::isfinite(z);}
    };
    enum class Phase { Free, Slide, Air, Recover };
    struct Input {
        Point position{},velocity{},wish{};
        float stamina=100,wetness=0,friction=1,injury=0;
        bool grounded=false,leftFoot=true,rightFoot=true,rightLead=false;
        bool control=false,jump=false,alive=true,enabled=true,mounted=false;
    };
    struct Contact {
        // Sweep the whole body. Fraction is the last safe point, normal
        // points out of the obstacle. Sample floor at that safe XY.
        float fraction=1;
        Point normal{};
        float floor=0;
        bool hasFloor=true;
    };
    struct Impact {
        Point position{},incoming{},remaining{};
        Phase before=Phase::Free,after=Phase::Free;
        float seconds=0;
    };
    struct Step {
        Point position{},velocity{};
        Phase phase=Phase::Free;
        float low=0,recovery=0,cost=0,scrape=0;
        int leg=0; // -1 left, +1 right. Nonzero only on a dry friction event.
        bool owns=false,started=false,landed=false,blocked=false;
        Impact impact{}; // first obstruction, even if recovery ends in this tick
    };

    void reset(){*this={};}

    template<class Sweep>
    Step tick(const Input& in,float dt,Sweep&& sweep){
        Step out;
        out.position=in.position.finite()?in.position:Point{};
        out.velocity=in.velocity.finite()?in.velocity:Point{};
        if(!in.alive||in.mounted||!valid(in)){
            reset();
            heldCtrl=in.control;heldJump=in.jump;
            return out;
        }
        out.phase=phase;
        if(!(dt>0&&std::isfinite(dt))){
            out.owns=phase!=Phase::Free;
            out.low=low;out.recovery=recovery;
            if(out.owns)out.velocity=v;
            return out;
        }
        const bool jump=in.jump&&!heldJump,slide=in.control&&!heldCtrl;
        heldCtrl=in.control;heldJump=in.jump;
        const float hurt=limit(in.injury),wet=limit(in.wetness);
        const bool able=in.leftFoot&&in.rightFoot&&in.enabled&&hurt<.92f;
        if(phase==Phase::Free){
            if(!able||!in.grounded||(!jump&&!slide))return out;
            const float speed=in.velocity.planar(),wish=in.wish.planar();
            const float effort=limit(in.stamina*.01f);
            const float cost=(jump?21.f:14.f)+5*hurt;
            if(in.stamina<cost)return out;
            if(jump){
                phase=Phase::Air;
                const float keep=std::fmin(1.f,7.f/std::fmax(.01f,speed));
                v={in.velocity.x*keep,in.velocity.y*keep,3.72f*(.78f+.22f*effort)*(1-.34f*hurt)};
            }else{
                // A held walking key and a sharp reversal are not a slide.
                const float align=in.velocity.x*in.wish.x+in.velocity.y*in.wish.y;
                if(speed<4.2f||wish<.1f||align<.55f*speed*wish)return out;
                phase=Phase::Slide;
                const float keep=std::fmin(speed,7.2f)/speed*(.85f+.15f*effort)*(1-.28f*hurt);
                v={in.velocity.x*keep,in.velocity.y*keep,0};
                leg=in.rightLead?1:-1;
            }
            elapsed=distance=low=recovery=0;
            scraped=false;out.cost=cost;out.started=out.owns=true;
        }
        // Loss of support cancels propulsion. In flight the body still has
        // to fall until it lands, even when another action has been disabled.
        if(phase==Phase::Slide&&!able)recover(.24f);
        out.owns=true;
        float left=std::fmin(.25f,dt);
        while(left>1.e-7f&&phase!=Phase::Free){
            const float h=std::fmin(1.f/120,left);
            left-=h;
            if(phase==Phase::Recover){
                low*=limit(1-h/std::fmax(h,recovery));
                recovery=std::fmax(0.f,recovery-h);
                if(recovery<1.e-6f){phase=Phase::Free;low=recovery=0;}
                continue;
            }
            elapsed+=h;
            const Phase before=phase;
            const Point beforeV=v;
            Point next=out.position;
            if(phase==Phase::Slide){
                // Constant deceleration integrated to the stopping time.
                // Friction is relative to loose dry sand, wetness is residual water.
                const float friction=limit(in.friction,.35f,1.5f);
                const float brake=11.4f*friction*(1-.57f*wet)*(1+.28f*hurt);
                const float speed=v.planar();
                const float advance=std::fmin(h,speed/brake);
                const float loss=advance*brake/std::fmax(.001f,speed);
                next=next+v*(advance*(1-.5f*loss));
                v=v*(1-loss);
                low=limit(elapsed/.095f);
            }else{
                constexpr float gravity=9.81f;
                next=next+v*h;
                next.z-=.5f*gravity*h*h;
                v.z-=gravity*h;
            }
            const Contact hit=sweep(out.position,next);
            const float begin=std::fmin(.25f,dt)-left-h;
            auto obstructionAt=[&](Point position,float fraction,Point incoming){
                if(!out.blocked)out.impact={position,incoming,v,before,phase,std::fmax(0.f,begin+h*fraction)};
                out.blocked=true;
            };
            if(!std::isfinite(hit.fraction)||!hit.normal.finite()||
                (hit.hasFloor&&!std::isfinite(hit.floor))||hit.fraction<0||hit.fraction>1){
                if(phase==Phase::Air)v={0,0,std::fmin(v.z,0.f)};
                else recover(.18f);
                obstructionAt(out.position,0,beforeV);break;
            }
            Point safe=out.position+(next-out.position)*hit.fraction;
            const bool obstruction=hit.fraction<1;
            const Point incoming=beforeV+(v-beforeV)*hit.fraction;
            if(hit.hasFloor&&hit.floor>std::fmax(out.position.z,safe.z)+.15f){
                if(phase==Phase::Air)v={0,0,std::fmin(v.z,0.f)};
                else recover(.25f);
                obstructionAt(out.position,0,beforeV);break;
            }
            if(phase==Phase::Slide){
                distance+=(safe-out.position).planar();
                if(!scraped&&distance>=.12f&&wet<.22f){
                    out.scrape=(1-wet/.22f)*limit(in.friction,.35f,1.5f)*2.f;
                    out.leg=leg;scraped=true;
                }
                if(!hit.hasFloor||hit.floor<out.position.z-.15f){
                    phase=Phase::Air;low=0;
                }else{
                    safe.z=hit.floor;
                    if(obstruction||v.planar()<.18f||elapsed>=1.08f)
                        recover(.17f+.16f*hurt+(obstruction?.08f:0.f));
                }
            }
            if(obstruction&&phase==Phase::Air){
                // Advance only to the time of contact. Keep tangential momentum.
                v=incoming;
                const float n2=hit.normal.dot(hit.normal);
                if(n2>1.e-6f){
                    const float into=std::fmin(0.f,v.dot(hit.normal)/n2);
                    v=v-hit.normal*into;
                }else v={0,0,std::fmin(v.z,0.f)};
            }
            if(phase==Phase::Air&&hit.hasFloor&&safe.z<=hit.floor+.00001f&&v.z<=0){
                safe.z=hit.floor;
                out.landed=true;low=.42f;
                recover(.13f+.12f*hurt+.013f*std::fabs(v.z));
            }
            if(obstruction)obstructionAt(safe,hit.fraction,incoming);
            out.position=safe;
        }
        out.phase=phase;out.velocity=v;
        out.low=low;out.recovery=recovery;
        return out;
    }
private:
    friend struct RunFields;
    Phase phase=Phase::Free;
    Point v{};
    float elapsed=0,distance=0,low=0,recovery=0;
    int leg=0;
    bool heldCtrl=false,heldJump=false,scraped=false;
    void recover(float duration){
        phase=Phase::Recover;v={};recovery=duration;
    }
    static float limit(float x,float a=0,float b=1){return std::fmax(a,std::fmin(b,x));}
    static bool valid(const Input& i){
        return i.position.finite()&&i.velocity.finite()&&i.wish.finite()&&
            std::isfinite(i.friction)&&std::isfinite(i.wetness)&&
            std::isfinite(i.stamina)&&std::isfinite(i.injury);
    }
};
} // namespace Sand
