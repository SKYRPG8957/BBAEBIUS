#pragma once
#include <math.h>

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
enum Zone { Chest, Arm, Leg, Head, SwordArm, RearLeg, ZoneCount };
constexpr int CrownStage=6;
enum Move { Slash, Thrust, Swing, Smash, Bash, Trip, Net };
enum class Weapon { Sword, Mace, Spear };
inline Weapon enemyWeapon(int stage){
    return stage%3==0?Weapon::Spear:stage%3==2?Weapon::Mace:Weapon::Sword;
}
constexpr float SpearExtension=.82f;
enum Phase { Fight, Reward, Defeat, Champion };
enum Button { Forward=1, Back=2, Left=4, Right=8, Light=16, Heavy=32, Guard=64,
    Dodge=128, Aim=256, One=512, Two=1024, Three=2048, Restart=4096, Shove=8192, Focus=16384, TurnLeft=32768, TurnRight=65536, Sprint=131072 };
enum Sound { StepDust=1, Clash=2, Hit=4, Roar=8, Gasp=16, Whoosh=32, Deflect=64, ShieldLand=128, Equip=256, Rally=512 };
constexpr float Recovery=.38f, LungeTime=.15f, ParryWindow=.14f, RecoilTime=.68f;
struct Rule {int hp,guard;float duration;};
constexpr Rule Rules[7][3]={
#include "Balance.inl"
};
// The shield centre is the seam between the metal rim and the painted face.
struct ShieldPose {
    V centre,normal,top;
};
struct LooseShield {
    V p,velocity,forward={1,0,0};
    float tilt=0,spin=0,tipRate=0,spinRate=0,elapsed=0;
    bool landed=false,resting=false;

