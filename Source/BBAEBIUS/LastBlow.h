#pragma once
#include "Performance.h"

namespace Sand {
// The socket sweep settles damage after the actors have posed. On the next
// simulation step Game::update stops both fighters and may switch the target
// instead of awarding a win. Keep only the outgoing take, never a combatant.
struct LastBlow {
    enum class Style { None, Fall, Cut, Draw, Hammer };
    struct Gesture {
        float bow=0,turn=0,gaze=0,look=0,reach=0,rest=0;
        V wrist{}; // rig centimetres, in the same space as the grip solver
    };
    struct Receipt {
        unsigned bout=0,swing=0,touch=0;
        int slot=-1,move=Slash,zone=Chest;
        BladeLine line=BladeLine::Free;
        float remaining=0,pitch=0;
    } edge;
    Style style=Style::None;
    unsigned bout=0;
    int phase=Fight;
    float call=0,span=0;
    bool skipped=false,voiced=false,attempted=false;
    float farewell=0;
    // The outgoing fighter has a single chance to speak. The cut, its
    // subtitle and the later verdict share the same pauseable bout clock.
    template<class Speak>
    bool parting(const Game& g,Speak&& say){
        if(attempted||skipped||!playing(g)||g.wait<.14f)return false;
        attempted=true;
        if(!g.b.touchSerial||g.wait>.62f||g.b.headLost||g.b.cuts[CutPlane::Waist].bone||
           g.b.mounted||g.b.lastZone==Head||g.b.trauma.ending==Condition::Delayed)return false;
        const float seconds=say();
        if(!(seconds>0)||!std::isfinite(seconds))return false;
        farewell=g.wait+cap(seconds,0,5.2f);
        const float later=fmaxf(call,farewell+.22f);
        span+=later-call;call=later;
        return true;
    }
    bool portrait(const Game& g)const{
        return !skipped&&farewell>0&&playing(g)&&g.wait>=.27f&&g.wait<call-.015f;
    }
    // A held breath between the initial reflex and the transfer to
    // physics. Dialogue continues in real time, never slow down the world.
    float gestureTime(const Game& g,float dt)const{
        if(!playing(g)||skipped||farewell<=0||g.wait<.18f||g.wait>=farewell-.37f)return dt;
        return dt*cap(.46f/fmaxf(.01f,farewell-.55f),.12f,.86f);
    }
    static constexpr float Fade=.28f;

