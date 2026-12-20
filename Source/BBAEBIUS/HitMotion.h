#pragma once
#include <cmath>

namespace Sand {
// Capture only the accepted body contact, after the gameplay depth is known.
// Keep it with the victim and replace it on the next hit. No timer or FX here.
struct HitMark {
    int zone=-1,side=-1;
    float depth=0,x=0,y=0;
    bool foot=false;
    template<class Touch>
    static HitMark measured(const Touch& hit,float depth){
        if(!hit.valid()||hit.shield||hit.zone<0||hit.zone>3||!(depth>0&&depth<=1)||
           !std::isfinite(hit.relative.x)||!std::isfinite(hit.relative.y)||!std::isfinite(hit.relative.z))return {};
        const float length=std::hypot(hit.relative.x,hit.relative.y);
        const float scale=length>.001f?1.f/length:0;
        return {hit.zone,hit.right?1:0,depth,hit.relative.x*scale,hit.relative.y*scale,hit.foot};
    }
};

// Read-only layer over the existing hurt take, in the actor's local frame.
// Lengths are cm, rotations radians, age seconds. Index 0 is shield side.
struct HitMotion {
    enum Site {Torso,Upper,Lower,Skull}; // Sand::Zone, asserted in noon_c10
    struct Hand {float back=0,out=0,down=0;};
    Hand hand[2]{};
    int side=-1;
    float turn=0,roll=0,pitch=0,lookYaw=0,lookPitch=0;
    float shift=0,sink=0,hipRoll=0;
    float hurt=1,opposite=1,legs=1;
    bool active=false,arm=false;

    // Reuse the loaded Littoral41 hurt take. Preserve locomotion under
    // upper-body flinches and keep the unaffected hand near its own take.
    float weight(int bone)const{
        if(!active||bone<=0||bone>18)return 1;
        if((bone>=9&&bone<=11)||bone>=16||bone==1)return legs;
        if(arm&&((side==0&&bone>=5&&bone<=8)||(side==1&&bone>=12&&bone<=15)))
            return opposite;
        return hurt;
    }

    template<class Actor>
    static HitMotion from(const Actor& f,HitMark mark={}){
        HitMotion out;
        const float age=f.hitAge;
        const int zone=f.lastZone;
        // Let the original landing, brace, crawl, hop, saddle and dodge
        // own their contacts. A parry must not restart a prior body hit.
        if(!(f.hp>0)||f.headLost||f.trauma.ending!=decltype(f.trauma.ending)::Active||
           f.trauma.falling()||f.prone()||f.hop||f.mounted||f.dodge||f.knock||
           f.recoil||!(age>=0&&age<4.f)||zone<Torso||zone>Skull)return out;
        const bool armHit=zone==Upper,legHit=zone==Lower;
        // Measured and host-estimated right hits both use the weapon side.
        // A contact without a side uses the left until only the right remains.
        const int index=(f.lastSide==1||(legHit&&f.legLost))?1:0;
        if(mark.zone>=0&&(mark.zone!=zone||mark.side!=index||!(mark.depth>0&&mark.depth<=1)||
            !std::isfinite(mark.x)||!std::isfinite(mark.y)))return out;
        const float load=armHit&&index?f.rightArmInjury:
                         legHit&&index?f.remainingLegInjury:f.injury[zone];
        // A measured follow-up may be a graze on a badly hurt arm. Never
        // replace its depth with the accumulated injury when a mark exists.
        const float depth=mark.zone>=0?mark.depth:load;
        if(!(depth>0)||!std::isfinite(depth)||!std::isfinite(f.trauma.kick))return out;
        const float strong=clamp(depth);
        const float severity=(.12f+.88f*strong)*(.74f+.26f*clamp(f.trauma.kick/1.4f));
        const float sign=index?1.f:-1.f;
        const bool direction=mark.zone>=0&&(mark.x!=0||mark.y!=0);
        const float x=direction?mark.x:f.push.x,y=direction?mark.y:f.push.y;
        const float across=clampSigned(y*f.face.x-x*f.face.y);
        const float along=clampSigned(x*f.face.x+y*f.face.y);
        const float easeOut=1-ease((age-.17f)/(.20f+.12f*strong));
        const float pulse=ease(age/.095f)*easeOut*severity;
        const float yield=ease((age-.045f)/.16f)*(1-ease((age-.29f)/(.22f+.38f*strong)))*severity;
        const float settle=1-ease((age-.38f)/.49f);
        const float gait=legHit&&f.speed>.12f&&f.slow>0&&std::isfinite(f.step)?
            ease(age/.16f)*(1-ease((age-3.6f)/.4f))*clamp(f.speed/1.5f)*
            clamp(f.slow/.28f)*(.5f+.5f*sign*std::sin(f.step)):0;
        if(settle<=0&&yield<=0&&gait<=0)return out;
        const bool busy=f.swing>0||f.held||f.charging;
        const float control=busy?.18f:f.block?.32f:1.f;
        out.active=true;out.arm=armHit;out.side=index;
        const float twist=armHit?.205f:legHit?.094f:0;
        // A front impact pushes the struck shoulder back. A reverse hit
        // changes the torque, a transverse hit instead rolls the trunk.
        out.turn=control*pulse*(-sign*twist*along-.105f*across);
        out.roll=control*(-.15f*across*pulse-(armHit?.103f*sign*yield:0));
        out.pitch=control*((zone==Skull?.15f:.086f)*pulse*along+
                           (zone==Torso?.19f:.054f)*yield);
        const float look=ease((age-.095f)/.19f)*settle*control*(.27f+.73f*strong);
        if(zone!=Skull){
            out.lookYaw=sign*(armHit?.59f:legHit?.24f:.05f)*look;
            out.lookPitch=(armHit?.39f:legHit?.59f:.43f)*look;
        }
        if(armHit&&!f.lostArm(index!=0)&&(index?!busy:!f.block&&(!f.leftGrip||!busy))){
            // Retain D07's shield release. Do not lower the same hand twice.
            const float free=index?1.f:1-clamp(f.armPain);
            auto& hand=out.hand[index];
            hand.back=-along*8.5f*pulse;
            hand.out=3.2f*pulse+sign*across*2.f*pulse;
            hand.down=free*(15.f*yield-2.f*pulse);
        }
        if(legHit&&!f.legLost){
            const float dip=(mark.foot?1.08f:1.f)*yield+.43f*gait*severity;
            // Shift to the sound leg and roll the affected hip down.
            // The rig solves both knees against the original ankle targets.
            out.shift=-sign*3.1f*dip;out.sink=3.7f*dip;out.hipRoll=-sign*.096f*dip;
        }
        out.hurt=clamp(.18f+.79f*strong);
        out.opposite=.42f*out.hurt;
        out.legs=legHit?.74f*out.hurt:.23f*out.hurt;
        return out;
    }
private:
    static float clamp(float t){return std::fmax(0.f,std::fmin(t,1.f));}
    static float clampSigned(float t){return std::isfinite(t)?std::fmax(-1.f,std::fmin(t,1.f)):0.f;}
    static float ease(float t){t=clamp(t);return t*t*(3-2*t);}
};
} // namespace Sand
