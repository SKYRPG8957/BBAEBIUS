#pragma once
#include <math.h>
#include "../Studio/Prologue/Entry.h"
#include "ArenaRun.h"
#include "Armorer.h"
#include "CampaignKit.h"
#include "ReadOpponent.h"
#include "Hemorrhage.h"
#include "HeadImpactClock.h"
#include "DirectionInput.h"
#include "CombatStep.h"
#include "DuelNerve.h"
#include "BoutSupplies.h"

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
#include "Contact.h"
#include "CutPlane.h"
#include "GearStress.h"
#include "WeaponRemnant.h"
enum Move { Slash, Thrust, Swing, Smash, Bash, Trip, Net };
constexpr int FinalRound=5;
enum Phase { Fight, Reward, Defeat, Champion };
enum Button { Forward=1, Back=2, Left=4, Right=8, Light=16, Heavy=32, Guard=64,
    Dodge=128, Aim=256, One=512, Two=1024, Three=2048, Restart=4096, Shove=8192, Focus=16384, TurnLeft=32768, TurnRight=65536, ContinueRun=131072, Creep=262144, Ride=524288, CycleRival=1048576, Four=2097152,
    Crouch=4194304, Jump=8388608, PassGrip=16777216 };
enum Sound { StepDust=1, Clash=2, Hit=4, Roar=8, Gasp=16, Whoosh=32 };
struct Rule {int hp,guard;float duration;};
constexpr Rule Rules[7][3]={
#include "Balance.inl"
};
// Entries are campaign inspirations. Skill and tactics are game values.
struct Career {int bouts,wins;float skill;};
constexpr Career opponents[5]={{0,0,.13f},{3,3,.31f},{13,0,.72f},{14,14,.87f},{34,21,.97f}};
#include "Response.h"
struct Fighter {
    School school=School::Open;
    CampaignKit fittings{};
    BoutSupplies supplies{};
    School boardSchool()const{return fittings.shield(school);}
    School edgeSchool()const{return school==School::Hoplomachus&&fittings.hand==2?School::Retiarius:school;}
    float bladeLength()const{
        const bool leaf=fittings.hand==1&&!weapon&&(school==School::Open||school==School::Murmillo);
        return weaponLength(edgeSchool())+(leaf?.125f:0.f);
    }
    int rank=0,slot=0;
    Throw throwing=Throw::None;
    float throwWait=0;
    bool finisher=false;
    // One arm can lose its grip without changing the skeleton or detaching
    // equipment. A right-side graze must not finish a left-arm cut.
    float shieldDelay=0,armPain=0,hitAge=10,rightArmInjury=0;
    int lastSide=-1;
    // Short, per-body history. Render/audio clients consume each serial once,
    // even across substeps, multiple opponents and changes of camera target.
    // Contact::valid() is reserved for measured sweeps, not pose estimates.
    struct Touch {
        unsigned serial=0;
        int zone=Chest, action=Slash;
        bool right=false,foot=false,detached=false,guarded=false,parried=false,finalBlow=false;
        bool straw=false;
        float depth=0,load=0,protection=0;
        V incoming{};
        Contact measured{};
    };
    static constexpr unsigned TouchCount=4;
    Touch touches[TouchCount]{};
    CutPlane cuts[CutPlane::Count]{};
    void rememberCut(const Contact& c,float square){
        auto& last=touches[touchSerial%TouchCount];
        if(!last.serial||last.action!=Slash||last.guarded||last.straw||last.zone!=c.zone||c.shield||
           (c.zone!=Chest&&c.zone!=Arm&&c.zone!=Leg))return;
        if(c.zone==Chest){
            // Only a deep terminal crossing passes all the way through
            // the abdomen. Ordinary hits keep the local wound.
            if(hp>0||!last.finalBlow||last.depth<.66f||square<.58f||last.protection>.38f)return;
        }else if(!last.detached||last.right!=c.right)return;
        const int id=CutPlane::slot(c.zone,c.right);
        if(cuts[id].bone)return;
        cuts[id]=CutPlane::measure(id,c);
        if(id==CutPlane::Waist&&cuts[id].bone)last.detached=true;
    }
    unsigned touchSerial=0;
    bool bleedRight=false;
    const Touch& touch(unsigned serial)const{return touches[serial%TouchCount];}
    Touch& note(int zone,int action,bool right,bool foot,float strength){
        Touch& hit=touches[(++touchSerial)%TouchCount];
        hit=Touch{};
        hit.serial=touchSerial;hit.zone=zone;hit.action=action;
        hit.right=right;hit.foot=foot;hit.load=cap(strength);hit.protection=cap(armor);
        hit.incoming=push.len()>.001f?push.unit():face*(-1);
        return hit;
    }
    // The gear ledger travels with this body across focus swaps. IDs remain
    // valid after a break so visual fragments retain their original owner.
    GearStress gear{};
    // The host and the renderer use exactly the same integer thresholds.
    // Head, torso, left/right arm, left/right greave; no shared side wear.
    unsigned char armorDamage[6]{};
    bool bareHead=false; // A participant with no helmet cannot fracture one.
    static int armorIndex(int zone,bool right){
        return zone==Head?0:zone==Chest?1:zone==Arm?2+int(right):zone==Leg?4+int(right):-1;
    }
    float armorWear(int zone,bool right=false)const{
        const int i=armorIndex(zone,right);
        return i<0?0.f:float(armorDamage[i])/255.f;
    }
    int armorStage(int zone,bool right=false)const{
        const int i=armorIndex(zone,right);
        const int wear=i<0?0:armorDamage[i];
        return wear==255?3:wear>=144?2:wear>=48?1:0;
    }
    bool armorBroken(int zone,bool right=false)const{return armorStage(zone,right)==3;}
    static float plateSupport(int stage){
        return stage==0?1.f:stage==1?.82f:stage==2?.48f:0.f;
    }
    // A stage is visible to the *next* hit. Even a plate that opens on
    // impact has resisted this strike. The six counters never wrap or heal.
    void stressPlate(int action,int zone,bool right,float load,float charge,float square,bool solid=false){
        const int i=armorIndex(zone,right);
        if((zone==Head&&bareHead)||i<0||armorDamage[i]==255||load<=(solid?0.f:.26f))return;
        const float weight=action==Smash?.81f:action==Swing?.65f:action==Thrust?.63f:
                           action==Slash?.56f:action==Bash?.20f:0.f;
        if(!weight)return;
        const float shell=zone==Chest?.86f:zone==Head?.95f:1.05f;
        const float padding=armor+(zone==Head?(1-armor)*fittings.headProtection():0.f);
        const float dose=weight*shell*cap((load-.26f)/.74f)*(.3f+.7f*square)*
                         (1-.30f*cap(padding))*(1+.15f*armorWear(zone,right));
        // A confirmed strike can always finish a cracked fitting. A glancing
        // blow chips it much more slowly, but there is no invulnerable tier.
        const int maximum=!solid&&(charge<.20f||square<.45f)?143:255;
        if(armorDamage[i]>=maximum)return;
        const float chip=solid?weight*cap(load*1.8f)*(.068f+.195f*square):0.f;
        const int wear=armorDamage[i]+int(255.f*fminf(.74f,fmaxf(chip,dose))+.5f);
        armorDamage[i]=static_cast<unsigned char>(wear<maximum?wear:maximum);
    }
    WeaponRemnant::Kind issuedPrimary=WeaponRemnant::Kind::None;
    School issuedBoard=School::Open,issuedGrip=School::Open;
    int issuedForm=0,issuedShield=0;
    bool shieldIntact()const{
        return usesShield(school)&&!gear.shieldBroken&&(!gear.bout||gear.shieldId!=0);
    }
#include "HandWork.inl"
    bool hasShield()const{return !severed&&!slung()&&shieldIntact();}
    bool canBlock()const{return hasShield()&&shieldDelay<=0&&hp>0;}
    // Call after the accepted guard contact has resolved. A broken shield
    // invalidates a buffered bash and guard, never a right-handed attack.
    void applyGearDamage(){
        if(hasShield())return;
        block=false;parry=0;
        if(move==Bash&&swing>0)interrupt();
    }
    Trauma trauma;
    Hemorrhage wounds{};
    HeadImpactClock headClock{};
    unsigned bluntContact=0;
    bool prone()const{return ankle||bothLegsLost||(legLost&&!hop);}
    bool crawling()const{return prone()&&grounded&&skill>=.6f&&hp>0&&breath>0&&!trauma.falling();}
    void finish(Condition result){
        if(trauma.ending==Condition::Active)trauma.ending=result;
        hp=0;interrupt();
    }
    void topple(float severity){
        trauma.drop(push.len()>.1f?push:face*(-1),face,severity,skill,speed);
        knock=fmaxf(knock,trauma.contact+trauma.settle+trauma.rise-trauma.fallTime);
        interrupt();
    }
    // Carry a live victim over the sand on the same timed fall used by the
    // ground contact solver. A subsequent fall never replays an old launch.
    CombatStep posture{};
    float scrapeTime=0;
    int lastScrapedSide=0;
    bool sliding()const{return posture.sliding();}
    bool lowStrike()const{return posture.low()&&!mounted&&!prone()&&!legLost&&!ankle;}
    int launch=0;
    float launchHeight()const{
        if(posture.airborne()&&hp>0)return posture.height;
        if(!launch||launch!=trauma.sequence||!trauma.descending()||!hp)return 0;
        const float t=trauma.fallTime;
        const float landing=fminf(trauma.contact,.6f);
        return 4.905f*t*fmaxf(0,landing-t);
    }
    float skill=.2f,collapse=0;
    bool ankle=false,rightFoot=false,grounded=false;
    void loseFoot(bool right,bool onImpact=false){
        if(ankle||legLost||(hp<=0&&!onImpact))return;
        ankle=true;rightFoot=right;interrupt();collapse=0;
        auto& last=touches[touchSerial%TouchCount];
        Touch& lost=last.serial&&last.zone==Leg&&hitAge<.001f&&!last.guarded?
            last:note(Leg,Slash,right,true,1.f);
        lost.foot=lost.detached=true;lost.right=bleedRight=right;
        lost.depth=fmaxf(.74f,lost.depth);bleedingZone=Leg;
        bleed=fmaxf(bleed,3.75f);
        trauma.record(InjuryKind::Amputation,Leg);
        if(hp<=0)return;
        topple(.85f);
        stun=.74f;flash=.19f;lastZone=Leg;
    }
    V p,face,dashDir,stride;
    float hp=100,maxHp=100,guard=100,breath=100,armor=0,power=1;
    float bleed=0,lung=0,stun=0,broken=0,slow=0,winded=0,locked=0,root=0,knock=0;
    float flash=0,dodge=0,charging=0,swing=0,wind=0,force=0,cool=0,step=0,speed=0,fall=0;
    // The legacy melee, projectile and fall checks all use dodge > .08.
    // Keep that exposure boundary separate from the full planted recovery.
    struct Evasion {
        float duration=0,elapsed=0,window=0,carry=0;
        V drift{},velocity{};
        bool roll=false;
        float speedAt(float u)const{
            const float tail=1-u;
            // A unit-area cubic push and a zero-area entry velocity term.
            return window*5.3f/duration*(u*tail*(6+3.4f*(1-2*u))+carry*tail*tail*(1-4*u));
        }
        static float coast(float t,float dt){
            // Shed lateral momentum over the first support.
            constexpr float settle=.135f;
            if(t>=settle)return 0;
            const float span=fminf(dt,settle-t);
            const float a=1-t/settle,b=1-(t+span)/settle;
            return span/dt*(a*a+a*b+b*b)/3;
        }
    } evade;
    bool evading()const{return dodge>0;}
    float evadePhase()const{return evade.duration?cap(evade.elapsed/evade.duration):0;}
    void stopEvade(){evade={};dodge=0;}
    void advanceEvade(float dt){
        if(dt<=0)return;
        const float before=evade.elapsed,span=fminf(dt,evade.duration-before);
        const float from=evadePhase();
        evade.elapsed=before+span;
        const float to=evadePhase();
        // Simpson's rule is exact for this cubic, even on a short final
        // substep where subtracting two metre positions loses precision.
        const float mean=(evade.speedAt(from)+4*evade.speedAt(.5f*(from+to))+evade.speedAt(to))/6;
        evade.velocity=dashDir*(mean*span/dt)+evade.drift*Evasion::coast(before,dt);
        dodge=fminf(evade.duration-evade.elapsed,fmaxf(.08f,evade.window-evade.elapsed));
    }
    void beginEvade(V direction,float window,float dt){
        dashDir=direction.unit();
        evade={};
        evade.roll=dot(face,dashDir)>.4f;
        evade.duration=evade.roll?.66f:.52f;
        evade.window=window;
        const V arrival=stride*fminf(speed,6.44f);
        const float along=fmaxf(0,dot(arrival,dashDir));
        evade.carry=cap(along*evade.duration/fmaxf(.01f,window*5.3f),0,2.6f);
        evade.drift=arrival-dashDir*along;
        advanceEvade(dt);
    }
    float injury[4]={};
    float warmth=100,hop=0,drip=0;
    bool headLost=false,legLost=false,bothLegsLost=false,mounted=false;
    float remainingLegInjury=0;
    float recoil=0,parry=0;
    int lastZone=Chest,bleedingZone=Chest;
    V push;
    // A single decision per swing. Latch the source of contact even if a
    // target change or a mount transition occurs mid-animation.
    BladeLine cut=BladeLine::Free;
    float chamber=0;
    // Positive looks down. Snapshot the visible line at release. The middle
    // of the shoulder camera (about five degrees) is a level point.
    float pointPitch=0;
    void aimPoint(float look){
        if(mounted||prone()||!std::isfinite(look)){pointPitch=0;return;}
        const float delta=look>.085f?look-.085f:fminf(0.f,look);
        pointPitch=cap(delta*(intactPole()?(delta<0?1.29f:1.08f):(delta<0?1.72f:1.58f)),
            intactPole()?-.52f:-.81f,intactPole()?.79f:1.08f);
    }
    int pointZone()const{
        return lowStrike()||pointPitch>(intactPole()?.24f:.35f)?Leg:
            pointPitch<(intactPole()?-.14f:-.23f)?Head:Chest;
    }
    void aimRivalPoint(){
        if(move==Thrust&&!mounted&&!prone())aimPoint(target==Leg?.49f:target==Head?-.19f:0.f);
    }
    // One committed revolution about the planted foot. The same heading
    // drives the mesh, the frontal guard test and the swept weapon.
    int wheel=0;
    bool turningCut()const{return wheel!=0&&swing>0&&wind>0&&(move==Slash||move==Swing);}
    static float pivotPhase(float remaining,float span){
        const float u=cap(1.f-(remaining-.38f)/span);
        return u*u*(3.f-2.f*u);
    }
    unsigned swingSerial=0,resolvedSwing=0;
    bool edgeDriven=false,edgeClosed=false;
    void interrupt(){
        stopPass();riposte=false;returnDenied=true;wheel=0;
        cut=BladeLine::Free;chamber=pointPitch=0;edgeClosed=true;
        held=0;charging=swing=0;stopEvade();block=false;
        throwing=Throw::None;finisher=false;parry=0;
    }
    int target=Chest,move=Slash,weapon=0,held=0;
    bool block=false,severed=false;
    int guardZone=Chest;
    void decay(float dt){
        if(gear.shieldBroken)applyGearDamage();
        throwWait=fmaxf(0,throwWait-dt);
        hitAge=fminf(10,hitAge+dt);
        scrapeTime=fmaxf(0.f,scrapeTime-dt);
        rightDelay=fmaxf(0,rightDelay-dt);
        shieldDelay=fmaxf(0,shieldDelay-dt);
        armPain=fmaxf(0,armPain-dt*.39f);
        if(evade.duration){
            if(!dodge||!hp||root||stun||broken||knock||legLost||prone()||mounted)stopEvade();
            else advanceEvade(dt);
        }else dodge=fmaxf(0,dodge-dt);
        float* timers[]={&stun,&broken,&slow,&winded,&locked,&root,&knock,&flash,&cool,&recoil,&parry};
        for(float* t:timers)*t=cap(*t-dt,0,99);
        if(bleed>0){
            const auto loss=advanceHemorrhage(wounds,bleed,dt,severed||rightArmLost||ankle||legLost||bothLegsLost);
            wounds=loss.next;
            hp=fmaxf(0,hp-loss.hpLoss*supplies.bleed());
            warmth=fmaxf(0,warmth-loss.warmthLoss);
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
        }else if(hp>0&&!held&&!swing&&!passing&&!dodge&&!posture.busy()){
            const float rate=!mounted&&speed>4.2f?-6.f:block?7.f:18.f;
            breath=cap(breath+dt*rate,0,100);
        }
        const bool awake=hp>0&&!headLost&&trauma.ending==Condition::Active;
        if(headClock.advance(headClock.bout,dt,false,awake))finish(Condition::Incapacitated);
        else if(awake)trauma.dizzy=fmaxf(trauma.dizzy,headClock.stagger);
        advancePass(dt);
        if(!block && !broken && !winded)guard=cap(guard+dt*12,0,100);
    }
    bool freeToAct()const{return !passing&&(!prone()||crawling()) && hp>0 && !stun && !broken && !swing && !dodge && !knock;}
    float weaponLoss()const{
        return gear.weaponBroken?WeaponRemnant::profile(school,weapon!=0).loss():0.f;
    }
    float weaponBonus()const{return bladeLength()-weaponLoss();}
    float classicPace(float range)const{
        const float lost=weaponLoss();
        return range>fmaxf(1.20f,1.72f-lost)?2.12f:range<fmaxf(1.05f,1.36f-lost)?-1.f:0;
    }
    bool usingRemnant()const{
        return gear.weaponBroken&&move!=Bash&&move!=Net&&throwing==Throw::None;
    }
    bool intactPole()const{
        return !gear.weaponBroken&&(school==School::Hoplomachus||school==School::Retiarius);
    }
    // Choose a short lateral stroke when the forward grip is crowded.
    // This only selects the windup. The actual hit still needs a sweep.
    static constexpr float ShaftRange=1.78f;
    bool boundBy(V to)const{
        const float d=to.len();
        return !mounted&&!prone()&&d>.12f&&d<ShaftRange&&dot(face,to)>.59f*d;
    }
    BladeLine poleLine(bool inside,BladeLine request)const{
        if(!inside&&((held&Light)||lowStrike()))return BladeLine::Point;
        if(request!=BladeLine::Free&&request!=BladeLine::Point)return request;
        return leftGrip?BladeLine::FromLeft:BladeLine::FromRight;
    }
    // A closing opponent can bind a charged point. Switch once before
    // release, never during the swing or on a target behind the user.
    void shortenPole(bool crowded,BladeLine request){
        if(!crowded||held!=Light||!intactPole()||cut!=BladeLine::Point)return;
        cut=poleLine(true,request);
        chamber=0;
    }
    int heldMove()const{
        if(intactPole())return cut==BladeLine::Point||cut==BladeLine::Free?Thrust:Slash;
        return weapon?((held&Light)?Swing:Smash):((held&Light)?Slash:Thrust);
    }
    int contactMove()const{
        if(usingRemnant()&&WeaponRemnant::profile(school,weapon!=0).blunt&&
           (move==Slash||move==Thrust))return Swing;
        return move;
    }
    float reach()const{
        const float blade=(move==Thrust?2.35f:2.06f)+bladeLength()-(usingRemnant()?weaponLoss():0.f);
        return (prone()?-.34f:0.f)+(mounted?1.03f:0.f)+(move==Bash?1.48f:blade)+force*.24f;
    }
    // The mounted-vs-mounted allowance includes both horses. Against a
    // pedestrian the arm reaches down the flank, not past a second saddle.
    float strikeReach(const Fighter& victim)const{
        if(!mounted||victim.mounted||move==Bash||move==Net)return reach();
        const float hand=move==Thrust?2.31f:2.19f;
        const float bonus=usingRemnant()?weaponBonus():bladeLength();
        return fminf(reach(),hand+bonus+.19f*cap(force));
    }
    // Snapshot at release. The displayed primary opponent may be elsewhere
    // when the rider cuts at a fighter in one of the four neighbouring lanes.
    struct SaddleAim {float lateral=0;bool high=false;} saddleAim;
    float exhaustion()const{return cap((28.f-breath)/28.f);}
    float progress()const{return swing>0?1-swing/(wind+.38f):0;}
    // Only a standing overhead with the intact one-handed mace. A low,
    // horizontal or mounted cut must not be redirected over the head.
    bool overhandMace(int action,BladeLine line)const{
        return weapon&&school==School::Open&&!gear.weaponBroken&&!mounted&&!prone()&&
            !posture.airborne()&&!lowStrike()&&!hop&&
            (action==Smash||action==Swing)&&
            (line==BladeLine::High||(line==BladeLine::Free&&action==Smash));
    }
    static constexpr float MaceLift=.235f,MaceFall=.290f;
    float maceHeld=0;
    void start(int action,float charge,bool npc,BladeLine line=BladeLine::Free){
        if(hp<=0||headLost||trauma.ending!=Condition::Active||(action==Bash&&!canBlock()))return;
        if(passing||(!armed()&&action!=Bash&&action!=Net))return;
        riposte=returnDenied=false;
        ++swingSerial;edgeDriven=false;edgeClosed=false;saddleAim={};wheel=0;
        if(npc||!held||action!=Thrust||mounted||prone())pointPitch=0;
        cut=(npc||prone()||action==Bash)?BladeLine::Free:line;
        if(cut==BladeLine::Free)
            chamber=!npc&&action==Swing&&weapon&&school==School::Open&&!gear.weaponBroken&&
                !mounted&&!prone()?cap(charging/.28f):0;
        finisher=false;throwing=Throw::None;
        const bool overhead=overhandMace(action,cut);
        // Measure actual preparation time before releasing the buttons.
        // AI strength is not elapsed input time.
        maceHeld=overhead&&!npc?cap(charging/1.4f,0.f,MaceLift):0.f;
        move=action; force=charge; held=0; charging=0; block=false;
        wind=(npc?.53f:.145f)+.11f*charge+.13f*trauma.grip+.1f*trauma.dizzy;
        if(prone()){wind+=.12f;target=Leg;}
        // Breath is oxygen for an injured lung. Don't subtract a second
        // exertion cost from that countdown. A tired combatant can still swing.
        const float tired=exhaustion();
        if(!lung&&hp>0){
            const float cost=(action==Smash?19.f:action==Swing?14.f:action==Bash?12.f:9.f)+cap(charge)*9.f;
            breath=fmaxf(0,breath-cost*(action<=Smash?supplies.grip():1.f));
        }
        // Finish lifting after a tap. A held attack pays only for time
        // still needed, and always keeps room for the forward stroke.
        if(!npc&&!gear.weaponBroken&&action!=Bash&&action!=Trip)
            wind=fmaxf(.095f,wind+fittings.wind(weapon!=0,school==School::Hoplomachus));
        if(overhead)wind=fmaxf(wind,MaceFall+(MaceLift-maceHeld));
        wind+=.17f*tired;
        swing=wind+.38f;cool=swing+(npc?.55f:.06f)+.22f*tired;
    }
    bool guarding(bool frontal)const{return frontal&&block&&canBlock()&&!broken;}
    // Only a measured collision can load a shield hanging off the wrist.
    // It costs more to recover than a brace and cannot earn a parry.
    float shieldImpact(int action,int zone,float strength,float charge,bool right,bool foot,bool loose){
        const float load=(.34f+charge*.66f)*strength;
        auto& hit=note(zone,action,right,foot,load);
        hit.guarded=true;hit.parried=!loose&&parry>0;
        recoil=loose?.26f:.18f;
        if(hit.parried){parry=0;guard=cap(guard+12,0,100);return 0;}
        const float cost=Rules[action][0].guard*strength*(1+charge*1.8f)*(1+.42f*trauma.grip)*
            blockCost(boardSchool())*fittings.guardScale()*supplies.guard();
        if(loose){
            if(evade.duration)stopEvade();
            block=false;parry=0;returnDenied=true;
            shieldDelay=fmaxf(shieldDelay,.10f+.12f*cap(load));
            breath=fmaxf(0,breath-8.f*cap(load));
        }
        guard=fmaxf(0,guard-cost*(loose?1.65f:1.f));
        if(!guard){broken=1.5f;block=false;}
        return 0;
    }
    // Fictional, normalized gameplay depth. Not a medical model.
    float receive(int action,int zone,float strength,float charge,bool frontal=true,int side=-1,bool foot=false,
                  float square=1.f,Contact::Cover cover=Contact::Cover::Unspecified){
        if(dodge>.08f||hp<=0||headLost||trauma.ending!=Condition::Active||
           zone<Chest||zone>Head||action<Slash||action>Net)return -1;
        // Explicit contacts cannot migrate to another limb after a loss.
        if(side>=0&&((zone==Arm&&lostArm(side==1))||(zone==Leg&&
            (lostLeg(side==1)||(foot&&ankle&&rightFoot==(side==1))))))return -1;
        if(evade.duration)stopEvade();
        if(zone==Arm&&severed&&side<0){
            if(rightArmLost)zone=Chest;
            else side=1;
        }
        if(zone==Leg && bothLegsLost)zone=Chest;
        const bool right=side==1||(zone==Leg&&legLost&&!rightLegFirst&&side<0);
        if(guarding(frontal))return shieldImpact(action,zone,strength,charge,right,foot,false);
        auto rule=Rules[action][broken>0?2:1];
        const float incomingLoad=(.34f+charge*.66f)*strength;
        square=cap(square);
        const bool gap=cover==Contact::Cover::Skin||foot||(zone==Head&&bareHead);
        const float support=gap?0.f:plateSupport(armorStage(zone,right));
        const bool solid=cover==Contact::Cover::Plate&&support>0;
        if(solid&&(action==Slash||action==Thrust)){
            stressPlate(action,zone,right,incomingLoad,charge,square,true);
            auto& contact=note(zone,action,right,foot,incomingLoad);
            contact.protection=1;contact.measured.cover=cover;
            // No hit stun, haemorrhage, limb event, parry or shield fatigue.
            // The opening belongs to the next swing, never the one that made it.
            return 0;
        }
        const float protection=cap(armor+(zone==Head?(1-cap(armor))*fittings.headProtection():0.f))*support;
        // Stock gear is already priced into Rules. An opening also matters
        // without a purchased armour upgrade. Glancing strokes part less.
        const float through=(1-protection)*(1+.14f*(1-support))*(.60f+.40f*square);
        const float depth=cap(incomingLoad*through,.08f,1);
        const float damage=rule.hp*(1+charge*.85f)*strength*through*(zone==Head?1.38f:1);
        hp=fmaxf(0,hp-damage);
        if(action==Net){root=rule.duration;return depth;}
        auto& hit=note(zone,action,right,foot,incomingLoad);
        hit.depth=depth;hit.protection=protection;
        if(!gap)stressPlate(action,zone,right,incomingLoad,charge,square,solid);
        returnDenied=true;
        if(passing)stopPass();
        const bool armBefore=lostArm(right),legBefore=legLost,secondBefore=bothLegsLost;
        float& localInjury=zone==Leg&&right?remainingLegInjury:
                           zone==Arm&&right?rightArmInjury:injury[zone];
        localInjury+=depth;
        lastZone=zone;lastSide=right?1:side;hitAge=0;
        // A wound on the weapon side affects the wind-up, not the other
        // hand's shield. Keep the ordinary health and bleed ledger unchanged.
        if(zone==Arm&&right)rightDelay=fmaxf(rightDelay,depth>.6f?.16f+.32f*depth:0.f);
        if(zone==Arm&&right!=leftGrip){
            const float shock=cap((depth-.24f)*1.32f);
            trauma.grip=fmaxf(trauma.grip,shock);
            if(shock>.51f){
                if((swing||held)&&move!=Bash)interrupt();
                cool=fmaxf(cool,.14f+.31f*shock);
            }
        }
        if(zone==Arm&&!right){
            const float sharp=action==Slash||action==Thrust?1.f:.72f;
            const float weakness=cap((.83f*depth+.17f*injury[Arm]-.30f)*1.55f)*sharp;
            armPain=fmaxf(armPain,weakness);
            if(weakness>.47f){
                shieldDelay=fmaxf(shieldDelay,.20f+.71f*weakness);
                block=false;parry=recoil=0;
                if(move==Bash&&swing)interrupt();
            }
        }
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
        float load=cap(depth*(1+.18f*localInjury+.05f*speed)+.17f*trauma.shock);
        if(trauma.evidence&1u)trauma.strain=cap(trauma.strain+load*.58f);
        if(trauma.evidence&4u){
            trauma.shock=cap(trauma.shock+load*.38f);
            float& local=zone==Arm?(right!=leftGrip?trauma.grip:!right?armPain:trauma.fatigue):
                zone==Leg?trauma.limp:zone==Head?trauma.dizzy:trauma.fatigue;
            local=cap(local+load*.62f);
        }
        if((trauma.evidence&8u)&&action==Trip&&load>.53f)topple(load);
        if((trauma.evidence&2u)&&action==Smash&&load>.88f&&!prone())topple(load);
        // A deep square cut can sever with enough local damage. A moderate
        // cut needs an existing opening. Neither a tap nor a deflection can
        // finish a limb, even if earlier wounds filled the injury counter.
        const bool cutting=action==Slash&&charge>=.28f&&square>=.45f;
        const bool throughGap=charge>=.34f&&depth>=.50f&&support<=.48f;
        // Accumulate an opening on this side only. A fast return may finish
        // the cut through an exposed plate. Grazes and shallow taps never do.
        const bool committed=action==Slash&&charge>=.32f&&square>=.45f;
        const float openingDepth=support<=.48f?1.19f:1.375f;
        const bool limbCut=committed&&localInjury>=openingDepth&&
            (depth>=.55f||(depth>=.43f&&support<=.48f)||(depth>=.40f&&localInjury>=1.8f&&square>=.70f));
        if(cutting && (depth>.70f||(throughGap&&support==0)) && zone==Head && injury[Head]>=2.25f){
            headLost=true;finish(Condition::Immediate);
        }
        if(!foot&&!ankle&&limbCut&&zone==Leg&&!lostLeg(right)){
            if(legLost){
                bothLegsLost=true;hop=0;bleed=fmaxf(8,bleed);topple(1);
            }else{
                legLost=true;rightLegFirst=right;hop=2.25f;
                stopEvade();bleed=fmaxf(bleed,5.f);
            }
            trauma.record(InjuryKind::Amputation,Leg);
        }
        if(zone==Arm&&limbCut&&!armBefore){
            if(right)rightArmLost=true;
            else{severed=true;block=false;parry=armPain=shieldDelay=0;}
            if(!armed()&&move!=Bash)interrupt();
            bleed=fmaxf(bleed,8);trauma.record(InjuryKind::Amputation,Arm);
        }else if(action==Slash&&depth>.56f)bleed=fminf(11,bleed+.65f);
        if(action==Slash&&(depth>.56f||headLost||armBefore!=lostArm(right)||legBefore!=legLost||secondBefore!=bothLegsLost)){
            bleedingZone=zone;bleedRight=right;
            wounds=afterSlash(wounds,depth,bleed);
        }
        // Both the fall sweep and ordinary strikes come through here, after guard.
        if(hp>0&&zone==Head&&(action==Smash||action==Swing||action==Bash)){
            const float forceIn=cap((.34f+charge*.66f)*strength)*(action==Bash?.65f:1.f);
            const float shell=(school==School::Secutor||school==School::Murmillo)?support:0.f;
            const double delay=4.+(HeadImpactClock::MaxDelay-4.)*double(1.f-forceIn);
            headClock.hit(headClock.bout,++bluntContact,forceIn,shell,delay);
        }
        if(zone==Chest && action==Thrust && depth>.67f)lung=fmaxf(lung,6+depth*3);
        if(zone==Leg)slow=fmaxf(slow,1+depth*3);
        if(zone==Head && depth>.73f)stun=fmaxf(stun,.48f);
        if(!hp)finish((trauma.evidence&16u)&&load>.87f?Condition::Immediate:Condition::Incapacitated);
        hit.detached=(zone==Arm&&lostArm(right)&&!armBefore)||
            (zone==Leg&&((legLost&&!legBefore)||(bothLegsLost&&!secondBefore)))||
            (zone==Head&&headLost);
        // A severed sleeve or greave no longer carries an intact plate.
        // Keep the remote wear ledger and the newly released piece in sync.
        if(hit.detached&&(zone==Arm||zone==Leg))armorDamage[armorIndex(zone,right)]=255;
        hit.finalBlow=hp<=0;
        if(stun || knock || !hp || (severed && move==Bash))interrupt();
        return depth;
    }
};
// One slot per body part and combatant. These objects have no damage authority.
struct Relic {
    bool active=false;
    V p,v,axis;
    float pitch=0,spin=0,floor=0;
    void drop(const Fighter& owner,int slot,V impulse){
        axis=owner.face;
        V side=axis.right();
        p=owner.p;active=true;
        float height=slot==0?1.15f:slot==1||slot==4?.44f:slot==2?1.71f:1.12f;
        if(slot==4)side=side*(-1);
        if(slot==2)p=p+axis*.09f;
        else p=p-side*(slot==1||slot==4?.18f:.43f)+axis*(slot==3?.48f:.15f);
        p.z=owner.p.z+height;
        v=impulse*(slot==3?1.24f:1.82f)-side*(slot==2?.34f:slot==0?.5f:1.3f)+Up*.71f;
        spin=slot==3?6.5f:10.4f;
        floor=owner.p.z+(slot==3?.066f:slot==2?.156f:.103f);
    }
    bool step(float dt){
        if(!active||(!spin&&!v.z&&v.len()<.01f))return false;
        pitch+=spin*dt;v.z-=dt*9.81f;p=p+v*dt;
        if(p.z>floor)return false;
        bool bounce=v.z<-1.2f;
        p.z=floor;v.z=bounce?-v.z*.28f:0;
        float drag=bounce?.53f:fmaxf(0,1-dt*10);
        v.x*=drag;v.y*=drag;
        spin=bounce?spin*.36f:0;
        if(!spin)pitch=0;
        return bounce;
    }
};
struct Particle {
    V p,v;float life=0,size=0;int type=0;
    int dripOwner=0; // One-shot socket alignment in the rendering layer.
    int hitOwner=0,hitZone=Chest;
    bool rightSide=false;
};
#include "ImpactLook.inl"
#include "BloodGround.inl"
struct Climate {
    Dice random;
    enum Sky{Clear,Storm,Winter};
    int sky=Clear,forced=-1;
    float rain=0,snow=0,water=0,ice=0,next=20,bolt=0,thunder=0;
    V impact;
    int struck=0;
    bool freshBolt=false;
    void season(int level){
        sky=forced>=0?forced:level%5==3?Winter:level%5==2||level%5==0?Storm:Clear;
        rain=sky==Storm?.68f:0; snow=sky==Winter?.62f:0;
        water=rain*.65f;ice=snow*.72f;next=14+random.roll()*12;
        bolt=thunder=0;struck=0;freshBolt=false;
    }
    float traction()const{return cap(1-.45f*water-.72f*ice,.19f,1.f);}
    void flash(Fighter& a,Fighter& b,V point){
        impact=point;bolt=.37f;thunder=.64f;struck=0;freshBolt=true;
        Fighter* f[]={&a,&b};
        for(int i=0;i<2;i++){
            if((f[i]->p-point).len()<1.25f && f[i]->hp>0){
                f[i]->hp=fmaxf(0,f[i]->hp-39);
                f[i]->stun=1.4f;f[i]->flash=.19f;f[i]->interrupt();
                f[i]->lastZone=Chest;struck|=1<<i;
                f[i]->push=(f[i]->p-point).unit();
                if(f[i]->hp)f[i]->topple(.76f);
                else f[i]->finish(Condition::Incapacitated);
            }
        }
    }
    void update(float dt,Fighter& a,Fighter& b){
        bolt=fmaxf(0,bolt-dt);thunder=fmaxf(0,thunder-dt);
        next-=dt;
        if(next<0){
            next=14+random.roll()*16;
            if(forced<0)sky=sky==Winter?Winter:sky==Clear?Storm:Clear;
        }
        auto ease=[dt](float& value,bool up,float rise,float fall){value=cap(value+dt*(up?rise:-fall));};
        ease(rain,sky==Storm,.48f,.24f);
        ease(snow,sky==Winter,.38f,.13f);
        ease(water,rain>.22f,.129f,.028f);
        ease(ice,snow>.34f,.093f,.017f);
        if(rain>.64f && thunder<=0 && random.roll()<dt*.18f){
            // Most strikes fall harmlessly outside the fighting line.
            float r=random.roll();
            V Spot=r<.0025f?a.p:r<.005f?b.p:dir(random.roll()*Tau)*(32+random.roll()*83);
            flash(a,b,Spot);
        }
    }
};
inline bool bodyAllows(const Fighter&,int);
struct Game {
#include "ArenaTactics.inl"
    Climate climate;
    V drift;
    ArenaStory::Entry entry;
    bool requestEntry=false;
    Fighter a,b;
    Dice rng;
    Armorer purse;
    BoutSupplies packed{};
    int level=1,phase=Fight,prev=0,sounds=0,count=0,upgrades[3]={};
    float time=0,wait=0,think=0,cheer=0,shake=0,impact=0,orbit=1,frame=0;
    float yaw=0,elevation=0,elapsed=0,perfect=0;
    int hits=0,parries=0;
    unsigned boutId=0,hurtHero=0,hurtRival=0,roundParries=0;
    Dice effects;
    ImpactLook lastContact;
    BloodGround ground{};
    // Accumulate transient events over all substeps. Bits 0/1 identify
    // Minwoo and the current opponent for the team's spatial mixer.
    int steps=0,rightStep=0,swishes=0,contacts=0,blocks=0,deflections=0;
    float strikeSpeed[2]={};
    void clearAudioEvents(){
        sounds=steps=rightStep=swishes=contacts=blocks=deflections=0;
    }
    int voiceBit(const Fighter& f)const{return &f==&a?1:&f==&b?2:0;}
    void contact(const Fighter& victim){
        if(&victim==&a||(card.teams()&&victim.slot>=5))++hurtHero;
        else ++hurtRival;
        rememberImpact(victim);
    }
    bool endless=false,veteran=false;
    // Set by the live socket adapter. Scripted fixtures can still use the
    // legacy combat clock without an evaluated skeletal mesh.
    bool traceMelee=false;
    BladeLine requestedCut=BladeLine::Free,bufferedCut=BladeLine::Free;
    int exposed=-1,pendingAttack=0;
    float bufferTime=0;
    float readCooldown=0,countered=0,opening=0;
    bool reading()const{
        return veteran && b.freeToAct() && b.canBlock() && readCooldown<=0 &&
               b.guard>=15 && exposed==a.target && a.move!=Bash &&
               a.swing>.38f && a.swing<.51f && (a.p-b.p).len()<=a.reach()+.14f;
    }
    int wins()const{return totalWins()>2147483647u?2147483647:int(totalWins());}
    int style()const{return longStory()?storyStyle(level):card.ranked()?card.stage-1:(level-1)%FinalRound;}
    void restart(){
        level=1;endless=series==Series::Infinite;elapsed=0;hits=parries=0;
        trials={};circuitBase=0;
        purse={};packed={};
        for(auto& n:upgrades)n=0;
        round();
    }
    bool playerView=false,firstView=false,freeLook=false;
    bool focused=false,field=false;
    V travel;
    // Mouse orbit, travel direction and torso heading are distinct. Holding
    // Alt freezes the movement axes instead of feeding the turn back into WASD.
    struct FootTurn {
        V basis{};
        float rate=0;
        V axes(V facing,V camera,bool orbiting,bool moving){
            if(!orbiting)basis=moving?camera:V{};
            else if(basis.len()<.5f)basis=facing;
            return orbiting?basis:camera;
        }
        void step(Fighter& f,V heading,float dt){
            const bool moving=heading.len()>.1f;
            const float sprint=cap(f.speed/6.44f);
            const float support=1-.26f*f.trauma.limp-.12f*f.exhaustion()-.34f*cap(f.flash/.19f);
            const float limit=(10.6f-2.5f*sprint)*support;
            const float brake=104.f*support;
            float error=0;
            if(moving){
                const float side=dot(f.face.right(),heading),along=dot(f.face,heading);
                error=atan2f(side,along);
                // At exactly 180 degrees do not let rounding choose a new
                // shoulder every frame. Keep the last turning impulse.
                if(along<-.999f)error=copysignf(fabsf(error),fabsf(rate)>.05f?rate:1.f);
            }
            const float goal=copysignf(fminf(limit,sqrtf(2*brake*fabsf(error))),error);
            const float accel=(goal*rate<=0||fabsf(goal)<fabsf(rate))&&rate!=0?
                brake:(76.f-19.f*sprint)*support;
            const float old=rate;
            rate+=cap(goal-rate,-accel*dt,accel*dt);
            float turn=.5f*(old+rate)*dt;
            if(moving&&turn*error>=0&&fabsf(turn)>=fabsf(error)){
                turn=error;rate=0;
            }
            if(turn!=0)f.face=(f.face*cosf(turn)+f.face.right()*sinf(turn)).unit();
        }
        void steer(Fighter& f,V& wish,V camera,bool aiming,float dt){
            if(wish.len()>.1f){
                // Back and both rear diagonals retreat along the input vector
                // while the torso stays on the view axis. Alt freezes that axis.
                // Brake against the new heading, not against the backwards stride.
                const V heading=dot(wish,camera)<-.001f?camera:wish;
                step(f,heading,dt);
                wish=wish*cap(.32f+.86f*dot(f.face,heading));
            }else if(aiming){
                // A stationary guard or quick cut must point at the reticle
                // immediately, even after dragging the camera through 180 degrees.
                rate=0;f.face=camera;
            }else step(f,wish,dt);
        }
        // A cut carries its release heading. Add only subsequent mouse motion,
        // never the pre-existing difference between travel and the camera.
        // The angular budget belongs to the committed stroke, including when
        // its user looks away and comes back. This never opens a second trace.
        V sight{};
        float pull=0,arc=0;
        unsigned stroke=0;
        void guide(Fighter& f,V camera,float dt,bool orbit){
            const V old=sight;
            const bool yielding=orbit||f.mounted||f.turningCut()||f.prone()||
                f.headLost||f.hp<=0||f.stun||f.knock||f.broken||f.dodge||f.root;
            sight=yielding?V{}:camera;
            if(!f.swing||stroke!=f.swingSerial){
                arc=0;pull=0;stroke=f.swingSerial;
            }
            if(yielding||!f.swing||old.len()<.5f||sight.len()<.5f){
                pull=0;return;
            }
            const bool heavy=f.move==Smash||f.move==Swing;
            const float budget=f.move==Thrust?.86f:heavy?1.02f:1.24f;
            const float balance=cap(1-.34f*f.trauma.limp-.20f*f.exhaustion());
            const float speed=(heavy?3.85f:5.55f)*balance*cap(f.swing/.30f,.16f,1.f);
            const float left=fmaxf(0.f,budget-arc);
            const float delta=atan2f(dot(old.right(),sight),dot(old,sight));
            // A quick reversal brakes immediately. Bank at most a short
            // catch-up, so a mouse flick cannot keep steering indefinitely.
            pull=cap((delta*pull<0.f?0.f:pull)+delta,-.46f,.46f);
            const float stride=fminf(left,speed*dt);
            const float turn=cap(pull,-stride,stride);
            pull-=turn;arc+=fabsf(turn);
            if(turn!=0)f.face=(f.face*cosf(turn)+f.face.right()*sinf(turn)).unit();
        }
        // A fighter already stepping out may finish a strike on the back
        // foot. Don't turn a stationary swing into an instant reverse dash.
        static V duringSwing(const Fighter& f,V wish,V velocity){
            const float along=dot(f.face,wish);
            if(along<-.25f&&dot(velocity,wish)>1.1f)return wish*.68f;
            return wish*cap(along);
        }
    } footTurn;
    const V* posts=nullptr; // Owned by the level. XY is base, Z is height.
    float dashBuild=0,engage=0,roundTime=0;
    float distance()const{return (b.p-a.p).len();}
    static constexpr float FieldRadius=120, Gallop=16.27f;
    float radius()const{return field?FieldRadius:10.f;}
    // The paired C06 solver and the playable rider use the same ground,
    // turning and braking laws. No velocities are inferred from camera yaw.
    struct MountGround {float grip=1,mud=0,limit=Gallop;};
    static MountGround mountGround(float water,float ice,float depth,float traction,bool deck){
        water=cap(water);ice=cap(ice);
        const float mud=deck?0:water*(.76f+.24f*cap(depth/30))*(1-ice);
        const float grip=fminf(traction,1-.45f*water-.72f*ice)-.17f*mud;
        return {cap(grip,.20f,1.f),mud,Gallop*(1-.162f*water-.04f*ice-.06f*mud)};
    }
    struct RideMotion {V front;float speed,distance;};
    static RideMotion rideMotion(const Fighter& f,V front,float speed,V want,float pace,MountGround ground,float dt,float rein=1.f,float braking=40.f){
        want.z=0;
        want=want.len()>.001f?want.unit():front;
        const float rate=2.95f*ground.grip*rein/(1+.081f*fabsf(speed));
        const float error=atan2f(dot(want,front.right()),dot(want,front));
        const float turn=cap(error,-rate*dt,rate*dt);
        front=(front*cosf(turn)+front.right()*sinf(turn)).unit();
        const float limit=f.block||f.swing||f.held?5.6f:ground.limit;
        float goal=cap(pace,-2.25f,limit)*cap(1.18f*dot(front,want));
        if(f.root||f.stun||f.broken)goal=0;
        if(f.slow)goal*=.43f;
        const bool brake=speed*goal<0||fabsf(goal)<fabsf(speed);
        const float acceleration=(brake?braking:32.f)*ground.grip;
        const float span=fminf(dt,fabsf(goal-speed)/acceleration);
        const float end=span<dt?goal:speed+cap(goal-speed,-acceleration*dt,acceleration*dt);
        return {front,end,(speed+end)*.5f*span+end*(dt-span)};
    }
    struct MountState {
        int hits=0;
        bool fled=false,touching[5]={};
        float startled=0,snare=0,brake=0,escapeAge=0,escapeSpeed=0;
        V intent{},refuge{};
    } mount;
    #include "RivalCavalry.inl"
    #include "FinalCircuit.inl"
    bool horseUnlocked()const{return field&&!mount.fled&&(card.ranked()?((extendedStory&&series==Series::Infinite)?circuit.rider:(card.mounted()||circuit.rider)):level>=4);}
    bool horseVisible()const{return field&&!card.bridge()&&(a.mounted||parkedHorse||mount.fled);}
    float horseSpeed()const{return a.mounted?a.speed:mount.fled?mount.escapeSpeed:0;}
    bool horseMoving()const{return a.mounted||(mount.fled&&!parkedHorse);}
    bool horseObstacle()const{return a.mounted||parkedHorse||(mount.fled&&mount.escapeAge>.55f);}
    float audibleHorse()const{
        return horseSpeed()*(mount.fled?cap((27.f-(parked-a.p).len())/18.f):1.f);
    }
    float saddleWeight()const{return seatWeight(a,mount);}
    void ride(V wish,float pace,float dt){
        const V front=dir(horseYaw);
        if(!a.swing||mount.intent.len()<.5f)mount.intent=a.face;
        const bool aiming=focused||a.swing||a.held||a.block;
        const V want=aiming?mount.intent:wish;
        if(wish.len()<.1f||mount.snare>0)pace=0;
        else if(aiming&&dot(wish,want)<-.5f)pace=-2.25f;
        if(mount.brake>0)pace=fminf(pace,3.f);
        const auto soil=mountGround(climate.water,climate.ice,0,1,false);
        // A full rein input tightens the player's high-speed turn without
        // removing the slower response of wet sand or ice under the hooves.
        const auto step=rideMotion(a,front,dot(travel,front),want,pace,soil,dt,1.18f,mount.brake>0?24.f:40.f);
        horseYaw=atan2f(step.front.y,step.front.x);
        a.face=step.front;
        if(focused){
            // Keep the lock-on strafe independent of the reins. Preserve
            // lateral momentum through the turn and cap the change by grip.
            const V change=wish*fminf(pace,soil.limit)-travel;
            travel=travel+change.unit()*fminf(32.f*soil.grip*dt,change.len());
            walk(a,travel,dt);
            return;
        }
        travel=a.face*step.speed;
        const V velocity=(front+a.face).unit()*(dt>0?step.distance/dt:0);
        walk(a,velocity,dt);
    }
    // Keep the opponent's slot unchanged. Choose one live body inside the
    // actual weapon cone at release, with the closest distance winning.
    Fighter& rideTarget(){
        Fighter* best=nullptr;
        float depth=a.reach();
        auto test=[&](Fighter& foe){
            const V to=foe.p-a.p;
            const float d=to.len();
            if(foe.hp<=0||foe.dodge>.08f||d>depth||d>a.strikeReach(foe)||d<.001f||
               dot(a.face,to)<d*(a.move==Thrust?.74f:.39f))return;
            if(!best||d<depth||foe.slot<best->slot){depth=d;best=&foe;}
        };
        test(b);
        for(auto& lane:lanes)test(lane.rival);
        return best?*best:b;
    }
    float mountedPower(const Fighter& f,V axis)const{
        const float power=f.power*(f.gear.weaponBroken||f.move==Bash||f.move==Trip?1.f:
            f.fittings.load(f.weapon!=0,f.school==School::Hoplomachus,f.move==Thrust,f.move==Smash));
        if(!f.mounted)return power;
        const float advance=cap(dot(f.stride,axis)*f.speed/Gallop);
        return power*(1.17f+.68f*advance);
    }
    // Measure the advancing jaw and shoulders of the Studio War Horse.
    // The tick is bounded to 1/90 s, below a jaw radius at top speed.
    void rideContact(Fighter& foe){chargeContact(a,foe,mount,travel,foe.slot);}
    void chargeContact(Fighter& rider,Fighter& foe,MountState& animal,V& velocity,int slot){
        if(slot<0||slot>=5||!rider.mounted||foe.hp<=0||foe.mounted)return;
        const V line=foe.p-rider.p;
        bool& seen=animal.touching[slot];
        if(line.len()>2.45f){seen=false;return;}
        if(seen||foe.prone()||foe.trauma.falling()||foe.dodge>.08f)return;
        const float ahead=dot(line,rider.face);
        if(ahead<.6f)return;
        const V contactAxis=line-rider.face*cap(ahead,.67f,1.44f);
        const float width=ahead>1.1f?.484f:.604f;
        if(contactAxis.len()>width)return;
        seen=true;
        const float forward=dot(rider.stride,rider.face)*rider.speed;
        if(forward<4)return;
        const float closing=forward-dot(foe.stride,rider.face)*foe.speed;
        const float direct=cap(1-sq(dot(line,rider.face.right())/width));
        if(closing<3)return;
        if(forward<8||closing*direct<6.5f){
            foe.recoil=fmaxf(foe.recoil,.18f);
            velocity=velocity*.84f;
            burst(foe.p,0,7);return;
        }
        const float energy=cap((closing*direct-5)/11);
        const V side=rider.face.right()*(dot(line,rider.face.right())<0?-1.f:1.f);
        const V push=(rider.face+side*.54f).unit();
        foe.push=push;
        foe.trauma.transfer(push,rider.face,rider.stride*rider.speed,foe.stride*foe.speed,energy,true);
        const float depth=foe.receive(Bash,Chest,.83f+energy,energy,false);
        if(depth<=0)return;
        if(foe.hp>0){
            foe.topple(.45f+.55f*energy);
            const float airborne=fmaxf(0,.40f+.20f*energy-foe.trauma.contact);
            foe.trauma.contact+=airborne;foe.knock+=airborne;
            foe.trauma.impulse=push*(6.3f+7.2f*energy);
            foe.launch=foe.trauma.sequence;
        }
        // Leave a short braking stride after impact instead of snapping
        // from gallop to an idle stance in a tenth of a second.
        velocity=velocity*.55f;animal.brake=.43f;
        impact=depth;contact(foe);if(&rider==&a)++hits;
        sounds|=Gasp|Hit;shake=.15f+.12f*energy;cheer=.7f+depth;
        lastContact=impactLook(Bash,Chest,depth,false,foe.injury[Chest]);
        burst(foe.p,0,21);
    }
    // A frontal hand and shield project past the walker's collision
    // capsule. Keep room for both during the lunge. At speed the actual
    // shoulder/jaw sweep must run first, including against a shield.
    float saddleGap(const Fighter& foe,V line)const{
        if(!a.mounted||foe.mounted||foe.hp<=0||foe.prone()||foe.trauma.falling())return 0;
        const float ahead=dot(line,a.face);
        if(ahead<=0||ahead>2.34f)return 0;
        const float creep=cap((5.6f-dot(a.stride,a.face)*a.speed)/2.f);
        const float lateral=dot(line,a.face.right());
        const float front=cap(1-sq(lateral/1.05f));
        const bool shield=foe.hasShield();
        const float reach=shield?cap((foe.reach()-.02f-2.05f)/.24f):0;
        const float arm=foe.swing>0?cap((foe.wind+.38f-foe.swing)/.26f)*cap(foe.swing/.24f):0;
        const float thrust=foe.move==Thrust?arm*reach:0;
        const float jaw=shield?cap(2.05f+weaponLength(foe.school),1.88f,2.05f):1.90f;
        return creep*front*(jaw+.24f*thrust);
    }
    void clearSaddle(Fighter& foe,bool primary){
        const V line=foe.p-a.p;
        const float distance=line.len();
        const float gap=fmaxf(primary?1.68f:0.f,saddleGap(foe,line));
        if(distance>=gap||distance<.0001f)return;
        // A stepping attacker cannot drag a stationary war horse backwards.
        const float carry=primary?cap(dot(a.stride,a.face)*a.speed/2.f)*.5f:0.f;
        const V step=line*((gap-distance)/distance);
        a.p=a.p-step*carry;
        foe.p=foe.p+step*(1-carry);
        if(!primary)limitArena(foe);
    }
    float mountDelay=0;
    V parked;
    float horseYaw=0;
    bool parkedHorse=false;
    static float approach(int i){
        constexpr float spans[]={39,27,56,156,195};
        return spans[i%5];
    }
    V forward()const{return dir(yaw);}
    // Mouse deltas are radians per input sample, not rates per simulation step.
    void rotateView(float horizontal,float vertical){
        if(!playerView&&(phase!=Fight||focused))return;
        yaw=fmodf(yaw+horizontal,Tau);
        elevation=playerView?cap(elevation+vertical,-1.32f,1.42f):cap(elevation+vertical,-.19f,.61f);
    }
    void trackEnemy(){
        V line=b.p-a.p;
        yaw=atan2f(line.y,line.x);
        elevation=0;
    }
    Particle dust[360];
    Relic debris[10];
    void detach(const Fighter& f,V impulse){
        if(card.teams() && &f!=&a){
            Relic& shield=shieldFor(f);
            if(f.severed&&!f.slung()&&f.shieldIntact()&&!shield.active)shield.drop(f,3,impulse);
            return;
        }
        int base=&f==&a?0:4;
        auto& rightLeg=debris[base==0?8:9];
        if(f.lostLeg(true)&&!rightLeg.active)rightLeg.drop(f,4,impulse);
        bool lost[]={f.severed,f.lostLeg(false),f.headLost,f.severed&&!f.slung()&&f.shieldIntact()};
        for(int i=0;i<4;++i){
            auto& item=debris[base+i];
            if(lost[i]&&!item.active)item.drop(f,i,impulse);
        }
    }
    // Issue opaque item serials once per physical item. The shield alone
    // changes when the merchant fits a tower shield to the same gladius.
    unsigned lastGearId=0;
    unsigned issueGear(){if(++lastGearId==0)++lastGearId;return lastGearId;}
    void equipGear(Fighter& f,unsigned actor){
        const bool same=f.gear.bout==boutId&&f.gear.owner==actor;
        const auto kind=WeaponRemnant::profile(f.school,f.weapon!=0).kind;
        const unsigned primary=same&&kind==f.issuedPrimary&&f.issuedForm==f.fittings.hand&&f.gear.weaponId?
            f.gear.weaponId:issueGear();
        const unsigned board=!usesShield(f.school)?0u:
            same&&f.issuedGrip==f.school&&f.issuedBoard==f.boardSchool()&&f.issuedShield==f.fittings.board&&f.gear.shieldId?f.gear.shieldId:issueGear();
        f.gear.equip(boutId,actor,primary,board);
        f.issuedPrimary=kind;f.issuedBoard=f.boardSchool();f.issuedGrip=f.school;
        f.issuedForm=f.fittings.hand;f.issuedShield=f.fittings.board;
        f.applyGearDamage();
    }
    // Temper belongs to the visible duellist. Keep observation independent
    // of the player's camera, keys and combat random stream.
    DuelNerve nerve;
    bool trainingPell=false,trainingRack=false; // Only a disposable lesson may replace a combatant.
    bool scriptedOpponent=false; // Rehearsals with timed attacks own the rival decision track.
    unsigned seenSelf=0,seenOther=0;
    int watchedSlot=0;
    V escapeLine{};
    void resetNerve(){
        // A 5v5 focus swap copies the outgoing rival, including their pose.
        if(card.teams()&&watchedSlot!=b.slot)for(auto& lane:lanes)
            if(lane.rival.slot==watchedSlot&&lane.rival.posture.pose.cower>0)
                lane.rival.posture.pose.fold(0,0);
        b.posture.pose.fold(0,0);
        const int tier=card.ranked()?b.rank:style()+1;
        nerve.reset(tier,unsigned(level)*5u+boutId+unsigned(b.slot)*7u);
        practice.reset(equipmentKey(b),equipmentKey(a),rng.seed^unsigned(level)*197u^boutId);
        if(longStory()&&(level==4||level==9||level==11))nerve.temper=DuelNerve::Temper::Hot;
        seenSelf=b.touchSerial;seenOther=a.touchSerial;watchedSlot=b.slot;
        escapeLine={};
    }
    bool safeStep(V direction,float length)const{
        const V end=b.p+direction*length;
        if(card.bridge())return fabsf(end.x)<DeckX-.17f&&fabsf(end.y)<DeckY-.17f;
        if(end.len()>radius()-.38f)return false;
        if(entry.enabled){
            V probe=end;entry.collide(b.p.x,b.p.y,probe.x,probe.y);
            if((probe-end).len()>.001f)return false;
        }
        if(posts&&end.len()>PoleBand-.5f){
            for(int i=0;i<PoleCount;++i){
                V offset=posts[i]-b.p;offset.z=0;
                V gap=offset-direction*cap(dot(offset,direction),0,length);
                if(dot(gap,gap)<sq(WalkingPost+.16f))return false;
            }
        }
        return true;
    }
    void readNerve(float dt,V toward,float range){
        using M=DuelNerve::Move;
        if(watchedSlot!=b.slot)resetNerve();
        if(scriptedOpponent||!field||!playerView||entry.holding()||handOver||a.mounted||b.mounted||
           b.school==School::Slinger||b.headLost||b.legLost||b.prone()){
            if(nerve.move!=M::Watch)resetNerve();
            seenSelf=b.touchSerial;seenOther=a.touchSerial;
            b.posture.pose.fold(0,0);b.face=toward;return;
        }
        DuelNerve::View v;
        v.range=range;v.health=b.hp/b.maxHp;v.guard=b.guard*.01f;
        v.playerHealth=a.hp/a.maxHp;v.breath=b.breath*.01f;
        v.disarmed=!b.armed()||b.severed||b.gear.weaponBroken||b.gear.shieldBroken;
        v.ready=b.freeToAct()&&!b.charging&&!b.locked&&!b.recoil;
        v.mobile=!b.knock&&!b.trauma.falling()&&!b.root&&!b.dodge;
        v.opening=hasOpening(a);v.menace=a.swing>.38f&&range<a.reach()+.27f;
        if(seenSelf!=b.touchSerial){
            const auto& h=b.touch(seenSelf=b.touchSerial);
            v.hit=h.depth;v.deflected=h.parried;
            v.guardLoad=h.guarded&&!h.parried?h.load:0;
        }
        if(seenOther!=a.touchSerial){
            const auto& h=a.touch(seenOther=a.touchSerial);
            v.success=h.depth;v.parried=h.parried;
        }
        const V away=toward*(-1);
        const bool fleeing=nerve.move==M::Flee;
        v.room=safeStep(fleeing?escapeLine:away,fleeing?.94f:.89f);
        // A sustained guard already has a feint / draw cycle in RivalStudy.
        if(a.block&&nerve.temper==DuelNerve::Temper::Patient)nerve.challenge=0;
        const auto before=nerve.move;
        nerve.step(dt,v);
        if(before!=nerve.move){
            if(nerve.move==M::Flee){
                // Keep a heading for the run. Recomputing it from the player
                // every tick makes a fleeing actor orbit a chasing player.
                V angle=(away+toward.right()*(.36f*nerve.side)).unit();
                escapeLine=safeStep(angle,1.6f)?angle:away;
            }
            if(nerve.withholding()||nerve.pushing()){
                study.feet.cancel();b.parry=0;
                if(study.feint){study.feint=false;b.charging=0;}
            }
            if(nerve.pushing())think=fminf(think,.09f);
        }
        if(nerve.move==M::Flee||nerve.move==M::Turn){
            const V goal=nerve.move==M::Flee?escapeLine:toward;
            const float turn=atan2f(dot(b.face.right(),goal),dot(b.face,goal));
            const float angle=cap(turn,-dt*8.4f,dt*8.4f);
            b.face=(b.face*cosf(angle)+b.face.right()*sinf(angle)).unit();
        }else b.face=toward;
        b.posture.pose.fold(nerve.sink(),nerve.age);
    }
    bool nerveDecision(float dist){
        using M=DuelNerve::Move;
        if(nerve.withholding()){
            // A Secutor backing away behind an intact shield still faces
            // the attacker. Turning back after a sprint starts unguarded.
            const bool raised=coveredRetreat();
            const bool guarded=nerve.move==M::GiveGround||
                (nerve.move==M::Turn&&(nerve.age>.30f||raised));
            b.block=guarded&&b.guard>14&&b.canBlock()&&b.freeToAct();
            if(!raised||!b.block)b.parry=0;
            think=fmaxf(think,.09f);return true;
        }
        if(!nerve.pushing())return false;
        if(!b.freeToAct()||b.locked||b.root||b.trauma.falling())return true;
        b.block=false;
        if(think>0||b.cool>0||b.exhaustion()||b.breath<24.f||
           (b.rank==5&&!hasOpening(a)))return true;
        const float extra=b.weaponBonus();
        const bool thrust=nerve.move==M::Riposte||dist>1.79f+extra||
            b.school==School::Hoplomachus||b.school==School::Retiarius;
        if(dist>(thrust?2.33f:2.02f)+extra)return true;
        const int move=thrust?Thrust:(b.canBlock()&&dist<1.41f&&b.move!=Bash?Bash:
            b.weapon?(b.move==Swing?Smash:Swing):(b.move==Slash?Thrust:Slash));
        const auto& rules=rankRules(nerve.rank);
        const float charge=cap(storyCharge(rules.charge)+(nerve.burst==1?.08f:-.07f));
        b.target=b.rank==5||nerve.burst==1?Head:nerve.burst==2&&!a.legLost?Leg:Chest;
        if(!bodyAllows(b,move))return true;
        b.start(move,charge,true);
        if(schooled())b.aimRivalPoint();
        b.finisher=b.rank==5;
        if(card.ranked()){
            const float timing=easyStory()?1.32f:hardStory()?.81f:1.f;
            b.wind=fmaxf(.24f,timing*rules.windup/(1+.13f*card.mastery()))+.075f*charge+
                .16f*b.trauma.grip+.08f*b.trauma.dizzy;
            b.swing=b.wind+.38f;b.cool=b.swing+timing*rules.recovery/(1+.2f*card.mastery());
        }
        think=b.wind+.12f;nerve.attacked();return true;
    }
    V nerveVelocity(V ordinary,float dist)const{
        using M=DuelNerve::Move;
        const V side=b.face.right()*float(nerve.side);
        switch(nerve.move){
        case M::Flee:return escapeLine*(3.95f*cap(dot(b.face,escapeLine)));
        case M::GiveGround:case M::Bait:{
            const float amount=nerve.move==M::Bait?1.52f:b.block?3.35f:2.17f;
            const V step=b.face*(-amount)+side*.63f;
            return safeStep(step.unit(),.52f)?step:V{};
        }
        case M::Turn:case M::Fold:return {};
        case M::Riposte:case M::Press:
            return b.face*cap((dist-meleeSpacing(b)+.18f)*5,0,nerve.move==M::Riposte?3.6f:3.12f)
                +side*(b.swing?.08f:.47f);
        default:return ordinary;
        }
    }
    Game(){round();}
    void round(){
        if(++boutId==0){boutId=1;purse.paidBout=purse.boughtBout=0;}
        hurtHero=hurtRival=roundParries=0;lastContact={};ground.reset(boutId);
        if(series==Series::Infinite)endless=true;
        card=longStory()?storyFixture(level):fixture(series,level);
        arrangeCard();beginTrial();reconcileContract();
        entry.reset(series==Series::Classic&&requestEntry&&playerView&&field&&level==1&&!endless);
        a=Fighter{}; b=Fighter{};
        requestedCut=bufferedCut=BladeLine::Free;
        yaw=elevation=0;focused=false;
        a.p={-1.65f,0,0}; b.p={1.65f,0,0}; a.face={1,0,0};b.face={-1,0,0};
        footTurn={};travel={};dashBuild=engage=roundTime=mountDelay=0;
        mount={};opposing={};enemyRest=false;enemyPark={};enemyYaw=passTime=0;
        parkedHorse=false;a.mounted=horseUnlocked();
        if(field){
            seasonTrial();drift={};
            constexpr float bearings[]={0,-.97f,.68f,2.08f,-.31f};
            yaw=bearings[style()];
            a.face=dir(yaw);b.face=a.face*(-1);
            a.p=a.face*(-approach(style())*.5f); b.p=a.p+a.face*approach(style());
            if(entry.enabled){
                a.p={ArenaStory::Entry::Start,0,0};
                b.p=a.p+a.face*approach(0);
            }
            parked=a.p;horseYaw=yaw;
        }
        if(field){
            a.skill=.71f;b.skill=opponents[style()].skill;
        }
        a.weapon=purse.mace?1:0;
        a.power=weaponMultiplier(upgrades[0]);a.armor=cap(.1f*upgrades[1],0,.58f);
        a.maxHp=a.hp=100+upgrades[2]*22.f;
        a.hp+=armorReserve(upgrades[1]);a.maxHp=a.hp;
        trainForTrial();
        b.maxHp=b.hp=92+12.f*(level-1);b.power=1+.08f*(level-1);
        b.weapon=(style()==1||style()==4);
        if(style()==4)b.maxHp=b.hp+=18;
        perfect=readCooldown=countered=opening=bufferTime=0;exposed=-1;pendingAttack=0;
        if(veteran){
            b.maxHp+=20;b.hp=b.maxHp;b.power+=.13f;
            think=.52f;
        }b.armor=cap(.025f*(level-1),0,.3f);
        phase=Fight;wait=0;think=.7f;shake=0;cheer=0;impact=0;
        for(auto& p:dust)p={};
        for(auto& item:debris)item={};
        prepareCard();tuneCard();restoreStoryRules();
        a.supplies=packed;packed={};
        equipGear(a,1);equipGear(b,2+unsigned(b.slot));
        scriptedOpponent=trainingPell=trainingRack=false;resetNerve();
        a.headClock.reset(boutId);b.headClock.reset(boutId);
        if(card.teams())for(auto& lane:lanes){
            equipGear(lane.ally,2+unsigned(lane.ally.slot));
            equipGear(lane.rival,2+unsigned(lane.rival.slot));
            lane.ally.headClock.reset(boutId);lane.rival.headClock.reset(boutId);
        }
    }
    void burst(V pos,int type,int n){
        for(int i=0;i<n;i++){
            auto& d=dust[(count++)%360];
            float r=rng.roll();
            d={pos,dir(rng.roll()*Tau)*(.2f+2.4f*r)+Up*(.5f+rng.roll()*(type?3.7f:1.7f)),
                .25f+.55f*r,(type?.009f:.016f)*(1+r),type};
        }
    }
    void footHit(Fighter& source,Fighter& victim,bool right){
        if(source.hp<=0||source.headLost||victim.hp<=0||victim.ankle||victim.legLost||victim.dodge>.08f)return;
        const V incoming=(victim.p-source.p).unit();
        if(mountHit(victim,incoming,false,Slash))return;
        victim.push=incoming;
        const float depth=victim.receive(Slash,Leg,source.power,source.force,false,int(right),true);
        if(depth<0)return;
        if(source.force>=.28f&&depth>.68f)victim.loseFoot(right);
        contact(victim);
        sounds|=Gasp|Hit;shake=.16f;
        burst(victim.p+Up*.12f,1,12);
    }
    #include "FallingContact.inl"
    void dripFrom(Fighter& f,float dt){
        if(!f.bleed||!f.hp)return;
        f.drip-=dt;
        if(f.drip>0)return;
        f.drip+=.24f-.12f*cap(f.bleed*.125f);
        auto emit=[&](int zone,bool right=false){
            const float side=right?1.f:-1.f;
            V p=f.p+f.face*.18f+Up*1.25f;
            if(zone==Arm)p=f.p+f.face.right()*(side*.31f)+Up*1.28f;
            else if(zone==Leg)p=f.p+f.face.right()*(side*.14f)+Up*.59f;
            else if(zone==Head)p=p+Up*.42f;
            auto& drop=dust[(count++)%360];
            drop={p,dir(effects.roll()*Tau)*.12f-Up*.18f,.75f,.017f,1,&f==&a?1:2+f.slot,0,zone,right};
        };
        if(f.severed)emit(Arm);
        if(f.rightArmLost)emit(Arm,true);
        if(f.lostLeg(false)||(f.ankle&&!f.rightFoot))emit(Leg);
        if(f.lostLeg(true)||(f.ankle&&f.rightFoot))emit(Leg,true);
        if(!f.severed&&!f.rightArmLost&&!f.legLost&&!f.ankle&&!f.bothLegsLost)emit(f.bleedingZone,f.bleedRight);
    }
    bool edgePair(const Fighter& f,const Fighter& t)const{
        const bool pair=(&f==&a && &t==&b)||(&f==&b && &t==&a);
        return traceMelee&&field&&phase==Fight&&pair&&f.armed()&&!f.passing&&!f.mounted&&!t.mounted&&
               f.throwing==Throw::None&&f.move!=Bash&&f.move!=Net&&f.school!=School::Slinger;
    }
    bool polePanel(const Fighter& f,const Fighter& t){
        return !trainingPell&&b.slot>=0&&b.slot<5&&edgePair(f,t)&&f.intactPole()&&(f.move==Thrust||f.move==Slash)&&
               t.hasShield()&&!t.prone()&&!t.trauma.falling()&&!shieldFor(t).active;
    }
    bool measuredHit(Fighter& f,Fighter& t,unsigned bout,unsigned serial,const Contact& edge,bool haft=false){
        if(haft&&!f.intactPole())return false;
        if(!edgePair(f,t)||bout!=boutId||serial!=f.swingSerial||!f.swing||!f.edgeDriven||
           f.edgeClosed||!edge.valid()||!(edge.closing>0&&edge.velocity>0)||
           !bodyAllows(f,f.move)||f.stun||t.hp<=0||t.headLost||t.trauma.ending!=Condition::Active||
           !fallPartPresent(t,edge.zone,edge.right,edge.foot))return false;
        // Only the nine swept strips on the attached panel can intercept
        // an unguarded pole. Never promote a nearby forearm to a shield.
        if(edge.shield&&!fallGuard(t)&&!(edge.zone==Arm&&!edge.right&&!edge.foot&&
           edge.bone>=-10&&edge.bone<=-2&&polePanel(f,t)))return false;
        const V line=t.p-f.p;
        if(line.len()>f.reach()+.2f||dot(line,f.face)<=0)return false;
        f.edgeClosed=true;
        if(t.dodge>.08f){observeMelee(f,t,-1.f,true);return false;}
        // Only the swept rim may block. Striking an exposed ankle bypasses
        // a raised shield. Never turn a missing region into a chest hit.
        f.target=edge.zone;
        if(trainingPell && &t==&b){
            // Retain the sweep and its timing, without running injury,
            // dismemberment, blood, scored kills or human voice reactions.
            auto& contact=t.note(edge.zone,haft?Swing:f.contactMove(),edge.right,false,contactWeight(edge));
            contact.measured=edge;contact.straw=true;contact.protection=0;
            contact.depth=cap(.17f+.53f*edge.closing/fmaxf(.01f,edge.velocity)+.22f*f.force);
            t.lastZone=edge.zone;t.hp=fmaxf(1.f,t.hp-contact.depth*12.f);
            f.resolvedSwing=f.swingSerial;++hits;exposed=edge.zone;
            contacts|=2;strikeSpeed[1]=edge.velocity;shake=.08f+.05f*contact.depth;
            return true;
        }
        resolveMelee(f,t,line.unit(),edge.zone,edge.shield,&edge,haft);
        return true;
    }
    void strike(Fighter& f,Fighter& requested,float dt){
        Fighter& t=(&f==&a&&a.mounted&&card.teams())?rideTarget():requested;
        if(f.swing<=0||!f.hp||!t.hp)return;
        float old=f.swing;
        if(f.mounted&&old>.38f){
            const V span=t.p-f.p;
            const bool nearby=span.len()<=f.strikeReach(t)+.3f&&dot(span,f.face)>0;
            f.saddleAim={nearby?dot(span,f.face.right()):0.f,nearby&&t.mounted};
        }
        f.swing=fmaxf(0,f.swing-dt);
        if(f.turningCut()){
            const float turn=f.wheel*Tau*(Fighter::pivotPhase(f.swing,f.wind)-Fighter::pivotPhase(old,f.wind));
            f.face=(f.face*cosf(turn)+f.face.right()*sinf(turn)).unit();
        }
        if(!f.swing)f.wheel=0;
        if(!f.edgeClosed&&edgePair(f,t))f.edgeDriven=true;
        if(f.edgeDriven&&!f.edgeClosed&&!f.swing){
            f.edgeClosed=true;observeMelee(f,t,-1.f);
        }
        if(old>.38f && f.swing<=.38f){
            if(!bodyAllows(f,f.move)){f.interrupt();return;}
            sounds|=Whoosh;
            swishes|=voiceBit(f);
            if(&f==&b&&f.throwing!=Throw::None){castMissile(f,t);return;}
            if(f.edgeDriven)return;
            f.edgeClosed=true;
            V line=t.p-f.p;
            if(line.len()>f.strikeReach(t)){observeMelee(f,t,-1.f);return;}
            V toward=line.unit();
            if(dot(toward,f.face)<(f.move==Thrust?.74f:.39f)){observeMelee(f,t,-1.f);return;}
            bool frontal=dot(t.face,toward)<-.25f;
            int zone=((f.target==Arm&&t.severed&&t.rightArmLost)||(f.target==Leg&&t.bothLegsLost))?Chest:f.target;
            if(t.dodge>.08f){observeMelee(f,t,-1.f,true);return;}
            if(trainingPell && &f==&b){
                // The padded crossbar swings once through the same block
                // and evasion windows as a bash. A miss never wounds a pupil.
                auto& tap=t.note(Chest,Bash,false,false,.5f);
                tap.guarded=t.guarding(frontal);tap.straw=true;
                f.resolvedSwing=f.swingSerial;contacts|=1;strikeSpeed[0]=4.8f;
                if(tap.guarded)blocks|=1;
                shake=tap.guarded?.07f:.13f;
                return;
            }
            resolveMelee(f,t,toward,zone,frontal,nullptr);
        }
    }
    void resolveMelee(Fighter& f,Fighter& t,V toward,int zone,bool frontal,const Contact* edge,bool haft=false){
        if(f.hp<=0||f.headLost||f.trauma.ending!=Condition::Active)return;
        resolveCommittedMelee(f,t,toward,zone,frontal,edge,haft);
    }
    // The host validates all attackers together at contact time. An earlier
    // seat may land a simultaneous lethal attack before this one is applied.
    void resolveCommittedMelee(Fighter& f,Fighter& t,V toward,int zone,bool frontal,const Contact* edge,bool haft=false){
            if(&f==&t||t.hp<=0||t.headLost||t.trauma.ending!=Condition::Active||
               (f.swingSerial&&f.resolvedSwing==f.swingSerial))return;
            f.resolvedSwing=f.swingSerial;
            const bool timed=t.parry>0&&t.guarding(frontal);
            // Host stance estimates have no swept blade coordinates. At short
            // range the target meets wood. Never override a measured point hit.
            const bool measured=edge&&edge->valid();
            const bool wood=f.intactPole()&&(f.move==Thrust||f.move==Slash)&&
                (measured?haft:!f.mounted&&!t.mounted&&(t.p-f.p).len()<Fighter::ShaftRange);
            const int action=wood?Swing:f.contactMove();
            const bool rightArm=zone==Arm&&(edge?edge->right:t.severed);
            const bool rightLeg=zone==Leg&&(edge?edge->right:t.lostLeg(false));
            const bool separated=zone==Arm?t.lostArm(rightArm):zone==Leg?t.lostLeg(rightLeg)||t.ankle:t.headLost;
            const int side=edge&&(zone==Arm||zone==Leg)?int(edge->right):-1;
            const bool onHorse=t.mounted;
            if(mountHit(t,toward,frontal,action)){
                if(onHorse&& &f==&a){++hits;++circuit.hits;}
                return;
            }
            t.push=toward;
            t.trauma.transfer(toward,f.face,f.stride*f.speed,t.stride*t.speed,f.force,action==Smash||action==Swing);
            const float square=measured?cap(edge->closing/fmaxf(.01f,edge->velocity)):
                cap(dot(f.face,toward))*(.72f+.28f*fabsf(dot(t.face,toward)));
            // A thrust crowded against the shaft has no room to extend.
            // Socket sweeps already require actual point contact, so never
            // apply the distance correction to a measured edge a second time.
            const float extension=!measured&&!f.mounted&&f.school==School::Hoplomachus&&
                !f.gear.weaponBroken&&action==Thrust&&f.fittings.hand?
                .26f+.74f*cap(((t.p-f.p).len()-1.36f)/.8f):1.f;
            const float bonus=laurel(f,t,action,zone);
            // A short lever transfers a smaller blunt impulse. It must not
            // inherit the piercing point's injury, bleed or sever response.
            const float lever=wood?(measured?.38f+.23f*cap(edge->blade):.51f):1.f;
            const float strength=mountedPower(f,toward)*(measured?contactWeight(*edge):extension)*bonus*lever;
            const unsigned prior=t.touchSerial;
            const bool loose=measured&&edge->shield&&!t.guarding(true)&&polePanel(f,t);
            auto cover=edge?edge->cover:Contact::Cover::Unspecified;
            // Mounted, grouped and remote exchanges have no evaluated socket
            // mesh. Estimate the centre of the targeted piece, never the feet.
            if(!measured&&cover==Contact::Cover::Unspecified&&(traceMelee||extendedStory)&&!trainingPell)
                cover=Contact::Cover::Plate;
            const float d=loose?t.shieldImpact(action,Arm,strength,f.force,false,false,true):
                t.receive(action,zone,strength,f.force,frontal,side,edge&&edge->foot,square,cover);
            const bool armorStop=d==0&&t.touchSerial!=prior&&!t.touch(t.touchSerial).guarded&&
                t.touch(t.touchSerial).measured.cover==Contact::Cover::Plate;
            // A rebound off the shell still permits the opposite return stroke.
            if((d<=0&&!armorStop)||(edge&&edge->shield))f.returnDenied=true;
            if(edge&&t.touchSerial!=prior)t.touches[t.touchSerial%Fighter::TouchCount].measured=*edge;
            // The UE sweep passes the actual shield frame to GearStress::strike
            // separately. Only a block without a sweep uses the stance model.
            if(!armorStop&&!measured&&!timed&&d==0&&action!=Net&&action!=Trip&&action!=Bash){
                const auto tool=GearStress::weaponFor(f.school,f.weapon!=0);
                const int sector=Fighter::armorIndex(zone,side==1);
                if(f.gear.stanceBlock(t.gear,f.swingSerial,tool,sector,f.force,strength,square))
                    t.applyGearDamage();
            }
            observeMelee(f,t,d,timed);
            if(d>0&&f.finisher&&t.hp>0&&!t.trauma.falling())t.topple(.96f);
            if(field && zone==Leg && action==Slash && f.force>=.28f && square>=.45f && d>.68f && !t.legLost && !t.ankle &&
                (edge?edge->foot:f.ankle||f.force>.92f))t.loseFoot(edge?edge->right:dot(t.face.right(),toward)<0,measured);
            if(measured&&d>0&&t.touchSerial!=prior)t.rememberCut(*edge,square);
            if(d<0)return;
            detach(t,toward*((.7f+.7f*f.force)*t.trauma.kick));
            if(d>0 && t.trauma.descending())t.trauma.impulse=t.trauma.impulse*t.trauma.kick;
            if(timed && d==0){
                f.interrupt();f.stun=.84f;f.cool=.9f;
                if(&t==&a){
                    perfect=.78f;parries++;roundParries++;opening=1.4f;
                    if(trials.discipline==1&&!a.lung)a.breath=fminf(100,a.breath+18);
                }
                else if(&t==&b){countered=.88f;think=.08f;b.cool=0;}
            }
            if(d>0 && &f==&a){
                hits++;++circuit.hits;recordLaurel(t,action,zone,bonus);
                exposed=zone;
                opening=0;
            }
            sounds|=d>0?Hit:Clash;
            const int struck=voiceBit(t);
            contacts|=struck;
            if(!d&&!armorStop)blocks|=struck;
            if(!d&&timed)deflections|=struck;
            if(struck)strikeSpeed[struck-1]=edge?edge->velocity:5.f+6.f*cap(f.force)+f.speed;
            if(t.lung>0)sounds|=Gasp;
            shake=.13f+d*.13f;cheer=.6f+d;impact=d;
            V hit=t.p-toward*.19f+Up*(zone==Head?1.74f:zone==Leg?.61f:1.28f);
            if(zone==Arm)hit=hit+t.face.right()*(rightArm?.3f:-.3f);
            if(zone==Leg)hit=hit+t.face.right()*(rightLeg?.14f:-.14f);
            if(edge)hit=edge->point;
            if(d>0)contact(t);
            const bool now=zone==Arm?t.lostArm(rightArm):zone==Leg?t.lostLeg(rightLeg)||t.ankle:t.headLost;
            const float localInjury=zone==Leg&&rightLeg?t.remainingLegInjury:
                                    rightArm?t.rightArmInjury:t.injury[zone];
            lastContact=impactLook(action,zone,d,!separated&&now,localInjury);
            // Keep the classic seed sequence independent of visual density.
            const int first=count;
            burst(hit,d==0?2:lastContact.drops?1:0,27);
            // Reposition this burst once, after animation. Nearby duels and
            // debris sparks must keep their own impact points across frames.
            // The animated contact point is already in world space. Only
            // approximate impacts need the later socket-centre alignment.
            const int owner=edge?0:&t==&a?1:card.teams()?2+t.slot:2;
            if(!d){
                for(int j=0;j<27;++j)dust[(first+j)%360].hitOwner=owner;
            }else{
                for(int j=0;j<27;j++){
                    auto& particle=dust[(first+j)%360];
                    if(j>=(lastContact.drops?lastContact.drops:7)){particle.life=0;continue;}
                    if(!lastContact.drops)continue;
                    particle.hitOwner=owner;particle.hitZone=zone;
                    particle.rightSide=edge?edge->right:(t.lastSide==1||(zone==Leg&&(rightLeg||(t.ankle&&t.rightFoot))));
                    particle.v=particle.v*lastContact.scatter+
                        (toward*.58f+f.face.right()*(f.move==Slash?.75f:.12f))*d;
                    particle.size*=lastContact.scale;
                }
            }
            burst(t.p,0,18);
    }
    // Use the same ring, post centres, bridge rails and fighter clearance as
    // ordinary travel. The stride is independent of camera and render rate.
    static void recoverPassage(V& pos){
        // Resolve a stale overlap before a sweep. Crossing a negative-time
        // face cannot stop an action that starts a few mm inside that face.
        using Gate=ArenaStory::Entry;
        constexpr float lane=Gate::Clearance-.40f,wall=Gate::Width+.98f;
        const float y=fabsf(pos.y);
        if(pos.x>=Gate::Exit||y<=lane||y>=wall)return;
        if(Gate::Exit-pos.x<fminf(y-lane,wall-y))pos.x=Gate::Exit;
        else pos.y=(pos.y<0?-1.f:1.f)*(y-lane<=wall-y?lane:wall);
    }
    // A successful frontal block resists the attacker's follow-through.
    // Only use a real shield impact. Merely raising guard must not push
    // a nearby rival away. Keep the free lanes around either shoulder.
    float braceGap(float start,float dt)const{
        constexpr float base=1.04f;
        if(!traceMelee||trainingPell||start>1.6f||!(dt>0))return base;
        auto pressure=[&](const Fighter& source,const Fighter& target){
            if(target.recoil<=0||!target.touchSerial||!target.hasShield()||
               !source.swing||!source.edgeClosed||!source.edgeDriven||!edgePair(source,target)||
               source.prone()||target.prone()||source.knock||target.knock||
               source.evading()||target.evading()||source.hp<=0||target.hp<=0)return 0.f;
            const auto& hit=target.touch(target.touchSerial);
            if(!hit.guarded||!hit.measured.valid()||!hit.measured.shield)return 0.f;
            const V line=(target.p-source.p).unit();
            const float square=cap((fminf(dot(source.face,line),-dot(target.face,line))-.57f)*3.4f);
            const School board=target.boardSchool();
            const float extension=board==School::Murmillo||board==School::Secutor?.46f:
                board==School::Open?.35f:.26f;
            return square*extension;
        };
        const float extra=fmaxf(pressure(a,b),pressure(b,a));
        // Resist forward input, then settle at up to 90 cm/s per fighter.
        return cap(start+1.8f*dt,base,base+extra);
    }
    void separateAtGate(V wasA,V wasB){
        // Project each separation onto the free half-space. Transfer the
        // blocked component to the other fighter instead of forcing the
        // pinned fighter into the masonry. Keep tangential motion intact.
        V intendedA=a.p,intendedB=b.p;
        auto clip=[&](V old,V& p){entry.collide(old.x,old.y,p.x,p.y);};
        clip(wasA,a.p);clip(wasB,b.p);
        const V blockedA=a.p-intendedA,blockedB=b.p-intendedB;
        if(blockedA.x||blockedA.y||blockedB.x||blockedB.y){
            a.p=a.p+blockedB;b.p=b.p+blockedA;
            clip(wasA,a.p);clip(wasB,b.p);
        }
    }
    static void sweepPassage(CombatStep::Sweep& s){
        // Once the grille has lifted, a returning fighter can jump or slide
        // through the doorway. Check the crossed faces, not just the endpoint.
        using Gate=ArenaStory::Entry;
        constexpr float lane=Gate::Clearance-.40f,wall=Gate::Width+.98f;
        const auto p=s.from,d=s.to-p;
        if(p.x>=Gate::Exit&&d.x<0){
            const float t=(Gate::Exit-p.x)/d.x;
            const float y=fabsf(p.y+t*d.y);
            if(y>lane&&y<wall)s.stop(t,{1,0,0});
        }
        if(d.x<0){
            constexpr float back=Gate::Back+.46f;
            const float t=(back-p.x)/d.x;
            if(fabsf(p.y+t*d.y)<=lane)s.stop(t,{1,0,0});
        }
        if(d.y==0)return;
        const float sign=d.y>0?1.f:-1.f;
        // Crossing an inner wall or returning from the outside. A path
        // entirely in front of the passage is never clipped by its sides.
        for(float face:{sign*lane,-sign*wall}){
            const float t=(face-p.y)/d.y;
            const float x=p.x+t*d.x;
            if(x<Gate::Exit||(x==Gate::Exit&&d.x<0))s.stop(t,{0,-sign,0});
        }
    }
    ActionTravel::Contact sweepStep(ActionTravel::Point from,ActionTravel::Point to)const{
        CombatStep::Sweep s{from,to};
        if(card.bridge()){
            s.hit.floor=DeckZ;
            s.wall({1,0,0},DeckX);s.wall({-1,0,0},DeckX);
            s.wall({0,1,0},DeckY);s.wall({0,-1,0},DeckY);
        }else{
            s.circle({},radius(),true);
            if(entry.enabled&&entry.entered)sweepPassage(s);
            if(posts&&from.planar()>PoleBand-.25f)
                for(int i=0;i<PoleCount;i++)
                    s.circle({posts[i].x,posts[i].y,0},WalkingPost);
        }
        auto avoid=[&](const Fighter& f){
            if(f.hp>0&&!f.prone())s.circle({f.p.x,f.p.y,0},f.mounted?1.35f:1.04f);
        };
        avoid(b);
        if(card.teams())for(const auto& l:lanes){avoid(l.ally);avoid(l.rival);}
        return s.hit;
    }
    bool stepAction(float dt,int keys,V wish,bool retreating){
        auto& pose=a.posture;
        if(!field||!playerView||entry.holding()||a.mounted||a.hp<=0){
            pose={};return false;
        }
        const float floor=card.bridge()?DeckZ:0;
        ActionTravel::Input in;
        in.position={a.p.x,a.p.y,floor};
        const V velocity=a.stride*a.speed;
        in.velocity={velocity.x,velocity.y,0};
        in.wish={wish.x,wish.y,0};
        in.control=(keys&Creep)!=0;
        in.jump=(keys&Jump)!=0;
        in.stamina=a.breath;
        in.wetness=card.bridge()?cap(.42f*climate.water):cap(climate.water);
        in.friction=card.bridge()?1.13f:1-.43f*climate.ice;
        in.injury=cap(a.trauma.limp);
        in.leftFoot=in.rightFoot=!a.legLost&&!a.ankle&&!a.bothLegsLost;
        in.rightLead=cosf(a.step)<0;
        in.grounded=!pose.airborne()&&!a.hop&&fabsf(a.p.z-floor)<.04f;
        in.enabled=canLower(a)&&!(keys&(Dodge|Ride));
        // Never start travel halfway through a held action. Continue feeding
        // the held state, so recovery is not treated as a fresh key press.
        if(!pose.busy()&&(a.swing||a.held||a.locked||(keys&(Guard|Shove))))in.grounded=false;
        // Ctrl during a third-person retreat is a change to a walk.
        // Consume the press so releasing S cannot start a delayed slide.
        if(retreating&&in.control&&!in.jump&&!pose.busy())in.grounded=false;
        const auto out=pose.advance(in,dt,floor,(keys&Crouch)!=0,
            [&](auto from,auto to){return sweepStep(from,to);});
        if(!out.owns)return false;
        if(!canLower(a)&&!pose.airborne()){
            travel={};return false;
        }
        if(out.started){
            if(!a.lung)a.breath=fmaxf(0.f,a.breath-out.cost);
            a.block=false;a.parry=0;dashBuild=0;
        }
        if(out.scrape>0){
            // Once per dry slide, never a blade contact or a new bleeding source.
            a.injury[Leg]+=.018f*out.scrape;
            a.slow=fmaxf(a.slow,.32f);
            a.lastScrapedSide=out.leg;
            a.scrapeTime=.5f;
        }
        const V before=a.p;
        a.p={out.position.x,out.position.y,floor};
        travel={out.velocity.x,out.velocity.y,0};
        a.speed=(a.p-before).len()/dt;
        if(a.speed>.05f)a.stride=(a.p-before).unit();
        if(out.landed||(out.started&&a.sliding())){
            burst(a.p,0,out.landed?13:8);sounds|=StepDust;steps|=1;
        }
        return true;
    }
    static bool canLower(const Fighter& f){
        return !f.mounted&&!f.passing&&!f.prone()&&!f.hop&&!f.stun&&!f.broken&&!f.dodge&&!f.knock&&
            !f.root&&!f.legLost&&!f.ankle&&!f.bothLegsLost&&!f.trauma.falling()&&f.hp>0;
    }
    void walk(Fighter& f,V v,float dt,int seat=-1){
        if(f.prone())v=f.crawling()?v.unit()*.79f:V{};
        if(f.root>0||f.stun||f.broken)v={};
        if(!f.mounted&&(f.held||f.block))v=v*.44f;
        if(!f.mounted&&f.slow)v=v*.43f;
        if(f.lung)v=v*(.55f+.004f*f.breath);
        if(f.swing&&!f.mounted&&!f.prone()){
            if(playerView && &f==&a)v=v*(f.swing>.38f?.44f:.57f);
            else{
                const bool pole=(traceMelee||extendedStory)&&f.move==Thrust&&!f.gear.weaponBroken&&
                    (f.school==School::Retiarius||f.school==School::Hoplomachus);
                // Keep the point in front of the target. The wrist already
                // travels through the lunge; a full extra step buries the head.
                const float advance=f.turningCut()?cap((distance()-1.62f)*4.f,0,1.4f):
                    pole?cap((distance()-2.15f)*6.f,0,2.7f):2.7f;
                v=f.face*(f.swing>.38f && f.swing<.53f?advance:0.f);
            }
        }
        if(f.knock)v=f.trauma.contact?f.trauma.impulse*sq(1-f.trauma.low)*(f.trauma.descending()?1.f:0.f):f.face*(-3.3f);
        // The AI issues a .29 s dodge directly. It uses the same motion
        // and retains its own shorter immunity and displacement.
        if(f.dodge&&!f.evade.duration)f.beginEvade(f.dashDir,f.dodge,dt);
        if(f.evade.duration){
            if(f.root||f.stun||f.broken||f.knock||f.legLost||f.prone()||f.mounted)f.stopEvade();
            else v=f.evade.velocity;
        }
        if(f.legLost&&f.hop&&!f.knock){
            float bounce=cap(sinf(f.hop*8.38f));
            v=(v.len()>0?v.unit():f.face*(-1))*(bounce*1.56f);
        }
        v=v*((.55f+.0045f*f.warmth)*(1-.28f*f.trauma.limp-.12f*f.trauma.fatigue-.05f*f.trauma.strain));
        if(ground.count&&ground.skate(seat>=0?seat:(&f==&a?0:f.slot+1),f,v))sounds|=StepDust;
        f.speed=v.len();
        if(f.speed>.05f)f.stride=v.unit();
        const V Was=f.p;
        f.p=f.p+v*dt;
        if(entry.enabled){
            entry.collide(Was.x,Was.y,f.p.x,f.p.y);
            if(dt>0)f.speed=(f.p-Was).len()/dt;
        }
        float old=f.step;
        f.step+=dt*f.speed*3.45f;
        if(int(old*2/Tau)!=int(f.step*2/Tau)){
            burst(f.p,0,f.dodge?20:7);sounds|=StepDust;
            const int walker=voiceBit(f);
            steps|=walker;
            if(int(f.step*2/Tau)&1)rightStep|=walker;
        }
    }
    void update(float dt,int keys){
        int tap=keys&~prev;prev=keys;time+=dt;
        shake=fmaxf(0,shake-dt);cheer=fmaxf(0,cheer-dt);
        for(auto& p:dust)if(p.life>0){
            p.life-=dt;p.v.z-=dt*(p.type?10.f:5.f);p.p=p.p+p.v*dt;
            if(p.p.z<(card.bridge()?DeckZ:0))p.life=0;
        }
        for(int i=0;i<10;i++){
            if(debris[i].step(dt)){
                burst(debris[i].p,0,6);
                if(i%4==3)sounds|=Clash;
            }
        }
        if(phase!=Fight){
            wait+=dt;
            a.flash=fmaxf(0,a.flash-dt);b.flash=fmaxf(0,b.flash-dt);
            a.recoil=fmaxf(0,a.recoil-dt);b.recoil=fmaxf(0,b.recoil-dt);
            if(!a.hp)a.fall=cap(wait*1.38f);
            if(!b.hp)b.fall=cap(wait*1.38f);
            if(wait<.85f)return;
            if(phase==Champion && (tap&ContinueRun)){
                if(series==Series::Story)series=Series::Infinite;
                endless=true;phase=Reward;
            }else if(phase==Reward){
                purse.denied=fmaxf(0,purse.denied-dt);
                if(tap&(One|Two|Three|Four)){
                    purse.selected=(tap&One)?0:(tap&Two)?1:(tap&Three)?2:3;
                    purse.denied=0;
                }
                if(tap&TurnLeft)purse.selected=(purse.selected+3)%4;
                if(tap&TurnRight)purse.selected=(purse.selected+1)%4;
                if((tap&ContinueRun)&&purse.buy(boutId,upgrades)){
                    nextBout();prev=keys;
                }
            }else if((phase==Defeat||phase==Champion) && (tap&Restart)){
                restart();
            }
            return;
        }
        // Preserve raw button edges in prev. Crossing the gate cannot turn
        // a press made inside the passage into a charged strike on release.
        if(entry.holding()){
            tap&=~(Light|Heavy|Shove);
            keys&=~(Light|Heavy|Shove);
            pendingAttack=a.held=0;bufferTime=a.charging=0;
        }
        if(entry.enabled){
            recoverPassage(a.p);recoverPassage(b.p);
            entry.tick(a.p.x,dt);
        }
        if(!entry.holding()){roundTime+=dt;elapsed+=dt;}
        perfect=fmaxf(0,perfect-dt);
        readCooldown=fmaxf(0,readCooldown-dt);
        countered=fmaxf(0,countered-dt);
        opening=fmaxf(0,opening-dt);
        a.decay(dt);b.decay(dt);
        advanceHorse(dt);
        if(card.ranked()){
            handOver=fmaxf(0,handOver-dt);
            exposedFor=a.block||a.dodge||a.swing||a.knock||a.trauma.falling()?0:exposedFor+dt;
            teamStep(dt);
            pickRival((tap&CycleRival)!=0);
            advanceMissile(dt);
        }
        if(field){
            climate.update(dt,a,b);
            if(climate.freshBolt&&climate.struck){
                shake=.36f;impact=.76f;sounds|=Gasp|Hit;
                if(climate.struck&1)contact(a);
                if(climate.struck&2)contact(b);
            }
            climate.freshBolt=false;
        }
        if(a.hp && b.hp){
            mountDelay=fmaxf(0,mountDelay-dt);
            if(horseUnlocked() && !a.posture.busy() && !a.ankle && (tap&Ride) && a.freeToAct()&&!a.legLost&&!mountDelay){
                if(a.mounted){
                    parked=a.p;horseYaw=atan2f(a.face.y,a.face.x);
                    parkedHorse=true;a.p=a.p+a.face.right()*1.34f;
                }else{
                    if((parked-a.p).len()<=3)a.p=parked;
                    parkedHorse=false;
                }
                a.mounted=!a.mounted;mountDelay=.48f;travel={};mount.intent={};
            }
            V line=b.p-a.p;
            float dist=line.len();
            const V facingBefore=b.face;
            if(!b.mounted){readNerve(dt,line.unit()*(-1),dist);turnRival(facingBefore,dt);}
            if(tap&Focus){
                if(playerView){trackEnemy();focused=false;}
                else focused=!focused;
            }
            if(focused)trackEnemy();
            else rotateView(dt*2.5f*(!!(keys&TurnRight)-!!(keys&TurnLeft)),0);
            const bool onFoot=playerView&&!firstView&&!a.mounted;
            if(!playerView||a.mounted)footTurn={};
            else{
                if(firstView)footTurn.basis={};
                footTurn.guide(a,forward(),dt,(freeLook&&!firstView)||focused);
            }
            const int ahead=!!(keys&Forward)-!!(keys&Back);
            const int across=!!(keys&Right)-!!(keys&Left);
            V view=onFoot?footTurn.axes(a.face,forward(),freeLook,ahead||across):
                playerView&&freeLook&&!firstView?a.face:forward();
            V wish=(view*float(ahead)+view.right()*float(across)).unit();
            const bool traveling=stepAction(dt,keys,wish,onFoot&&ahead<0);
            if(traveling){
                keys&=~(Dodge|Guard|Shove|Ride);tap&=~(Dodge|Guard|Shove|Ride);
            }
            const bool facingAttack=a.held||(keys&(Light|Heavy|Guard|Shove));
            if(onFoot&&a.freeToAct()&&!a.root&&!(tap&Dodge)&&!traveling){
                footTurn.steer(a,wish,view,facingAttack||focused,dt);
            }else{
                footTurn.rate=0;
                // Travel uses the newly planted facing, as does the edge sweep.
                if(onFoot&&a.swing)wish=footTurn.duringSwing(a,wish,travel);
                else if(focused)a.face=view;
                else if(a.freeToAct()){
                    if((playerView&&firstView&&!a.mounted)||facingAttack)a.face=view;
                    else if(!onFoot&&wish.len()>0)a.face=wish;
                }
            }
            if(playerView && !a.prone()&&!a.severed){
                a.guardZone=a.lowStrike()||elevation>.34f?Leg:elevation<-.09f?Head:Chest;
            }
            if(a.prone())a.target=Leg;
            if(!traceMelee&&(tap&Aim)&&!a.prone()&&!a.swing)a.target=(a.target+1)%4;
            if(traceMelee&&!a.prone()&&!a.swing&&!a.held)a.target=Chest;
            if(!traceMelee&&b.severed&&b.rightArmLost&&a.target==Arm&&!a.swing)a.target=Leg;
            if(traceMelee&&(tap&PassGrip)&&!(keys&(Light|Heavy|Guard|Dodge|Shove|Ride|Jump|Crouch))&&
               a.beginPass()){
                pendingAttack=0;bufferTime=0;
            }
            if((tap&Guard) && a.freeToAct() && a.canBlock() && !a.held && !a.cool){
                a.parry=.145f;a.cool=.33f;
            }
            if(!(keys&Guard))a.parry=0;
            // Remember a single fresh press during the last part of recovery.
            bufferTime=fmaxf(0,bufferTime-dt);
            if((tap&(Light|Heavy))&&a.armed()&&!a.passing&&!a.held&&a.cool<=.16f){
                pendingAttack=(tap&Light)?Light:Heavy;
                bufferedCut=requestedCut;
                bufferTime=.17f;
            }
            if(!a.armed()||a.passing||!bufferTime||a.stun||a.broken||a.knock||(keys&Guard)||(tap&(Dodge|Shove))){
                pendingAttack=0;
            }
            a.block=(keys&Guard)&&a.freeToAct()&&a.canBlock()&&!a.held;
            if(a.freeToAct()){
                if((tap&Dodge)&& !a.mounted && !a.ankle && !a.locked && !a.legLost && a.breath>=a.supplies.evade() && !a.root){
                    a.beginEvade(wish.len()?wish:view*(-1),.32f,dt);a.breath-=a.supplies.evade();
                    a.block=false;a.held=0;a.charging=0;
                }else if(!a.block && !a.cool){
                    if((tap&Shove)&&a.canBlock())a.start(Bash,0,false);
                    else{
                        if(!a.held && pendingAttack){
                            a.held=pendingAttack;pendingAttack=0;
                            a.cut=a.intactPole()?a.poleLine(a.boundBy(b.p-a.p),bufferedCut):bufferedCut;
                            a.chamber=0;
                        }
                        if(a.held){
                            if(a.intactPole())a.shortenPole(a.boundBy(b.p-a.p),requestedCut);
                            const int action=a.heldMove();
                            if(traceMelee&&!a.prone()){
                                const auto next=action==Thrust?BladeLine::Point:
                                    (a.lowStrike()||((keys&Crouch)&&canLower(a)&&!a.posture.airborne()))?BladeLine::LowLeft:
                                    a.posture.airborne()?BladeLine::High:
                                    requestedCut==BladeLine::Free?a.cut:requestedCut;
                                if(next!=a.cut)a.chamber=0;
                                a.cut=next;a.chamber=cap(a.chamber+dt/.15f);
                                // Anticipation hint for the opponent. The actual region
                                // is supplied later by the evaluated blade and body.
                                if(action==Thrust)a.aimPoint(elevation);
                                else a.pointPitch=0;
                                a.target=action==Thrust?a.pointZone():next==BladeLine::High?Head:
                                    next==BladeLine::LowLeft||next==BladeLine::LowRight?Leg:
                                    next==BladeLine::FromLeft||next==BladeLine::FromRight?Arm:Chest;
                            }
                            a.charging=cap(a.charging+dt*1.4f);
                            if(!(keys&a.held)||a.charging>=1){
                                a.start(action,a.charging,false,a.cut);
                            }
                        }
                    }
                }
            }
            think-=dt;
            if(!b.freeToAct())b.block=false;
            const bool deliberate=scriptedOpponent||b.mounted||rivalReply(dt,dist)||counterStep(dist)||
                nerveDecision(dist)||rivalTurn(dist);
            if(!deliberate&&!liveDuel()&&!card.ranked() && reading() && !opening){
                b.block=true;b.parry=.16f;think=.29f;readCooldown=2.35f;
            }
            if(field&&dist>5&&!card.ranked()){b.block=false;think=.31f;}
            if(!deliberate && think<=0 && b.freeToAct() && card.ranked()){
                orbit=rng.roll()<.5f?1.f:-1.f;
                choose(b,a,dist,think,true);
            }else if(!deliberate && think<=0 && b.freeToAct()){
                orbit=rng.roll()<.5f?1:-1;
                float chance=style()==2?.44f:style()==3?.16f:.28f;
                b.block=b.canBlock() && rng.roll()<chance;
                think=.34f+rng.roll()*.43f;
                if(b.armed()&&dist<2.26f-b.weaponLoss() && !b.block && b.cool<=0){
                    b.target=int(rng.roll()*4);
                    if(a.severed && a.rightArmLost && b.target==Arm)b.target=Chest;
                    int act=b.weapon?Swing:Slash;
                    if(rng.roll()<.48f)act++;
                    if(style()==2 && dist<1.65f && b.canBlock() && rng.roll()<.42f)act=Bash;
                    else if(level>=3 && rng.roll()<.18f)act=Trip;
                    else if(style()==3)act=Thrust;
                    else if(style()==4 && rng.roll()<.6f)act=Smash;
                    if(b.prone()){act=b.weapon?Swing:Slash;b.target=Leg;}
                    b.start(act,.12f+rng.roll()*.78f,true);
                    if(field){
                        b.wind+=.17f-.25f*b.skill;b.swing=b.wind+.38f;
                        b.cool+=.28f-.39f*b.skill;
                    }
                    if(style()==3 || style()==4)b.cool-=.23f;
                    if(veteran)b.cool-=.105f;
                }
            }
            setGuardHeight(dt);
            if(field){
                bool Push=!traveling&&!a.posture.duck&&wish.len()>.1f && !a.block && !a.swing && !a.held && !(keys&Creep) && a.freeToAct();
                dashBuild=cap(dashBuild+dt*(Push?1.27f:-4.f));
                float Clear=playerView?1.f:cap((dist-2.4f)/4.5f);
                float Run=Clear*dashBuild*dashBuild*(3-2*dashBuild);
                float Pace=(keys&Creep)||a.posture.duck>0?1.28f:3.28f+Run*3.16f;
                if(a.mounted){
                    Pace=(keys&Creep)?3.6f:(a.block||a.held||a.swing)?5.6f:Gallop;
                    if(focused)Pace=fminf(Pace,3.9f+Clear*12.37f);
                    ride(wish,Pace,dt);
                }else if(!traveling){
                    Pace*=a.fittings.pace();
                    V Change=wish*Pace-travel;
                    float Accel=(wish.len()<.1f||a.swing||dist<3.8f)?32:16;
                    Accel*=climate.traction();
                    travel=travel+Change.unit()*fminf(Accel*dt,Change.len());
                    if(!a.freeToAct()&&!(playerView&&a.swing))travel={};
                    walk(a,travel*(1-.162f*climate.water-.04f*climate.ice),dt);
                }
                if(b.mounted)rideRival(dt);
                else{
                float Rush=cap((dist-3.8f)/7);
                float Enemy=b.classicPace(dist);
                if(b.prone())Enemy=dist>fmaxf(1.10f,1.42f-b.weaponLoss())?1.f:0.f;
                if(dist>6)Enemy=roundTime<1.15f?1.05f:(style()==3?5.62f:4.39f);
                if(card.ranked())Enemy=pace(b,dist);
                float Flank=orbit*(style()==3?1.05f:.52f)*(1-Rush)+sinf(roundTime*1.37f)*.57f*Rush;
                V Want=recoveringWheel()?V{}:nerveVelocity(rivalTravel(b.face*Enemy+b.face.right()*Flank,dist),dist);
                V Delta=Want-drift;
                drift=drift+Delta.unit()*fminf(Delta.len(),dt*19*climate.traction());
                if(entry.holding())drift={};
                walk(b,drift*(1-.162f*climate.water-.04f*climate.ice),dt);
                }
                engage=cap(engage+dt*(dist<5?2.3f:-.96f));
            }else{
                walk(a,wish*3.55f,dt);
                walk(b,b.face*(card.ranked()?pace(b,dist):(b.classicPace(dist)))+b.face.right()*(orbit*(style()==3?1.05f:.52f)),dt);
            }
            if(b.mounted)separateRiders();
            if(a.mounted){
                rideContact(b);
                if(!b.mounted)clearSaddle(b,true);
                if(card.teams())for(auto& lane:lanes){
                    rideContact(lane.rival);
                    if(lane.challengesRider)clearSaddle(lane.rival,false);
                }
            }else if(!b.mounted){
                V separation=b.p-a.p;
                const float overlap=braceGap(dist,dt)-separation.len();
                if(overlap>0){
                    const V wasA=a.p,wasB=b.p;
                    V correction=separation.unit()*(overlap*.5f);
                    a.p=a.p-correction;b.p=b.p+correction;
                    if(entry.enabled)separateAtGate(wasA,wasB);
                }
            }
            Fighter* pair[]={&a,&b};for(Fighter* f : pair){
                limitArena(*f);
                if(entry.enabled)recoverPassage(f->p);
                dripFrom(*f,dt);
                if(f->lung && int(time*2)!=int((time-dt)*2))sounds|=Gasp;
            }
            if(horsePairContact&&enemyHorseVisible())horsePairContact(*this);
            if(focused)trackEnemy();
            strike(a,b,dt);
            if(b.hp)strike(b,a,dt);
            if(a.mounted && (a.legLost||a.ankle||a.knock)){
                parked=a.p-a.face.right()*1.48f;
                a.mounted=false;parkedHorse=true;travel={};mountDelay=.9f;
            }
        }
        if(b.mounted&&(!b.hp||b.legLost||b.ankle||b.knock))unseat(b,opposing,b.face.right());
        if(!b.hp)pickRival(false);
        if(!a.hp||!b.hp){
            if(a.hp>0)settleVictory();
            phase=a.hp?(finale()?Champion:Reward):Defeat;wait=0;cheer=3;sounds|=Roar;
            missile={};
            if(card.teams())for(auto& lane:lanes){lane.ally.interrupt();lane.rival.interrupt();}
            a.interrupt();b.interrupt();a.speed=b.speed=0;
            a.posture={};b.posture={};resetNerve();
        }
    }
    // A paid visit has already applied its upgrades. Leaving without an
    // order consumes this visit but carries every denarius to the next one.
    bool leaveArmory(){
        if(phase!=Reward||wait<=.85f||purse.paidBout!=boutId)return false;
        if(purse.boughtBout!=boutId){
            purse.selected=3;
            if(!purse.buy(boutId,upgrades))return false;
        }
        nextBout();prev=0;
        return true;
    }
    void runoff(float dt){
        if(trainingPell||trainingRack||(!traceMelee&&!extendedStory))return;
        if(ground.bout!=boutId)ground.reset(boutId);
        if(!ground.count&&!a.touchSerial&&!b.touchSerial&&!card.teams()&&!a.bleed&&!b.bleed)return;
        ground.advance(dt,climate.rain);
        const float deck=card.bridge()?DeckZ:0;
        ground.collect(0,a,deck,dt);ground.collect(b.slot+1,b,deck,dt);
        if(card.teams())for(const auto& lane:lanes){
            ground.collect(lane.rival.slot+1,lane.rival,deck,dt);
            ground.collect(lane.ally.slot+1,lane.ally,deck,dt);
        }
    }
    void tick(float dt,int keys){
        clearAudioEvents();dt=cap(dt,0,.1f);
        // Avoid a tiny final update when the frame is almost a multiple of
        // 1/90 s. At the gate, a displacement below one float ULP would
        // otherwise become the speed used for the next slide or jump.
        constexpr float h=1.f/90;
        while(dt>0){
            const float step=dt<=h?dt:dt<1.25f*h?.5f*dt:h;
            update(step,keys);runoff(step);dt-=step;
        }
    }
};
}
#include "BodyReaction.h"
