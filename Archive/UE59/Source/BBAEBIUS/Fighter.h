#pragma once
#include <math.h>
#include "ReadOpponent.h"
#include "ArenaSurface.h"

namespace Sand {
constexpr float Tau = 6.283185307f;
inline float cap(float a,float lo=0,float hi=1){ return fminf(hi,fmaxf(lo,a)); }
inline float sq(float x){return x*x;}
struct V {
    float x=0,y=0,z=0;
    V operator+(V b)const{return {x+b.x,y+b.y,z+b.z};}
    V operator-(V b)const{return {x-b.x,y-b.y,z-b.z};}
    V operator*(float t)const{return {x*t,y*t,z*t};}
    float len()const{return sqrtf(x*x+y*y+z*z);}
    V unit()const{return *this*(1/fmaxf(.0001f,len()));}
    V right()const{return {-y,x,0};}
};
constexpr V Up={0,0,1};
inline V cross(V a,V b){return {a.y*b.z-b.y*a.z,a.z*b.x-b.z*a.x,a.x*b.y-b.x*a.y};}
inline float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline V mix(V a,V b,float u){return a+(b-a)*u;}
inline V dir(float t){return {cosf(t),sinf(t),0};}
struct Dice {
    unsigned seed=3411;
    float roll(){seed=1664525u*seed+1013904223u;return (seed>>8)*(1.f/16777216);}
};
enum Zone { Chest, Arm, Leg, Head };
enum Move { Slash, Thrust, Swing, Smash, Bash, Trip, Net };
constexpr int FinalRound=5;
constexpr float MountedRunSpeed=16.27f;
enum Phase { Fight, Reward, Defeat, Champion };
enum Button { Forward=1, Back=2, Left=4, Right=8, Light=16, Heavy=32, Guard=64,
    Dodge=128, Aim=256, One=512, Two=1024, Three=2048, Restart=4096, Shove=8192, Focus=16384, TurnLeft=32768, TurnRight=65536, ContinueRun=131072, Creep=262144, Ride=524288 };
enum Sound { StepDust=1, Clash=2, Hit=4, Roar=8, Gasp=16, Whoosh=32 };
struct Rule {int hp,guard;float duration;};
constexpr Rule Rules[7][3]={
#include "Balance.inl"
};
// Entries are campaign inspirations. Skill and tactics are game values.
struct Career {int bouts,wins;float skill;};
constexpr Career opponents[5]={{0,0,.13f},{3,3,.31f},{13,0,.72f},{14,14,.87f},{34,21,.97f}};
#include "Response.h"
#include "Contact.h"
struct Fighter {
    Trauma trauma;
    bool connected=false,observed=false,disarmed=false,legRight=false,bothFeet=false;
    bool missingArm(bool right)const{return right?disarmed:severed;}
    bool missingLeg(bool right)const{return bothLegsLost||(legLost&&right==legRight);}
    bool missingFoot(bool right)const{return missingLeg(right)||bothFeet||(ankle&&rightFoot==right);}
    bool prone()const{return ankle||bothLegsLost||(legLost&&!hop);}
    bool crawling()const{return prone()&&grounded&&skill>=.6f&&hp>0&&breath>0&&!trauma.falling();}
    void finish(Condition result){
        if(trauma.ending==Condition::Active)trauma.ending=result;
        hp=0;interrupt();
    }
    void topple(float severity){
        trauma.drop(push.len()>.1f?push:face*(-1),face,severity,skill,speed);
        // Regaining a low base takes less time than standing up.
        if(prone())trauma.rise=.91f-.21f*skill;
        knock=fmaxf(knock,trauma.contact+trauma.settle+trauma.rise-trauma.fallTime);
        interrupt();
    }
    float skill=.2f,collapse=0;
    bool ankle=false,rightFoot=false,grounded=false;
    void loseFoot(bool right){
        if(missingFoot(right)||hp<=0)return;
        if(ankle)bothFeet=true;
        hop=0;
        ankle=true;rightFoot=right;interrupt();collapse=0;
        bleed=fmaxf(bleed,3.75f);
        trauma.record(InjuryKind::Amputation,Leg);topple(.85f);
        stun=.74f;flash=.19f;lastZone=Leg;
    }
    V p,face,dashDir,stride;
    float hp=100,maxHp=100,guard=100,breath=100,armor=0,power=1;
    float bleed=0,lung=0,stun=0,broken=0,slow=0,winded=0,locked=0,root=0,knock=0;
    float flash=0,dodge=0,charging=0,swing=0,wind=0,force=0,cool=0,step=0,speed=0,fall=0;
    float injury[4]={};
    float arms[2]={},legs[2]={};
    int lastBone=-1;
    V woundOffset;
    bool trackedWound=false;
    float warmth=100,hop=0,drip=0;
    bool headLost=false,legLost=false,bothLegsLost=false,mounted=false;
    float remainingLegInjury=0;
    float recoil=0,parry=0;
    static constexpr float FakeTime=.46f;
    float feint=0,guardTime=0;
    int guardZone=Chest;
    bool spear=false;
    bool longWeapon()const{return (mounted||spear)&&!disarmed;}
    float feintWeight()const{
        if(feint<=0)return 0;
        float x=cap(1-feint/FakeTime);
        float w=x<.59f?x/.59f:(1-x)/.41f;
        return w*w*(3-2*w);
    }
    int lastZone=Chest;
    V push;
    void interrupt(){
        held=0;charging=swing=dodge=feint=guardTime=0;block=false;
    }
    int target=Chest,move=Slash,weapon=0,held=0;
    unsigned swingId=0;
    bool block=false,severed=false;
    void decay(float dt){
        float* timers[]={&stun,&broken,&slow,&winded,&locked,&root,&knock,&flash,&dodge,&cool,&recoil,&parry,&guardTime,&feint};
        for(float* t:timers)*t=cap(*t-dt,0,99);
        if(bleed>0){
            hp=fmaxf(0,hp-dt*bleed);
            warmth=fmaxf(0,warmth-dt*bleed*.92f);
        }
        trauma.step(dt,prone());
        if(bleed>0&&!hp)finish(Condition::Delayed);
        if(prone()){
            collapse+=dt;
            grounded=trauma.low>=.999f;
            if(grounded&&skill<.6f&&collapse>(legLost?.42f:2.2f+skill*4))finish(Condition::Incapacitated);
        }
        if(legLost&&hop>0){
            hop=fmaxf(0,hop-dt);
            if(!hop){topple(.88f);if(skill<.6f)finish(Condition::Incapacitated);}
        }
        if(lung>0){
            breath=cap(breath-dt*lung,0,100);
            if(breath<=0)finish(Condition::Incapacitated);
        }else if(!held && !swing && !dodge)breath=cap(breath+dt*18,0,100);
        if(!block && !broken && !winded)guard=cap(guard+dt*12,0,100);
    }
    bool freeToAct()const{return !(disarmed&&severed) && (!prone()||crawling()) && hp>0 && !stun && !broken && !swing && !dodge && !knock && !feint;}
    float reach()const{return (prone()?-.34f:0.f)+(longWeapon()&&move!=Bash?1.03f:0.f)+(move==Bash?1.48f:move==Thrust?2.35f:2.06f)+force*.24f;}
    float progress()const{return swing>0?1-swing/(wind+.38f):0;}
    void start(int action,float charge,bool npc){
        if(disarmed&&severed)return;
        if(disarmed)action=Bash;
        if(action==Bash&&severed)return;
        connected=observed=false;feint=guardTime=0;
        ++swingId;move=action; force=charge; held=0; charging=0; block=false;
        wind=(npc?.53f:.145f)+.11f*charge+.13f*trauma.grip+.1f*trauma.dizzy;
        if(prone()){wind+=.12f;target=Leg;}
        swing=wind+.38f;cool=swing+(npc?.55f:.06f);
    }
    // Fictional, normalized gameplay depth. Not a medical model.
    float receive(int action,int zone,float strength,float charge,bool frontal=true,int side=-1,bool foot=false){
        if(dodge>.08f || hp<=0)return -1;
        bool right=side<0?(zone==Leg && legLost && !legRight):side==1;
        if(zone==Arm && missingArm(right))zone=Chest;
        if(zone==Leg && missingLeg(right))zone=Chest;
        if(zone==Leg && bothLegsLost)zone=Chest;
        bool guarded=frontal && block && !broken;
        auto rule=Rules[action][guarded?0:broken>0?2:1];
        if(guarded){
            recoil=.18f;
            if(parry>0){parry=0;guard=cap(guard+12,0,100);return 0;}
            guard=fmaxf(0,guard-rule.guard*strength*(1+charge*1.8f)*(1+.42f*trauma.grip));
            if(!guard){broken=1.5f;block=false;guardTime=0;}
            return 0;
        }
        float depth=cap((.34f+charge*.66f)*strength*(1-armor),.08f,1);
        float damage=rule.hp*(1+charge*.85f)*strength*(1-armor)*(zone==Head?1.38f:1);
        hp=fmaxf(0,hp-damage);
        if(action==Net){root=rule.duration;return depth;}
        // Legacy setup may supply an initial injury for an unspecified side.
        if(zone==Arm){
            if(side<0 && !arms[0]&&!arms[1])arms[0]=injury[Arm];
            arms[right]+=depth;
        }
        if(zone==Leg){
            if(side<0&&!legs[0]&&!legs[1])legs[right]=injury[Leg];
            legs[right]+=depth;
        }
        if(zone==Leg && legLost)remainingLegInjury+=depth;
        else injury[zone]+=depth;
        lastZone=zone;
        flash=.19f;
        switch(action){
            case Slash: winded=rule.duration;break;
            case Thrust: locked=rule.duration;break;
            case Swing: stun=rule.duration;break;
            case Smash: winded=rule.duration;break;
            case Bash: knock=rule.duration;break;
            case Trip: slow=rule.duration;break;
            case Net: root=rule.duration;break;
        }
        InjuryKind kind=action==Slash?InjuryKind::Cut:action==Thrust?InjuryKind::Puncture:
            action==Trip?InjuryKind::Strain:action==Bash&&zone==Arm?InjuryKind::Dislocation:
            action==Smash&&depth>.74f?InjuryKind::Fracture:InjuryKind::Bruise;
        if((zone==Chest||zone==Head)&&depth>.8f&&(action==Smash||action==Thrust))
            kind=InjuryKind::Internal;
        trauma.record(kind,zone);
        // Distinct reaction paths require repeated observations. All magnitudes
        // below are fictional balance values, independent of clinical frequencies.
        float load=cap(depth*(1+.18f*injury[zone]+.05f*speed)+.17f*trauma.shock);
        if(trauma.evidence&1u)trauma.strain=cap(trauma.strain+load*.58f);
        if(trauma.evidence&4u){
            trauma.shock=cap(trauma.shock+load*.38f);
            float& local=zone==Arm?trauma.grip:zone==Leg?trauma.limp:zone==Head?trauma.dizzy:trauma.fatigue;
            local=cap(local+load*.62f);
        }
        if((trauma.evidence&8u)&&action==Trip&&load>.53f)topple(load);
        if((trauma.evidence&2u)&&action==Smash&&load>.88f&&!prone())topple(load);
        if(action==Slash && depth>.70f && zone==Head && injury[Head]>=2.25f){
            headLost=true;finish(Condition::Immediate);
        }
        if(action==Slash && zone==Leg){
            if(foot && !missingFoot(right) && depth>.68f)loseFoot(right);
            else if(!foot && depth>.70f && !missingLeg(right) &&
                    fmaxf(legs[right],legLost?remainingLegInjury:0.f)>=1.55f){
                if(legLost){
                    bothLegsLost=true;hop=0;bleed=fmaxf(8,bleed);topple(1);
                }else{
                    legLost=true;legRight=right;hop=ankle?0.f:2.25f;dodge=0;
                    bleed=fmaxf(bleed,5.f);
                    if(ankle)topple(1);
                }
                trauma.record(InjuryKind::Amputation,Leg);
            }
        }
        if(zone==Arm && action==Slash && depth>.70f && arms[right]>=1.55f && !missingArm(right)){
            if(right){disarmed=true;interrupt();}
            else{severed=true;block=false;}
            bleed=fmaxf(bleed,8.f);
            trauma.record(InjuryKind::Amputation,Arm);
            if(disarmed&&severed)finish(Condition::Incapacitated);
        }else if(action==Slash && depth>.56f)bleed=fminf(11,bleed+.65f);
        if(zone==Chest && action==Thrust && depth>.67f)lung=fmaxf(lung,6+depth*3);
        if(zone==Leg)slow=fmaxf(slow,1+depth*3);
        if(zone==Head && depth>.73f)stun=fmaxf(stun,.48f);
        // The hospital disposition includes no clock. The finishing blow is
        // decided by the fictional move, guard state and stored energy alone.
        bool finisher=(action==Smash||action==Swing||action==Slash||action==Thrust)
            && charge>.83f && load>.87f && strength*(1-armor)>.72f;
        if(!hp)finish(finisher?Condition::Immediate:Condition::Incapacitated);
        if(stun || knock || !hp || (severed && move==Bash))interrupt();
        return depth;
    }
};
// One slot per body part and combatant. These objects have no damage authority.
}
