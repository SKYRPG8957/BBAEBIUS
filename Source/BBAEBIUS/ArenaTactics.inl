// Included in Sand::Game. The original five-bout verification harness uses Classic.
Series series=Series::Classic;
Encounter card;
struct Pair {
    Fighter ally,rival;
    float allyThink=0,rivalThink=0;
    bool challengesRider=false;
};
Pair lanes[4];
Relic squadShields[9];
// Preserve the actual point of each hit until the next gallery update.
// Capture before pickRival can swap the current opponent with a lane fighter.
struct ImpactSite { V point{}; unsigned bout=0,serial=0; float strength=0; };
static constexpr unsigned ImpactHistory=8;
ImpactSite impactSites[2][ImpactHistory]{};
void rememberImpact(const Fighter& victim){
    const bool friendly=(&victim==&a)||(card.teams()&&victim.slot>=5);
    const unsigned serial=friendly?hurtHero:hurtRival;
    impactSites[friendly?0:1][serial%ImpactHistory]={victim.p,boutId,serial,impact};
}
ImpactSite impactPoint(bool friendly,unsigned serial)const{
    const auto& site=impactSites[friendly?0:1][serial%ImpactHistory];
    if(site.bout==boutId&&site.serial==serial)return site;
    return {friendly?a.p:b.p,boutId,serial,impact}; // Scripted counters without a live hit.
}
// Only the current duellist observes Minwoo. Off-camera lanes have no shared memory.
struct RivalStudy {
    ReadOpponent reader;
    struct Exchange {
        bool dealt=false,received=false,blocked=false,missed=false,opponentMissed=false;
    } events;
    float tendency=0,spacing=0;
    bool feint=false;
    // Distances in metres, deadlines on the existing bout clock. Movement
    // cannot create an attack or alter a weapon's range or recovery.
    struct Footwork {
        float drawUntil=0,returnUntil=0,next=.46f,limit=0,closing=0;
        bool mobile(const Fighter& f)const{
            return f.rank>=4&&f.school!=School::Slinger&&f.freeToAct()&&!f.prone()&&
                !f.headLost&&!f.legLost&&!f.hop&&!f.mounted&&!f.root&&!f.locked&&
                !f.slow&&!f.trauma.falling()&&f.trauma.limp<.55f&&!f.exhaustion();
        }
        static bool room(const Fighter& f,bool bridge,float arenaRadius){
            const V behind=f.p-f.face*.86f;
            return bridge?(fabsf(behind.x)<DeckX-.12f&&fabsf(behind.y)<DeckY-.12f):
                behind.len()<arenaRadius-.28f;
        }
        void cancel(){drawUntil=returnUntil=0;}
    } feet;
} study;
bool studying()const{return card.ranked()&&phase==Fight&&b.rank>=3;}
static int equipmentKey(const Fighter& f){
    return int(f.school)*16+4*f.weapon+2*int(f.mounted)+int(f.severed)
        +128*int(f.gear.weaponBroken)+256*int(f.gear.shieldBroken)+512*int(f.rightArmLost)
        +1024*int(f.leftGrip);
}
void resetStudy(){
    study={};
    study.reader.beginRound(rng.seed^0x46a9f821u^unsigned(b.slot),equipmentKey(b),equipmentKey(a));
}
// Called once at the strike threshold, including misses. A dodge is only
// credited when it avoided an otherwise in-range, correctly aimed blow.
void observeMelee(const Fighter& source,const Fighter& victim,float depth,bool special=false){
    watchExchange(source,victim,depth,special);
    if(!studying())return;
    const bool hero=&source==&a && &victim==&b;
    if(!hero&&!(&source==&b && &victim==&a))return;
    auto& events=study.events;
    if(depth>0)(hero?events.received:events.dealt)=true;
    else if(depth==0)events.blocked=true;
    else (hero?events.opponentMissed:events.missed)=true;
    study.reader.setWeapons(equipmentKey(b),equipmentKey(a));
    using Defense=ReadOpponent::Defense;
    if(hero)study.reader.recordAttack(roundTime,source.move,source.target);
    else if(depth==0)study.reader.recordDefense(roundTime,special?Defense::Parry:Defense::Block);
    else if(special&&depth<0)study.reader.recordDefense(roundTime,Defense::Dodge);
}
struct Missile {
    Throw type=Throw::None;
    V p,start,goal;
    float time=0,flight=0;
    bool finisher=false;
    bool flying()const{return type!=Throw::None;}
} missile;
float exposedFor=0,handOver=0;
int focusChanges=0;

