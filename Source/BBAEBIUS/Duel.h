#pragma once
#include "Fighter.h"
#include "RivalPlan.h"
#include "VeteranCrawl.h"
#include "DuelPacing.h"
#include "CombatBreath.h"
#include "SteelContact.h"
#include "SkyBelt.h"

namespace Sand {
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
struct Game {
    Climate climate;
    SkyBelt weather;
    Climate atmosphere(V p)const{
        return weather.air(p,climate);
    }
    // The arena, not either fighter, owns the grid. Headless battles
    // without a terrain renderer can retain the uniform climate model.
    ArenaSurface* ground=nullptr;
    ArenaSurface::Sample underfoot(V p)const{
        if(ground&&field)return ground->sample(p.x,p.y);
        return {1-.45f*climate.water-.72f*climate.ice,climate.water,climate.ice,0,0};
    }
    V drift;
    Fighter a,b;
    CombatBreath breathing[2];
    CombatBreath::Pose respiration[2];
    Dice rng;
    ReadOpponent observer;
    RivalPlan plan;
    VeteranCrawl lowPlan;
    VeteranCrawl::Plan lowIntent;
    DuelPacing tempo;
    DuelPacing::Exchange lastExchange;
    DuelPacing::Weights pacing;
    int lowCounters=0,lowGuards=0;
    int spillSequence[2]={-1,-1};
    bool decideProne(float dt,float range){
        lowIntent={};
        if(!field||!b.prone()||!b.hp){lowPlan.reset();return false;}
        using Decision=VeteranCrawl::Choice;
        auto in=VeteranCrawl::Input::from(b,a,!b.disarmed,!b.severed&&!debris[7].active);
        in.aggression=cap(.4f+.27f*b.skill+.38f*(pacing.pressure-pacing.space));
        lowIntent=lowPlan.step(dt,in);
        if(!in.eligible){b.block=false;return true;}
        if(lowIntent.choice==Decision::Counter){
            b.target=Leg;b.start(b.longWeapon()?Thrust:b.weapon?Swing:Slash,.27f,true);
            b.wind=fmaxf(.24f,b.wind-.26f*b.skill);
            b.swing=b.wind+.38f;b.cool=b.swing+.53f;
            think=.34f;lowCounters++;
            return true;
        }
        bool defend=lowIntent.choice==Decision::Guard&&range<2.38f&&(a.swing||a.charging>.1f);
        if(defend&&!b.block)lowGuards++;
        b.block=defend;
        if(defend){
            b.guardZone=Leg;
            b.guardTime=.18f;
        }
        // A grounded veteran also initiates attacks during a lull. Preserve
        // the game's stamina, cooldown and wind-up rules for these attacks.
        if(!defend&&think<=0&&in.ready&&in.stamina>.15f&&range<(in.blade?1.72f:1.15f)){
            b.target=Leg;b.start(in.blade?(b.longWeapon()?Thrust:b.weapon?Swing:Slash):Bash,.18f,true);
            think=.35f;
        }
        return true;
    }
    int switched=0,feints=0;
    static int weaponId(const Fighter& f){
        return f.disarmed?-1:f.longWeapon()?2:f.weapon;
    }
    void observeAttack(Fighter& f){
        if(field && &f==&a && !f.observed){
            observer.setWeapons(weaponId(b),weaponId(a));
            observer.recordAttack(roundTime,f.move,f.target);
            f.observed=true;
        }
    }
    bool adapt(float dist){
        if(!field||phase!=Fight||dist>2.65f||opening||!a.hp||!b.freeToAct()||
           b.prone()||b.hop||b.trauma.falling()||b.parry>0)return false;
        auto choice=observer.suggest(roundTime,b.skill,b.trauma.fatigue,
            !b.severed&&b.guard>=15,!b.disarmed&&b.cool<=0&&dist<2.35f);
        if(choice.tactic==ReadOpponent::Tactic::SwitchGuard){
            b.block=true;
            b.guardZone=choice.zone;
            think=b.guardTime=.48f+.17f*b.skill;
            ++switched;
            return true;
        }
        if(choice.tactic==ReadOpponent::Tactic::Feint){
            b.block=false;b.guardTime=0;b.feint=Fighter::FakeTime;
            think=b.feint+.03f+.10f*(1-b.skill);
            ++feints;
            return true;
        }
        return false;
    }
    int level=1,phase=Fight,prev=0,sounds=0,count=0,upgrades[3]={};
    SteelContact steel[2];
    float frameStep=0;
    struct AudioCues {
        SteelContact::Response metal[2];
        // Per visual frame. Do not lose a contact that occurred in an
        // earlier simulation substep or reissue a held input every tick.
        unsigned feet=0,hooves=0,swishes=0,contacts=0,blocks=0,deflections=0;
        void contact(int fighter,bool blocked,bool parried){
            const unsigned bit=1u<<fighter;
            contacts|=bit;
            if(blocked)blocks|=bit;
            if(parried)deflections|=bit;
        }
    } cues;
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
    bool focused=false,field=false,liveContacts=false;
    bool firstView=false,lookAround=false,playerCamera=false;
    V travel;
    float dashBuild=0,engage=0,roundTime=0;
    float distance()const{return (b.p-a.p).len();}
    static constexpr float FieldRadius=120, Gallop=MountedRunSpeed;
    float radius()const{return field?FieldRadius:10.f;}
    bool horseUnlocked()const{return field&&level>=4;}
    float mountDelay=0;
    V parked;
    float horseYaw=0;
    bool parkedHorse=false;
#include "LooseHorse.inl"
    static float approach(int i){
        constexpr float spans[]={39,27,56,156,195};
        return spans[i%5];
    }
    V forward()const{return dir(yaw);}
    // Mouse deltas are radians per input sample, not rates per simulation step.
    void rotateView(float horizontal,float vertical){
        if(phase!=Fight||focused)return;
        yaw=fmodf(yaw+horizontal,Tau);
        elevation=playerCamera?cap(elevation+vertical,firstView?-1.11f:-.69f,1.17f):cap(elevation+vertical,-.19f,.61f);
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
        a=Fighter{}; b=Fighter{};
        yaw=elevation=0;focused=false;
        a.p={-1.65f,0,0}; b.p={1.65f,0,0}; a.face={1,0,0};b.face={-1,0,0};
        travel={};dashBuild=engage=roundTime=mountDelay=0;
        loose={};parkedHorse=false;a.mounted=horseUnlocked();
        if(field){
            climate.season(level);drift={};
            if(ground)ground->reset(climate.water,climate.ice);
            constexpr float bearings[]={0,-.97f,.68f,2.08f,-.31f};
            yaw=bearings[style()];
            a.face=dir(yaw);b.face=a.face*(-1);
            a.p=a.face*(-approach(style())*.59f); b.p=a.p+a.face*approach(style());
            parked=a.p;horseYaw=yaw;
            weather.reset(level,climate,a.p,b.p);
        }
        if(field){
            a.skill=.71f;b.skill=opponents[style()].skill;
        }
        a.power=1+.19f*upgrades[0];a.armor=cap(.1f*upgrades[1],0,.58f);
        a.maxHp=a.hp=100+upgrades[2]*22.f;
        if(upgrades[1]>6){a.hp+=12.f*(upgrades[1]-6);a.maxHp=a.hp;}
        b.maxHp=b.hp=92+12.f*(level-1);b.power=1+.08f*(level-1);
        b.weapon=(style()==1||style()==4);
        b.spear=field&&style()==3;
        plan.reset(rng.seed+unsigned(level)*2917u);
        lowPlan.reset();lowIntent={};lowCounters=lowGuards=0;
        steel[0].reset();steel[1].reset();spillSequence[0]=spillSequence[1]=-1;
        tempo.reset();pacing={};lastExchange={};
        for(int j=0;j<2;++j){breathing[j].reset();respiration[j]={};}
        observer.beginRound(rng.seed^(0x9e3779b9u*unsigned(level)),weaponId(b),weaponId(a));
        switched=feints=0;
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
    void ring(Fighter& source,Fighter& victim,const Contact& hit,bool blocked){
        using S=SteelContact;
        int j=&source==&a?0:1;
        const bool lance=source.longWeapon();
        const bool rim=blocked&&hit.shield;
        const bool plate=!rim&&((&victim==&b && (hit.zone==Chest||hit.zone==Head||
            (hit.zone==Leg&&!hit.foot)))||(&victim==&a&&((upgrades[1]&&hit.zone==Chest)||
            (upgrades[2]&&hit.zone==Head))));
        if(!rim&&!plate)return;
        const auto layer=rim?S::Surface::Bronze:S::Surface::Steel;
        auto effect=steel[j].touch(frameStep,hit.point,hit.normal,
            {lance?S::Part::Spear:S::Part::Sword,S::Surface::Steel,hit.relative},
            {rim?S::Part::Rim:S::Part::Armour,layer,{}},climate.rain);
        if(effect.onset||effect.scrapeSound>0)cues.metal[j]=effect;
    }
    bool fallHit(Fighter& source,Fighter& victim,const Contact& hit){
        int& sequence=spillSequence[&source==&a?0:1];
        if(!field||phase!=Fight||!source.hp||!victim.hp||victim.dodge>.08f||
           sequence==source.trauma.sequence||
           !hit.valid()||source.disarmed||source.mounted||!source.trauma.contact||
           source.trauma.fallTime>source.trauma.contact+.065f||hit.velocity<1.16f||hit.closing<.39f)return false;
        if((hit.foot&&victim.missingFoot(hit.right))||
            (hit.zone==Leg&&victim.missingLeg(hit.right))||
            (hit.zone==Arm&&!hit.shield&&victim.missingArm(hit.right)))return false;
        victim.push=(victim.p-source.p).unit();
        victim.trauma.transfer(victim.push,source.face,source.stride*source.speed,
            victim.stride*victim.speed,cap(hit.closing/9.f),false);
        const float force=contactWeight(hit);
        const float entry=cap(hit.closing/3.f);
        const float load=.08f+.64f*entry*cap(hit.velocity/8.f)*(.61f+.39f*hit.blade);
        const int action=source.longWeapon()?Thrust:source.weapon?Swing:Slash;
        const bool guarding=hit.shield&&victim.block&&!victim.severed;
        if(hit.shield&&!guarding)return false;
        const bool parried=guarding&&victim.parry>0;
        const float depth=victim.receive(action,hit.zone,source.power*force,load,
                                         guarding,int(hit.right),hit.foot);
        if(depth<0)return false;
        sequence=source.trauma.sequence;
        detach(victim,victim.push*((.7f+.7f*load)*victim.trauma.kick));
        if(depth>0&&victim.trauma.descending())
            victim.trauma.impulse=victim.trauma.impulse*victim.trauma.kick;
        if(depth>0){
            victim.lastBone=hit.bone;victim.trackedWound=false;
            if(hit.foot&&!victim.prone()&&victim.hp>0&&depth>.31f&&entry>.41f)
                victim.topple(cap(depth+.19f));
            if(&source==&a){lastExchange.dealt=true;++hits;}
            else lastExchange.received=true;
        }else{
            lastExchange.blocked=true;
            if(&victim==&a)observer.recordDefense(roundTime,
                parried?ReadOpponent::Defense::Parry:ReadOpponent::Defense::Block);
            if(parried){
                source.interrupt();source.stun=fmaxf(source.stun,.84f);source.cool=fmaxf(source.cool,.9f);
                if(&victim==&a){perfect=.78f;++parries;opening=1.4f;}
                else{countered=.88f;think=.08f;b.cool=0;}
            }
        }
        cues.contact(&source==&a?0:1,depth==0,parried&&depth==0);
        ring(source,victim,hit,depth==0);
        sounds|=depth>0?Gasp|Hit:Clash;
        shake=.041f+.09f*force;impact=depth;
        burst(hit.point,depth>0?1:2,depth>0?12:4);
        return true;
    }
    void strike(Fighter& f,Fighter& t,float dt){
        if(f.swing<=0||!f.hp||!t.hp)return;
        float old=f.swing;
        f.swing=fmaxf(0,f.swing-dt);
        if(!f.swing&&!f.connected){
            if(&f==&a)lastExchange.opponentMissed=true;
            else lastExchange.missed=true;
        }
        if(old>.38f && f.swing<=.38f){
            cues.swishes|=&f==&a?1u:2u;
            sounds|=Whoosh;
            observeAttack(f);
            if(liveContacts && field && f.move!=Net)return;
            resolve(f,t);
        }
    }
    void resolve(Fighter& f,Fighter& t,const Contact* sample=nullptr){
            if(f.connected||(sample&&f.swing<=0)||!f.hp||!t.hp||phase!=Fight)return;
            if(sample&&!sample->valid())return;
            V line=t.p-f.p;
            V toward=line.unit();
            if(!sample&&(line.len()>f.reach()||dot(toward,f.face)<(f.move==Thrust?.74f:.39f)))return;
            // A weapon sweep can arrive a few frames ahead of the nominal beat.
            observeAttack(f);
            if(t.dodge>.08f){
                if(&f==&a)lastExchange.opponentMissed=true;
                else lastExchange.missed=true;
                f.connected=true;
                if(field&& &t==&a)observer.recordDefense(roundTime,ReadOpponent::Defense::Dodge);
                return;
            }
            bool frontal=sample?sample->shield:dot(t.face,toward)<-.25f;
            bool timed=t.parry>0 && t.block && frontal;
            int zone=sample?sample->zone:(f.target==Arm&&t.severed)?Chest:f.target;
            bool rightLeg=sample?sample->right:(zone==Leg&&t.legLost&&!t.legRight);
            f.connected=true;
            t.push=toward;
            t.trauma.transfer(toward,f.face,f.stride*f.speed,t.stride*t.speed,f.force,f.move==Smash||f.move==Swing);
            float effect=1;
            if(sample){
                // Geometry, not selected aim, supplies the region. Speed and
                // lever arm are bounded gameplay modifiers in this layer.
                effect=contactWeight(*sample);
            }
            float d=t.receive(f.move,zone,f.power*effect,f.force,frontal,
                sample?int(sample->right):-1,sample&&sample->foot);
            if(sample&&d>0){t.lastBone=sample->bone;t.trackedWound=false;}
            if(d<0)return;
            if(field&& &t==&a&&d==0)
                observer.recordDefense(roundTime,timed?ReadOpponent::Defense::Parry:ReadOpponent::Defense::Block);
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
            if(d==0)lastExchange.blocked=true;
            else if(&t==&b)lastExchange.received=true;
            else lastExchange.dealt=true;
            cues.contact(&f==&a?0:1,d==0,timed&&d==0);
            if(sample)ring(f,t,*sample,d==0);
            sounds|=d>0?Hit:Clash;
            if(t.lung>0)sounds|=Gasp;
            shake=.13f+d*.13f;cheer=.6f+d;impact=d;
            V hit=t.p-toward*.19f+Up*(zone==Head?1.74f:zone==Leg?.61f:1.28f);
            if(zone==Arm)hit=hit-t.face.right()*.3f;
            if(zone==Leg)hit=hit+t.face.right()*(rightLeg?.14f:-.14f);
            if(sample)hit=sample->point;
            burst(hit,d>0?1:2,27);burst(t.p,0,18);
    }
    void walk(Fighter& f,V v,float dt){
        if(f.prone()){
            const bool leverage=!(f.disarmed&&f.severed&&f.bothLegsLost);
            const float crawl=field&& &f==&b?fminf(.79f,v.len()):.79f;
            v=f.crawling()&&leverage?v.unit()*crawl:V{};
        }
        if(f.root>0||f.stun||f.broken)v={};
        if(f.held||f.block||f.feint)v=v*.44f;
        if(f.slow)v=v*.43f;
        if(f.lung)v=v*(.55f+.004f*f.breath);
        if(f.swing&&!f.mounted&&!f.prone())v=f.face*(f.swing>.38f && f.swing<.53f?2.7f:0);
        if(f.knock)v=f.trauma.contact?f.trauma.impulse*sq(1-f.trauma.low)*(f.trauma.descending()?1.f:0.f):f.face*(-3.3f);
        if(f.dodge)v=f.dashDir*5.3f;
        if(f.legLost&&f.hop&&!f.knock){
            float bounce=cap(sinf(f.hop*8.38f));
            v=(v.len()>0?v.unit():f.face*(-1))*(bounce*1.56f);
        }
        v=v*((.55f+.0045f*f.warmth)*(1-.28f*f.trauma.limp-.12f*f.trauma.fatigue-.05f*f.trauma.strain));
        f.speed=v.len();
        if(f.speed>.05f)f.stride=v.unit();
        f.p=f.p+v*dt;
        float old=f.step;
        f.step+=dt*f.speed*3.45f;
        if(int(old*2/Tau)!=int(f.step*2/Tau)){
            burst(f.p,0,f.dodge?20:7);sounds|=StepDust;
        }
    }
    void update(float dt,int keys){
        int tap=keys&~prev;prev=keys;time+=dt;
        if(parkedHorse)loose.step(dt,parked,horseYaw,a.p,b.p,radius());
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
        roundTime+=dt;elapsed+=dt;perfect=fmaxf(0,perfect-dt);
        readCooldown=fmaxf(0,readCooldown-dt);
        countered=fmaxf(0,countered-dt);
        opening=fmaxf(0,opening-dt);
        a.decay(dt);b.decay(dt);
        if(field){
            climate.update(dt,a,b);
            weather.advance(dt,climate,a.p,b.p,ground);
            if(climate.bolt>.35f&&climate.struck){shake=.36f;sounds|=Gasp|Hit;}
        }
        if(a.hp && b.hp){
            mountDelay=fmaxf(0,mountDelay-dt);
            if(horseUnlocked() && !a.ankle && (tap&Ride) && a.freeToAct()&&!a.legLost&&!mountDelay){
                if(a.mounted){
                    parked=a.p;horseYaw=atan2f(a.face.y,a.face.x);
                    loose={};parkedHorse=true;a.p=a.p+a.face.right()*1.34f;
                    a.mounted=false;mountDelay=.72f;travel={};
                }else if(parkedHorse&&(parked-a.p).len()<=2.14f&&loose.speed<=2.5f){
                    a.p=parked;loose={};parkedHorse=false;
                    a.mounted=true;mountDelay=.72f;travel={};
                }else if(parkedHorse){
                    loose.called=true;
                    mountDelay=.35f;
                }
            }
            if(field)observer.setWeapons(weaponId(b),weaponId(a));
            V line=b.p-a.p;
            b.face=line.unit()*(-1);
            float dist=line.len();
            if(tap&Focus)focused=!focused;
            if(focused)trackEnemy();
            else rotateView(dt*2.5f*(!!(keys&TurnRight)-!!(keys&TurnLeft)),0);
            V view=lookAround&&!focused?a.face:forward();
            V wish=(view*float(!!(keys&Forward)-!!(keys&Back))+
                view.right()*float(!!(keys&Right)-!!(keys&Left))).unit();
            if(focused)a.face=view;
            else if(a.freeToAct()){
                if(firstView&&!a.mounted)a.face=view;
                else if(a.held || (keys&(Light|Heavy|Guard|Shove)))a.face=view;
                else if(wish.len()>0)a.face=wish;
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
            if(field){
                pacing=tempo.step(*this,0,dt,lastExchange);
                lastExchange={};
            }
            if(reading() && !opening&&!b.prone()){
                b.block=true;b.parry=.16f;think=.29f;readCooldown=2.35f;
            }
            bool reacting=decideProne(dt,dist)||(field&&plan.respond(*this,dt,dist));
            if(field&&dist>5&&!reacting){b.block=false;b.guardTime=0;think=.31f;}
            if(!reacting && think<=0 && b.freeToAct() && !adapt(dist)){
                orbit=rng.roll()<.5f?1:-1;
                float chance=style()==2?.44f:style()==3?.16f:.28f;
                bool reply=field&&plan.reply>0&&!opening;
                b.block=!b.severed && !b.prone() && !reply && rng.roll()<chance;
                think=.34f+rng.roll()*.43f;
                if(field)think*=(1.14f-.34f*b.skill)*
                    cap(1.f+.17f*pacing.space-.19f*pacing.pressure-.085f*pacing.reenter,.76f,1.15f);
                float reach=b.spear&&!b.disarmed&&!b.prone()?2.75f:2.26f;
                if(dist<reach && !b.block && b.cool<=0){
                    if(reply){plan.reply=0;++plan.replies;}
                    b.target=int(rng.roll()*4);
                    if(a.severed && b.target==Arm)b.target=Chest;
                    int act=b.weapon?Swing:Slash;
                    if(rng.roll()<.48f)act++;
                    if(style()==2 && dist<1.65f && !b.severed && rng.roll()<.42f)act=Bash;
                    else if(level>=3 && rng.roll()<.18f)act=Trip;
                    else if(style()==3)act=Thrust;
                    else if(style()==4 && rng.roll()<.6f)act=Smash;
                    if(b.spear&&!b.disarmed)act=Thrust;
                    if(b.prone()){act=b.longWeapon()?Thrust:b.weapon?Swing:Slash;b.target=Leg;}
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
                float Clear=cap((dist-2.4f)/4.5f);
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
                const auto playerSoil=underfoot(a.p),enemySoil=underfoot(b.p);
                Accel*=playerSoil.traction;
                travel=travel+Change.unit()*fminf(Accel*dt,Change.len());
                if(!a.freeToAct()&&!a.mounted)travel={};
                walk(a,travel*(1-.162f*playerSoil.water-.04f*playerSoil.ice),dt);
                float Rush=cap((dist-3.8f)/7);
                float Enemy=dist>1.72f?2.12f:dist<1.36f?-1.f:0;
                if(b.prone())Enemy=dist>1.42f?1.f:0.f;
                if(dist>6)Enemy=roundTime<1.15f?1.05f:(style()==3?5.62f:4.39f);
                float Flank=orbit*(style()==3?1.05f:.52f)*(1-Rush)+sinf(roundTime*1.37f)*.57f*Rush;
                if(!b.prone()&&dist<5.f){
                    if(b.spear&&!b.disarmed){
                        Enemy=dist<2.05f?-1.68f:dist<2.48f?.05f:1.86f;
                        Flank*=1.15f;
                    }
                    if(plan.reply>0&&dist>(b.spear?2.52f:1.9f))Enemy=2.89f;
                }
                if(!b.prone()&&dist<6.f&&!b.swing&&!b.root){
                    const float Urge=cap(pacing.pressure+.69f*pacing.reenter-pacing.space,-1.f,1.f);
                    Enemy+=Urge*cap((dist-1.28f)/.78f)*.67f;
                    if(dist<2.15f)Enemy-=.41f*pacing.space;
                    Flank*=1.f+.43f*pacing.space-.28f*cap(pacing.lull/5.f);
                }
                V Want=b.prone()?lowIntent.velocity:b.face*Enemy+b.face.right()*Flank;
                V Delta=Want-drift;
                drift=drift+Delta.unit()*fminf(Delta.len(),dt*19*enemySoil.traction);
                walk(b,drift*(1-.162f*enemySoil.water-.04f*enemySoil.ice),dt);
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
                        if(f->trackedWound)wound=f->p+f->woundOffset;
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
        if(a.mounted && (!a.hp||a.legLost||a.ankle||a.knock))loseSaddle();
        if(!a.hp||!b.hp){
            phase=a.hp?(level==FinalRound&&!endless?Champion:Reward):Defeat;wait=0;cheer=3;sounds|=Roar;
            a.interrupt();b.interrupt();a.speed=b.speed=0;
        }
    }
    void tick(float dt,int keys){
        sounds=0;cues={};dt=cap(dt,0,.1f);
        const float elapsedStep=dt;
        frameStep=dt;
        for(int j=0;j<2;++j)cues.metal[j]=steel[j].separated(dt);
        while(dt>0){float step=fminf(dt,1.f/90);update(step,keys);dt-=step;}
        if(field){
            for(int j=0;j<2;j++){
                const auto& actor=j?b:a;
                const auto& opponent=j?a:b;
                const float exchange=cap((4.f-distance())*.5f)*cap(opponent.swing*1.8f+(actor.block?.5f:.17f));
                respiration[j]=breathing[j].step(actor,elapsedStep,exchange);
            }
        }
    }
};
}
