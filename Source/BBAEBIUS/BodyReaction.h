#pragma once
#include "Duel.h"
#include "RecoverySupport.h"
#include "HitMotion.h"

namespace Sand {
inline bool bodyActive(const Fighter& f){
    return f.hp>0&&!f.headLost&&f.trauma.ending==Condition::Active;
}

// Physical requirements only. Keep freeToAct and the existing attack timers
// at input time. Recheck the limb used by the move at contact or net release.
struct BodyUse {
    bool step[2]={},guard=false,weapon=false,net=false;
    bool allows(int move)const{
        if(move==Bash)return guard;
        if(move==Net)return net;
        if(move==Trip)return weapon&&step[0]&&step[1];
        return weapon&&(move==Slash||move==Thrust||move==Swing||move==Smash);
    }
    static BodyUse from(const Fighter& f){
        BodyUse out;
        if(!bodyActive(f)||f.knock||f.trauma.falling()||(f.prone()&&!f.crawling()))return out;
        if(!f.prone()&&!f.mounted){
            const auto in=SupportInput::from(f);
            for(int i=0;i<2;++i)out.step[i]=in.usable[i].sole;
        }
        out.guard=f.canBlock();
        out.net=!f.severed&&!f.slung(); // Game::choose already selects the school and throw cooldown.
        out.weapon=f.armed()&&!f.passing;
        return out;
    }
};

// Forward-declarable from Duel.h before the complete Game definition.
inline bool bodyAllows(const Fighter& f,int move){
    return BodyUse::from(f).allows(move);
}

// Per performer, keyed by stable slot rather than camera focus. Consume once
// on the game thread, before the existing Fallen guard hands motion to Chaos.
struct FallEdges {
    struct Event {
        bool start=false,dropLeft=false,dropWeapon=false;
        float pelvisDown=0,back[2]={}; // velocity changes in cm/s, left then right
    };
    unsigned bout=0;
    bool fallen=false,leftLost=false;
    void reset(unsigned id){*this={};bout=id;}
    Event take(unsigned id,const Fighter& f,bool leftAttached,bool weaponAttached){
        Event out;
        if(id!=bout||fallen)return out;
        fallen=!bodyActive(f);
        if(!leftLost&&((f.severed&&!f.slung())||fallen)){
            leftLost=true;
            out.dropLeft=leftAttached;
        }
        if(!fallen)return out;
        out.start=true;
        out.dropWeapon=weaponAttached;
        // Preserve the rider's launch and an already grounded body's contact.
        if(f.mounted||f.grounded)return out;
        const auto in=SupportInput::from(f);
        const float weight=1-cap(f.trauma.low);
        const bool abrupt=f.headLost||f.bothLegsLost;
        out.pelvisDown=(abrupt?145.f:78.f)*weight;
        for(int i=0;i<2;++i)if(in.usable[i].knee)
            out.back[i]=(abrupt?56.f:32.f)*weight;
        return out;
    }
};

// One consumer per Game, after tick has resolved simultaneous exits and
// replaced fallen team rivals. Share this single value with the UI and E08.
struct BoutResult {
    struct Start {
        unsigned bout=0;
        int phase=Fight;
        bool grandmother=false;
        bool started()const{return phase!=Fight;}
    };
    unsigned bout=0;
    bool sent=false;
    void reset(unsigned id){bout=id;sent=false;}
    Start take(const Game& g){
        if(g.boutId!=bout||sent||g.phase==Fight)return {};
        const auto cause=g.a.trauma.ending;
        const bool died=cause==Condition::Immediate||cause==Condition::Delayed;
        sent=true;
        return {bout,g.phase,g.phase==Defeat&&died};
    }
};

// Shared additive pose cues. All amplitudes are art direction in radians or cm.
// The observed fall timing is already selected by Trauma::drop. Do not sample it twice.
struct BodyReaction {
    float chestPitch=0,chestRoll=0,turn=0,head=0,breathing=0,shake=0;
    float drop=0,hop=0,braceLeft=0,braceRight=0,limp=0;
    float release=0,sway=0,lookYaw=0,lookPitch=0;
    bool active=false,shieldArm=false,oneLeg=false;
    // Snapshot the existing fall clock, never an extra get-up timer. The
    // proxy keeps B2 history per skeleton and never reads a live Fighter.
    SupportInput support;
    int sequence=0;
    float groundAge=0,pull=0,settled=0,leftHeight=9;
    float buckle[2]={}; // additive knee flexion, handed off at ground contact
    bool low=false;
    HitMotion reaction{};