void selectSeries(Series kind){
    series=kind;restart();
}
// The ten-bout fixture is retained for existing saves and replay tests.
bool extendedStory=false;
StoryDifficulty difficulty=StoryDifficulty::Normal;
bool easyStory()const{return longStory()&&difficulty==StoryDifficulty::Easy;}
bool hardStory()const{return longStory()&&difficulty==StoryDifficulty::Hard;}
// Change decisions, never the damage of an identical contact. The same
// reference charge applies to every tier and difficulty in the campaign.
float storyCharge(float ranked)const{return longStory()?.60f:ranked;}
void restoreStoryRules(){
    if(!longStory())return;
    b.power=1;veteran=false;
    if(card.teams())for(auto& lane:lanes)lane.rival.power=lane.ally.power=1;
}
#include "EndlessTrials.inl"
#include "RivalPractice.inl"
bool longStory()const{return extendedStory&&series==Series::Story;}
bool finale()const{
    if(series==Series::Infinite)return false;
    if(longStory())return !endless&&storyFinale(level);
    return !endless&&level==(series==Series::Story?StoryLength:FinalRound);
}
int standing(bool friendly)const{
    int n=(friendly?a:b).hp>0;
    if(card.teams())for(const Pair& lane:lanes)n+=(friendly?lane.ally:lane.rival).hp>0;
    return n;
}
const Fighter* bySlot(int id)const{
    if(b.slot==id)return &b;
    if(card.teams())for(const auto& lane:lanes){
        if(lane.ally.slot==id)return &lane.ally;
        if(lane.rival.slot==id)return &lane.rival;
    }
    return nullptr;
}
Relic& shieldFor(const Fighter& f){
    if(&f==&a)return debris[3];
    return card.teams()?squadShields[f.slot]:debris[7];
}
void train(Fighter& f,int rank,School school,int slot){
    f.rank=rank;f.school=school;f.slot=slot;f.skill=rankRules(rank).skill;
    f.maxHp=f.hp=(72+rank*12.f+(school==School::Murmillo?15:0)+14*card.mastery());
    f.power=longStory()?1.f:.65f+.12f*rank+.14f*card.mastery();
    f.armor=school==School::Secutor?.15f:school==School::Murmillo?.13f:.025f*rank;
    f.weapon=0;
}
void prepareCard(){
    exposedFor=handOver=0;focusChanges=0;missile={};
    for(auto& item:squadShields)item={};
    for(auto& lane:lanes)lane=Pair{};
    if(!card.ranked()){study={};return;}
    train(b,card.rank,card.school,0);
    resetStudy();
    if(veteran&&!longStory()){b.power+=.13f;b.maxHp+=20;b.hp=b.maxHp;}
    yaw=0;a.face={1,0,0};b.face={-1,0,0};horseYaw=0;
    const float gap=card.bridge()?15.f:card.teams()?58.f:field?18.f+2*card.stage:3.3f;
    a.p={-gap*.5f,0,card.bridge()?DeckZ:0};b.p={gap*.5f,0,a.p.z};parked=a.p;
    if(card.teams())for(int i=0;i<4;++i){
        Pair& lane=lanes[i];
        const float side=(i&1?1.f:-1.f)*(6.f+(i/2)*5.2f);
        train(lane.ally,2,TeamAllies[i],i+5);
        train(lane.rival,3,TeamRivals[i],i+1);
        lane.ally.p={-10.f+.47f*i,side,0};lane.rival.p={10.f-.47f*i,side,0};
        lane.ally.face=a.face;lane.rival.face=b.face;
        lane.allyThink=.65f+.09f*i;lane.rivalThink=.45f+.07f*i;
    }
}
// The rendered venue owns the measured gate and pole geometry. Plain
// simulations can omit that adapter, just as they can omit the pole array.
void (*mountedContact)(Game&,Fighter&)=nullptr;
struct MountPose { V center,front; float time=0; unsigned bout=0; } rimPose;
static constexpr float WalkingPost=.26f,PoleBand=116.f;
static constexpr int PoleCount=172;
void limitGround(Fighter& f)const{
    if(field&&posts&&f.p.len()>PoleBand){
        // Entrances interrupt the spacing. Look up the actual post positions.
        const float allowance=f.mounted?.57f:WalkingPost;
        for(int k=0;k<PoleCount;++k){
            V post=posts[k];post.z=0;
            V away=f.p-post;
            if(dot(away,away)<allowance*allowance){
                if(away.len()<.0001f)away=f.face*(-1.f);
                f.p=post+away.unit()*allowance;
            }
        }
    }
    if(f.p.len()>radius())f.p=f.p.unit()*radius();
}
void limitArena(Fighter& f){
    if(card.bridge()){
        f.p.x=cap(f.p.x,-DeckX,DeckX);f.p.y=cap(f.p.y,-DeckY,DeckY);f.p.z=DeckZ;
    }else if(field&&mountedContact&&horseObstacle()){
        mountedContact(*this,f);
    }else limitGround(f);
}
bool hasOpening(const Fighter& target)const{
    // Read only visible, committed states. Never inspect keys, held actions or the queue.
    return !target.block&&!target.dodge&&!target.knock&&!target.trauma.falling()&&
        (target.broken>0||target.stun>0||target.root>0||
        (target.swing>0&&target.swing<=.38f)||(!target.swing&&target.cool>0)||
        target.guard<18||dot(target.face,(b.p-target.p).unit())<-.1f||exposedFor>.92f);
}
void castMissile(Fighter& f,const Fighter& target){
    // Recheck the net hand after windup. A cut during that window can
    // remove the held net before the normal attack reaches its release.
    if(f.throwing==Throw::CastNet&&f.severed){f.interrupt();return;}
    missile.type=f.throwing;missile.finisher=f.finisher;missile.time=0;
    missile.p=missile.start=f.p+Up*1.46f+f.face*.38f;
    missile.goal=target.p+Up*(target.prone()?.42f:1.14f);
    missile.flight=cap((missile.goal-missile.p).len()/(f.throwing==Throw::Stone?17.f:8.8f),.28f,1.48f);
    f.throwing=Throw::None;f.throwWait=3.1f;
}
void advanceMissile(float dt){
    if(!missile.flying())return;
    missile.time+=dt;
    float t=cap(missile.time/missile.flight);
    float peak=missile.type==Throw::Stone?1.05f:.56f;
    missile.p=mix(missile.start,missile.goal,t)+Up*(4*t*(1-t)*peak);
    if(t<1)return;
    const bool net=missile.type==Throw::CastNet;
    missile.type=Throw::None;
    const V aim=a.p+Up*(a.prone()?.42f:1.14f);
    if(!a.hp||!b.hp||a.dodge>.08f||(aim-missile.p).len()>(net?1.1f:.57f))return;
    V line=(a.p-missile.start).unit();
    const bool frontal=dot(a.face,line)<-.25f;
    if(mountHit(a,line,frontal,net?Net:Swing))return;
    a.push=line;
    const float d=a.receive(net?Net:Swing,Chest,b.power,net?0:.38f,frontal);
    if(d<0)return;
    impact=d;
    if(d>0)contact(a);
    lastContact=impactLook(net?Net:Swing,Chest,d,false,0);
    if(d>0&&missile.finisher&&!net&&a.hp)a.topple(.9f);
    sounds|=d>0?Hit:Clash;shake=d>0?.18f:.06f;
    burst(aim,d>0?0:2,9);
}

