#pragma once
#include "Duel.h"
#include <cstdint>
#include <cstddef>
#include <vector>

namespace Sand {
// Retargeted BMC1 stream from the field art pack. Position is in hundredths
// of a centimetre, local unit quaternions are signed normalized XYZW.
struct Performance {
    static constexpr int Clips=21,Joints=18,Stride=3+Joints*4;
    struct Range {int start=0,frames=0,hz=0;};
    struct Pose {float translation[3]{};float rotation[Joints][4]{};};
    Range range[Clips]{};
    std::vector<std::int16_t> data;
    bool ready()const{return !data.empty();}
    bool load(const std::uint8_t* raw,std::size_t bytes){
        data.clear();
        if(!raw||bytes<8||bytes>4*1024*1024||raw[0]!='B'||raw[1]!='M'||raw[2]!='C'||raw[3]!='1')return false;
        auto u16=[raw](std::size_t off){return raw[off]+256*raw[off+1];};
        if(u16(4)!=Clips||u16(6)!=Joints)return false;
        std::vector<std::int16_t> keys;
        keys.reserve(bytes/2);
        std::size_t off=8;
        for(auto& clip:range){
            if(off+4>bytes)return false;
            clip={int(keys.size()),u16(off),u16(off+2)};off+=4;
            if(clip.frames<2||(clip.hz!=30&&clip.hz!=60)||off+clip.frames*Stride*2>bytes)return false;
            for(int i=0;i<clip.frames;i++){
                float norm=0;
                for(int j=0;j<Stride;j++){
                    const int word=u16(off);off+=2;
                    const int value=word<32768?word:word-65536;
                    keys.push_back(std::int16_t(value));
                    if(j<3)continue;
                    norm+=sq(value/32767.f);
                    if((j-3)%4==3){
                        if(norm<.98f||norm>1.02f)return false;
                        norm=0;
                    }
                }
            }
        }
        if(off!=bytes)return false;
        data.swap(keys);
        return true;
    }
    float seconds(int id)const{
        return ready()&&id>=0&&id<Clips?float(range[id].frames-1)/range[id].hz:0;
    }
    bool sample(int id,float phase,Pose& out)const{
        if(!ready()||id<0||id>=Clips||!(phase>=0&&phase<=1))return false;
        const auto& clip=range[id];
        const float f=phase*(clip.frames-1);
        const int i=int(f),k=i+1<clip.frames?i+1:i;
        const auto* a=data.data()+clip.start+i*Stride;
        const auto* b=data.data()+clip.start+k*Stride;
        const float t=f-i;
        for(int j=0;j<3;j++)out.translation[j]=.01f*(a[j]+(b[j]-a[j])*t);
        for(int joint=0;joint<Joints;joint++){
            const int start=3+joint*4;
            float cosine=0;
            for(int j=0;j<4;j++)cosine+=float(a[start+j])*b[start+j];
            const float signedT=cosine<0?-t:t;
            float norm=0;
            auto& q=out.rotation[joint];
            for(int j=0;j<4;j++){
                q[j]=a[start+j]*(1-t)+b[start+j]*signedT;
                norm+=sq(q[j]);
            }
            const float inv=1/sqrtf(norm);
            for(float& value:q)value*=inv;
        }
        return true;
    }
};

// Preserve the UE take's footwork during launch and braking. A sustained
// stride uses measured walk/run cadence instead of scaling every take by
// instantaneous speed (which had jog and sprint both close to two cycles/s).
struct FootCadence {
    float previous=0,settled=0;
    static float advance(float phase,float turns,const Fighter& f,bool moving){
        phase+=moving&&dot(f.face,f.stride)<-.2f?-turns:turns;
        return phase-floorf(phase);
    }
    float rate(const Fighter& f,float dt,float span,bool moving){
        const float speed=f.speed;
        const float acceleration=fabsf(speed-previous)/fmaxf(.0001f,dt);
        previous=speed;
        if(!moving){settled=0;return 1/fmaxf(.001f,span);}
        const float steady=1-cap((acceleration-1.6f)/3.f);
        settled+=cap(steady-settled,-12*dt,5*dt);
        const float base=speed<1.6f?1.22f:speed<3.6f?2.9f:5.65f;
        const float launch=cap(speed/base,.65f,1.28f)/fmaxf(.001f,span);
        // BMC1 clips 7 and 9 last 64/60 and 45/60s respectively. The UE
        // jog retains its own lower body while the two captures crossfade.
        const float stride=speed<1.6f?cap(speed/1.28f,.55f,1.22f)*(60.f/64):
            speed<3.6f?(60.f/45)*(.87f+.065f*speed):
            (60.f/45)*(1.10f+.048f*(speed-3.6f)*2);
        const float limp=f.slow||f.trauma.limp>.3f?1-.22f*cap(f.trauma.limp):1;
        return launch+(cap(stride,.48f,2.04f)*limp-launch)*settled;
    }
};

// Snapshot of the authored shield take. Its clock always runs forwards,
// even while the two legs travel backwards through the locomotion cycle.
struct GuardStride {
    int take=-1;
    float at=0,weight=0;
    bool moving=false;
    // Only the first release of this broken board eases the free hand.
    // Performer fades its brace at 6/s once recoil drops to .02 seconds.
    static constexpr float ArmSpan=.18f;
    unsigned brokenBoard=0;
    float remaining=0;
    // Normal shield lowering follows Performer's independent 18/6 brace
    // clock. These fields never keep a take, block or hit window alive.
    unsigned board=0;
    // Third-person backstepping can spend .40s turning even after a tap.
    static constexpr float TurnSpan=.25f;
    float brace=0,lowering=0,runBlend=0;
    static float easeArm(float seconds){
        const float t=cap(1-seconds/ArmSpan);
        return t*t*(3-2*t);
    }
    float freeArm()const{return easeArm(remaining);}
    float carryGain()const{return easeArm(lowering-TurnSpan);}
    void update(const Fighter& f,float dt,float span,int sequence,bool rig,float pain){
        const float elapsed=fmaxf(0,dt);
        if(f.gear.shieldBroken&&f.gear.shieldId&&!f.severed&&f.hp>0&&usesShield(f.school)){
            const bool braced=f.recoil>.02f;
            if(brokenBoard!=f.gear.shieldId){
                const bool held=braced||weight>0;
                *this={}; // Drop the guard take and its weight immediately.
                brokenBoard=f.gear.shieldId;
                if(held)remaining=1.f/6+ArmSpan;
            }
            if(!braced)remaining=fmaxf(0,remaining-elapsed);
            return;
        }
        if(brokenBoard||(board&&board!=f.gear.shieldId))*this={}; // Refit or different actor.
        // GuardRig goes false when the take is gone. The arm solve is
        // still braced for a few ticks, so finish only an existing return.
        const bool available=span>0&&f.canBlock()&&!f.headLost&&!f.prone()&&!f.hop&&
            !f.mounted&&!f.dodge&&!f.swing&&!f.charging&&!f.held&&!f.recoil&&
            !f.stun&&!f.knock&&!f.broken&&!f.trauma.falling()&&pain<=0;
        if(!available||(!rig&&(f.block||weight>0))){*this={};return;}
        if(f.block){
            board=f.gear.shieldId;
            brace+=cap(1-.24f*f.trauma.grip-brace,-18*elapsed,18*elapsed);
            lowering=runBlend=0;
        }else if(brace>0||lowering>0||runBlend>0){
            if(brace>0){
                brace=fmaxf(0,brace-6*elapsed);
                lowering=ArmSpan+TurnSpan;
            }else lowering=fmaxf(0,lowering-elapsed);
            // Only an actual jog can hand off its upper capture gain to
            // the run. Give FMeasuredPose one full ramp (6.5/s) to catch up.
            if(f.slow||f.trauma.limp>.3f||f.speed<=1.6f)runBlend=0;
            else if(f.speed<3.6f)runBlend=lowering>0?1.f/6.5f:0;
            else runBlend=fmaxf(0,runBlend-elapsed);
        }else{*this={};return;}
        weight=cap(weight+elapsed*(f.block?16.f:-10.f));
        if(weight<=0){take=-1;at=0;moving=false;return;}
        moving=f.block&&f.speed>.12f;
        take=sequence;
        at=fmodf(at+elapsed,span);
    }
    // On Portrait24 the spine branches at index 2. Test ancestry so fingers
    // follow the guard while shins, ankles and any toe descendants stay free.
    template<class Parent>
    static bool upper(int joint,Parent parent){
        while(joint>2)joint=parent(joint);
        return joint==2;
    }
};
// One countdown drives the retargeted upper body, attached weapon and C03.
// Inputs are in seconds and world metres. No aim zone or enemy position.
struct AttackMotion {
    enum class Line { None, RightCut, LeftCut, Rise, Down, Point, Low, Shield };
    struct Window {
        float from=0,to=0;
        bool valid()const{return to>from;}
    };
    static constexpr float ContactAt=.38f;
    // Even the last interpolated contact at +122 ms can use a sample
    // 125 ms later. Leave one more millisecond before adjusting the exit.
    static constexpr float ReturnSpan=.132f;
    Line line=Line::None;
    int clip=-1;
    float phase=0,take=0,weight=0,lead=0,follow=0;
    V axis{};
    float draw=0;
    static bool maceOverhead(const Fighter& f){
        if(!f.swing&&!(f.held&&f.charging>0))return false;
        const int motion=f.swing?f.move:((f.held&Light)?Swing:Smash);
        return f.overhandMace(motion,f.cut);
    }
    static bool maceReady(const Fighter& f){
        return f.weapon&&f.school==School::Open&&!f.gear.weaponBroken&&!f.mounted&&!f.prone()&&
               !f.hop&&!f.posture.airborne()&&!f.lowStrike();
    }
    static bool maceCharge(const Fighter& f){
        return !f.swing&&f.held&&f.charging>0&&maceReady(f);
    }
    // Subinterval of the current tick. Do not promote the entire tick to active.
    Window window(float previous,float current)const{
        if(line==Line::None||line==Line::Shield||!(previous>current&&current>=0))return {};
        const float dt=previous-current;
        return {cap((previous-ContactAt-lead)/dt),cap((previous-ContactAt+follow)/dt)};
    }
    // Evaluated only for an actual contact on this swing, never a timed miss.
    static float rebound(float age,float strength,bool blocked){
        const float span=blocked?.175f:.136f;
        if(!(age>0&&age<span))return 0;
        const float t=age/span;
        return cap(strength)*(blocked?1.f:.62f)*(256.f/27)*t*(1-t)*sq(1-t);
    }
    // Constrain the ray at the sword socket, leaving the grip in place.
    // Return false when the wrist already covers the origin. In that case
    // the animator must separate the arms before permitting a weapon sweep.
    static bool clearHand(V origin,V other,float clearance,V& direction){
        const V span=other-origin;
        const float d=span.len();
        if(!(clearance>0&&d>clearance&&direction.len()>.001f))return false;
        const V aim=direction.unit(),toHand=span*(1/d);
        const float sine=clearance/d,cosine=sqrtf(fmaxf(0,1-sq(sine)));
        const float cosineNow=dot(aim,toHand);
        if(cosineNow<=cosine){direction=aim;return true;}
        V tangent=aim-toHand*cosineNow;
        if(tangent.len()<.0001f)tangent=cross(fabsf(toHand.z)<.9f?Up:V{1,0,0},toHand);
        direction=(toHand*cosine+tangent.unit()*sine).unit();
        return true;
    }
    static AttackMotion pose(const Fighter& f,int variant,bool slide=false,float pulse=0){
        AttackMotion m;
        const bool overhead=maceOverhead(f)&&!slide;
        const bool preparing=!f.swing&&f.held&&f.charging>0&&(f.cut!=BladeLine::Free||maceCharge(f))&&!f.prone();
        const int action=preparing?f.heldMove():f.move;
        if(!(f.hp>0&&(preparing||(f.swing>0&&f.wind>0)))||f.throwing!=Throw::None||f.headLost||
           f.dodge||f.trauma.falling()||f.trauma.ending!=Condition::Active||
           f.school==School::Slinger||action==Net)return m;
        // A settled veteran can still strike with the weapon hand. Never
        // use freeToAct here: an active swing itself makes it false.
        if((action==Bash&&!f.canBlock())||(action!=Bash&&!f.armed())||f.passing)return m;
        const bool crawl=f.prone();
        if(crawl&&(!f.crawling()||f.knock||f.stun||f.broken||f.mounted||f.move==Trip))return m;
        const bool pole=f.school==School::Hoplomachus||f.school==School::Retiarius;
        const bool heavy=f.weapon||(preparing?f.charging:f.force)>.65f;
        const bool lowCut=crawl?(action!=Thrust):(slide||action==Trip);
        float anchor=.5f;
        if(action==Bash){m.line=Line::Shield;m.clip=15;}
        else if(lowCut||f.cut==BladeLine::LowLeft){m.line=Line::Low;m.clip=14;anchor=.48f;}
        else if(action==Thrust){m.line=Line::Point;m.clip=13;anchor=.37f;}
        else if(f.cut==BladeLine::RiseRight||f.cut==BladeLine::RiseLeft||f.cut==BladeLine::Lift){
            m.line=Line::Rise;m.clip=f.cut==BladeLine::RiseLeft?11:12;anchor=.49f;
        }
        else if(f.cut==BladeLine::FromRight||f.cut==BladeLine::ChopRight){m.line=Line::RightCut;m.clip=10;}
        else if(f.cut==BladeLine::FromLeft||f.cut==BladeLine::ChopLeft){m.line=Line::LeftCut;m.clip=11;anchor=.515f;}
        else if(f.cut==BladeLine::LowRight){m.line=Line::Rise;m.clip=12;anchor=.49f;}
        else if(f.cut==BladeLine::High||action==Smash||(heavy&&action!=Swing)){m.line=Line::Down;m.clip=13;anchor=.51f;}
        else if(action==Swing){m.line=Line::Rise;m.clip=12;anchor=.49f;}
        else if(variant&1){m.line=Line::RightCut;m.clip=10;}
        else {m.line=Line::LeftCut;m.clip=11;anchor=.515f;}
        const bool thrust=m.line==Line::Point;
        // Lead the selected take into its attack from the held pose. Do not
        // restart at frame zero after charging or change the contact frame.
        const float wind=preparing?(overhead?Fighter::MaceFall:.145f+.11f*f.charging):f.wind;
        const float t=preparing?-wind:ContactAt-f.swing;
        m.lead=fminf(wind*.54f,thrust?.087f:pole?.115f:.101f);
        m.follow=thrust?.072f:heavy||pole?.122f:.097f;
        const bool club=maceReady(f)&&!slide&&(action==Swing||action==Smash);
        const float lift=ease(club&&preparing&&f.cut==BladeLine::Free&&action==Swing?
                              f.charging/.28f:f.chamber);
        const float fromReady=lift*ease(-t/wind);
        m.phase=clockAt(t,wind,anchor)+.15f*fromReady;
        m.take=clockAt(t,wind,thrust||m.line==Line::Shield?2.f/11:.5f);
        const float onset=ease((t+wind)/fminf(pole?.20f:.14f,wind*.70f));
        const float fade=(onset+(1-onset)*lift*.85f)*(preparing?1.f:ease(f.swing/.17f));
        const float tired=cap(.70f*f.exhaustion()+.30f*f.trauma.fatigue);
        m.weight=(thrust?.22f:m.line==Line::Shield?.31f:.66f)*fade*(1-.21f*tired);
        const V look={f.face.x,f.face.y,0};
        const V forward=look.len()>.001f?look.unit():V{1,0,0};
        const V side=forward.right();
        // Use a bounded angular speed at contact, independent of wind-up.
        // Recoil turns against travel, with a shorter lever for a polearm.
        const float kick=cap(pulse)*(pole?.084f:.145f);
        // A held sweep has one set angle for every blunt head. A faster or
        // heavier fitting changes the time to contact, not the entry angle.
        // Join the authored arc before any part of the live contact window.
        const float arcTime=club&&t<-m.lead&&!overhead?
            t+(-.205f-t)*ease((-m.lead-t)/fmaxf(.001f,wind-m.lead)):t;
        const float arc=1.22f*tanhf(arcTime*(pole?6.4f:heavy?7.f:8.4f))-kick;
        float yaw=0,pitch=0;
        switch(m.line){
            case Line::RightCut: yaw=-arc;pitch=.12f*arc;break;
            case Line::LeftCut: yaw=arc;pitch=.055f*arc;break;
            case Line::Rise: yaw=-.71f*arc;pitch=.78f*arc-(f.cut==BladeLine::LowRight?.32f:.045f);break;
            case Line::Down: pitch=(f.cut==BladeLine::High?.17f:.055f)-arc;break;
            case Line::Point: pitch=.13f*arc*arc+kick-f.pointPitch;break;
            case Line::Low: yaw=arc;pitch=f.cut==BladeLine::LowLeft?-.56f:slide?-.39f:-.68f;break;
            case Line::Shield: yaw=.61f;pitch=.65f;break;
            default:break;
        }
        // Drive the same basis through the arm cue, grip and measured edge.
        // At contact the tip crosses the opponent's centre line while travelling
        // down the full diagonal, not a horizontal slice with a tilted icon.
        if(!lowCut&&!thrust&&action!=Bash){
            if(f.cut==BladeLine::ChopLeft||f.cut==BladeLine::ChopRight){
                yaw=(f.cut==BladeLine::ChopLeft?.82f:-.82f)*arc;pitch=.052f-.76f*arc;
            }else if(f.cut==BladeLine::RiseLeft||f.cut==BladeLine::RiseRight){
                yaw=(f.cut==BladeLine::RiseLeft?.8f:-.8f)*arc;pitch=-.18f+.76f*arc;
            }else if(f.cut==BladeLine::Lift){yaw=0;pitch=-.23f+arc*.92f;}
        }
        if(crawl&&m.line!=Line::Shield){
            // Sweep across the sand from a low socket. The measured wrist
            // supplies thrust travel. Do not aim down at a selected leg.
            if(!thrust)yaw=.76f*arc;
            pitch=thrust?.035f*arc*arc+.3f*kick:.045f*arc;
            m.weight*=.55f;
        }
        const float idleYaw=pole?.3805f:f.leftGrip?-.3912f:.3912f,idlePitch=crawl?.055f:club?.253f:(pole?.4192f:-.4975f);
        yaw=idleYaw+(yaw-idleYaw)*fade;
        pitch=idlePitch+(pitch-idlePitch)*fade;
        // Wind the haft over the right shoulder. Taper back into the
        // measured strike BEFORE its first live socket sample. Use pitch,
        // not a chord between unit vectors, to pass over the shoulder.
        if(overhead&&t<-.138f){
            const float seconds=preparing?f.charging/1.4f:f.maceHeld+fmaxf(0.f,t+wind);
            const float set=ease(seconds/Fighter::MaceLift);
            const float before=ease((-t-.138f)/(Fighter::MaceFall-.138f));
            m.draw=set*before;
            yaw+=((.3912f-.43f*set)*(f.leftGrip?-1.f:1.f)-yaw)*before;
            pitch+=(.253f+2.30f*set-pitch)*before;
        }
        m.axis=(forward*cosf(yaw)+side*sinf(yaw))*cosf(pitch)+Up*sinf(pitch);
        if(m.draw>0)m.axis=(m.axis+side*((f.leftGrip?-.135f:.135f)*m.draw)).unit();
        // The first pose of the return is the last evaluated exit. Finish
        // turning the wrist before the second edge enters its live window.
        if(f.riposte&&!f.weapon&&t<-m.lead&&f.returnRay.len()>.99f){
            const V exit=forward*f.returnRay.x+side*f.returnRay.y+Up*f.returnRay.z;
            const float turn=ease((t+wind)/fmaxf(.001f,wind-m.lead));
            m.axis=(exit*(1-turn)+m.axis*turn).unit();
        }
        // Work on the outgoing pose only, after the authored blade arc.
        // A held direction has no running swing and owns its own clock.
        if(!crawl&&!f.mounted&&!f.hop&&f.swing>0&&f.swing<ReturnSpan){
            const float u=f.swing/ReturnSpan;
            const float curve=sq(u*(1-u));
            // A tired arm trails the shoulder. Both clips rejoin their
            // original time and slope at either end of the return.
            const float play=t+ReturnSpan*curve*(.5f-3*tired);
            m.phase=clockAt(play,f.wind,anchor);
            m.take=clockAt(play,f.wind,thrust||m.line==Line::Shield?2.f/11:.5f);
            if(fade>0)m.weight+=m.weight*(5*u*curve*(.72f-u))/fade;
        }
        return m;
    }
private:
    static float ease(float u){u=cap(u);return u*u*(3-2*u);}
    // Cubic segments have matching slopes at contact and ease at both ends.
    static float clockAt(float t,float wind,float key){
        const float rate=fminf(1.87f,2.25f*fminf(key/wind,(1-key)/ContactAt));
        if(t<0){
            const float u=cap(1+t/wind);
            return cap(key*ease(u)-wind*rate*u*u*(1-u));
        }
        const float u=cap(t/ContactAt);
        return cap(key+(1-key)*ease(u)+ContactAt*rate*u*sq(1-u));
    }
};

// A guard may stop the fist itself when a cut is crowded at the rim.
// The game thread supplies the same nine strips used by StrikePath, in
// component-space centimetres. A pose worker never queries a foreign actor.
struct WristStop {
    V outward{};
    Segment boards[9]{};
    V correction(V grip)const{
        if(!(outward.x<-.25f&&fabsf(dot(outward,outward)-1)<.01f&&grip.x>15))return {};
        float push=0;
        for(const Segment& strip:boards){
            if(!(strip.radius>0))continue;
            const V span=strip.b-strip.a;
            const V delta=grip-strip.at(cap(dot(grip-strip.a,span)/fmaxf(.001f,dot(span,span))));
            const float depth=dot(outward,delta);
            const V across=delta-outward*depth;
            // Allow the knuckles and cuff to pass beside or over a finite
            // rim. Reserve a finger's width for movement between two poses.
            const float r=strip.radius+9.f;
            const float margin=sq(r)-dot(across,across);
            if(margin<=0)continue;
            push=fmaxf(push,(sqrtf(margin)-depth)*cap(margin/(r*3.f)));
        }
        // Do not pull the fist through its own sternum in a body check.
        return outward*fminf(push,fminf(42.f,(grip.x-15.f)/-outward.x));
    }
};

// The captured lunge reaches extension before the pole's damage window.
// Guide the actual grip from a chambered, bent elbow through that window,
// then release it to the captured recovery. Coordinates are rig centimetres.
// This uses only the attacker's clock and posture, never the target.
struct SpearReach {
    V wrist{};
    float weight=0;
    // Torso only, in radians. Positive turn draws the right shoulder back,
    // positive lean carries the chest forward. The wrist goal stays put.
    float turn=0,lean=0;
    // The same two-bone solve also lifts or drops the sword hand. Fade out
    // at level aim so the unmodified lunge keeps its authored wrist travel.
    static SpearReach sword(const Fighter& f,float kick){
        if(!f.swing||f.wind<=0||f.move!=Thrust||f.mounted||f.prone()||f.weapon||
           f.gear.weaponBroken||f.leftGrip||f.intactPole()||!f.armed()||!f.pointPitch)return {};
        const auto ease=[](float x){x=cap(x);return x*x*(3-2*x);};
        const float t=AttackMotion::ContactAt-f.swing;
        const float dip=sinf(f.pointPitch);
        // Chamber beside the ribs. Reaching full extension before the
        // sweep starts creates an initial overlap instead of a contact.
        const float lead=fminf(.087f,f.wind*.54f);
        const float draw=ease((t+f.wind)/fmaxf(.01f,f.wind-lead));
        const float weight=ease(4*fabsf(dip))*draw*(1-ease((t-.059f)/.19f))*
            (1-cap(f.posture.pose.duck+f.posture.pose.slide));
        const float drive=ease((t+lead)/(lead+.043f));
        const V rear{4,29,114-12*dip};
        const V out{68.f-9.f*sq(dip)-8*cap(kick),16.f,126.f-34.f*dip};
        return {mix(rear,out,drive),weight};
    }
    static SpearReach read(const Fighter& f,AttackMotion::Line line,float kick){
        if(!f.armed()||f.hp<=0||f.headLost||
           f.gear.weaponBroken||f.weapon||f.mounted||f.prone()||f.hop||f.dodge||
           f.stun||f.knock||f.trauma.falling()||f.throwing!=Throw::None||
           (f.school!=School::Hoplomachus&&f.school!=School::Retiarius))return {};
        const auto& stance=f.posture.pose;
        const float upright=1-cap(stance.duck+stance.slide+stance.jump+stance.land);
        const auto ease=[](float x){x=cap(x);return x*x*(3-2*x);};
        if(!upright)return {};
        // A full-size point already overlaps a chest at 1.89 m if the
        // palm starts in front of the hip. Draw the actual arm back before
        // the live window. Never authorize damage from an initial overlap.
        const V rear{-34.f,36.f,116.f};
        if(line!=AttackMotion::Line::Point){
            // The sword clip throws the fist forward almost to the target.
            // Keep a bent elbow on a pole sweep, so the middle of the shaft
            // arrives first. Apply the same rig cue to the sweep and the mesh.
            if(f.leftGrip||(!f.held&&(f.move!=Slash||!(f.swing>0&&f.wind>0))))return {};
            const bool right=line==AttackMotion::Line::RightCut&&f.cut==BladeLine::FromRight;
            const bool left=line==AttackMotion::Line::LeftCut&&f.cut==BladeLine::FromLeft;
            if(!right&&!left)return {};
            // Closing during a hold changes the intended line, not the
            // palm position. Grip pressure carries across the new chamber.
            const float ready=f.chamber>0?ease((f.held?f.charging:f.force)/.21f):0;
            if(f.held)return {rear,upright*ready};
            const float t=AttackMotion::ContactAt-f.swing;
            const float lead=fminf(.132f,f.wind);
            const float enter=ease((t+lead)/(.70f*lead));
            const float carry=ready*(1-enter),weight=enter+carry;
            if(weight<=0)return {};
            const float across=ease((t+.091f)/.186f),push=4*across*(1-across);
            const float y=21.f+(right?1.f:-1.f)*(26.f-52.f*across);
            const V sweep{32.f+12.f*push-6.f*cap(kick),y,108.f+4.f*push};
            const float back=carry/weight;
            return {mix(sweep,rear,back)+V{0,36*back*(1-back),0},
                    weight*upright*(1-ease((t-.044f)/.156f))};
        }
        if(!f.held&&!(f.swing>0&&f.wind>0&&f.move==Thrust))return {};
        const float t=f.held?-1.f:AttackMotion::ContactAt-f.swing;
        const float release=f.held?0:ease((t+f.wind)/fminf(.132f,.50f*f.wind));
        const float hold=release+(1-release)*ease(f.chamber);
        const float lead=fminf(.091f,.54f*f.wind);
        const float drive=ease((t+lead)/(lead+.058f));
        const float withdraw=ease((t-.058f)/.190f);
        const float fatigue=cap(.56f*f.exhaustion()+.44f*f.trauma.grip);
        const float dip=sinf(f.pointPitch);
        const V out{69-9*fatigue-6*sq(dip),16,124-4*fatigue-30*dip};
        const V grip=mix(mix(rear,out,drive),V{25,32,107},withdraw)-V{8,0,3}*cap(kick);
        SpearReach pose{grip,upright*hold*(1-ease((t-.128f)/.151f))};
        // Lead with the shoulder. Coil behind the hand and unwind just before
        // the wrist drives. The captured lunge already turns the shoulder in,
        // so return to it at extension. Turning past it folds the elbow.
        const float unwind=ease((t+lead+.035f)/(lead+.075f));
        const float settle=1-ease((t-.066f)/.205f);
        const float effort=upright*hold*settle*(1-.45f*fatigue);
        pose.turn=effort*.44f*(1-unwind)*(1-.35f*cap(kick));
        pose.lean=effort*(.02f*unwind-.06f*(1-unwind));
        return pose;
    }
};

struct PerformanceCue {
    int clip=-1;
    float phase=0,weight=0;
    bool loop=false;
    float running=0,mass=0,weak=0;
    bool shield=false;
    GuardStride guard{};
    AttackMotion::Line attack=AttackMotion::Line::None;
    float glance=0,kick=0;
    bool lostShieldArm=false,crawlStrike=false;
    float poseScale=1;
    // A component-space direction is safe to copy to an animation proxy.
    V maceAxis{};
    float maceDraw=0;
    WristStop stop{};
    SpearReach spear{};
    bool recovery()const{return clip>=0&&clip<6;}
    bool move()const{return clip>=6&&clip<10;}
    bool gesture()const{return clip>=16;}
    float freeHands(float captured)const{return gesture()?1.f-cap(captured):1.f;}
    // Apply the second take only above the pelvis. Leg timing, support and
    // sole deformation remain on the very same phase as the UE jog.
    bool upperBlend()const{return clip==7&&running>0;}
    float armCapture(int joint)const{
        if(joint==5||joint==12)return 1;
        const bool left=joint>=12;
        const bool hand=joint==8||joint==15;
        const float burden=left?(shield?.9f:0):mass;
        return (hand?.64f:.94f)-.18f*burden-(left?0:.15f*weak);
    }
    static bool upperJoint(int id){return (id>=2&&id<=8)||(id>=12&&id<=15);}
    float influence(int id,float alpha)const{
        const bool arm=(id>=5&&id<=8)||(id>=12&&id<=15);
        if(move()){
            if(!upperJoint(id))return alpha;
            // The UE jog supplies the legs. Its smaller capture weight must
            // not also erase the rolling shoulders and opposing arm swing.
            if(upperBlend()||(clip==9&&shield&&guard.runBlend>0))
                alpha=fmaxf(alpha,fminf(.78f,alpha*2.35f));
            return arm?alpha*armCapture(id):alpha;
        }
        if(attack!=AttackMotion::Line::None){
            // Recover this take's visual proportion without passing the
            // same residual blend to an unrelated first stride.
            if(poseScale>1)alpha=cap(fminf(alpha,weight)*poseScale);
            // Keep the pelvis, support, gaze and opposite arm in the low pose.
            if(crawlStrike&&(id<5||id>8))return 0;
            // Leave the gaze with BodyReaction and the wrist with the base
            // weapon take. A look at a wound never steers either hand.
            if(id==3||id==4)return alpha*(id==4?.34f:.53f)*(1-glance);
            if(id>=12&&id<=15){
                if(lostShieldArm)return 0;
                return alpha*(shield?.28f:.71f)*(id==15?.40f:1.f);
            }
            if(id>=5&&id<=8){
                const bool lunge=attack==AttackMotion::Line::Point;
                const float strength=id==8?(lunge?.23f:.57f):lunge?.42f:1.f;
                return alpha*strength*(1-.43f*weak)*(1-(id==8?0:.15f)*kick);
            }
        }
        if(!upperJoint(id)&&!recovery())alpha*=gesture()?.16f:.23f;
        return alpha;
    }
    // Only the carried weapon and shield trail the sampled shoulders.
    // Strikes, parries and get-ups read their authored pose immediately.
    float follow(int joint,float dt)const{
        if(!move())return 1;
        // A run sample enters at 31%. Ease the remaining gap above the
        // pelvis so the shoulder cannot pull the palm ahead of the wrist.
        const float catchUp=clip==9&&shield?fminf(.045f,.5f*guard.runBlend):0;
        if(catchUp>0&&(joint==2||joint==5||joint==12))
            return 1-expf(-fmaxf(0,dt)/catchUp);
        if(!((joint>=6&&joint<=8)||(joint>=13&&joint<=15)))return 1;
        const bool left=joint>=13;
        const int link=joint-(left?13:6);
        const float inertia=left?(shield?.9f:.08f):mass+.28f*weak;
        const float seconds=.009f+link*.009f+inertia*(.008f+.011f*link)+catchUp;
        return 1-expf(-fmaxf(0,dt)/seconds);
    }
    // Offsets in centimetres from the relaxed ready stance. Use the
    // captured weight shift, never a second free-running animation clock.
    V carry(bool left,float alpha,float forward,float side,float height)const{
        if(!move()||alpha<=0)return {};
        const float t=cap(alpha*2.8f)*(shield?guard.carryGain():1.f);
        const float x=cap(forward,-12,12),y=cap(side,-6,6);
        const float z=cap(height-(clip==6||clip==8?75.f:84.5f),-6,6);
        if(left){
            if(!shield)return V{-.22f*x-8,.6f*y-5,.54f*z-13}*(t*guard.freeArm());
            return V{.22f*x-4*running,.45f*y-2*running,.65f*z-6*running}*t;
        }
        return V{.30f*x-6*running+3*mass,.54f*y+3*running,
            .68f*z+4*running-11*weak}*t;
    }
    static PerformanceCue actor(const Fighter& f,int variant,bool moving,float cycle,
                                bool slide=false,float pulse=0){
        if(!f.hp||f.mounted||f.dodge||f.headLost||f.hop)return {};
        const auto& damage=f.trauma;
        if(damage.falling()&&damage.contact>0){
            // Clips 0..5 begin at ground contact. Blend toward the first
            // position during descent and play forward on a successful recovery.
            const int id=damage.orientation==2?4+variant%2:damage.orientation==3?2:
                damage.orientation==4?3:damage.orientation;
            const float land=cap(damage.fallTime/damage.contact);
            const float rise=cap((damage.fallTime-damage.contact-damage.settle)/fmaxf(.01f,damage.rise));
            const float blend=land*land*(3-2*land);
            const float leave=f.prone()?1-rise:1-sq(sq(rise));
            return {id,f.prone()?0:rise,blend*leave*.96f};
        }
        if((f.swing>0||(f.held&&f.charging>0&&(f.cut!=BladeLine::Free||AttackMotion::maceCharge(f))))&&f.throwing==Throw::None){
            const auto swing=AttackMotion::pose(f,variant,slide,pulse);
            if(swing.clip<0||(f.prone()&&swing.line==AttackMotion::Line::Shield))return {};
            PerformanceCue cue{swing.clip,swing.phase,swing.weight};
            cue.crawlStrike=f.prone();
            if(!cue.crawlStrike&&f.swing>0&&f.swing<AttackMotion::ReturnSpan){
                // FMeasuredPose blends the previous rotation into a new
                // clip above .02. Release that history by the last 30 Hz
                // sample, while influence() still eases the hand to rest.
                constexpr float last=.034f;
                const float u=cap((f.swing-last)/(AttackMotion::ReturnSpan-last));
                const float retain=.20f+.80f*u*u*(3-2*u);
                cue.weight*=retain;
                cue.poseScale=1/retain;
            }
            cue.attack=swing.line;cue.kick=cap(pulse);
            if(!slide)cue.spear=swing.line==AttackMotion::Line::Point&&!f.intactPole()?
                SpearReach::sword(f,pulse):SpearReach::read(f,swing.line,pulse);
            if(AttackMotion::maceReady(f)&&!slide&&swing.line!=AttackMotion::Line::Shield){
                cue.maceDraw=swing.draw;
                const V facing=V{f.face.x,f.face.y,0}.unit();
                cue.maceAxis={dot(swing.axis,facing),dot(swing.axis,facing.right()),swing.axis.z};
            }
            cue.weak=cap(.69f*(f.leftGrip?f.injury[Arm]:f.rightArmInjury)+.31f*f.trauma.grip);
            if(f.leftGrip&&(cue.clip==10||cue.clip==11))cue.clip=21-cue.clip;
            cue.lostShieldArm=f.severed;
            // Breakage frees the arm. Only limb loss suppresses its capture.
            cue.shield=f.hasShield();
            if(f.lastZone!=Head)
                cue.glance=cap((f.hitAge-.09f)/.19f)*cap((.84f-f.hitAge)/.37f)*(1-cap(f.swing*4));
            return cue;
        }
        if(f.prone()||!moving||f.held||f.stun||f.knock)return {};
        const bool limp=f.slow||f.trauma.limp>.3f;
        const int id=limp?(f.trauma.limp>.57f?8:6):f.speed>=3.6f?9:7;
        const float jog=cap((f.speed-1.6f)/2.f);
        PerformanceCue cue{id,cycle,limp?.82f:f.speed<1.6f?.84f:f.speed>=3.6f?.78f:.33f,true};
        cue.running=jog*jog*(3-2*jog);
        cue.mass=f.school==School::Hoplomachus||f.school==School::Retiarius?.94f:f.weapon?.76f:.30f;
        cue.weak=cap(.69f*(f.leftGrip?f.injury[Arm]:f.rightArmInjury)+.31f*f.trauma.grip);
        cue.shield=f.hasShield();
        return cue;
    }
    static PerformanceCue spectator(int index,float beat,float cheer,float jeer){
        const int id=cheer>.19f?16+(index%2)*2:jeer>.2f?19+(index%2):17;
        return {id,beat,.36f+.51f*cap(fmaxf(cheer,jeer)),true};
    }
};
} // namespace Sand