    void release(ShieldPose mount,V incoming,V movement,float depth){
        p=mount.centre;
        forward=mount.normal;
        velocity=movement*.55f+incoming*(.65f+depth)+forward*.48f+Up*(.32f*depth);
        tipRate=1.4f+.75f*depth;
        spinRate=dot(incoming,forward.right())*5.f-2.f;
    }
    ShieldPose pose()const{
        V n=forward*cosf(tilt)+Up*sinf(tilt);
        V top=cross(n,forward.right());
        return {p,n,top*cosf(spin)+forward.right()*sinf(spin)};
    }
    float clearance()const{
        // Lower of the rim's two circular edges as it tips onto its back.
        return fmaxf(.4f*cosf(tilt),.39f*cosf(tilt)+.09f*sinf(tilt));
    }
    bool advance(float dt){
        if(resting)return false;
        bool firstContact=false;
        constexpr float step=1.f/180,flat=Tau/4;
        elapsed+=dt;
        while(elapsed>=step && !resting){
            elapsed-=step;
            velocity.z-=9.81f*step;
            p=p+velocity*step;
            tilt=fminf(flat,tilt+tipRate*step);
            spin+=spinRate*step;
            float floorHeight=clearance();
            if(p.z>floorHeight)continue;
            p.z=floorHeight;
            if(!landed){landed=true;firstContact=true;}
            velocity.z=velocity.z<-.8f?-velocity.z*.2f:0;
            float damping=velocity.z>0?.72f:.94f;
            velocity.x*=damping;velocity.y*=damping;spinRate*=damping;
            if(tilt==flat && !velocity.z && velocity.len()<.025f && fabsf(spinRate)<.05f){
                velocity={};spinRate=0;resting=true;
            }
        }
        return firstContact;
    }
};
struct Stance {
    V x,y,z,origin,hip,neck,shieldHand;
    float run,wave,pain,kneel,strike,draw,recoil;
    int action;
    ShieldPose shield;
    V armWound(float side=-1)const{return neck+y*(side*.309f)-z*.229f;}
};
struct Fighter {
    V p,face={1,0,0},dashDir,velocity,knockDir,travel;
    bool running=false;
    LooseShield dropped;
    // Relative mount points published by the most recent evaluated rig.
    // These follow a translating fighter even between two animation samples.
    struct Attachments {
        bool valid=false;
        struct Capsule {
            V a,b;
            float radius=0;
        } region[ZoneCount];
        V anchor[ZoneCount]={};
        V ankle[2]={};
        ShieldPose shield{};
    } sockets;
    float hp=100,maxHp=100,guard=100,breath=100,armor=0,power=1;
    int helm=0,bladeRank=0,cuirass=0,crest=0,rank=0;
    float bleed=0,lung=0,stun=0,broken=0,slow=0,winded=0,locked=0,root=0,knock=0;
    float flash=0,dodge=0,charging=0,swing=0,wind=0,force=0,cool=0,step=0,speed=0,fall=0;
    float injury[ZoneCount]={};
    float warmth=100,hop=0,drip=0;
    float parry=0,rearm=0,recoil=0,drawStart=0;
    bool headLost=false,legLost=false,rightLegLost=false,disarmed=false;
    bool impaired()const{return legLost || rightLegLost;}
    bool canAttack(int action)const{return action==Bash?!severed:!disarmed;}
    int target=Chest,attackZone=Chest,move=Slash,held=0;
    Weapon weapon=Weapon::Sword;
    bool block=false,severed=false;
    bool hasZone(int zone)const{
        return !((zone==Arm && severed) || (zone==Leg && legLost) || (zone==Head && headLost)
            || (zone==SwordArm && disarmed) || (zone==RearLeg && rightLegLost));
    }
    int nextZone(int zone)const{
        do{zone=(zone+1)%ZoneCount;}while(!hasZone(zone));
        return zone;
    }
    Stance stance(float time)const;
    void decay(float dt){
        float* timers[]={&stun,&broken,&slow,&winded,&locked,&root,&knock,&flash,&dodge,&cool,&parry,&rearm,&recoil};
        for(float* t:timers)*t=cap(*t-dt,0,99);
        if(bleed>0){
            hp=fmaxf(0,hp-dt*bleed);
            warmth=fmaxf(0,warmth-dt*bleed*.92f);
        }
        if(impaired()){
            hop=fmaxf(0,hop-dt);
            if(!hop)hp=0;
        }
        if(lung>0){
            breath=cap(breath-dt*lung,0,100);
            if(breath<=0)hp=0;
        }else if(!held && !swing && !dodge)breath=cap(breath+dt*18,0,100);
        if(!block && !broken && !winded)guard=cap(guard+dt*12,0,100);
    }
    bool freeToAct()const{return hp>0 && !stun && !broken && !swing && !dodge && !knock && !recoil;}
    void guardInput(bool down,bool pressed){
        block=down && freeToAct() && !severed && !held;
        if(!block)parry=0;
        else if(pressed && !rearm){
            parry=ParryWindow;
            rearm=.55f;
        }
    }
    bool spearThrust()const{return weapon==Weapon::Spear && move==Thrust;}
    float reach()const{
        float base=move==Bash?1.48f:move==Thrust?2.35f:2.06f;
        return base+force*.24f+(spearThrust()?SpearExtension:0);
    }
    float untilHit()const{return fmaxf(0,swing-Recovery);}
    float windProgress()const{return wind>0?cap(1-untilHit()/wind):0;}
    float lungeLeft(float after=0)const{return cap(untilHit()-after,0,LungeTime)*2.7f;}
    float mobility()const{return .55f+.0045f*warmth;}
    bool covers(V offset)const{
        float angleLimit=spearThrust()?.9f:move==Thrust?.74f:.39f;
        return offset.len()<=reach() && dot(offset.unit(),face)>=angleLimit;
    }
    V projectedLine(V point)const{
        return point-p-face*(lungeLeft()*mobility());
    }
    static bool frontalHit(V facing,V incoming){
        return dot(facing,incoming.unit())<-.25f;
    }
    static float guardCost(int action,float strength,float charge){
        return Rules[action][0].guard*strength*(1+charge*1.8f);
    }
    void start(int action,float charge,bool npc){
        if(hp<=0 || !canAttack(action))return;
        move=action; attackZone=target; force=charge; held=0; charging=0; block=false;parry=0;
        drawStart=npc?0:charge;
        wind=(npc?.53f:.145f)+.11f*charge+(spearThrust()?.12f:0);
        swing=wind+Recovery;cool=swing+(npc?.55f:.06f);
    }
    // Fictional, normalized gameplay depth. Not a medical model.
    float receive(int action,int zone,float strength,float charge,bool frontal=true,V incoming={},float time=0){
        if(dodge>.08f || hp<=0 || !hasZone(zone))return -1;
        bool guarded=frontal && block && !broken && !severed;
        auto rule=Rules[action][guarded?0:broken>0?2:1];
        if(guarded){
            guard=fmaxf(0,guard-guardCost(action,strength,charge));
            if(!guard){broken=1.5f;block=false;parry=0;}
            return 0;
        }
        // Reinforced helmets absorb direct hits, but break a plate at a time.
        bool protectedHead=zone==Head && helm>0;
        if(protectedHead)--helm;
        float depth=cap((.34f+charge*.66f)*strength*(1-armor),.08f,1);
        if(protectedHead)depth*=.45f;
        bool loseShield=zone==Arm && action==Slash && depth>.70f && injury[Arm]+depth>=1.55f;
        if(loseShield){
            ShieldPose release=stance(time).shield;
            if(sockets.valid){release=sockets.shield;release.centre=release.centre+p;}
            dropped.release(release,incoming,velocity,depth);
        }
        float damage=rule.hp*(1+charge*.85f)*strength*(1-armor)*(protectedHead?.55f:zone==Head?1.38f:1);
        hp=fmaxf(0,hp-damage);
        injury[zone]+=depth;
        flash=.19f;
        switch(action){
            case Slash: winded=rule.duration;break;
            case Thrust: locked=rule.duration;break;
            case Swing: stun=rule.duration;break;
            case Smash: winded=rule.duration;break;
            case Bash: knock=rule.duration;knockDir=incoming.len()?incoming:face*(-1);break;
            case Trip: slow=rule.duration;break;
            case Net: root=rule.duration;break;
        }
        if(action==Slash && depth>.70f && zone==Head && injury[Head]>=2.25f){
            headLost=true;hp=0;block=false;swing=0;
        }
        if(action==Slash && depth>.70f && (zone==Leg || zone==RearLeg) && injury[zone]>=1.55f){
            if(zone==Leg)legLost=true;else rightLegLost=true;
            hop=legLost && rightLegLost?0:2.25f;
            if(!hop)hp=0;
            dodge=0;
            bleed=fmaxf(bleed,5.f);
        }
        if(zone==SwordArm && action==Slash && depth>.70f && injury[zone]>=1.55f){
            disarmed=true;held=0;charging=0;drip=0;
            if(move!=Bash)swing=0;
            bleed=fmaxf(bleed,8.f);
        }
        if(loseShield){
            severed=true;bleed=fmaxf(bleed,8);block=false;parry=0;drip=0;
        }else if(action==Slash && depth>.56f)bleed=fminf(11,bleed+.65f);
        if(zone==Chest && action==Thrust && depth>.67f)lung=fmaxf(lung,6+depth*3);
        if(zone==Leg || zone==RearLeg)slow=fmaxf(slow,1+depth*3);
        if(zone==Head && depth>.73f)stun=fmaxf(stun,.48f);
        if(stun || knock || !hp){held=0;charging=0;swing=0;block=false;parry=0;}
        if(severed && move==Bash)swing=0;
        return depth;
    }
};
// Rendering, detachment and the wound emitter share the same animated joints.
inline Stance Fighter::stance(float time)const{
    Stance s;
    s.run=cap(speed*.46f);s.wave=sinf(step)*s.run;s.pain=flash*3.8f;
    s.kneel=headLost?cap(fall*2.7f):0;
    float lean=headLost?cap((fall-.37f)*1.59f)*1.44f:fall*1.5f;
    float bounce=impaired()?cap(sinf(hop*8.38f))*(1-fall):0;
    float air=sinf(time*(lung?10.f:3.4f))*(lung?.039f:.012f);
    s.y=face.right();s.x=face*cosf(lean)+Up*sinf(lean);s.z=Up*cosf(lean)-face*sinf(lean);
    s.origin=p+Up*(.22f*fall+.17f*bounce);
    s.hip=s.origin+s.z*(.91f-.05f*fabsf(s.wave)-.26f*cap(dodge*6)-.47f*s.kneel);
    s.strike=cap(1-untilHit()/LungeTime)*cap(swing/Recovery);
    s.draw=swing?cap(untilHit()/LungeTime)*cap(windProgress()*3+drawStart):charging;
    s.recoil=sinf(cap(recoil/RecoilTime)*Tau*.5f);
    s.action=held?(held==Heavy?Thrust:Slash):move;
    float brace=s.draw*(s.action==Smash?.11f:.055f)+s.recoil*.18f;
    s.neck=s.hip+s.z*(.62f+air)+s.x*(.06f+.16f*s.strike+.1f*!!lung-.14f*s.pain+.18f*!!broken+.16f*(1-warmth*.01f)-brace);
    float raised=block?.29f:0;
    s.shieldHand=s.neck-s.y*.419f+s.x*(.35f+raised+(s.action==Bash?s.strike*.43f:0))
        -s.z*(.399f-raised+.044f*s.wave*s.run);
    V n=(s.x-s.y*(block?.07f:.53f)).unit();
    s.shield={s.shieldHand+n*.15f+s.z*.01f,n,s.z};
    return s;
}
struct WeaponPose { V hand,blade,tip; };
inline WeaponPose weaponPose(const Fighter& f,const Stance& pose){
    V x=pose.x,y=pose.y,z=pose.z;
    int action=pose.action,zone=f.swing?f.attackZone:f.target;
    bool spear=f.weapon==Weapon::Spear,stab=action==Thrust,overhead=action==Smash;
    float guard=f.block?.29f:0,reach=spear?1.03f+SpearExtension:1.03f;
    V shoulder=pose.neck+y*.309f-z*.079f;
    V hand=shoulder+x*(.35f+guard)+y*.11f-z*(.32f-guard+.044f*pose.wave*pose.run);
    V blade=spear?x*.8f+z*.6f:x*.61f+z*.79f;
    if(action!=Bash){
        bool low=zone==Leg || zone==RearLeg;
        V ready=stab?x*.13f-z*.18f:overhead?z*.59f-x*.11f:
            y*.43f-x*.22f+z*(low?-.34f:.18f);
        V aim=stab?x:overhead?z-x*.65f:y+z*(low?-.22f:.46f)-x*.47f;
        // At impact align the wrist with the selected line. The blade keeps
        // sweeping past it during recovery instead of reversing at contact.
        float h=zone==Head?.24f:low?-.58f:-.13f;
        float lateral=zone==Arm?.30f:zone==SwordArm?-.30f:zone==Leg?.16f:zone==RearLeg?-.16f:0;
        float follow=f.swing>0?cap((Recovery-f.swing)/.16f):0;
        float sweep=stab || overhead?0:1.22f*cap(f.untilHit()/.095f)-follow*1.25f;
        float strike=pose.strike;
        V across=x*cosf(sweep)+y*sinf(sweep);
        hand=mix(hand,shoulder+ready,pose.draw);
        hand=mix(hand,shoulder+across*(low?.53f:.67f)+y*(lateral*.62f-.23f)+z*(h-overhead*.25f*follow),strike);
        hand=hand+(y*.35f+z*.42f-x*.32f)*pose.recoil;
        V direction=across+z*((low?-.27f:h*.18f)/reach-(overhead?.56f*follow:0))
            +y*((lateral*.38f-.08f)/reach);
        blade=mix(mix(blade,aim,pose.draw),direction,strike).unit();
    }
    return {hand,blade,hand+blade*reach};
}
inline V zoneCentre(const Fighter& f,int zone,float time){
    const auto& Shape=f.sockets.region[zone];
    if(f.sockets.valid&&Shape.radius>0)return f.p+mix(Shape.a,Shape.b,.5f);
    Stance pose=f.stance(time);
    switch(zone){
        case Head:return pose.neck+pose.z*.18f;
        case Arm:case SwordArm:return pose.armWound(zone==Arm?-1.f:1.f);
        case Leg:case RearLeg:return pose.hip-pose.z*.32f+pose.y*(zone==Leg?-.16f:.16f);
        default:return mix(pose.hip,pose.neck,.6f);
    }
}
inline V closestOnBlade(V p,V a,V b){
    V edge=b-a;
    return a+edge*cap(dot(p-a,edge)/fmaxf(.000001f,dot(edge,edge)));
}
// Return the separation of two finite axes and the nearest blade point.
// Clamping one parameter may change the other, especially at the sword tip.
inline float segmentDistance(V a,V b,V c,V d,V& point){
    V edge=b-a,bone=d-c,w=a-c;
    float ee=dot(edge,edge),bb=dot(bone,bone),eb=dot(edge,bone);
    float ew=dot(edge,w),bw=dot(bone,w),det=ee*bb-eb*eb;
    if(ee<1e-7f){point=a;return (a-closestOnBlade(a,c,d)).len();}
    if(bb<1e-7f){point=closestOnBlade(c,a,b);return (point-c).len();}
    float t=det>1e-7f?cap((eb*bw-bb*ew)/det):0;
    float u=cap((eb*t+bw)/bb);
    t=cap((eb*u-ew)/ee);
    point=a+edge*t;
    return (point-c-bone*u).len();
}
// Sample the final 70 ms at fixed offsets, independent of how far the game
// frame passed contact. Each attack can still produce only one hit.
inline bool bladeContact(const Fighter& f,const Fighter& target,float time,V& point){
    V centre=zoneCentre(target,f.attackZone,time);
    if(f.move==Bash){point=centre;return true;}
    Fighter sample=f;
    V previous{};
    const auto& Region=target.sockets.region[f.attackZone];
    bool Rig=target.sockets.valid&&Region.radius>0;
    V lower=Rig?target.p+Region.a:centre,upper=Rig?target.p+Region.b:centre;
    float best=100;
    for(int i=0;i<=7;i++){
        float ago=(7-i)*.01f;
        sample.p=f.p-f.face*(ago*2.7f*f.mobility());
        sample.swing=Recovery+ago;
        WeaponPose weapon=weaponPose(sample,sample.stance(time-ago));
        V nearPoint;
        float gap=segmentDistance(weapon.hand,weapon.tip,lower,upper,nearPoint);
        if(i){
            V between;
            float sweep=segmentDistance(previous,weapon.tip,lower,upper,between);
            if(sweep<gap){nearPoint=between;gap=sweep;}
        }
        previous=weapon.tip;
        if(gap<best){point=nearPoint;best=gap;}
    }
    // Includes the target capsule, weapon width and a small input tolerance.
    float radius=f.move==Thrust?.53f:f.weapon==Weapon::Mace?.48f:.41f;
    if(Rig)radius=Region.radius+(f.move==Thrust?.33f:f.weapon==Weapon::Mace?.29f:.236f);
    return best<=radius;
}
struct Particle {V p,v;float life=0,size=0;int type=0;};
struct Game {
    Fighter a,b;
    Dice rng,effects{7201};
    int level=1,phase=Fight,prev=0,sounds=0,count=0,upgrades[3]={};
    float approval=0,reactionAge=10;
    void audience(float mood){
        approval=mood;reactionAge=0;
    }
    float time=0,wait=0,think=0,cheer=0,shake=0,impact=0,orbit=1,frame=0;
    float yaw=0,elevation=0;
    bool focused=false,enraged=false;
    int parries=0,hits=0,enemyTurns=0;
    float seconds=0;
    bool boss()const{return level%CrownStage==0;}
    int victories()const{return level-1+(phase==Reward || phase==Champion);}
    void resetRun(){
        level=1;parries=hits=0;seconds=0;
        for(auto& n:upgrades)n=0;
        round();
    }
    V forward()const{return dir(yaw);}
    // Mouse deltas are radians per input sample, not rates per simulation step.
    void rotateView(float horizontal,float vertical){
        if(phase!=Fight||focused)return;
        yaw=fmodf(yaw+horizontal,Tau);
        elevation=cap(elevation+vertical,-.19f,.61f);
    }
    void trackEnemy(){
        V line=b.p-a.p;
        yaw=atan2f(line.y,line.x);
        elevation=0;
    }
    Particle dust[360];
    struct Pulse {V at,axis;bool spark=false;};
    Pulse pulses[8];
    int pulseCount=0;
    void emit(V at,V axis,bool spark=false){
        if(pulseCount<8)pulses[pulseCount++]={at,axis.unit(),spark};
    }
    struct Mark { V position,direction;float size=0,age=0;int side=0; };
    Mark track[144];
    unsigned cursor=0;
    void imprint(V pos,V direction,float size,int side){
        pos.z=.0024f+.00007f*(cursor%11);
        track[cursor++%144]={pos,direction,size,0,side};
    }
    Game(){round();}
    void round(){
        a=Fighter{}; b=Fighter{};
        yaw=elevation=0;focused=false;
        a.p={-1.65f,0,0}; b.p={1.65f,0,0}; a.face={1,0,0};b.face={-1,0,0};
        a.bladeRank=upgrades[0];a.cuirass=upgrades[1];a.crest=upgrades[2];
        a.helm=a.crest>0?1+(a.crest>2):0;
        a.power=1+.19f*upgrades[0];a.armor=cap(.1f*upgrades[1],0,.58f);
        a.maxHp=a.hp=100+upgrades[2]*22.f;
        if(upgrades[1]>6){a.hp+=12.f*(upgrades[1]-6);a.maxHp=a.hp;}
        b.maxHp=b.hp=92+12.f*(level-1);b.power=1+.08f*(level-1);
        b.weapon=enemyWeapon(level);b.armor=cap(.025f*(level-1),0,.3f);
        enraged=false;enemyTurns=0;
        b.rank=1+(level-1)%CrownStage;
        b.helm=boss()?4:b.rank==5?2:b.rank==4?1:0;
        if(boss())b.maxHp=b.hp+=32;
        approval=0;reactionAge=10;
        phase=Fight;wait=0;think=.7f;shake=0;cheer=0;impact=0;
        for(auto& p:dust)p.life=0;
        for(auto& m:track)m.size=0;
        cursor=0;pulseCount=0;
    }
    void burst(V pos,int type,int n){
        for(int i=0;i<n;i++){
            auto& d=dust[(count++)%360];
            float r=effects.roll();
            d={pos,dir(effects.roll()*Tau)*(.2f+2.4f*r)+Up*(.5f+effects.roll()*(type?3.7f:1.7f)),
                .25f+.55f*r,(type?.009f:.016f)*(1+r),type};
        }
    }
    void strike(Fighter& f,Fighter& t,float dt){
        if(f.swing<=0 || !f.hp || !t.hp)return;
        float old=f.swing;
        f.swing=fmaxf(0,f.swing-dt);
        if(old>Recovery && f.swing<=Recovery){
            sounds|=Whoosh;
            V line=t.p-f.p;
            if(!f.covers(line))return;
            V hit;
            if(!bladeContact(f,t,time,hit))return;
            V toward=line.unit();
            bool frontal=Fighter::frontalHit(t.face,line);
            int oldHelm=t.helm;
            float d=t.receive(f.move,f.attackZone,f.power,f.force,frontal,toward,time);
            if(d<0)return;
            if(!t.hasZone(f.target))f.target=t.nextZone(f.target);
            sounds|=d>0?Hit:Clash;
            if(&f==&a && d>0)++hits;
            // Only a shield that survived the impact can turn the weapon aside.
            if(d==0 && t.parry && !t.broken){
                t.parry=0;
                f.swing=0;
                f.recoil=RecoilTime;
                sounds|=Deflect;
                if(&t==&a)++parries;
            }
            if(t.lung>0)sounds|=Gasp;
            bool turned=d==0 && f.recoil>0;
            bool success=turned?&t==&a:&f==&a;
            audience((success?1.f:-1.f)*(turned?1.f:d>0?.78f:.26f));
            shake=.13f+d*.13f;cheer=turned?1.55f:.6f+d;impact=d;
            if(d==0){
                ShieldPose shield=t.sockets.valid?t.sockets.shield:t.stance(time).shield;
                if(t.sockets.valid)shield.centre=shield.centre+t.p;
                V delta=hit-shield.centre;
                V plane=delta-shield.normal*dot(shield.normal,delta);
                hit=shield.centre+shield.normal*.054f+plane.unit()*fminf(plane.len(),.32f);
            }
            if(!d||oldHelm>t.helm||(f.attackZone==Chest&&(t.cuirass||t.rank)))
                emit(hit,Up*.74f-toward*.58f+f.face.right()*.36f,true);
            if(oldHelm>t.helm)sounds|=Clash;
            burst(hit,d>0 && oldHelm==t.helm?1:2,27);burst(t.p,0,18);
        }
    }
    void walk(Fighter& f,V v,float dt){
        if(f.root>0||f.stun||f.broken)v={};
        if(f.held||f.block)v=v*.44f;
        if(f.slow)v=v*.43f;
        if(f.lung)v=v*(.55f+.004f*f.breath);
        // Integrate just the part of this step that overlaps the lunge.
        if(f.swing)v=f.face*((f.lungeLeft()-f.lungeLeft(dt))/dt);
        if(f.knock)v=f.knockDir*3.3f;
        if(f.dodge)v=f.dashDir*5.3f;
        if(f.impaired()){
            float bounce=cap(sinf(f.hop*8.38f));
            v=(v.len()>0?v.unit():f.face*(-1))*(bounce*1.56f);
        }
        if(f.recoil)v={};
        v=v*f.mobility();
        f.velocity=v;
        f.speed=v.len();
        f.p=f.p+v*dt;
        float old=f.step;
        f.step+=dt*f.speed*3.45f;
        if(int(old*2/Tau)!=int(f.step*2/Tau)){
            V trail=f.p;
            if(f.sockets.valid){
                auto& feet=f.sockets.ankle;
                int side=f.legLost?0:f.rightLegLost?1:feet[0].z<feet[1].z?0:1;
                trail=trail+feet[side];trail.z=.012f;
                imprint(trail,f.face,.105f,side?-1:1);
            }
            emit(trail,Up*.61f-v.unit()*.82f);
            burst(trail,0,f.dodge?20:7);sounds|=StepDust;
        }
    }
    void decideAttack(float dist){
        orbit=rng.roll()<.5f?1.f:-1.f;
        if(b.disarmed){
            b.target=Chest;
            think=.31f;
            if(!b.severed && !b.cool && dist<1.8f)b.start(Bash,.55f,true);
            else b.guardInput(dist<2.5f,!b.block);
            return;
        }
        if(b.rank==4 && dist<2.4f && !b.severed && a.held && a.charging>.4f && !b.block){
            b.guardInput(true,true);think=.65f;return;
        }
        if(b.rank==5 && !b.cool && dist<2.43f){
            bool heavy=enemyTurns++%2!=0;
            b.target=heavy?Head:Chest;
            b.start(heavy?Smash:Swing,heavy?.92f:.25f,true);
            b.cool=b.swing+(heavy?.59f:.08f);think=.16f;return;
        }
        if(boss() && !b.cool && dist<3.26f){
            int turn=enemyTurns++%4;
            b.target=turn==1?SwordArm:turn==2?Head:Chest;
            if(!a.hasZone(b.target))b.target=Chest;
            if(turn==1 && dist<2.48f)b.start(Slash,.96f,true);
            else if(turn==3 && dist<1.76f && !b.severed)b.start(Bash,.46f,true);
            else b.start(Thrust,enraged?.95f:.65f,true);
            if(enraged)b.cool=b.swing+.13f;
            think=.18f;
            return;
        }
        bool spear=b.weapon==Weapon::Spear;
        // A shield shove creates space for one thrust. Never chain shoves.
        bool shove=spear && dist<1.78f && !b.severed && !b.cool && b.move!=Bash;
        bool guard=!shove && !b.severed && (!spear || dist<2.35f) && rng.roll()<.28f;
        b.guardInput(guard,!b.block);
        think=.34f+rng.roll()*.43f;
        if(b.block || b.cool || dist>=(spear?3.24f:2.26f))return;
        if(spear){
            b.target=!shove && !a.legLost && rng.roll()<.35f?Leg:Chest;
            b.start(shove?Bash:Thrust,shove?0:.28f+rng.roll()*.54f,true);
            return;
        }
        b.target=int(rng.roll()*(level>3?ZoneCount:4));
        if(!a.hasZone(b.target))b.target=a.nextZone(b.target);
        int act=b.weapon==Weapon::Mace?Swing:Slash;
        if(rng.roll()<.48f)act++;
        if(level>=3 && rng.roll()<.18f)act=Trip;
        b.start(act,.12f+rng.roll()*.78f,true);
    }
    void update(float dt,int keys){
        int tap=keys&~prev;prev=keys;time+=dt;
        reactionAge+=dt;
        shake=fmaxf(0,shake-dt);cheer=fmaxf(0,cheer-dt);
        for(auto& m:track)if(m.size>0){
            m.age+=dt;
            if(m.age>(m.side?8.f:23.f))m.size=0;
        }
        for(auto& p:dust)if(p.life>0){
            p.life-=dt;p.v.z-=dt*(p.type?10.f:5.f);p.p=p.p+p.v*dt;
            if(p.p.z<0){
                if(p.type==1)imprint(p.p,dir(p.p.x*31+p.p.y*55),p.size*1.55f,0);
                p.life=0;
            }
        }
        Fighter* pair[]={&a,&b};
        for(Fighter* f:pair){
            if(f->severed && f->dropped.advance(dt)){
                sounds|=ShieldLand;
                V sand=f->dropped.p;sand.z=.01f;
                emit(sand,Up);
                burst(sand,0,14);
            }
        }
        if(phase!=Fight){
            wait+=dt;
            if(!a.hp)a.fall=cap(wait*1.38f);
            if(!b.hp)b.fall=cap(wait*1.38f);
            if(wait<.85f)return;
            if(phase==Champion && (tap&Restart)){resetRun();return;}
            if((phase==Reward || phase==Champion) && (tap&(One|Two|Three))){
                sounds|=Equip;
                upgrades[(tap&One)?0:(tap&Two)?1:2]++;level++;round();
            }else if(phase==Defeat && (tap&Restart)){
                resetRun();
            }
            return;
        }
        seconds+=dt;
        a.decay(dt);b.decay(dt);
        if(boss() && !enraged && b.hp>0 && b.hp<=b.maxHp*.52f){
            enraged=true;b.guard=100;think=.25f;cheer=1.6f;sounds|=Rally;
        }
        if(a.hp && b.hp){
            V line=b.p-a.p;
            if(!b.swing && !b.recoil)b.face=line.unit()*(-1);
            float dist=line.len();
            if(tap&Focus)focused=!focused;
            if(focused)trackEnemy();
            else rotateView(dt*2.5f*(!!(keys&TurnRight)-!!(keys&TurnLeft)),0);
            V view=forward();
            V wish=(view*float(!!(keys&Forward)-!!(keys&Back))+
                view.right()*float(!!(keys&Right)-!!(keys&Left))).unit();
            if(focused && !a.swing && !a.recoil)a.face=view;
            else if(a.freeToAct()){
                if(a.held || (keys&(Light|Heavy|Guard|Shove)))a.face=view;
                else if(wish.len()>0)a.face=wish;
            }
            if((tap&Aim) || !b.hasZone(a.target))a.target=b.nextZone(a.target);
            a.guardInput(keys&Guard,tap&Guard);
            if(a.freeToAct()){
                if((tap&Dodge)&& !a.locked && !a.impaired() && a.breath>=14 && !a.root){
                    a.dodge=.32f;a.dashDir=wish.len()?wish:view*(-1);a.breath-=14;
                    a.block=false;a.parry=0;a.held=0;a.charging=0;
                }else if(!a.block && !a.cool){
                    if((tap&Shove)&&!a.severed)a.start(Bash,0,false);
                    else{
                        if(!a.held && !a.disarmed)a.held=(tap&Light)?Light:(tap&Heavy);
                        if(a.held){
                            a.charging=cap(a.charging+dt*1.4f);
                            if(!(keys&a.held)||a.charging>=1)a.start((a.held&Light)?Slash:Thrust,a.charging,false);
                        }
                    }
                }
            }
            think-=dt;
            if(!b.freeToAct())b.guardInput(false,false);
            if(think<=0 && b.freeToAct())decideAttack(dist);
            // Keep short steps immediate. A sprint carries weight into a turn
            // or stop, but never stores speed through a guard, root or strike.
            bool canRun=a.freeToAct()&&!a.root&&!a.held&&!a.block&&!a.slow&&!a.lung&&!a.impaired();
            bool accelerate=canRun&&(keys&Sprint)&&wish.len()>.5f;
            V goal=wish*(accelerate?6.4f:3.55f);
            if(canRun&&(accelerate||a.running)){
                V change=goal-a.travel;
                float limit=dt*(accelerate?19.f:34.f);
                if(change.len()>limit){
                    a.travel=a.travel+change.unit()*limit;
                    a.running=true;
                }else{
                    a.travel=goal;
                    a.running=accelerate;
                }
                if(!focused&&a.travel.len()>.23f)a.face=a.travel.unit();
            }else{
                a.travel=canRun?goal:V{};
                a.running=false;
            }
            walk(a,a.running?a.travel:goal,dt);
            float pace=b.disarmed || (boss() && enraged)?(dist>1.45f?2.38f:0):b.weapon==Weapon::Spear?(dist>2.88f?2.12f:dist<2.46f?-1.65f:0)
                :(dist>1.72f?2.12f:dist<1.36f?-1.f:0);
            walk(b,b.face*pace+b.face.right()*(orbit*.52f),dt);
            V separation=b.p-a.p;
            float overlap=1.04f-separation.len();
            if(overlap>0){
                V correction=separation.unit()*(overlap*.5f);
                a.p=a.p-correction;b.p=b.p+correction;
            }
            for(Fighter* f : pair){
                if(f->p.len()>10)f->p=f->p.unit()*10;
                if(f->bleed){
                    f->drip-=dt;
                    if(f->drip<=0){
                        f->drip=.12f;
                        V wound=f->p+Up*.59f+f->face.right()*(f->rightLegLost?.19f:-.19f);
                        if(f->severed || f->disarmed)
                            wound=f->stance(time).armWound(f->disarmed && (!f->severed || int(time*8)%2)?1.f:-1.f);
                        if(f->sockets.valid){
                            int zone=f->disarmed&&(!f->severed||int(time*8)%2)?SwordArm:f->severed?Arm:
                                f->rightLegLost?RearLeg:Leg;
                            wound=f->p+f->sockets.anchor[zone];
                        }
                        auto& drop=dust[(count++)%360];
                        drop={wound,dir(effects.roll()*Tau)*.12f-Up*.18f,.75f,.017f,1};
                    }
                }
                if(f->lung && int(time*2)!=int((time-dt)*2))sounds|=Gasp;
            }
            if(focused)trackEnemy();
            strike(a,b,dt);
            if(b.hp)strike(b,a,dt);
        }
        if(!a.hp||!b.hp){
            // No reappearance of movement once the result has been awarded.
            a.velocity=b.velocity={};a.travel={};a.running=false;
            a.dodge=b.dodge=a.knock=b.knock=0;
            audience(a.hp?1.f:-1.f);
            phase=a.hp?(level==CrownStage?Champion:Reward):Defeat;wait=0;cheer=3;sounds|=Roar;
            a.swing=b.swing=a.speed=b.speed=0;
            a.charging=b.charging=a.parry=b.parry=a.recoil=b.recoil=0;
            a.block=b.block=false;
            a.held=b.held=0;
        }
    }
    void tick(float dt,int keys){
        pulseCount=0;sounds=0;dt=cap(dt,0,.1f);
        while(dt>0){float step=fminf(dt,1.f/90);update(step,keys);dt-=step;}
    }
};
}