// The opponent must close the same distance that its attack lost. A guard,
// a net or an earlier thrown stone must not become the new weapon length.
static float meleeSpacing(const Fighter& f){
    const float gap=1.58f+f.weaponBonus();
    return f.gear.weaponBroken?fmaxf(1.19f,gap):gap;
}
void choose(Fighter& f,const Fighter& target,float dist,float& delay,bool primary){
    const Discipline& rules=rankRules(f.rank);
    const float extra=card.mastery();
    const bool rival=f.slot<=4;
    const float timing=rival?(easyStory()?1.32f:hardStory()?.73f:1.f):1.f;
    delay=timing*(rules.think+.18f*rng.roll())/(1+.13f*extra);
    const bool hurt=f.prone();
    const bool alert=target.swing>.38f&&dist<target.reach()+.45f;
    const bool gap=primary&&f.rank==5&&hasOpening(target);
    const bool observer=primary && &f==&b && &target==&a && studying();
    auto& feet=study.feet;
    const bool mobile=observer&&!card.teams()&&!entry.holding()&&!handOver&&!opening&&
        target.hp>0&&!target.knock&&!target.trauma.falling()&&feet.mobile(f);
    const bool punish=mobile&&hasOpening(target);
    if(observer){
        if(!mobile||alert)feet.cancel();
        else if(punish)feet.drawUntil=0;
        if(study.feint){f.charging=0;study.feint=false;}
        f.guardZone=Chest;
        study.reader.setWeapons(equipmentKey(f),equipmentKey(target));
        study.spacing=gap||hurt||opening>0||f.cool>0?0:study.tendency;
    }
    if(!hurt&&alert&&f.rank>=3&&!gap){
        if(f.canBlock()&&f.guard>=15&&rng.roll()<rules.guardChance){
            f.block=true;
            if(f.rank>=4&&target.swing<.55f&&rng.roll()<rules.skill*.66f)f.parry=.17f;
            delay=fmaxf(delay,target.swing-.29f);
            return;
        }
        if(!f.canBlock()&&f.breath>=14&&!f.locked&&!f.root&&!f.legLost&&rng.roll()<rules.skill){
            f.dodge=.29f;f.dashDir=f.face.right()*(rng.roll()<.5f?-1.f:1.f);
            f.breath-=14;f.block=false;return;
        }
    }
    // B1 changes an ordinary stance choice, never the immediate parry above.
    // A feint only shows a windup until the next scheduled decision.
    float guardBias=0;
    if(observer&&!gap&&!hurt&&!opening&&dist<2.26f&&f.freeToAct()&&!f.trauma.falling()&&!f.parry){
        const auto hint=study.reader.suggest(roundTime,f.skill,f.trauma.fatigue,
            f.canBlock()&&f.guard>=15,f.cool<=0);
        if(hint.tactic==ReadOpponent::Tactic::SwitchGuard){
            f.guardZone=hint.zone;
            guardBias=.15f*(1-rules.guardChance);
        }else if(hint.tactic==ReadOpponent::Tactic::Feint){
            f.move=f.school==School::Hoplomachus||f.school==School::Retiarius?Thrust:Slash;
            f.charging=.42f;f.block=false;f.finisher=false;study.feint=true;
            return;
        }
    }
    // Show the edge of reach, take a single short step out, then retake
    // the line. A fighter chasing a retreating player keeps closing instead.
    if(mobile&&!alert&&!punish&&!f.parry){
        const float measure=meleeSpacing(f);
        if(roundTime>=feet.next&&feet.room(f,card.bridge(),radius())&&
           dist<=measure+.30f&&feet.closing>-.85f){
            const float mastery=cap(extra*.38f);
            const float pressure=cap(feet.closing*.25f);
            const float draw=f.rank==4?.38f:.31f-.045f*mastery;
            feet.limit=fminf(measure+.65f,dist+(f.rank==4?.43f:.55f)+.12f*pressure);
            feet.drawUntil=roundTime+draw;
            feet.returnUntil=feet.drawUntil+(f.rank==4?.63f:.52f);
            feet.next=feet.returnUntil+(f.rank==4?1.15f:.86f-.20f*mastery);
        }
        if(roundTime<feet.drawUntil){f.block=false;return;}
    }
    const bool reenter=mobile&&roundTime>=feet.drawUntil&&roundTime<feet.returnUntil;
    const bool awaitingOpening=f.rank==5&&!gap;
    const float guardChance=(reenter&&!alert)?0:rules.guardChance*(awaitingOpening?1.f:.55f)+guardBias;
    f.block=!hurt&&f.canBlock()&&!gap&&f.guard>=12&&rng.roll()<guardChance;
    if(awaitingOpening||f.cool>0||f.block||rng.roll()>rules.initiative)return;
    const bool canThrow=primary&&!hurt&&!missile.flying()&&f.throwWait<=0;
    const bool masterTrident=f.rank==5&&f.school==School::Retiarius;
    const float leastCharge=cap(storyCharge(rules.charge)-.4f*.23f);
    const bool point=punish&&(reenter||dist>1.70f+f.weaponBonus());
    const float melee=f.weaponBonus()+(masterTrident||point?
        2.35f+.24f*leastCharge-(hurt?.34f:0):2.12f-(hurt?.3f:0));
    // Rank five still requires a committed opening. Prefer the thrust
    // inside its reach, and use the net only to set up a distant finish.
    const bool net=canThrow&&f.school==School::Retiarius&&!f.severed&&dist>2.55f&&dist<6.4f&&
        (!point||dist>melee)&&(!masterTrident||(gap&&!target.root&&dist>melee));
    const bool rock=canThrow&&f.school==School::Slinger&&dist>2.8f&&dist<14.5f;
    if(!net&&!rock&&dist>melee)return;
    const bool spear=f.school==School::Retiarius||f.school==School::Hoplomachus;
    const float r=rng.roll();
    int act=spear||point?Thrust:f.school==School::Thraex?Slash:r<.46f?Thrust:Slash;
    if(!point&&!hurt&&dist<1.38f&&f.canBlock()&&r<.24f&&f.rank<5)act=Bash;
    else if(!point&&f.rank>=3&&f.rank<5&&!spear&&r>.87f)act=Trip;
    f.target=hurt?Leg:f.rank>=4&&rng.roll()<.68f?Head:int(rng.roll()*4);
    if(target.severed&&target.rightArmLost&&f.target==Arm)f.target=Chest;
    if(net||rock){act=net?Net:Swing;f.target=Chest;}
    if(observer)feet.cancel();
    const float charge=cap(storyCharge(rules.charge)+(rng.roll()-.4f)*.23f);
    // start spends breath. The ranked windup below replaces its base
    // duration, so retain the same pre-attack exhaustion penalty once.
    const float tired=f.exhaustion();
    if(!bodyAllows(f,act))return;
    f.start(act,charge,true);
    f.throwing=net?Throw::CastNet:rock?Throw::Stone:Throw::None;
    f.finisher=f.rank==5&&!net;
    f.wind=fmaxf(.24f,timing*rules.windup/(1+.13f*extra))+.075f*charge+.16f*f.trauma.grip+
        .08f*f.trauma.dizzy+(hurt?.12f:0)+(net||rock?.16f:0)+.17f*tired;
    f.swing=f.wind+.38f;f.cool=f.swing+timing*rules.recovery/(1+.2f*extra)+.22f*tired;
    delay=f.wind+.12f;
}
float pace(const Fighter& f,float dist)const{
    if(f.prone())return dist>fmaxf(1.09f,1.48f-f.weaponLoss())?.79f:0;
    const auto& rules=rankRules(f.rank);
    if(f.rank==1&&dist<fmaxf(1.08f,1.75f-f.weaponLoss()))return -.87f;
    if(f.school==School::Slinger&&dist>2.8f&&dist<11.f&&f.throwWait<=0)return dist<6?-1.5f:0;
    const bool adapt=&f==&b&&studying()&&!opening&&!f.cool&&!(f.rank==5&&hasOpening(a));
    const float optimal=meleeSpacing(f)+(adapt?study.spacing:0.f);
    if(dist>5)return rules.pace+1.36f;
    const auto& feet=study.feet;
    if(&f==&b&&studying()&&!card.teams()&&!opening&&!handOver&&!entry.holding()&&
       !a.knock&&!a.trauma.falling()&&feet.mobile(f)){
        if(roundTime<feet.drawUntil){
            // Never keep backing up once the player has withdrawn.
            if(dist>=feet.limit)return dist>feet.limit+.18f?rules.pace:0;
            if(!feet.room(f,card.bridge(),radius()))return 0;
            return -fminf((feet.limit-dist)*8.f,rules.pace*(f.rank==4?.68f:.84f));
        }
        if(roundTime<feet.returnUntil){
            const float stop=fmaxf(1.24f,1.48f+f.weaponBonus());
            return fminf(fmaxf(0,dist-stop)*7.f,rules.pace*(f.rank==4?1.f:1.14f));
        }
        // Hold the line after re-entry rather than continuously retreating
        // as the player's advance closes the distance.
        if(dist<optimal-.28f&&(roundTime<feet.next||!feet.room(f,card.bridge(),radius())))return 0;
    }
    return dist>optimal+.12f?rules.pace:dist<optimal-.28f?-rules.pace*.58f:0;
}

