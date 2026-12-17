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
enum Phase { Fight, Reward, Defeat };
enum Button { Forward=1, Back=2, Left=4, Right=8, Light=16, Heavy=32, Guard=64,
    Dodge=128, Aim=256, One=512, Two=1024, Three=2048, Restart=4096, Shove=8192, Focus=16384, TurnLeft=32768, TurnRight=65536 };
enum Sound { StepDust=1, Clash=2, Hit=4, Roar=8, Gasp=16, Whoosh=32, Deflect=64 };
constexpr float Recovery=.38f, LungeTime=.15f, ParryWindow=.14f, RecoilTime=.68f;
struct Rule {int hp,guard;float duration;};
constexpr Rule Rules[7][3]={
#include "Balance.inl"
};
struct Fighter {
    V p,face,dashDir;
    float hp=100,maxHp=100,guard=100,breath=100,armor=0,power=1;
    float bleed=0,lung=0,stun=0,broken=0,slow=0,winded=0,locked=0,root=0,knock=0;
    float flash=0,dodge=0,charging=0,swing=0,wind=0,force=0,cool=0,step=0,speed=0,fall=0;
    float injury[4]={};
    float warmth=100,hop=0,drip=0;
    float parry=0,rearm=0,recoil=0;
    bool headLost=false,legLost=false;
    int target=Chest,attackZone=Chest,move=Slash,weapon=0,held=0;
    bool block=false,severed=false;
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
    float reach()const{return (move==Bash?1.48f:move==Thrust?2.35f:2.06f)+force*.24f;}
    float untilHit()const{return fmaxf(0,swing-Recovery);}
    float windProgress()const{return wind>0?cap(1-untilHit()/wind):0;}
    float lungeLeft(float after=0)const{return cap(untilHit()-after,0,LungeTime)*2.7f;}
    float mobility()const{return .55f+.0045f*warmth;}
    bool covers(V offset)const{
        return offset.len()<=reach() && dot(offset.unit(),face)>=(move==Thrust?.74f:.39f);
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
        move=action; attackZone=target; force=charge; held=0; charging=0; block=false;parry=0;
        wind=(npc?.53f:.145f)+.11f*charge;
        swing=wind+Recovery;cool=swing+(npc?.55f:.06f);
    }
    // Fictional, normalized gameplay depth. Not a medical model.
    float receive(int action,int zone,float strength,float charge,bool frontal=true){
        if(dodge>.08f || hp<=0)return -1;
        bool guarded=frontal && block && !broken && !severed;
        auto rule=Rules[action][guarded?0:broken>0?2:1];
        if(guarded){
            guard=fmaxf(0,guard-guardCost(action,strength,charge));
            if(!guard){broken=1.5f;block=false;parry=0;}
            return 0;
        }
        float depth=cap((.34f+charge*.66f)*strength*(1-armor),.08f,1);
        float damage=rule.hp*(1+charge*.85f)*strength*(1-armor)*(zone==Head?1.38f:1);
        hp=fmaxf(0,hp-damage);
        injury[zone]+=depth;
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
        if(action==Slash && depth>.70f && zone==Head && injury[Head]>=2.25f){
            headLost=true;hp=0;block=false;swing=0;
        }
        if(action==Slash && depth>.70f && zone==Leg && injury[Leg]>=1.55f && !legLost){
            legLost=true;hop=2.25f;dodge=0;
            bleed=fmaxf(bleed,5.f);
        }
        if(zone==Arm && action==Slash && depth>.70f && injury[Arm]>=1.55f){
            severed=true;bleed=8;block=false;
        }else if(action==Slash && depth>.56f)bleed=fminf(11,bleed+.65f);
        if(zone==Chest && action==Thrust && depth>.67f)lung=fmaxf(lung,6+depth*3);
        if(zone==Leg)slow=fmaxf(slow,1+depth*3);
        if(zone==Head && depth>.73f)stun=fmaxf(stun,.48f);
        if(stun || knock || !hp){held=0;charging=0;swing=0;block=false;parry=0;}
        if(severed && move==Bash)swing=0;
        return depth;
    }
};
struct Particle {V p,v;float life=0,size=0;int type=0;};
struct Game {
    Fighter a,b;
    Dice rng;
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
        b.weapon=(level%3==2);b.armor=cap(.025f*(level-1),0,.3f);
        phase=Fight;wait=0;think=.7f;shake=0;cheer=0;impact=0;
        for(auto& p:dust)p.life=0;
    }
    void burst(V pos,int type,int n){
        for(int i=0;i<n;i++){
            auto& d=dust[(count++)%360];
            float r=rng.roll();
            d={pos,dir(rng.roll()*Tau)*(.2f+2.4f*r)+Up*(.5f+rng.roll()*(type?3.7f:1.7f)),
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
            float d=t.receive(f.move,f.attackZone,f.power,f.force,frontal);
            if(d<0)return;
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
            if(d==0)hit=t.p+t.face*.78f-t.face.right()*.34f+Up*1.37f;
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
        if(f.knock)v=f.face*(-3.3f);
        if(f.dodge)v=f.dashDir*5.3f;
        if(f.legLost){
            float bounce=cap(sinf(f.hop*8.38f));
            v=(v.len()>0?v.unit():f.face*(-1))*(bounce*1.56f);
        }
        if(f.recoil)v={};
        v=v*f.mobility();
        f.speed=v.len();
        f.p=f.p+v*dt;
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
            if(tap&Aim)a.target=(a.target+1)%4;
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
            if(think<=0 && b.freeToAct()){
                orbit=rng.roll()<.5f?1.f:-1.f;
                b.guardInput(!b.severed && rng.roll()<.28f,!b.block);
                think=.34f+rng.roll()*.43f;
                if(dist<2.26f && !b.block && b.cool<=0){
                    b.target=int(rng.roll()*4);
                    int act=b.weapon?Swing:Slash;
                    if(rng.roll()<.48f)act++;
                    if(level>=3 && rng.roll()<.18f)act=Trip;
                    b.start(act,.12f+rng.roll()*.78f,true);
                }
            }
            walk(a,wish*3.55f,dt);
            walk(b,b.face*(dist>1.72f?2.12f:dist<1.36f?-1.f:0)+b.face.right()*(orbit*.52f),dt);
            V separation=b.p-a.p;
            float overlap=1.04f-separation.len();
            if(overlap>0){
                V correction=separation.unit()*(overlap*.5f);
                a.p=a.p-correction;b.p=b.p+correction;
            }
            Fighter* pair[]={&a,&b};for(Fighter* f : pair){
                if(f->p.len()>10)f->p=f->p.unit()*10;
                if(f->bleed){
                    f->drip-=dt;
                    if(f->drip<=0){
                        f->drip=.12f;
                        V wound=f->p-f->face.right()*.31f+Up*(f->severed?1.27f:.59f);
                        auto& drop=dust[(count++)%360];
                        drop={wound,dir(rng.roll()*Tau)*.12f-Up*.18f,.75f,.017f,1};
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
