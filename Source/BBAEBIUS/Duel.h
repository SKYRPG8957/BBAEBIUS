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
enum Zone { Chest, Arm, Leg, Head };
enum Move { Slash, Thrust, Swing, Smash, Bash, Trip, Net };
enum class Weapon { Sword, Mace, Spear };
inline Weapon enemyWeapon(int stage){
    return stage%3==0?Weapon::Spear:stage%3==2?Weapon::Mace:Weapon::Sword;
}
constexpr float SpearExtension=.82f;
enum Phase { Fight, Reward, Defeat };
enum Button { Forward=1, Back=2, Left=4, Right=8, Light=16, Heavy=32, Guard=64,
    Dodge=128, Aim=256, One=512, Two=1024, Three=2048, Restart=4096, Shove=8192, Focus=16384, TurnLeft=32768, TurnRight=65536 };
enum Sound { StepDust=1, Clash=2, Hit=4, Roar=8, Gasp=16, Whoosh=32, Deflect=64, ShieldLand=128 };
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
    V armWound()const{return neck-y*.309f-z*.229f;}
};
struct Fighter {
    V p,face={1,0,0},dashDir,velocity,knockDir;
    LooseShield dropped;
    float hp=100,maxHp=100,guard=100,breath=100,armor=0,power=1;
    float bleed=0,lung=0,stun=0,broken=0,slow=0,winded=0,locked=0,root=0,knock=0;
    float flash=0,dodge=0,charging=0,swing=0,wind=0,force=0,cool=0,step=0,speed=0,fall=0;
    float injury[4]={};
    float warmth=100,hop=0,drip=0;
    float parry=0,rearm=0,recoil=0,drawStart=0;
    bool headLost=false,legLost=false;
    int target=Chest,attackZone=Chest,move=Slash,held=0;
    Weapon weapon=Weapon::Sword;
    bool block=false,severed=false;
    bool hasZone(int zone)const{
        return !((zone==Arm && severed) || (zone==Leg && legLost) || (zone==Head && headLost));
    }
    int nextZone(int zone)const{
        do{zone=(zone+1)%4;}while(!hasZone(zone));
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
        if(legLost){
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
        if(action==Bash && severed)return;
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
        float depth=cap((.34f+charge*.66f)*strength*(1-armor),.08f,1);
        bool loseShield=zone==Arm && action==Slash && depth>.70f && injury[Arm]+depth>=1.55f;
        if(loseShield)dropped.release(stance(time).shield,incoming,velocity,depth);
        float damage=rule.hp*(1+charge*.85f)*strength*(1-armor)*(zone==Head?1.38f:1);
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
        if(action==Slash && depth>.70f && zone==Leg && injury[Leg]>=1.55f && !legLost){
            legLost=true;hop=2.25f;dodge=0;
            bleed=fmaxf(bleed,5.f);
        }
        if(loseShield){
            severed=true;bleed=fmaxf(bleed,8);block=false;parry=0;drip=0;
        }else if(action==Slash && depth>.56f)bleed=fminf(11,bleed+.65f);
        if(zone==Chest && action==Thrust && depth>.67f)lung=fmaxf(lung,6+depth*3);
        if(zone==Leg)slow=fmaxf(slow,1+depth*3);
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
    float bounce=legLost?cap(sinf(hop*8.38f))*(1-fall):0;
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
struct Particle {V p,v;float life=0,size=0;int type=0;};
struct Game {
    Fighter a,b;
    Dice rng,effects{7201};
    int level=1,phase=Fight,prev=0,sounds=0,count=0,upgrades[3]={};
    float time=0,wait=0,think=0,cheer=0,shake=0,impact=0,orbit=1,frame=0;
    float yaw=0,elevation=0;
    bool focused=false;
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
    Game(){round();}
    void round(){
        a=Fighter{}; b=Fighter{};
        yaw=elevation=0;focused=false;
        a.p={-1.65f,0,0}; b.p={1.65f,0,0}; a.face={1,0,0};b.face={-1,0,0};
        a.power=1+.19f*upgrades[0];a.armor=cap(.1f*upgrades[1],0,.58f);
        a.maxHp=a.hp=100+upgrades[2]*22.f;
        if(upgrades[1]>6){a.hp+=12.f*(upgrades[1]-6);a.maxHp=a.hp;}
        b.maxHp=b.hp=92+12.f*(level-1);b.power=1+.08f*(level-1);
        b.weapon=enemyWeapon(level);b.armor=cap(.025f*(level-1),0,.3f);
        phase=Fight;wait=0;think=.7f;shake=0;cheer=0;impact=0;
        for(auto& p:dust)p.life=0;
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
            V toward=line.unit();
            bool frontal=Fighter::frontalHit(t.face,line);
            float d=t.receive(f.move,f.attackZone,f.power,f.force,frontal,toward,time);
            if(d<0)return;
            if(!t.hasZone(f.target))f.target=t.nextZone(f.target);
            sounds|=d>0?Hit:Clash;
            // Only a shield that survived the impact can turn the weapon aside.
            if(d==0 && t.parry && !t.broken){
                t.parry=0;
                f.swing=0;
                f.recoil=RecoilTime;
                sounds|=Deflect;
            }
            if(t.lung>0)sounds|=Gasp;
            shake=.13f+d*.13f;cheer=.6f+d;impact=d;
            V hit=t.p-toward*.19f+Up*(f.attackZone==Head?1.74f:f.attackZone==Leg?.61f:1.28f);
            if(f.attackZone==Arm)hit=hit-t.face.right()*.3f;
            if(d==0)hit=t.stance(time).shield.centre;
            burst(hit,d>0?1:2,27);burst(t.p,0,18);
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
        if(f.legLost){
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
            burst(f.p,0,f.dodge?20:7);sounds|=StepDust;
        }
    }
    void decideAttack(float dist){
        orbit=rng.roll()<.5f?1.f:-1.f;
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
        b.target=int(rng.roll()*4);
        if(!a.hasZone(b.target))b.target=a.nextZone(b.target);
        int act=b.weapon==Weapon::Mace?Swing:Slash;
        if(rng.roll()<.48f)act++;
        if(level>=3 && rng.roll()<.18f)act=Trip;
        b.start(act,.12f+rng.roll()*.78f,true);
    }
    void update(float dt,int keys){
        int tap=keys&~prev;prev=keys;time+=dt;
        shake=fmaxf(0,shake-dt);cheer=fmaxf(0,cheer-dt);
        for(auto& p:dust)if(p.life>0){
            p.life-=dt;p.v.z-=dt*(p.type?10.f:5.f);p.p=p.p+p.v*dt;
            if(p.p.z<0)p.life=0;
        }
        Fighter* pair[]={&a,&b};
        for(Fighter* f:pair){
            if(f->severed && f->dropped.advance(dt)){
                sounds|=ShieldLand;
                V sand=f->dropped.p;sand.z=.01f;
                burst(sand,0,14);
            }
        }
        if(phase!=Fight){
            wait+=dt;
            if(!a.hp)a.fall=cap(wait*1.38f);
            if(!b.hp)b.fall=cap(wait*1.38f);
            if(wait<.85f)return;
            if(phase==Reward && (tap&(One|Two|Three))){
                upgrades[(tap&One)?0:(tap&Two)?1:2]++;level++;round();
            }else if(phase==Defeat && (tap&Restart)){
                level=1;for(auto& n:upgrades)n=0;round();
            }
            return;
        }
        a.decay(dt);b.decay(dt);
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
                if((tap&Dodge)&& !a.locked && !a.legLost && a.breath>=14 && !a.root){
                    a.dodge=.32f;a.dashDir=wish.len()?wish:view*(-1);a.breath-=14;
                    a.block=false;a.parry=0;a.held=0;a.charging=0;
                }else if(!a.block && !a.cool){
                    if((tap&Shove)&&!a.severed)a.start(Bash,0,false);
                    else{
                        if(!a.held)a.held=(tap&Light)?Light:(tap&Heavy);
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
            walk(a,wish*3.55f,dt);
            float pace=b.weapon==Weapon::Spear?(dist>2.88f?2.12f:dist<2.46f?-1.65f:0)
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
                        V wound=f->severed?f->stance(time).armWound():f->p-f->face.right()*.31f+Up*.59f;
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
            phase=a.hp?Reward:Defeat;wait=0;cheer=3;sounds|=Roar;
            a.swing=b.swing=a.speed=b.speed=0;
            a.charging=b.charging=a.parry=b.parry=a.recoil=b.recoil=0;
            a.block=b.block=false;
            a.held=b.held=0;
        }
    }
    void tick(float dt,int keys){
        sounds=0;dt=cap(dt,0,.1f);
        while(dt>0){float step=fminf(dt,1.f/90);update(step,keys);dt-=step;}
    }
};
}