void swapFocus(Pair& lane){
    // Keep identity, health, wound timers, dropped gear and the renderer slot with
    // each combatant. An old windup must never be redirected to a new target.
    if(lane.rival.hp<=0)return;
    b.interrupt();lane.rival.interrupt();lane.challengesRider=false;
    b.guardZone=lane.rival.guardZone=Chest;
    Fighter old=b;b=lane.rival;lane.rival=old;
    lane.rivalThink=.55f;
    handOver=.62f;think=handOver;orbit=0;drift={};missile={};exposed=-1;
    countered=opening=readCooldown=0;exposedFor=0;focusChanges++;resetStudy();
}
void pickRival(bool request){
    if(!card.teams()||a.hp<=0||b.mounted)return;
    if(b.hp>0&&(!request||handOver>0||a.swing||a.held))return;
    Pair* best=nullptr;
    float score=1e6f;
    for(auto& lane:lanes)if(lane.rival.hp>0){
        const V line=lane.rival.p-a.p;
        float cost=line.len();
        if(!request&&lane.ally.hp>0)cost+=64; // spare rivals step in first
        if(request)cost-=dot(forward(),line.unit())*7;
        if(cost<score){score=cost;best=&lane;}
    }
    if(best)swapFocus(*best);
}
void teamStep(float dt){
    if(!card.teams())return;
    for(auto& shield:squadShields)if(shield.step(dt))sounds|=Clash;
    for(int i=0;i<4;++i){
        Pair& lane=lanes[i];
        Fighter& ally=lane.ally;
        Fighter& foe=lane.rival;
        // A flanking fighter may answer a passing rider, even after losing
        // their own opponent. Commit at windup. Never redirect a live swing
        // between the ally and a rider, or pursue someone on foot.
        if(lane.challengesRider&&!a.mounted){
            foe.interrupt();lane.rivalThink=fmaxf(lane.rivalThink,.55f);
        }
        if(!foe.swing){
            const float riderGap=(a.p-foe.p).len();
            lane.challengesRider=a.mounted&&a.hp>0&&foe.hp>0&&!foe.prone()&&
                riderGap<=2.65f&&(ally.hp<=0||riderGap+.28f<(ally.p-foe.p).len());
        }
        auto advance=[&](Fighter& f,Fighter& target,float& delay){
            if(f.hp<=0)return;
            f.decay(dt);
            if(f.hp<=0)return;
            dripFrom(f,dt);
            delay-=dt;
            if(!f.freeToAct())f.block=false;
            if(target.hp<=0){
                if(f.swing||f.held)f.interrupt();
                V center=mix(a.p,b.p,.32f);
                V point=center+dir((i+.5f)*Tau*.25f+roundTime*.11f)*(5.6f+float(i%2));
                V to=point-f.p;
                // Circle the duel instead of crossing a stationary horse to
                // reach a waiting point on the far side of the arena.
                if(a.mounted){
                    const V away=f.p-a.p;
                    const float distance=away.len();
                    const V radial=away.unit();
                    if(distance<4.2f&&dot(to,radial)<0)
                        to=radial.right()*(dot(to,radial.right())<0?-2.f:2.f)+radial*(4.2f-distance);
                }
                f.face=(center-f.p).unit();
                f.block=f.canBlock()&&f.freeToAct()&&to.len()<1.25f;
                walk(f,to.unit()*fminf(3.f,to.len()*1.55f),dt);
            }else{
                V line=target.p-f.p;
                float dist=line.len();
                f.face=line.unit();
                if(f.freeToAct()&&delay<=0)choose(f,target,dist,delay,false);
                V steering=f.face*pace(f,dist);
                // Both paired fighters skirt the player's duel instead of walking through it.
                const Fighter* duelists[]={&a,&b};
                for(const Fighter* main:duelists){
                    if(main==&target)continue;
                    V away=f.p-main->p;
                    if(away.len()<3.3f)steering=steering+away.unit()*(3.3f-away.len())*1.6f;
                }
                walk(f,steering,dt);
            }
            limitArena(f);
        };
        advance(ally,foe,lane.allyThink);
        Fighter& target=lane.challengesRider?a:ally;
        advance(foe,target,lane.rivalThink);
        if(ally.hp&&foe.hp){
            V delta=foe.p-ally.p;
            if(delta.len()<1.04f){
                const V shift=delta.unit()*((1.04f-delta.len())*.5f);
                ally.p=ally.p-shift;foe.p=foe.p+shift;
            }
            strike(ally,foe,dt);
        }
        if(foe.hp>0&&target.hp>0)strike(foe,target,dt);
    }
}