    static float ease(float u){u=cap(u);return u*u*(3.f-2.f*u);}
    static float between(float t,float a,float b){return ease((t-a)/(b-a));}
    // The deciding stroke hangs for a moment, then the world catches up. The
    // verdict clock is scaled with it, and full speed is back before the cut
    // to the fallen man, so his last words keep their own time.
    // A fall without a stroke (bleeding, a distant collapse) stays in real time.
    float pace(const Game& g)const{
        if(!playing(g)||skipped||style==Style::None||style==Style::Fall)return 1.f;
        const float low=style==Style::Hammer?.22f:.28f;
        return low+(1.f-low)*between(g.wait,.10f,.27f);
    }
    static bool grounded(const Fighter& f){
        return f.hp>0&&!f.headLost&&!f.prone()&&!f.hop&&!f.mounted&&!f.legLost&&
            !f.dodge&&!f.stun&&!f.broken&&!f.knock&&!f.trauma.falling()&&
            !f.posture.busy()&&!f.gear.weaponBroken&&f.armed()&&!f.passing;
    }
    void record(const Game& g,const Fighter& before,unsigned accepted){
        edge={};
        const Fighter& a=g.a;
        const Fighter& b=g.b;
        if(!(accepted&1u)||g.phase!=Fight||g.trainingPell||!g.traceMelee||
           !grounded(a)||!a.swingSerial||a.swingSerial!=a.resolvedSwing||!a.edgeDriven||
           !(a.swing>0&&a.wind>0)||a.throwing!=Throw::None||a.move>Smash||
           b.hp>0||before.hp<=0||before.mounted||before.slot!=b.slot||
           before.touchSerial==b.touchSerial||b.trauma.ending==Condition::Delayed)return;
        const auto& hit=b.touch(b.touchSerial);
        if(hit.serial!=b.touchSerial||!hit.finalBlow||!hit.measured.valid()||hit.guarded||
           hit.parried||hit.straw||hit.action!=a.move||!(hit.depth>0))return;
        edge={g.boutId,a.swingSerial,b.touchSerial,b.slot,a.move,hit.zone,a.cut,a.swing,a.pointPitch};
    }
    void settle(const Game& g){
        const Receipt r=edge;
        *this={};
        if(!g.field||!g.playerView||!g.extendedStory||g.trainingPell||
           (g.phase!=Reward&&g.phase!=Champion)||g.a.hp<=0||g.b.hp>0)return;
        bout=g.boutId;phase=g.phase;
        style=Style::Fall;
        // Never play a remembered strike for bleeding, a mounted pass, another
        // lane, a broken weapon or a collapse at a distance.
        const V d=g.b.p-g.a.p;
        if(r.swing&&r.swing==g.a.swingSerial&&r.bout==bout&&r.slot==g.b.slot&&
           r.touch==g.b.touchSerial&&g.b.trauma.ending!=Condition::Delayed&&
           grounded(g.a)&&!g.b.mounted&&g.a.move==r.move&&d.len()>.40f&&
           d.len()<=g.a.reach()+.24f&&dot(d,g.a.face)>.10f){
            edge=r;
            style=g.a.weapon||r.move==Swing||r.move==Smash?Style::Hammer:
                r.move==Thrust||g.a.school==School::Hoplomachus||g.a.school==School::Retiarius?
                Style::Draw:Style::Cut;
        }
        call=style==Style::Hammer?1.48f:style==Style::Draw?1.36f:style==Style::Cut?1.27f:1.11f;
        const auto& fall=g.a.trauma;
        if(fall.falling()&&!g.a.prone()&&!g.a.legLost)
            call=fmaxf(call,fall.contact+fall.settle+fall.rise-fall.fallTime+.18f);
        span=call+1.15f+Fade;
    }
    bool owns(const Game& g)const{
        return style!=Style::None&&g.boutId==bout&&g.phase==phase&&g.a.hp>0&&g.b.hp<=0;
    }
    bool playing(const Game& g)const{return owns(g)&&g.wait<span;}
    bool defer(const Game& g)const{return owns(g)&&(skipped||g.wait<call);}
    void speech(const Game& g,float seconds){
        if(!playing(g)||voiced||defer(g))return;
        voiced=true;
        span=fmaxf(span,g.wait+cap(seconds,0,5.f)+.08f+Fade);
    }
    // Seconds into the winner's hop, which follows the call. A rival who was
    // given last words is not danced over.
    static constexpr float Relief=.24f;
    float joy(const Game& g)const{
        if(!playing(g)||skipped||farewell>0||g.a.mounted||g.wait<=call+Relief)return 0;
        return g.wait-call-Relief;
    }
    bool skip(const Game& g){
        if(!playing(g)||skipped||g.wait<.60f)return false;
        skipped=true;span=fminf(span,g.wait+Fade);
        return true;
    }

