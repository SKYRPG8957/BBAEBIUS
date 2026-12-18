#pragma once
#include "ImpactRoute.h"
#include "Performance.h"

namespace Sand {
// Presentation only. The committed attack can briefly resist the contact;
// the opponent, collision clock, input and world time continue uninterrupted.
struct ImpactCadence {
    struct Hold {
        unsigned serial=0;
        int clip=-1,take=-1;
        float age=0,at=0,phase=0,span=0,force=0;
        bool guard=false;
        static bool committed(const Fighter& f){
            return f.edgeClosed&&f.swing>0&&f.hp>0&&!f.mounted&&!f.headLost&&!f.prone()&&!f.evading();
        }
        template<class Pose>
        void begin(const Fighter& f,const Pose* pose,const ImpactRoute::Pulse& p,bool first){
            if(!pose||!committed(f)||f.swing<.16f||!f.swingSerial||
               pose->Cue.attack==AttackMotion::Line::None)return;
            serial=f.swingSerial;take=pose->Current;clip=pose->Cue.clip;
            age=0;at=pose->At;phase=pose->Cue.phase;guard=p.guarded;
            force=cap(p.force+.11f*p.guarded+.14f*p.breaks());
            const float hold=.009f+.019f*force+.005f*p.heavy+.004f*p.guarded;
            span=hold*(first?.62f:1.f);
        }
        template<class Pose>
        void follow(const Fighter& f,Pose* pose){
            if(!serial)return;
            if(!pose||!committed(f)||f.swingSerial!=serial||pose->Current!=take||pose->Cue.clip!=clip||
               pose->Cue.attack==AttackMotion::Line::None||age>=.15f||pose->At<at||pose->Cue.phase<phase){
                *this={};return;
            }
            if(age<=0)return;
            // Retain 12% of the motion through the squeeze. Pay the small
            // delay back on the same clip, smoothly and without rewinding it.
            const float t=cap((age-span)/(.15f-span));
            const float lag=.88f*fminf(age,span)*(1-t*t*(3-2*t));
            const float u=cap(1-lag/age);
            pose->At=at+(pose->At-at)*u;
            pose->Cue.phase=phase+(pose->Cue.phase-phase)*u;
            pose->Cue.kick=fmaxf(pose->Cue.kick,AttackMotion::rebound(age,force,guard));
        }
    };
    Hold wind[2]{};
    ImpactRoute contact;
    V shift{},direction{};
    float elapsed=0,duration=0,weight=0;
    int mode=-1;
    bool received=false;
    void reset(){*this={};}
    static float limit(int camera,bool riding){
        return camera==1?.0032f:riding?.0055f:camera==3?.012f:.009f;
    }
    template<class Pose>
    void step(const Game& g,float dt,int camera,bool live,V blade,Pose* hero,Pose* other,
              const ImpactRoute::Panels& gear,float reduction=0){
        if(!live||!g.playerView||!g.field||g.phase!=Fight||g.entry.holding()||
           g.a.hp<=0||g.b.hp<=0||!(dt>0&&dt<=.125f)){
            reset();return;
        }
        const int selected=g.firstView?1:camera;
        if(mode!=selected||contact.bout!=g.boutId||g.time<contact.stamp){
            reset();mode=selected;
        }
        for(auto& w:wind)w.age+=dt;
        elapsed+=dt;
        float strongest=0;
        const auto batch=contact.read(g,gear);
        for(int i=0;i<batch.size;++i){
            const auto& p=batch.events[i];
            if(p.surface==ImpactRoute::Surface::Air)continue;
            const bool hurt=p.body==0;
            if((!hurt&&p.body!=ImpactRoute::owner(g,g.b))||!(g.contacts&(hurt?1:2)))continue;
            const Fighter& actor=hurt?g.b:g.a;
            const auto& victim=hurt?g.a:g.b;
            // A measured sweep has already closed. Never move a live blade
            // into a different line, or hold a fall, evade, walk or next swing.
            if(p.serial&&victim.touch(p.serial).measured.valid())
                wind[hurt?1:0].begin(actor,hurt?other:hero,p,selected==1);
            const float strength=cap((p.force+.14f*p.parry+.18f*p.breaks())*(1-.4f*p.slide));
            if(strength<=strongest)continue;
            strongest=weight=strength;
            received=hurt;elapsed=0;
            duration=p.parry?.088f:p.heavy?.131f:.109f;
            direction=(p.direction*(hurt?1.f:-1.f)-Up*(hurt?.10f:.16f)).unit();
        }
        wind[0].follow(g.a,hero);
        wind[1].follow(g.b,other);
        if(g.freeLook||reduction>=1){shift={};duration=0;return;}
        V wanted{};
        const float ceiling=limit(selected,g.a.mounted)*(1-cap(reduction));
        if(elapsed<duration){
            const float pulse=sq(sinf(.5f*Tau*elapsed/duration));
            // Reuse the swept edge axis. Do not add its translation twice
            // or amplify a simultaneous incoming/outgoing pair.
            V axis=direction;
            if(ImpactRoute::valid(blade)&&blade.len()>.0001f&&dot(blade,axis)>0)
                axis=mix(axis,blade.unit(),.72f).unit();
            // Third person already has MotionComfort for hits on Minwoo.
            const float overlap=received&&selected!=1?1-.84f*cap(g.a.flash*5):1.f;
            wanted=axis*(pulse*weight*ceiling*overlap);
        }
        const V travel=wanted-shift;
        const float stepMax=ceiling*dt*32;
        shift=shift+(travel.len()>stepMax?travel.unit()*stepMax:travel);
        if(shift.len()>ceiling)shift=shift.unit()*ceiling;
        if(shift.len()<.00001f)shift={};
    }
    // Eye, aim and the sweep endpoints are in world metres. Sweep returns
    // the unobstructed fraction. Apply the result equally to Eye and Aim.
    template<class Sweep>
    V place(const Game& g,V eye,V aim,bool selecting,Sweep&& sweep)const{
        if(!ImpactRoute::valid(eye)||!ImpactRoute::valid(aim)||shift.len()<.00001f||
           g.freeLook||!g.playerView||g.phase!=Fight||g.entry.holding())return {};
        const V ray=(aim-eye).unit();
        if(ray.len()<.99f)return {};
        const V along=ray*dot(shift,ray);
        V across=shift-along;
        const V focus=g.b.p+Up*(g.b.prone()?.45f:1.22f);
        const float depth=fmaxf(.27f,dot(focus-eye,ray));
        // About 2.5 pixels at 1600x900/80 deg. A raised shield or a
        // captured pointer keeps an even narrower envelope.
        const float lateral=depth*(selecting?.00036f:g.a.block?.00084f:.0025f);
        if(across.len()>lateral)across=across.unit()*lateral;
        const V move=along+across;
        if(move.len()<.00001f)return {};
        const V end=eye+move;
        if(end.z<.20f||hypotf(end.x,end.y)>g.radius()+.55f)return {};
        const float room=sweep(eye,end);
        return std::isfinite(room)?move*cap(room):V{};
    }
};
} // namespace Sand
