// Included inside Sand::Game. A decision consumes a visible action once.
// The practice partner never receives buttons, the camera or buffered intent.
struct Practice {
    Dice random{};
    unsigned observed=0;
    int lastMove=-1,lastZone=-1,repeats=0,denied=0;
    int own=0,other=0;
    float lastStrike=-9,interval=0,readAt=0,guardTime=0,answerUntil=0;
    float nextStep=0,nextFeint=0,nextEvade=0,side=1,roll=0;
    bool replied=false,evadeBeat=false;
    unsigned watched=0;
    int chain=0;
    // Only a completed strike can invite the next one. The first whiff,
    // timed block, injury or change of kit ends this particular sequence.
    bool raised=false;
    struct Watch {
        int pending=-1,guard=-1;
        BladeLine axis=BladeLine::Free,line=BladeLine::Free;
        float after=0,decision=0;
        bool loaded=false,moved=false;
    } sight;
    float retreat=0,reenter=0,counterAt=0,wheelAt=0,plantUntil=0;
    unsigned counter=0;
    int links=0;
    unsigned contactSwing=0;
    float linkUntil=0,resetUntil=0;
    void breakSequence(float now){
        links=0;linkUntil=0;resetUntil=now+.68f;
    }
    BladeLine line=BladeLine::Free;
    float predict=-1,tempo=0,recover=0;
    void reset(int yours,int theirs,unsigned seed){
        *this={};own=yours;other=theirs;
        random.seed=seed;side=random.roll()<.5f?-1.f:1.f;
    }
    void record(float now,bool incoming,int action,int zone,float depth,bool escaped){
        if(incoming){
            const bool again=now-lastStrike<=3.5f&&lastMove==action&&lastZone==zone;
            const float gap=now-lastStrike;
            interval=again&&gap>=.38f&&gap<2.6f?(interval?.4f*interval+.6f*gap:gap):0;
            repeats=again?(repeats<4?repeats+1:4):1;
            lastStrike=now;lastMove=action;lastZone=zone;
            if(depth<=0)answerUntil=now+.65f;
        }else if(depth>0)denied=0;
        else if(depth==0||escaped)denied=denied<3?denied+1:3;
    }
} practice;