    // Optional on the game thread, after Update and before the breath mixer.
    // Only replace the recoil term. A second read of the same sample is inert.
    void refine(const Fighter& f,HitMark mark){
        if(!active||mark.zone<0)return;
        HitMotion sample;
        if(f.recoil>0){
            // receive starts the guard clock at .18 s, and resets hitAge
            // only on damage. An older block cannot mask a new body hit.
            // For same-tick ties the caller supplies only the latest receipt.
            if(f.hitAge+f.recoil>.18001f)return;
            auto body=f;
            body.recoil=0;
            sample=HitMotion::from(body,mark);
        }else{
            // A pose replay can carry a measured mark without the live
            // contact ledger. Use that mark's own side and depth. A live
            // contact still requires the current, matching body reaction.
            if(reaction.active?mark.side!=reaction.side:f.touchSerial!=0)return;
            sample=HitMotion::from(f,mark);
        }
        if(sample.active)applyHit(f,sample);
    }
    static BodyReaction derive(const Fighter& f,float seconds,float flinch){
        BodyReaction out;
        if(!bodyActive(f)){
            out.support.active=out.support.grounded=false;
            for(auto& limb:out.support.usable)limb={false,false,false};
            return out;
        }
        out.active=true;out.shieldArm=!f.severed;
        const float deficit=cap(1-f.breath*.01f);
        const float effort=cap(.13f*f.speed+.45f*f.trauma.fatigue+deficit);
        const float lung=cap(f.lung/9);
        const float cold=cap(1-f.warmth*.01f);
        const float pain=cap(flinch/.36f);
        // A measured flinch replaces the old, uniform push. The latter
        // remains available to knockdowns and non-wounding reactions.
        const auto hit=HitMotion::from(f);
        const float impulse=(hit.active||f.recoil)?0.f:cap(f.trauma.kick/1.4f)*pain*pain;
        const float side=cap(dot(f.face.right(),f.push),-1,1);
        const float forward=cap(dot(f.face,f.push),-1,1);
        const float stagger=(f.lastZone==Head?1.f:f.lastZone==Leg?.44f:.74f)*impulse;
        const float inhale=.5f+.5f*sinf(seconds*(2.15f+lung*1.8f)+f.step*.13f);
        out.breathing=(.022f+effort*.045f+lung*.084f)*inhale;
        out.chestPitch=out.breathing+.19f*lung+.17f*cold+.105f*deficit+.23f*forward*stagger;
        out.chestRoll=-.24f*side*stagger+.135f*(int(f.severed)-int(f.rightArmLost));
        out.turn=(f.lastZone==Arm?.26f:.09f)*impulse*(side>.05f?-1.f:1.f);
        out.head=.18f*deficit+.1f*cold+.29f*stagger*(f.lastZone==Head?1:.47f);
        out.shake=(.016f*cold+.009f*f.trauma.grip)*(sinf(48*seconds)+.38f*sinf(79*seconds));
        out.limp=cap(f.trauma.limp+.17f*fmaxf(f.injury[Leg],f.remainingLegInjury));
        if(!f.prone()&&!f.trauma.falling()&&!f.mounted&&!f.dodge&&!f.knock){
            // Brief visual check of the actual impact, then eyes back on
            // the opponent. Don't compete with a roll, a brace or a strike.
            auto ease=[](float t){t=cap(t);return t*t*(3-2*t);};
            const float gaze=ease((f.hitAge-.09f)/.19f)*(1-ease((f.hitAge-.47f)/.37f))*
                (1-cap(f.swing*4))*(f.block?.23f:1.f);
            if(!hit.active&&!f.recoil&&f.lastZone!=Head){
                const float sign=f.lastSide==1?1.f:-1.f;
                out.lookYaw=sign*gaze*(f.lastZone==Arm?.61f:f.lastZone==Leg?.25f:.09f);
                out.lookPitch=gaze*(f.lastZone==Leg?.60f:f.lastZone==Arm?.41f:.45f);
            }
            if(!f.severed){
                const float onset=f.lastZone==Arm&&f.lastSide!=1?ease(f.hitAge/.12f):1.f;
                out.release=onset*f.armPain*(f.block?.19f:1.f);
                out.sway=out.release*sinf((1-f.armPain)*27.f)*.83f;
                out.chestRoll-=.062f*out.release;
            }
        }
        out.drop=.8f*effort+2.1f*cold+2*lung+2.4f*impulse;
        out.support=SupportInput::from(f);
        if(f.mounted)return out;
        const auto& t=f.trauma;
        out.sequence=t.sequence;
        out.oneLeg=out.support.hopping&&!f.ankle&&!f.knock&&!t.falling();
        out.support.hopping=out.oneLeg;
        out.low=t.falling()||f.prone();
        out.support.grounded=out.oneLeg||(out.low&&(t.contact>0?t.fallTime>=t.contact:f.grounded));
        // An occupied wrist cannot brace and perform a weapon action at once.
        // Otherwise the forearm or shield edge can catch the fall without
        // releasing the hand's existing grasp or moving the weapon socket.
        if(f.block||f.parry||f.recoil||f.throwing==Throw::CastNet||(f.swing&&f.move==Bash))
            out.support.usable[0].palm=false;
        if(f.swing||f.held||f.charging||f.throwing!=Throw::None)
            out.support.usable[f.leftGrip?0:1].palm=false;
        // A broken or absent board leaves the palm free. Guard cooldown
        // alone never removes the grip, and severed arms have no support.
        if(f.hasShield())out.leftHeight=f.boardSchool()==School::Murmillo||f.boardSchool()==School::Secutor?40.f:28.f;
        if(out.oneLeg){
            // Same phase as Game::walk, loading only the surviving knee.
            out.hop=cap(sinf(f.hop*8.38f));
            out.buckle[f.rightLegFirst?0:1]=.77f-.53f*out.hop;
            out.chestRoll+=(f.rightLegFirst?1.f:-1.f)*(.22f-.08f*out.hop);
            out.drop+=6*(1-out.hop);
        }
        if(t.descending()){
            // Peak before impact. LandingMotion owns the knees from contact on.
            const float descent=cap(t.fallTime/t.contact);
            const float fold=4*descent*(1-descent);
            for(int i=0;i<2;++i)if(out.support.usable[i].knee)out.buckle[i]=.52f*fold;
            out.drop+=(f.bothLegsLost?8.f:3.f)*fold;
        }
        if(out.low){
            if(out.support.grounded)out.groundAge=t.contact>0?t.fallTime-t.contact:f.collapse;
            const float landing=t.contact>0?cap((t.fallTime/t.contact-.26f)/.64f):float(f.grounded);
            const float rise=cap((out.groundAge-t.settle)/fmaxf(.01f,t.rise));
            const float catchWeight=landing*(f.prone()?1.f:1-rise);
            const bool left=out.support.usable[0].palm,right=out.support.usable[1].palm;
            out.braceLeft=left?catchWeight*(right&&t.orientation==3?.2f:1.f):0;
            out.braceRight=right?catchWeight*(left&&t.orientation==4?.2f:1.f):0;
            out.chestPitch+=(t.orientation==2?-.19f:.23f)*landing*(1-rise);
            if(f.prone()&&out.support.grounded){
                out.settled=cap(out.groundAge/fmaxf(.1f,t.settle));
                // Couple the pull to distance travelled, not global idle time.
                const bool canPull=left||right||out.support.usable[0].knee||out.support.usable[1].knee;
                if(canPull&&f.crawling()&&!f.root&&!f.knock&&!f.stun&&!f.broken)
                    out.pull=cap(f.speed/.79f)*sinf(f.step*2.4f);
            }
        }
        if(hit.active)out.applyHit(f,hit);
        return out;
    }
private:
    void applyHit(const Fighter& f,HitMotion sample){
        // A throw owns its hands until the game releases the prop.
        if(f.throwing!=Throw::None){
            sample.hand[1]={};
            if(f.throwing==Throw::CastNet)sample.hand[0]={};
        }
        if(f.parry||(f.swing&&f.move==Bash))sample.hand[0]={};
        chestPitch+=sample.pitch-reaction.pitch;
        chestRoll+=sample.roll-reaction.roll;
        turn=sample.turn;
        // Follow the rising forearm first, then look down as the weapon
        // yields. CastMotion shares this angle across neck and head.
        const float follow=cap((f.hitAge-.17f)/.16f);
        const float lower=sample.arm?.92f:f.lastZone==Leg?.54f:0.f;
        lookYaw=sample.lookYaw;
        lookPitch=cap(sample.lookPitch*(1+lower*follow*follow*(3-2*follow)),0,.86f);
        // Flexion cues for the standing solver, in radians. The hip
        // supplies the displacement. Keep both ankle targets in place.
        for(int i=0;i<2;++i)
            buckle[i]=support.usable[i].sole?sample.sink*(i==sample.side?.09f:.034f):0.f;
        reaction=sample;
    }
};
} // namespace Sand
