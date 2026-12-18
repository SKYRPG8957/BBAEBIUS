#pragma once
#include "Duel.h"

namespace Sand {
// Shared additive pose cues. All amplitudes are art direction in radians or cm.
// The observed fall timing is already selected by Trauma::drop. Do not sample it twice.
struct BodyReaction {
    float chestPitch=0,chestRoll=0,turn=0,head=0,breathing=0,shake=0;
    float drop=0,hop=0,braceLeft=0,braceRight=0,limp=0;
    bool active=false,shieldArm=false,oneLeg=false;
    static BodyReaction derive(const Fighter& f,float seconds,float flinch){
        BodyReaction out;
        if(f.hp<=0||f.headLost||f.trauma.ending!=Condition::Active)return out;
        out.active=true;out.shieldArm=!f.severed;
        const float deficit=cap(1-f.breath*.01f);
        const float effort=cap(.13f*f.speed+.45f*f.trauma.fatigue+deficit);
        const float lung=cap(f.lung/9);
        const float cold=cap(1-f.warmth*.01f);
        const float pain=cap(flinch/.36f);
        const float impulse=cap(f.trauma.kick/1.4f)*pain*pain;
        const float side=cap(dot(f.face.right(),f.push),-1,1);
        const float forward=cap(dot(f.face,f.push),-1,1);
        const float stagger=(f.lastZone==Head?1.f:f.lastZone==Leg?.44f:.74f)*impulse;
        const float inhale=.5f+.5f*sinf(seconds*(2.15f+lung*1.8f)+f.step*.13f);
        out.breathing=(.022f+effort*.045f+lung*.084f)*inhale;
        out.chestPitch=out.breathing+.19f*lung+.17f*cold+.105f*deficit+.23f*forward*stagger;
        out.chestRoll=-.24f*side*stagger+(f.severed?.135f:0);
        out.turn=(f.lastZone==Arm?.26f:.09f)*impulse*(side>.05f?-1.f:1.f);
        out.head=.18f*deficit+.1f*cold+.29f*stagger*(f.lastZone==Head?1:.47f);
        out.shake=(.016f*cold+.009f*f.trauma.grip)*(sinf(48*seconds)+.38f*sinf(79*seconds));
        out.limp=cap(f.trauma.limp+.17f*f.injury[Leg]);
        out.drop=.8f*effort+2.1f*cold+2*lung+2.4f*impulse;
        out.oneLeg=f.legLost&&!f.bothLegsLost&&!f.ankle&&f.hop>0&&!f.knock;
        if(out.oneLeg){
            // Same phase as Game::walk. The right leg is the only remaining support.
            out.hop=cap(sinf(f.hop*8.38f));
            out.chestRoll-=.22f-.08f*out.hop;
            out.drop+=6*(1-out.hop);
        }
        if(f.trauma.falling()&&f.trauma.contact>0){
            const auto& t=f.trauma;
            const float landing=cap((t.fallTime/t.contact-.26f)/.64f);
            const float recover=cap((t.fallTime-t.contact-t.settle)/fmaxf(.01f,t.rise));
            const float catchWeight=landing*(1-recover);
            const bool back=t.orientation==2;
            out.braceLeft=out.shieldArm?catchWeight*(t.orientation==3?.2f:1):0;
            out.braceRight=catchWeight*(t.orientation==4?.2f:1);
            out.chestPitch+=(back?-.19f:.23f)*catchWeight;
        }
        return out;
    }
};
} // namespace Sand
