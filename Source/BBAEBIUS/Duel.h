#pragma once
#include <math.h>
#include "../Studio/Prologue/Entry.h"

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
struct Fighter {
    Trauma trauma;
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
    float skill=.2f,collapse=0;
    bool ankle=false,rightFoot=false,grounded=false;
    void loseFoot(bool right){
        if(ankle||legLost||hp<=0)return;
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
    float warmth=100,hop=0,drip=0;
    bool headLost=false,legLost=false,bothLegsLost=false,mounted=false;
    float remainingLegInjury=0;
    float recoil=0,parry=0;
    int lastZone=Chest;
    V push;
    void interrupt(){
        held=0;charging=swing=dodge=0;block=false;
    }
    int target=Chest,move=Slash,weapon=0,held=0;
    bool block=false,severed=false;
    int guardZone=Chest;
    void decay(float dt){
        float* timers[]={&stun,&broken,&slow,&winded,&locked,&root,&knock,&flash,&dodge,&cool,&recoil,&parry};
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
    bool freeToAct()const{return (!prone()||crawling()) && hp>0 && !stun && !broken && !swing && !dodge && !knock;}
    float reach()const{return (prone()?-.34f:0.f)+(mounted?1.03f:0.f)+(move==Bash?1.48f:move==Thrust?2.35f:2.06f)+force*.24f;}
    float progress()const{return swing>0?1-swing/(wind+.38f):0;}
    void start(int action,float charge,bool npc){
        move=action; force=charge; held=0; charging=0; block=false;
        wind=(npc?.53f:.145f)+.11f*charge+.13f*trauma.grip+.1f*trauma.dizzy;
        if(prone()){wind+=.12f;target=Leg;}
        swing=wind+.38f;cool=swing+(npc?.55f:.06f);
    }
    // Fictional, normalized gameplay depth. Not a medical model.
    float receive(int action,int zone,float strength,float charge,bool frontal=true){
        if(dodge>.08f || hp<=0)return -1;
        if(zone==Arm && severed)zone=Chest;
        if(zone==Leg && bothLegsLost)zone=Chest;
        bool guarded=frontal && block && !broken;
        auto rule=Rules[action][guarded?0:broken>0?2:1];
        if(guarded){
            recoil=.18f;
            if(parry>0){parry=0;guard=cap(guard+12,0,100);return 0;}
            guard=fmaxf(0,guard-rule.guard*strength*(1+charge*1.8f)*(1+.42f*trauma.grip));
            if(!guard){broken=1.5f;block=false;}
            return 0;
        }
        float depth=cap((.34f+charge*.66f)*strength*(1-armor),.08f,1);
        float damage=rule.hp*(1+charge*.85f)*strength*(1-armor)*(zone==Head?1.38f:1);
        hp=fmaxf(0,hp-damage);
        if(action==Net){root=rule.duration;return depth;}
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
        if(!ankle && action==Slash && depth>.70f && zone==Leg && legLost && remainingLegInjury>=1.55f){
            bothLegsLost=true;hop=0;bleed=fmaxf(8,bleed);
            trauma.record(InjuryKind::Amputation,Leg);topple(1);
        }else if(!ankle && action==Slash && depth>.70f && zone==Leg && injury[Leg]>=1.55f && !legLost){
            legLost=true;hop=2.25f;dodge=0;trauma.record(InjuryKind::Amputation,Leg);
            bleed=fmaxf(bleed,5.f);
        }
        if(zone==Arm && action==Slash && depth>.70f && injury[Arm]>=1.55f && !severed){
            severed=true;bleed=8;block=false;trauma.record(InjuryKind::Amputation,Arm);
        }else if(action==Slash && depth>.56f)bleed=fminf(11,bleed+.65f);
        if(zone==Chest && action==Thrust && depth>.67f)lung=fmaxf(lung,6+depth*3);
        if(zone==Leg)slow=fmaxf(slow,1+depth*3);
        if(zone==Head && depth>.73f)stun=fmaxf(stun,.48f);
        if(!hp)finish((trauma.evidence&16u)&&load>.87f?Condition::Immediate:Condition::Incapacitated);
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
        p.z=height;
        v=impulse*(slot==3?1.24f:1.82f)-side*(slot==2?.34f:slot==0?.5f:1.3f)+Up*.71f;
        spin=slot==3?6.5f:10.4f;
        floor=slot==3?.066f:slot==2?.156f:.103f;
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
struct Particle {V p,v;float life=0,size=0;int type=0;};
struct Climate {
    Dice random;
    enum Sky{Clear,Storm,Winter};
    int sky=Clear,forced=-1;
    float rain=0,snow=0,water=0,ice=0,next=20,bolt=0,thunder=0;
    V impact;
    int struck=0;
    void season(int level){
        sky=forced>=0?forced:level%5==3?Winter:level%5==2||level%5==0?Storm:Clear;
        rain=sky==Storm?.68f:0; snow=sky==Winter?.62f:0;
        water=rain*.65f;ice=snow*.72f;next=14+random.roll()*12;
        bolt=thunder=0;struck=0;
    }
    void flash(Fighter& a,Fighter& b,V point){
        impact=point;bolt=.37f;thunder=.64f;
        Fighter* f[]={&a,&b};
        for(int i=0;i<2;i++){
            if((f[i]->p-point).len()<1.25f && f[i]->hp>0){
                f[i]->hp=fmaxf(0,f[i]->hp-39);
                f[i]->stun=1.4f;f[i]->flash=.19f;f[i]->interrupt();
                f[i]->lastZone=Chest;struck=i+1;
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
struct Game {
    Climate climate;
    V drift;
    ArenaStory::Entry entry;
    bool requestEntry=false;
    Fighter a,b;
    Dice rng;
    int level=1,phase=Fight,prev=0,sounds=0,count=0,upgrades[3]={};
    float time=0,wait=0,think=0,cheer=0,shake=0,impact=0,orbit=1,frame=0;
    float yaw=0,elevation=0,elapsed=0,perfect=0;
    int hits=0,parries=0;
    bool endless=false,veteran=false;
    int exposed=-1,pendingAttack=0;
    float bufferTime=0;
    float readCooldown=0,countered=0,opening=0;
    bool reading()const{
        return veteran && b.freeToAct() && !b.severed && readCooldown<=0 &&
               b.guard>=15 && exposed==a.target && a.move!=Bash &&
               a.swing>.38f && a.swing<.51f && (a.p-b.p).len()<=a.reach()+.14f;
    }
    int wins()const{return level-1+(phase==Champion||phase==Reward);}
    int style()const{return (level-1)%FinalRound;}
    void restart(){
        level=1;endless=false;elapsed=0;hits=parries=0;
        for(auto& n:upgrades)n=0;
        round();
    }
    bool playerView=false,firstView=false,freeLook=false;
    bool focused=false,field=false;
    V travel;
    float dashBuild=0,engage=0,roundTime=0;
    float distance()const{return (b.p-a.p).len();}
    static constexpr float FieldRadius=120, Gallop=16.27f;
    float radius()const{return field?FieldRadius:10.f;}
    bool horseUnlocked()const{return field&&level>=4;}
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
        int base=&f==&a?0:4;
        auto& rightLeg=debris[base==0?8:9];
        if(f.bothLegsLost&&!rightLeg.active)rightLeg.drop(f,4,impulse);
        bool lost[]={f.severed,f.legLost,f.headLost,f.severed};
        for(int i=0;i<4;++i){
            auto& item=debris[base+i];
            if(lost[i]&&!item.active)item.drop(f,i,impulse);
        }
    }
    Game(){round();}
    void round(){
        entry.reset(requestEntry&&playerView&&field&&level==1&&!endless);
        a=Fighter{}; b=Fighter{};
        yaw=elevation=0;focused=false;
        a.p={-1.65f,0,0}; b.p={1.65f,0,0}; a.face={1,0,0};b.face={-1,0,0};
        travel={};dashBuild=engage=roundTime=mountDelay=0;
        parkedHorse=false;a.mounted=horseUnlocked();
        if(field){
            climate.season(level);drift={};
            constexpr float bearings[]={0,-.97f,.68f,2.08f,-.31f};
            yaw=bearings[style()];
            a.face=dir(yaw);b.face=a.face*(-1);
            a.p=a.face*(-approach(style())*.59f); b.p=a.p+a.face*approach(style());
            if(entry.enabled){
                a.p={ArenaStory::Entry::Start,0,0};
                b.p=a.p+a.face*approach(0);
            }
            parked=a.p;horseYaw=yaw;
        }
        if(field){
            a.skill=.71f;b.skill=opponents[style()].skill;
        }
        a.power=1+.19f*upgrades[0];a.armor=cap(.1f*upgrades[1],0,.58f);
        a.maxHp=a.hp=100+upgrades[2]*22.f;
        if(upgrades[1]>6){a.hp+=12.f*(upgrades[1]-6);a.maxHp=a.hp;}
        b.maxHp=b.hp=92+12.f*(level-1);b.power=1+.08f*(level-1);
        b.weapon=(style()==1||style()==4);
        if(style()==4)b.maxHp=b.hp+=18;
        perfect=readCooldown=countered=opening=bufferTime=0;exposed=-1;pendingAttack=0;
        if(veteran){
            b.maxHp+=20;b.hp=b.maxHp;b.power+=.13f;
            think=.52f;
        }b.armor=cap(.025f*(level-1),0,.3f);
        phase=Fight;wait=0;think=.7f;shake=0;cheer=0;impact=0;
        for(auto& p:dust)p.life=0;
        for(auto& item:debris)item={};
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
        if(victim.hp<=0||victim.ankle||victim.legLost||victim.dodge>.08f)return;
        victim.push=(victim.p-source.p).unit();
        victim.receive(Slash,Leg,source.power,.27f,false);
        victim.loseFoot(right);
        sounds|=Gasp|Hit;shake=.16f;
        burst(victim.p+Up*.12f,1,12);
    }
    void strike(Fighter& f,Fighter& t,float dt){
        if(f.swing<=0||!f.hp||!t.hp)return;
        float old=f.swing;
        f.swing=fmaxf(0,f.swing-dt);
        if(old>.38f && f.swing<=.38f){
            sounds|=Whoosh;
            V line=t.p-f.p;
            if(line.len()>f.reach())return;
            V toward=line.unit();
            if(dot(toward,f.face)<(f.move==Thrust?.74f:.39f))return;
            bool frontal=dot(t.face,toward)<-.25f;
            bool timed=t.parry>0 && t.block && frontal;
            int zone=(f.target==Arm && t.severed)?Chest:f.target;
            bool rightLeg=zone==Leg && t.legLost;
            if(t.dodge>.08f)return;
            t.push=toward;
            t.trauma.transfer(toward,f.face,f.stride*f.speed,t.stride*t.speed,f.force,f.move==Smash||f.move==Swing);
            float d=t.receive(f.move,zone,f.power,f.force,frontal);
            if(field && zone==Leg && f.move==Slash && d>.68f && !t.legLost && !t.ankle &&
                (f.ankle || f.force>.92f))t.loseFoot(dot(t.face.right(),toward)<0);
            if(d<0)return;
            detach(t,toward*((.7f+.7f*f.force)*t.trauma.kick));
            if(d>0 && t.trauma.descending())t.trauma.impulse=t.trauma.impulse*t.trauma.kick;
            if(timed && d==0){
                f.interrupt();f.stun=.84f;f.cool=.9f;
                if(&t==&a){perfect=.78f;parries++;opening=1.4f;}
                else{countered=.88f;think=.08f;b.cool=0;}
            }
            if(d>0 && &f==&a){
                hits++;
                exposed=zone;
                opening=0;
            }
            sounds|=d>0?Hit:Clash;
            if(t.lung>0)sounds|=Gasp;
            shake=.13f+d*.13f;cheer=.6f+d;impact=d;
            V hit=t.p-toward*.19f+Up*(zone==Head?1.74f:zone==Leg?.61f:1.28f);
            if(zone==Arm)hit=hit-t.face.right()*.3f;
            if(zone==Leg)hit=hit+t.face.right()*(rightLeg?.14f:-.14f);
            burst(hit,d>0?1:2,27);burst(t.p,0,18);
        }
    }
    void walk(Fighter& f,V v,float dt){
        if(f.prone())v=f.crawling()?v.unit()*.79f:V{};
        if(f.root>0||f.stun||f.broken)v={};
        if(f.held||f.block)v=v*.44f;
        if(f.slow)v=v*.43f;
        if(f.lung)v=v*(.55f+.004f*f.breath);
        if(f.swing&&!f.mounted&&!f.prone()){
            if(playerView && &f==&a)v=v*(f.swing>.38f?.44f:.57f);
            else v=f.face*(f.swing>.38f && f.swing<.53f?2.7f:0);
        }
        if(f.knock)v=f.trauma.contact?f.trauma.impulse*sq(1-f.trauma.low)*(f.trauma.descending()?1.f:0.f):f.face*(-3.3f);
        if(f.dodge)v=f.dashDir*5.3f;
        if(f.legLost&&f.hop&&!f.knock){
            float bounce=cap(sinf(f.hop*8.38f));
            v=(v.len()>0?v.unit():f.face*(-1))*(bounce*1.56f);
        }
        v=v*((.55f+.0045f*f.warmth)*(1-.28f*f.trauma.limp-.12f*f.trauma.fatigue-.05f*f.trauma.strain));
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
        }
    }
    void update(float dt,int keys){
        int tap=keys&~prev;prev=keys;time+=dt;
        shake=fmaxf(0,shake-dt);cheer=fmaxf(0,cheer-dt);
        for(auto& p:dust)if(p.life>0){
            p.life-=dt;p.v.z-=dt*(p.type?10.f:5.f);p.p=p.p+p.v*dt;
            if(p.p.z<0)p.life=0;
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
                endless=true;phase=Reward;
            }else if(phase==Reward && (tap&(One|Two|Three))){
                upgrades[(tap&One)?0:(tap&Two)?1:2]++;level++;round();
            }else if((phase==Defeat||phase==Champion) && (tap&Restart)){
                restart();
            }
            return;
        }
        if(entry.enabled)entry.tick(a.p.x,dt);
        if(!entry.holding()){roundTime+=dt;elapsed+=dt;}
        perfect=fmaxf(0,perfect-dt);
        readCooldown=fmaxf(0,readCooldown-dt);
        countered=fmaxf(0,countered-dt);
        opening=fmaxf(0,opening-dt);
        a.decay(dt);b.decay(dt);
        if(field){
            climate.update(dt,a,b);
            if(climate.bolt>.35f&&climate.struck){shake=.36f;sounds|=Gasp|Hit;}
        }
        if(a.hp && b.hp){
            mountDelay=fmaxf(0,mountDelay-dt);
            if(horseUnlocked() && !a.ankle && (tap&Ride) && a.freeToAct()&&!a.legLost&&!mountDelay){
                if(a.mounted){
                    parked=a.p;horseYaw=atan2f(a.face.y,a.face.x);
                    parkedHorse=true;a.p=a.p+a.face.right()*1.34f;
                }else{
                    if((parked-a.p).len()<=3)a.p=parked;
                    parkedHorse=false;
                }
                a.mounted=!a.mounted;mountDelay=.48f;travel={};
            }
            V line=b.p-a.p;
            b.face=line.unit()*(-1);
            float dist=line.len();
            if(tap&Focus){
                if(playerView){trackEnemy();focused=false;}
                else focused=!focused;
            }
            if(focused)trackEnemy();
            else rotateView(dt*2.5f*(!!(keys&TurnRight)-!!(keys&TurnLeft)),0);
            V view=playerView&&freeLook?a.face:forward();
            V wish=(view*float(!!(keys&Forward)-!!(keys&Back))+
                view.right()*float(!!(keys&Right)-!!(keys&Left))).unit();
            if(focused)a.face=view;
            else if(a.freeToAct()){
                if(playerView&&firstView&&!a.mounted)a.face=view;
                else if(a.held || (keys&(Light|Heavy|Guard|Shove)))a.face=view;
                else if(wish.len()>0)a.face=wish;
            }
            if(playerView && !a.prone()&&!a.severed){
                a.guardZone=elevation>.34f?Leg:elevation<-.09f?Head:Chest;
            }
            if(a.prone())a.target=Leg;
            if((tap&Aim) && !a.prone() && !a.swing)a.target=(a.target+1)%4;
            if(b.severed && a.target==Arm && !a.swing)a.target=Leg;
            if((tap&Guard) && a.freeToAct() && !a.severed && !a.held && !a.cool){
                a.parry=.145f;a.cool=.33f;
            }
            if(!(keys&Guard))a.parry=0;
            // Remember a single fresh press during the last part of recovery.
            bufferTime=fmaxf(0,bufferTime-dt);
            if((tap&(Light|Heavy))&&!a.held&&a.cool<=.16f){
                pendingAttack=(tap&Light)?Light:Heavy;
                bufferTime=.17f;
            }
            if(!bufferTime||a.stun||a.broken||a.knock||(keys&Guard)||(tap&(Dodge|Shove))){
                pendingAttack=0;
            }
            a.block=(keys&Guard)&&a.freeToAct()&&!a.severed&&!a.held;
            if(a.freeToAct()){
                if((tap&Dodge)&& !a.mounted && !a.ankle && !a.locked && !a.legLost && a.breath>=14 && !a.root){
                    a.dodge=.32f;a.dashDir=wish.len()?wish:view*(-1);a.breath-=14;
                    a.block=false;a.held=0;a.charging=0;
                }else if(!a.block && !a.cool){
                    if((tap&Shove)&&!a.severed)a.start(Bash,0,false);
                    else{
                        if(!a.held && pendingAttack){
                            a.held=pendingAttack;pendingAttack=0;
                        }
                        if(a.held){
                            a.charging=cap(a.charging+dt*1.4f);
                            if(!(keys&a.held)||a.charging>=1)a.start((a.held&Light)?Slash:Thrust,a.charging,false);
                        }
                    }
                }
            }
            think-=dt;
            if(!b.freeToAct())b.block=false;
            if(reading() && !opening){
                b.block=true;b.parry=.16f;think=.29f;readCooldown=2.35f;
            }
            if(field&&dist>5){b.block=false;think=.31f;}
            if(think<=0 && b.freeToAct()){
                orbit=rng.roll()<.5f?1:-1;
                float chance=style()==2?.44f:style()==3?.16f:.28f;
                b.block=!b.severed && rng.roll()<chance;
                think=.34f+rng.roll()*.43f;
                if(dist<2.26f && !b.block && b.cool<=0){
                    b.target=int(rng.roll()*4);
                    if(a.severed && b.target==Arm)b.target=Chest;
                    int act=b.weapon?Swing:Slash;
                    if(rng.roll()<.48f)act++;
                    if(style()==2 && dist<1.65f && !b.severed && rng.roll()<.42f)act=Bash;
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
            if(field){
                bool Push=wish.len()>.1f && !a.block && !a.swing && !a.held && !(keys&Creep) && a.freeToAct();
                dashBuild=cap(dashBuild+dt*(Push?1.27f:-4.f));
                float Clear=playerView?1.f:cap((dist-2.4f)/4.5f);
                float Run=Clear*dashBuild*dashBuild*(3-2*dashBuild);
                float Pace=keys&Creep?1.28f:3.28f+Run*3.16f;
                if(a.mounted){
                    Pace=(keys&Creep)?3.6f:(a.block||a.held||a.swing)?5.6f:Gallop;
                    if(focused)Pace=fminf(Pace,3.9f+Clear*12.37f);
                    if(wish.len()>.1f && !a.swing && !a.held && !focused){
                        float Turn=atan2f(wish.y,wish.x)-horseYaw;
                        horseYaw+=cap(atan2f(sinf(Turn),cosf(Turn)),-dt*3.3f,dt*3.3f);
                        a.face=dir(horseYaw);wish=a.face;
                    }else horseYaw=atan2f(a.face.y,a.face.x);
                }
                V Change=wish*Pace-travel;
                float Accel=(wish.len()<.1f||a.swing||dist<3.8f)?32:16;
                if(a.mounted)Accel=32;
                Accel*=1-.45f*climate.water-.72f*climate.ice;
                travel=travel+Change.unit()*fminf(Accel*dt,Change.len());
                if(!a.freeToAct()&&!a.mounted&&!(playerView&&a.swing))travel={};
                walk(a,travel*(1-.162f*climate.water-.04f*climate.ice),dt);
                float Rush=cap((dist-3.8f)/7);
                float Enemy=dist>1.72f?2.12f:dist<1.36f?-1.f:0;
                if(b.prone())Enemy=dist>1.42f?1.f:0.f;
                if(dist>6)Enemy=roundTime<1.15f?1.05f:(style()==3?5.62f:4.39f);
                float Flank=orbit*(style()==3?1.05f:.52f)*(1-Rush)+sinf(roundTime*1.37f)*.57f*Rush;
                V Want=b.face*Enemy+b.face.right()*Flank;
                V Delta=Want-drift;
                drift=drift+Delta.unit()*fminf(Delta.len(),dt*19*(1-.45f*climate.water-.72f*climate.ice));
                if(entry.holding())drift={};
                walk(b,drift*(1-.162f*climate.water-.04f*climate.ice),dt);
                engage=cap(engage+dt*(dist<5?2.3f:-.96f));
            }else{
                walk(a,wish*3.55f,dt);
                walk(b,b.face*(dist>1.72f?2.12f:dist<1.36f?-1.f:0)+b.face.right()*(orbit*(style()==3?1.05f:.52f)),dt);
            }
            V separation=b.p-a.p;
            float overlap=(a.mounted?1.68f:1.04f)-separation.len();
            if(overlap>0){
                V correction=separation.unit()*(overlap*.5f);
                a.p=a.p-correction;b.p=b.p+correction;
            }
            Fighter* pair[]={&a,&b};for(Fighter* f : pair){
                if(f->p.len()>radius())f->p=f->p.unit()*radius();
                if(f->bleed){
                    f->drip-=dt;
                    if(f->drip<=0){
                        f->drip=.12f;
                        V wound=f->p+f->face*.18f+Up*1.25f;
                        if(f->severed)wound=f->p-f->face.right()*.31f+Up*1.28f;
                        else if(f->legLost||f->lastZone==Leg)wound=f->p-f->face.right()*.14f+Up*.59f;
                        else if(f->lastZone==Head)wound=wound+Up*.42f;
                        auto& drop=dust[(count++)%360];
                        drop={wound,dir(rng.roll()*Tau)*.12f-Up*.18f,.75f,.017f,1};
                    }
                }
                if(f->lung && int(time*2)!=int((time-dt)*2))sounds|=Gasp;
            }
            if(focused)trackEnemy();
            strike(a,b,dt);
            if(b.hp)strike(b,a,dt);
            if(a.mounted && (a.legLost||a.ankle||a.knock)){
                parked=a.p-a.face.right()*1.48f;
                a.mounted=false;parkedHorse=true;travel={};mountDelay=.9f;
            }
        }
        if(!a.hp||!b.hp){
            phase=a.hp?(level==FinalRound&&!endless?Champion:Reward):Defeat;wait=0;cheer=3;sounds|=Roar;
            a.interrupt();b.interrupt();a.speed=b.speed=0;
        }
    }
    void tick(float dt,int keys){
        sounds=0;dt=cap(dt,0,.1f);
        while(dt>0){float step=fminf(dt,1.f/90);update(step,keys);dt-=step;}
    }
};
}