    // Strike just once. Run through the original directional clip, then
    // decelerate the follow-through and return the wrist with a separate
    // shoulder/elbow gesture. Animation samples only affect a render copy.
    float remaining(float t)const{
        const bool point=style==Style::Draw;
        const float end=style==Style::Hammer?1.02f:point?.91f:.78f;
        const float u=cap(t/end);
        const float travel=point?.25f*u+.75f*between(u,.12f,.97f):
            style==Style::Hammer?.40f*u+.60f*ease(u):.65f*u+.35f*ease(u);
        return edge.remaining*(1.f-travel);
    }
    // The round is over. Decay only visible recovery, never hp, bleeding,
    // inventory or game timers. A rider or missing leg has no standing take.
    static void recover(Fighter& actor,float t){
        if(actor.legLost&&actor.hop>0){
            const float until=actor.hop;
            actor.hop=fmaxf(0.f,until-t);
            if(!actor.hop){
                actor.topple(.88f);
                t-=until;
            }
        }
        actor.trauma.step(t,actor.prone());
        actor.hitAge+=t;
        actor.stun=fmaxf(0.f,actor.stun-t);
        actor.knock=fmaxf(0.f,actor.knock-t);
        actor.broken=fmaxf(0.f,actor.broken-t);
    }
    Gesture pose(const Game& g,Fighter& actor)const{
        Gesture p;
        if(!playing(g))return p;
        const float t=g.wait;
        recover(actor,t);
        if(!grounded(actor))return p;
        // Open the silhouette for the final portrait. Let the blade sink
        // to a low carry instead of drawing its point across the eyes.
        p.rest=between(t,style==Style::Fall?.05f:.69f,call+.12f);
        const V d=g.b.p-g.a.p;
        const float facing=dot(g.a.face,d.unit());
        // Let the eyes follow the descent before lifting the chin on the call.
        const float look=between(t,.15f,.78f)*(1.f-between(t,call+.05f,call+.89f));
        if(facing>0){
            p.gaze=look*cap(.60f-.104f*d.len(),.13f,.49f);
            p.look=look*cap(dot(g.a.face.right(),d.unit()),-.46f,.46f);
        }
        const float cheer=joy(g)>0?between(t,call+Relief,call+Relief+.24f):0;
        if(cheer>0){
            p.rest*=1.f-cheer;p.reach=cheer;p.wrist=V{16,38,176};
            return p;
        }
        if(style==Style::Fall)return p;
        actor.swing=remaining(t);
        if(actor.swing>0){
            actor.cut=edge.line;actor.pointPitch=edge.pitch;
            actor.move=edge.move;
        }
        const bool draw=style==Style::Draw;
        const bool hammer=style==Style::Hammer;
        const float out=between(t,0,draw?.23f:hammer?.44f:.34f);
        const float lift=between(t,draw?.38f:hammer?.61f:.45f,call+.15f);
        const float follow=out*(1.f-lift);
        const float recover=between(t,draw?.25f:hammer?.53f:.42f,call-.25f)*
            (1.f-between(t,call+.12f,call+.84f));
        const bool fromRight=edge.line==BladeLine::FromRight||edge.line==BladeLine::LowRight||
            edge.line==BladeLine::ChopRight||edge.line==BladeLine::RiseRight;
        const float side=fromRight?-1.f:1.f;
        p.bow=(hammer?.17f:draw?.105f:.069f)*follow+.037f*recover;
        p.turn=(draw?.06f:hammer&&edge.move==Smash?.045f:side*.19f)*follow-.08f*recover;
        p.gaze=fmaxf(.0f,p.gaze-.62f*p.bow);
        // Do not carry the arm back across a shield or demand a new grip.
        p.reach=recover*(1.f-.55f*cap(actor.leftGrip?actor.injury[Arm]:actor.rightArmInjury));
        p.wrist=draw?V{13,35,104}:hammer?V{23,50,92}:V{27,47,97};
        return p;
    }
};

// Frame in metres. Keep the viewpoint on the same side of the duel, even
// when the defeated body spins or rolls in Chaos. No camera-space root motion.
struct VictoryLens {
    struct Shot {
        V eye{},aim{};
        float fov=55;
        bool edit=false;
    };
    unsigned bout=0;
    int take=0;
    float sign=1;
    V axis{},spine{},focus{};
    template<class Sweep>
    Shot frame(const Game& g,const LastBlow& ending,V body,float dt,Sweep&& sweep,
               V face={},V look={}){
        const float t=g.wait;
        const V a=g.a.p,b=g.b.p;
        const bool mounted=g.a.mounted;
        const float height=mounted?1.06f:0;
        const float distance=(b-a).len();
        const bool single=distance>(mounted?5.6f:4.15f);
        const bool close=ending.portrait(g)&&look.len()>.5f&&(face-b).len()<4.f;
        const int next=t>=ending.call-.015f?2:close?3:1;
        const bool edit=!take||bout!=g.boutId||next!=take;
        auto posture=g.a.trauma;
        const bool prone=g.a.prone()||g.a.legLost;
        posture.step(t,prone);
        const float low=prone?1.f:cap(posture.low);
        if(!take||bout!=g.boutId){
            bout=g.boutId;
            axis={b.x-a.x,b.y-a.y,0};
            axis=axis.len()>.03f?axis.unit():g.a.face;
            spine=b+Up*1.15f;
            sign=1;
        }
        take=next;
        V drag=body-b;
        if(!(drag.len()<8.f))drag=spine-b;
        drag.z=cap(drag.z,.17f,1.63f);
        const float z=drag.z;
        drag.z=0;
        if(drag.len()>2.5f)drag=drag.unit()*2.5f;
        spine=mix(spine,b+drag+Up*z,1.f-expf(-10.f*cap(dt,0,.1f)));

        // Track the real torso during the fall. Lean into a low angle next
        // to a seated rider. At long range isolate the fall instead of
        // dollying through the arena to fit a distant pair into one frame.
        V center,advance,side;
        float lens;
        if(take==3){
            // Cut to the actual head socket, including kneeling and resting
            // poses. Keep the horizon level as the opponent rolls over.
            const V gaze=look.unit();
            const V mark=face+gaze*.067f;
            if(edit)focus=mark;
            const float follow=1.f-expf(-17.f*cap(dt,0,.10f));
            focus=mix(focus,mark,follow);
            if((focus-mark).len()>.24f)focus=mark+(focus-mark).unit()*.24f;
            const float arc=LastBlow::between(t,.27f,ending.call);
            center=focus+Up*.022f;
            center.z=fmaxf(b.z+.11f,center.z);
            side=axis.right()*(.93f-.14f*arc);
            advance=axis*(-.59f-.036f*arc)+Up*(.157f+cap(.83f+b.z-center.z)*.67f);
            lens=45.f-6.f*arc;
        }else if(take==1){
            const float ease=LastBlow::between(t,0,ending.call);
            const float floor=b.z;
            const V partner=single?b:a;
            const float span=(spine-partner).len();
            center=mix(partner,spine,single?.78f:.547f);
            center.z=floor+(single?.35f+.62f*(spine.z-floor):
                .982f+.254f*(spine.z-floor)+height*.46f-.32f*low);
            const float gap=single?0.f:cap(span-2.12f,0,4);
            // Leave the floor in frame for the last beat of the fall.
            const float settle=cap((1.05f+floor-spine.z)/.8f);
            // Open tight and low on the stroke, then release into the fall.
            const float strike=single||g.a.mounted||ending.style==LastBlow::Style::Fall?0.f:
                1.f-LastBlow::between(t,.13f,.64f);
            const float tracked=(single?3.24f:3.28f+.29f*settle+.75f*gap+1.61f*height)*(1.f-.27f*strike);
            const float travel=ease-.5f;
            side=axis.right()*(tracked+.18f*travel);
            advance=axis*(-.39f+.82f*travel);
            advance.z=(floor+1.04f+height*.48f-.21f*ease+1.21f*low-.34f*strike)-center.z;
            lens=57.f+1.8f*ease-5.f*strike;
        }else{
            const float rise=LastBlow::between(t,ending.call,ending.call+2.7f);
            const V front=g.a.face;
            const float tall=height-1.04f*low;
            center=a+front*.17f+Up*(1.45f+tall+.046f*rise);
            side=front.right()*(1.23f-.21f*rise+low*.86f);
            advance=front*(1.63f-.13f*rise)+Up*(-.23f+.083f*rise+1.92f*low);
            lens=49.f+low*14.f;
        }
        // A long lens crosses the near parapet on the raised bridge.
        // Stay on the deck and look down through the gap between rails.
        if(g.card.bridge()&&take!=3){
            advance.z=fmaxf(advance.z,1.98f+b.z-center.z);
            side=side*.80f;
        }
        auto room=[&](float mirror){
            const V arm=advance+side*mirror;
            float fraction=g.entry.cameraFraction(center.x,center.y,center.z,arm.x,arm.y,arm.z);
            const float wall=g.radius()+.41f;
            auto outside=[&](float u){
                const V p=center+arm*u;
                return p.x*p.x+p.y*p.y>wall*wall;
            };
            if(outside(fraction)){
                float lo=0,hi=fraction;
                for(int n=0;n<10;n++){
                    const float m=.5f*(lo+hi);
                    if(outside(m))hi=m;else lo=m;
                }
                fraction=lo;
            }
            return fminf(fraction,cap(sweep(center,center+arm)));
        };
        float free=room(sign);
        if(edit&&free<.97f){
            const float other=room(-sign);
            if(other>free+.015f){sign=-sign;free=other;}
        }
        V boom=advance+side*sign;
        if(free<.51f){
            // A wall at the end of a passage can obstruct both obliques.
            // First lift the lens away from the bodies.
            const V above=Up*3.f+side*(.23f*sign);
            const float safe=cap(sweep(center,center+above));
            if(safe*above.len()>free*boom.len()){boom=above;free=safe;}
        }
        const float half=lens*Tau/720.f;
        lens=fminf(90.f,atanf(tanf(half)/fmaxf(free,.30f))*720.f/Tau);
        return {center+boom*fmaxf(.01f,free),center,lens,edit};
    }
};
} // namespace Sand