bool expectsRepeat()const{
    if(easyStory()||practice.repeats<2||!practice.interval||a.block||b.guard<20||!b.canBlock())return false;
    const float until=practice.lastStrike+practice.interval-roundTime;
    return until>-.12f&&until<.52f;
}
bool liveDuel()const{
    return field&&playerView&&!scriptedOpponent&&phase==Fight&&!card.teams()&&
        !entry.holding()&&!handOver&&a.hp>0&&b.hp>0&&!b.mounted;
}
float ringSkill()const{
    const int tier=card.ranked()?b.rank:style()+1;
    const float drill=longStory()?(.068f+.048f*cap((level-1)/9.f)+(storyBoss(level)?.04f:0.f))*
        (b.school==School::Secutor&&storyBoss(level)?.44f:1.f):0.f;
    const float bonus=series==Series::Classic?.09f:
        series==Series::Infinite?.16f*cap(card.mastery()*.65f):0.f;
    const float basics=card.ranked()&&tier<3?.05f*(3-tier):0.f;
    const float coaching=easyStory()?-.26f:hardStory()?.24f:0.f;
    return cap(.19f+coaching+.13f*tier+drill+bonus+basics+(veteran?.10f:0.f)-.17f*b.exhaustion()
        -.12f*b.trauma.dizzy,.13f,.975f);
}
// Timing is learned only from completed contacts, including a clean miss.
// The prediction stays at the old beat if the player waits, changes the
// line or walks away. It knows neither the next button nor its release.
void learnCadence(const Fighter& source,int zone){
    auto& p=practice;
    if((!longStory()&&endlessSchool()<.26f)||easyStory()||card.teams()||source.mounted||source.throwing!=Throw::None||
       !source.swingSerial||p.watched==source.swingSerial)return;
    p.watched=source.swingSerial;
    const float gap=roundTime-p.lastStrike;
    const int move=source.contactMove();
    const bool repeat=p.lastMove==move&&gap>.39f&&gap<1.92f&&
        (p.lastZone==zone||(p.line!=BladeLine::Free&&p.line==source.cut));
    p.line=source.cut;
    p.predict=-1;
    if(!repeat){p.chain=0;p.tempo=0;return;}
    if(!p.tempo||fabsf(gap-p.tempo)>.18f){p.chain=1;p.tempo=gap;}
    else{p.chain=p.chain<4?p.chain+1:4;p.tempo=.36f*p.tempo+.64f*gap;}
    const bool expert=hardStory()||b.rank>=3||storyBoss(level);
    if(p.chain<(expert?1:2)||roundTime<p.recover)return;
    const float roll=p.random.roll(),skill=ringSkill();
    if(roll>.40f+.49f*skill-(b.school==School::Secutor&&storyBoss(level)?.163f:0.f))return;
    p.predict=roundTime+p.tempo+(.16f-.097f*skill)*(p.random.roll()-.5f);
    p.evadeBeat=!b.canBlock()||b.guard<25||
        (b.school==School::Thraex&&roll<.46f)||(b.school==School::Hoplomachus&&roll<.24f);
}
bool meetCadence(float distance){
    auto& p=practice;
    if((!longStory()&&endlessSchool()<.26f)||p.predict<0)return false;
    const float remaining=p.predict-roundTime;
    if(remaining<-.075f||a.mounted||!b.armed()||b.locked||b.root||b.breath<19){
        p.predict=-1;return false;
    }
    if(remaining>.236f||distance>a.reach()+.36f||
       dot(b.face,(a.p-b.p).unit())<.72f||study.feint)return false;
    const float recovery=1.53f+.68f*(1-ringSkill())-.67f*endlessSchool();
    if(p.evadeBeat){
        if(remaining>.163f)return false;
        p.predict=-1;p.recover=roundTime+recovery;
        return stepAside(false);
    }
    if(!b.canBlock()||b.guard<20||b.cool)return false;
    // Raise the guard first. A late or aborted sweep leaves a short recovery
    // instead of a new parry every frame.
    b.block=true;b.guardZone=p.lastZone;
    think=fmaxf(think,remaining+.082f);
    if(remaining<.078f){
        p.predict=-1;p.recover=roundTime+recovery;
        b.parry=.138f;b.cool=.33f;
    }
    return true;
}
bool followingThrough()const{
    const auto& p=practice;
    return combinationSchool()&&p.links>0&&p.contactSwing==b.swingSerial&&roundTime<p.linkUntil&&
        b.breath>=24&&!b.lung&&b.armed()&&!b.gear.weaponBroken&&!b.stun&&!b.broken&&
        !b.prone()&&!b.locked&&!b.root&&!b.knock&&!b.dodge&&!b.passing&&
        !b.trauma.falling()&&!a.knock&&!a.trauma.falling()&&!a.prone()&&!nerve.withholding();
}
void linkAfterContact(bool incoming,float depth,bool special){
    auto& p=practice;
    if(incoming){
        if(depth>0)p.breakSequence(roundTime);
        return;
    }
    if(!b.swingSerial||p.contactSwing==b.swingSerial)return;
    p.contactSwing=b.swingSerial;
    if(depth<0||special||b.throwing!=Throw::None||roundTime<p.resetUntil||b.breath<26||
       b.lung||!b.armed()||b.gear.weaponBroken||b.prone()||a.knock||a.trauma.falling()||
       p.links>=2||(p.links==1&&(b.breath<35||(!storyBoss(level)&&p.random.roll()>.48f+.48f*endlessSchool())))){
        p.breakSequence(roundTime);return;
    }
    // Re-angle on contact, recover in full, then step into the exposed line.
    ++p.links;p.side=-p.side;p.nextStep=roundTime+.92f;
    p.linkUntil=roundTime+fmaxf(b.cool,b.swing)+.44f;
}
#include "RivalExchange.inl"
void watchExchange(const Fighter& source,const Fighter& victim,float depth,bool special){
    if(!liveDuel())return;
    const bool incoming=&source==&a && &victim==&b;
    if(!incoming&&!(&source==&b && &victim==&a))return;
    // A measured blade can land elsewhere than its intended target.
    const int zone=depth>=0&&victim.touchSerial?victim.touch(victim.touchSerial).zone:source.target;
    if(incoming){
        learnCadence(source,zone);
        if(schooled())markOpening(source,depth,special);
    }
    if(combinationSchool())linkAfterContact(incoming,depth,special);
    practice.record(roundTime,incoming,source.contactMove(),zone,depth,special);
}
void turnRival(V old,float dt){
    if(!liveDuel()||old.len()<.9f)return;
    if(!b.swing){
        // A sidestep should leave the attacker facing the missed line.
        // Reacquire on the recovery step rather than snapping to the target.
        if(practice.plantUntil>0&&roundTime<practice.plantUntil+.23f){
            const float change=atan2f(dot(old.right(),b.face),dot(old,b.face));
            const float speed=roundTime<practice.plantUntil?2.7f:7.6f;
            const float turn=cap(change,-speed*dt,speed*dt);
            b.face=(old*cosf(turn)+old.right()*sinf(turn)).unit();
        }
        return;
    }
    if(b.turningCut()){
        if(!sureFooted()||!b.armed()||b.stun||b.broken||b.gear.weaponBroken)b.interrupt();
        else b.face=old;
        return;
    }
    if(nerve.withholding())return;
    // Once committed, a blade can follow a short step, not a full sidestep.
    const float change=atan2f(dot(old.right(),b.face),dot(old,b.face));
    const float bound=(b.swing>.38f?2.18f+1.46f*command():1.13f)*dt;
    const float angle=cap(change,-bound,bound);
    b.face=(old*cosf(angle)+old.right()*sinf(angle)).unit();
}
bool stepAside(bool horse){
    if(b.breath<22||b.lung||b.root||b.slow||b.locked||b.legLost||b.ankle||b.hop||
       b.trauma.limp>.55f||roundTime<practice.nextEvade)return false;
    V side=b.face.right()*practice.side;
    if(!safeStep(side,1.8f))side=side*(-1);
    if(!safeStep(side,1.8f))return false;
    b.block=false;b.parry=0;b.dashDir=side;b.dodge=.29f;b.breath-=14;
    practice.nextEvade=roundTime+(horse?1.52f:1.18f);
    practice.answerUntil=roundTime+.89f;
    think=.19f;
    return true;
}
bool coveredRetreat()const{
    return liveDuel()&&b.school==School::Secutor&&b.block&&b.canBlock()&&
        (nerve.move==DuelNerve::Move::GiveGround||nerve.move==DuelNerve::Move::Turn)&&
        dot(b.face,(a.p-b.p).unit())>.65f;
}
bool rivalReply(float dt,float distance){
    if(!liveDuel())return false;
    auto& p=practice;
    if(p.own!=equipmentKey(b)||p.other!=equipmentKey(a))
        p.reset(equipmentKey(b),equipmentKey(a),p.random.seed);
    if(recoveringWheel()){b.block=false;b.parry=0;return true;}
    const bool nearby=distance<(b.school==School::Slinger?14.5f:5.f);
    p.guardTime=a.block&&nearby?fminf(10.f,p.guardTime+dt):0.f;
    if(roundTime-p.lastStrike>3.5f)p.repeats=0;
    const float skill=ringSkill();
    const bool committed=a.swing>.38f&&!a.edgeClosed;
    const bool duel=schooled();
    if(!a.charging||a.swing){p.raised=false;p.sight={};}
    // At most one reaction roll per release. Only finished exchanges grant
    // a faster read. An early tap still beats a slow or tired guard.
    if(committed&&p.observed!=a.swingSerial){
        p.observed=a.swingSerial;p.replied=false;p.roll=p.random.roll();
        const bool seen=p.repeats>0&&p.lastMove==a.contactMove()&&roundTime-p.lastStrike<2.2f;
        const float pattern=!easyStory()&&seen?(p.repeats>=2?.037f:.018f):0.f;
        const float schooling=endlessSchool();
        const float settle=easyStory()?.32f:hardStory()?.16f:.19f-.073f*schooling;
        const float floor=hardStory()?.070f:.054f-.032f*schooling;
        p.readAt=roundTime+fmaxf(floor,settle-.10f*skill-pattern)+p.random.roll()*.035f*(1-.81f*schooling);
        // A trained guard keeps watching a familiar blade until the
        // reaction delay elapses, instead of starting a new swing halfway.
        if(duel&&seen&&p.roll<skill&&b.freeToAct()&&!b.charging&&
           distance<=a.strikeReach(b)+.23f&&seesThreat(distance))
            think=fmaxf(think,p.readAt-roundTime+.02f);
    }
    const bool shieldStep=coveredRetreat();
    if((nerve.withholding()&&!shieldStep)||!b.freeToAct()||b.prone()||b.trauma.falling()||think>2.f||
       opening>0||b.recoil>0||b.charging)return false;
    if(!shieldStep&&meetCadence(distance))return true;
    if(!shieldStep&&watchDraw(distance))return true;
    if(!shieldStep&&a.mounted&&a.speed>6.5f&&distance<2.5f+.22f*a.speed&&
       dot(a.stride,b.face)<-.91f&&distance>2.f&&stepAside(true))return true;
    if(!committed||p.replied||roundTime<p.readAt||distance>a.strikeReach(b)+.32f||
       dot(a.face,b.face)>-.24f)return false;
    const bool poleAnswer=extendedStory&&b.rank>=3&&!a.mounted&&a.school==School::Hoplomachus&&
        !a.gear.weaponBroken&&p.lastMove==Thrust&&a.contactMove()==Thrust;
    const bool learned=(p.repeats>=2&&p.lastMove==a.contactMove())||poleAnswer;
    const float chance=(easyStory()?.09f:hardStory()?.29f:.20f)+.63f*skill+
        (learned&&!easyStory()?.16f:0)+.225f*endlessSchool()+
        (duel&&(a.force>=.56f||presentation(a)==Leg)?.109f:0.f);
    const bool read=p.roll<=fminf(.94f+.058f*endlessSchool(),chance);
    if(read&&duel&&seesThreat(distance))return evadeOrCatch(distance,learned);
    p.replied=true;
    if(!read)return false;
    // Keep the trained shield available for a timed catch. Slip around
    // a repeated cut instead when the shield arm is nearly spent.
    const bool slip=(poleAnswer&&p.roll<.32f&&distance>2.14f)||
        (b.school==School::Thraex&&p.roll<.23f)||
        (learned&&p.roll<.32f&&(b.school!=School::Secutor||b.guard<45));
    if(!shieldStep&&(!b.canBlock()||b.guard<20||slip)&&stepAside(false))return true;
    if(!b.canBlock()||b.guard<12)return false;
    b.block=true;
    b.guardZone=learned&&a.cut==BladeLine::Free&&a.move!=Thrust&&!a.lowStrike()?p.lastZone:presentation(a);
    const float remaining=a.swing-.38f;
    const float catchRate=poleAnswer?.93f:learned?(shieldStep?1.15f:.76f):.37f;
    if(remaining<=.14f&&!b.cool&&p.roll<fminf(.78f,skill*catchRate)){
        b.parry=.145f;b.cool=.33f;
    }
    think=fmaxf(think,remaining+.055f);
    return true;
}
bool drawingGuard()const{
    // Masters first draw the guard out and return, as in the ranked duel.
    // If several measures pass unanswered, tap the shield instead of
    // circling forever. A slinger has no draw cycle and probes earlier.
    return card.ranked()&&b.rank==5&&b.school!=School::Slinger&&a.block&&
        practice.guardTime<(hardStory()?1.45f:7.f-6.57f*endlessSchool())&&!study.feint&&practice.answerUntil<=roundTime;
}
bool rivalTurn(float distance){
    if(!liveDuel()||think>0||!b.freeToAct()||b.prone()||b.trauma.falling())return false;
    auto& p=practice;
    const bool link=followingThrough();
    if(p.links&&(!link||distance>2.68f+b.weaponBonus()))p.breakSequence(roundTime);
    if(!p.links&&drawingGuard())return false;
    const float skill=ringSkill();
    const bool follow=study.feint||p.links;
    if(follow){study.feint=false;b.charging=0;}
    if(roundTime>=p.nextStep){
        p.side=p.random.roll()<.5f?-1.f:1.f;
        p.nextStep=roundTime+(hardStory()?.38f:easyStory()?1.12f:.61f)+.57f*p.random.roll();
    }
    orbit=p.side;
    const bool emptyGuard=p.guardTime>.64f+.33f*(1-skill);
    const bool punish=hasOpening(a)||p.answerUntil>roundTime;
    if(!b.armed()){
        // Survive the injury on the remaining shield. A shield shove is
        // possible at contact, never a strike with the departed weapon.
        if(b.canBlock()&&!b.cool&&!b.locked&&distance<1.4f&&b.breath>16){
            b.start(Bash,0,true);think=.66f;
        }else{b.block=b.canBlock()&&distance<2.4f;think=.17f;}
        return true;
    }
    const bool spear=b.school==School::Retiarius||b.school==School::Hoplomachus;
    const float weapon=b.weaponBonus();
    const float reach=2.35f+weapon+.08f;
    // Preserve the original net and stone windows, including their tell,
    // throw-hand checks, flight, dodge and shield interception.
    if(b.school==School::Slinger&&distance>2.8f){
        if(a.swing>.38f&&distance<a.reach()+.45f)return true;
        if(!emptyGuard||distance>=14.5f||b.cool>0||b.throwWait>0||missile.flying()||
           b.locked||b.root||b.breath<16.f||!bodyAllows(b,Swing))return false;
        b.target=Chest;
        b.start(Swing,.42f,true);
        b.throwing=Throw::Stone;
        think=b.wind+.12f;
        return true;
    }
    if(b.school==School::Retiarius&&distance>reach&&!emptyGuard)
        return a.swing>.38f&&distance<a.reach()+.45f;
    think=(hardStory()?.073f:easyStory()?.30f:.13f-.09f*endlessSchool())+
        .15f*(1-skill)+.095f*p.random.roll()*(1-.67f*endlessSchool());
    if(b.locked||b.root||distance>reach+.13f){
        b.block=false;return true;
    }
    const bool brace=b.canBlock()&&b.guard>=18;
    // Secutors train to keep a shield up through an incoming strike.
    // Cover an expected beat, not an uncommitted input. If the opponent
    // pauses or changes rhythm they can catch the reply instead.
    const bool pointDrill=extendedStory&&b.rank>=4&&a.school==School::Hoplomachus&&
        !a.mounted&&!a.gear.weaponBroken&&p.lastMove==Thrust&&p.repeats>=2;
    if(!follow&&brace&&(b.school==School::Secutor||pointDrill)){
        if(b.block&&a.swing>.38f&&!a.edgeClosed&&distance<a.strikeReach(b)+.27f){
            think=a.swing-.38f+.055f;return true;
        }
        if(expectsRepeat()&&(pointDrill||!a.cool)&&b.breath>21.f){
            b.block=true;b.guardZone=p.lastZone;think=.15f;return true;
        }
    }
    if(b.cool||b.breath<16.f){
        b.block=brace&&b.guard>36&&distance<2.45f;
        return true;
    }
    const auto hint=studying()?study.reader.suggestFor(roundTime,b,punish):ReadOpponent::Advice{};
    if(!p.links&&hint.tactic==ReadOpponent::Tactic::SwitchGuard&&brace){
        b.block=true;b.guardZone=hint.zone;return true;
    }
    // Show the wide cut when a defender camps behind a shield. The long
    // commitment can be punished or stepped out of. Later turns remain
    // opportunistic, so holding guard does not loop the same animation.
    if(!p.links&&combinationSchool()&&!p.wheelAt&&p.guardTime>1.52f&&!a.swing&&
       !a.charging&&startWheel(distance))return true;
    if(!follow&&!punish&&!easyStory()&&p.nextFeint<=roundTime&&distance<reach&&
       (hint.tactic==ReadOpponent::Tactic::Feint||p.denied>=2||
        (emptyGuard&&p.random.roll()<.45f)||(combinationSchool()&&p.random.roll()<.31f))){
        b.block=false;b.move=spear?Thrust:b.weapon?Swing:Slash;
        b.charging=.41f;b.finisher=false;study.feint=true;
        think=.23f+.14f*p.random.roll();
        p.nextFeint=roundTime+2.6f;p.denied=0;
        return true;
    }
    if(!follow&&schooled()&&!a.swing&&!a.charging&&roundTime>=p.wheelAt&&
       (emptyGuard||punish||fabsf(dot(a.stride,b.face.right()))*a.speed>1.17f||
        (b.swingSerial>0&&b.swingSerial%3==1))&&
       p.random.roll()<(emptyGuard?.55f:hardStory()?.45f:.29f)&&startWheel(distance))return true;
    const bool master=card.ranked()&&b.rank==5;
    // A shield held continuously can be tested with a non-finishing blow.
    // Only an actual opening permits the master's knockdown.
    const bool waitForOpening=master&&!combinationSchool()&&!punish&&!emptyGuard&&!follow;
    // A shield fighter under repeated pressure can offer a guarded
    // opening on the approach and retake the line once the blade passes.
    if(!follow&&!punish&&!emptyGuard&&brace&&p.lastStrike>0&&
       roundTime-p.lastStrike<1.55f&&p.random.roll()<.44f){
        b.block=true;b.guardZone=p.lastZone;return true;
    }
    if(waitForOpening||(!punish&&!follow&&!emptyGuard&&p.random.roll()>.44f+.47f*skill)){
        b.block=brace&&p.random.roll()<.41f+.41f*skill;
        if(b.block)b.guardZone=p.repeats>=2?p.lastZone:Chest;
        return true;
    }
    const float choice=p.random.roll();
    const bool close=distance<1.49f;
    int action=spear||distance>2.05f+weapon?Thrust:b.weapon?(choice<.48f?Swing:Smash):
        b.school==School::Thraex||choice<.51f?Slash:Thrust;
    const bool answerPoint=(b.school==School::Secutor||pointDrill)&&brace&&b.block&&p.repeats>=2&&
        p.answerUntil>roundTime&&!b.gear.weaponBroken&&distance>1.28f;
    // When the opponent binds the shaft, use the buckler to make room
    // for the next thrust. A lost guard or an injured arm removes the option.
    if(longStory()&&spear&&!brace&&distance<1.68f&&b.move!=Trip&&
       !a.legLost&&!a.slow&&bodyAllows(b,Trip)&&(p.repeats>=2||choice>.52f))action=Trip;
    else if(extendedStory&&spear&&brace&&distance<1.53f&&b.move!=Bash)action=Bash;
    else if(answerPoint)action=Thrust;
    else if(brace&&close&&(emptyGuard||(choice<.19f&&!master)))action=Bash;
    else if(!spear&&!master&&distance<1.93f+weapon&&choice>.86f&&!a.legLost&&
            (b.school!=School::Secutor||(!a.slow&&b.move!=Trip)))action=Trip;
    if(p.links){
        if(close&&brace&&a.block&&b.move!=Bash)action=Bash;
        else if(spear)action=Thrust;
        else if(b.weapon)action=b.move==Swing?Smash:Swing;
        else action=b.move==Slash||distance>1.96f+weapon?Thrust:Slash;
    }
    // The rival works the same haft at clinch distance. A bash or trip
    // already chosen above still takes priority over a weapon stroke.
    const bool shortGrip=action==Thrust&&b.intactPole()&&b.boundBy(a.p-b.p);
    if(shortGrip)action=Slash;
    if(!bodyAllows(b,action))return true;
    int zone=shortGrip?Arm:action==Trip?Leg:action==Bash?Chest:
        a.block?(a.guardZone==Leg?Head:Leg):
        punish&&choice<.62f?Head:choice<.28f?Arm:choice<.58f?Leg:Chest;
    if(p.links&&zone==b.target&&!a.block&&action!=Bash)zone=zone==Chest?Leg:Chest;
    if(!shortGrip)zone=exploitOpening(action,zone,choice);
    if((zone==Arm&&a.severed&&a.rightArmLost)||(zone==Leg&&a.bothLegsLost))zone=Chest;
    const float force=cap((longStory()?.50f:.22f+.60f*skill)+.20f*p.random.roll()+(punish?.08f:0));
    const float tired=b.exhaustion();
    b.target=zone;
    b.start(action,force,true);
    if(schooled())b.aimRivalPoint();
    b.cut=action==Bash?BladeLine::Free:action==Thrust?BladeLine::Point:
        zone==Head?BladeLine::High:zone==Leg?(p.side>0?BladeLine::LowLeft:BladeLine::LowRight):
        p.side>0?BladeLine::FromLeft:BladeLine::FromRight;
    b.finisher=master&&hasOpening(a);
    b.wind=.51f-.245f*skill+.072f*force+.16f*b.trauma.grip+.08f*b.trauma.dizzy+
        .17f*tired+(action==Smash?.075f:0)+(p.random.roll()-.5f)*.086f;
    // A point already chambered behind the shield needs less preparation.
    if(answerPoint)b.wind=fmaxf(.27f,b.wind-.065f);
    if(longStory()&&spear&&action==Thrust&&b.rank>=3&&p.denied>=1&&!tired)
        b.wind+=.18f+.12f*p.random.roll();
    if(longStory()&&punish&&!tired&&b.armed()&&!b.gear.weaponBroken)
        b.wind=fmaxf(.263f,b.wind-.046f);
    if(easyStory())b.wind+=.14f;
    if(hardStory()&&!tired){
        // Make the second beat quick and the third deliberately late. Never
        // shorten the heavy lift or erase an injury / exhaustion penalty.
        if(p.links==2)b.wind+=.12f;
        else if(p.links||punish)b.wind=fmaxf(.235f,b.wind-.061f);
        else if(!follow&&choice<.23f)b.wind+=.13f;
    }
    if(!tired&&combinationSchool()){
        const float fluency=endlessSchool();
        b.wind=fmaxf(.175f,b.wind-fluency*(p.links||punish?.131f:.097f));
    }
    if(b.overhandMace(action,b.cut))b.wind=fmaxf(b.wind,Fighter::MaceLift+Fighter::MaceFall);
    b.swing=b.wind+.38f;
    b.cool=b.swing+.54f-.29f*skill+.13f*p.random.roll()+.22f*tired;
    if(easyStory())b.cool+=.23f;
    if(hardStory()&&!tired){
        if(p.links==2)b.cool+=.25f;
        else b.cool=fmaxf(b.swing+.16f,b.cool-.12f);
    }
    if(!tired&&series==Series::Infinite)
        b.cool=fmaxf(b.swing+.11f,b.cool-.212f*endlessSchool());
    think=b.wind+.12f;
    return true;
}
V rivalTravel(V ordinary,float distance)const{
    if(!liveDuel()||nerve.move!=DuelNerve::Move::Watch||b.prone()||
       b.legLost||b.trauma.falling()||distance>5.f||b.school==School::Slinger||
       think>2.f||b.root||b.stun||b.broken||drawingGuard())return ordinary;
    const float skill=ringSkill();
    // A spinning strike plants the pivot foot. Do not orbit with the
    // moving chest axis while the blade travels through the back arc.
    if(b.turningCut())return {};
    V step{};
    if(playDistance(step,distance))return step;
    const bool close=practice.answerUntil>roundTime||practice.guardTime>.75f||hasOpening(a);
    const bool recovering=b.breath<23||b.guard<16||study.feint;
    // Close inside a spear after seeing the point. Attacking from the
    // flank or varying the line defeats this response. Never read input.
    if(extendedStory&&b.rank>=3&&!recovering&&b.school!=School::Hoplomachus&&
        b.school!=School::Retiarius&&a.school==School::Hoplomachus&&
        !a.mounted&&!a.gear.weaponBroken&&practice.lastMove==Thrust&&
        roundTime-practice.lastStrike<1.86f&&distance<3.4f){
        const V flank=b.face.right()*practice.side;
        const float press=cap((distance-1.14f)*6.f,0,3.5f+skill);
        return b.face*press+(safeStep(flank,.68f)?flank*1.42f:V{});
    }
    if(longStory()&&b.school==School::Retiarius&&practice.denied>0&&distance<2.74f&&
       !b.gear.weaponBroken&&!recovering&&b.breath>24){
        const V wing=b.face.right()*practice.side;
        if(safeStep(wing,.89f))return wing*2.84f+b.face*(distance-2.36f);
    }
    const bool measure=b.school==School::Secutor&&expectsRepeat();
    const bool longPoint=(traceMelee||extendedStory)&&!b.gear.weaponBroken&&
        (b.school==School::Hoplomachus||b.school==School::Retiarius);
    // A net fighter needs room to turn the trident. Make an early
    // withdrawal on the line, keeping the bridge edge out of the step.
    const bool netter=longStory()&&longPoint&&b.school==School::Retiarius;
    const bool press=followingThrough()&&!recovering;
    const bool withdrawal=hardStory()&&!press&&!b.swing&&!close&&
        (recovering||practice.resetUntil>roundTime||practice.denied>0);
    const float desired=longPoint?(netter?2.47f:2.26f)+(recovering?.20f:0.f):
        meleeSpacing(b)+study.tendency+(recovering?.43f:measure?.39f:close?-.17f:.15f);
    const float pace=2.18f+skill*1.17f;
    const float target=desired+(withdrawal?.39f:press&&!longPoint?-.22f:0.f);
    float forward=cap((distance-target)*5.f,-pace*(netter?.91f:.69f),pace);
    const float flankSpeed=easyStory()?.58f:hardStory()?(b.swing?1.18f:press?1.62f:1.88f):1.f;
    const float side=practice.side*flankSpeed*(b.school==School::Thraex?1.13f:netter?1.17f:.68f);
    if(forward<0&&!safeStep(b.face*(-1),.67f))forward=0;
    const V flank=b.face.right()*side;
    return b.face*forward+(safeStep(flank.unit(),.60f)?flank:V{});
}
