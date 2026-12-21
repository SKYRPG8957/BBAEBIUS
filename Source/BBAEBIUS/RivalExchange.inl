// Single-opponent footwork. The only pre-release cue is the visible raised
// weapon. Input, camera, queue and the eventual collision are never sampled.
bool schooled()const{
    return liveDuel()&&!a.mounted&&b.school!=School::Slinger&&
        (hardStory()||(longStory()&&!easyStory()&&b.rank>=3)||
         (series==Series::Infinite&&level>=5));
}
bool sureFooted()const{
    return !b.lung&&!b.root&&!b.slow&&!b.locked&&!b.legLost&&!b.ankle&&!b.hop&&
        !b.knock&&!b.prone()&&!b.trauma.falling()&&b.trauma.limp<=.55f;
}
bool seesThreat(float range)const{
    if(range<.1f||range>2.9f+a.weaponBonus())return false;
    const V to=(b.p-a.p).unit();
    return dot(b.face,to)<-.42f&&dot(a.face,to)>.5f;
}
// One appraisal per visible draw. A player can bait this step by cancelling,
// delaying release, or changing the line. Never slide out of a committed cut.
bool readDraw(float range){
    auto& p=practice;
    if(!a.charging||a.swing){p.raised=false;return false;}
    if(p.raised||a.charging<.22f||a.chamber<.65f||
       !seesThreat(range)||b.breath<22||!sureFooted())return false;
    p.raised=true;
    const float choice=p.random.roll(),skill=ringSkill();
    if(choice>skill*(hardStory()?.94f:.78f))return false;
    if(p.links){
        // Break a rehearsed follow-up only if pressure warrants it.
        if(!hardStory()||(!p.repeats&&b.guard>34)||choice>.52f)return false;
        p.breakSequence(roundTime);
    }
    const bool point=a.cut==BladeLine::Point||a.cut==BladeLine::High;
    if(point||a.cut==BladeLine::Free)p.side=p.random.roll()<.5f?1.f:-1.f;
    else p.side=a.cut==BladeLine::FromRight?1.f:-1.f;
    // After observing a real swing, a fighter under pressure may commit
    // early. Holding the weapon instead of releasing can bait this step.
    const bool pressured=p.repeats>0&&roundTime-p.lastStrike<2.4f;
    if(pressured&&(point||range>=1.95f+a.weaponBonus())&&range<a.reach()+.22f&&
       choice<skill*(p.repeats>=2?.64f:.42f)&&
       slipLine(point))return true;
    if(nerve.pushing())nerve.settle(.52f);
    p.nextStep=roundTime+.64f;
    p.retreat=roundTime+(point?.32f:.47f);
    p.reenter=p.retreat+.32f;
    const bool shield=b.canBlock()&&b.guard>24;
    b.block=shield&&choice>.34f;
    if(b.block)b.guardZone=a.cut==BladeLine::High?Head:
        a.lowStrike()||a.cut==BladeLine::LowLeft||a.cut==BladeLine::LowRight?Leg:Chest;
    think=fmaxf(think,.39f+.11f*p.random.roll());
    return true;
}
// A lateral pass clears a point, a diagonal retreat clears a wide sweep.
// Both consume the same stamina and run through the player's evade animation.
// Probe the whole step (including the braking margin) on both sides.
bool slipLine(bool straight){
    auto& p=practice;
    if(!sureFooted()||!b.freeToAct()||b.breath<24||roundTime<p.nextEvade)return false;
    const V wing=b.face.right()*p.side;
    V step{};
    for(float sign:{1.f,-1.f}){
        const V option=(wing*sign+b.face*(straight?.09f:-1.45f)).unit();
        if(!safeStep(option,1.72f))continue;
        p.side*=sign;step=option;break;
    }
    if(step.len()<.9f)return false;
    study.feint=false;b.charging=0;b.parry=0;b.block=false;
    b.dashDir=step;b.dodge=.265f;b.breath-=14;
    p.nextEvade=roundTime+1.18f+.52f*p.random.roll();
    p.nextStep=roundTime+.69f;p.retreat=0;p.reenter=roundTime+.94f;
    p.predict=-1;think=.21f;
    return true;
}
bool evadeOrCatch(float range,bool learned){
    auto& p=practice;
    const bool point=a.move==Thrust||a.cut==BladeLine::High||a.move==Smash;
    const bool shield=b.canBlock()&&b.guard>17;
    const float skill=ringSkill(),left=a.swing-.38f;
    // Long mace wind-ups must not exhaust the dodge window before contact.
    if(left>.161f){
        p.readAt=roundTime+left-.142f;
        if(shield){b.block=true;b.guardZone=a.cut==BladeLine::High?Head:Chest;}
        think=fmaxf(think,left);
        return true;
    }
    p.replied=true;
    const float agility=b.school==School::Thraex?.14f:b.school==School::Secutor?-.12f:0;
    const bool edge=range>a.strikeReach(b)-.43f;
    const float prefer=.33f+agility+(point?.14f:edge?.23f:0)+(learned?.19f:0);
    const float choice=p.random.roll();
    if((!shield||choice<prefer)&&slipLine(point))return true;
    if(!shield)return false;
    if(nerve.pushing())nerve.settle(.34f);
    b.block=true;
    b.guardZone=a.lowStrike()||a.cut==BladeLine::LowLeft||a.cut==BladeLine::LowRight?Leg:
        a.cut==BladeLine::High?Head:a.move==Thrust?a.pointZone():learned?p.lastZone:Chest;
    const float catchRate=skill*(learned?.89f:.58f);
    if(!b.cool&&left<=.145f&&p.random.roll()<catchRate){
        b.parry=.145f;b.cool=.33f;
    }
    think=fmaxf(think,left+.085f);
    return true;
}
// A return is earned by an actual miss or shield contact. The short window
// outlives a sidestep, but never a second incoming swing or an injury.
void markOpening(const Fighter& source,float depth,bool timely){
    auto& p=practice;
    p.counter=0;
    if(depth>0||!source.swingSerial||b.swing||b.stun||b.trauma.falling()||b.knock||
       (a.p-b.p).len()>3.75f||!b.armed()||b.gear.weaponBroken)return;
    // A retreat behind the shield earned a clean deflection. Stop giving
    // ground and use it, without overriding flight, a collapse or a stagger.
    if(timely&&depth==0&&b.canBlock()&&b.breath>=24&&
       (nerve.move==DuelNerve::Move::GiveGround||nerve.move==DuelNerve::Move::Turn))
        nerve.settle(.86f);
    p.counter=source.swingSerial;
    p.counterAt=roundTime+(timely?.084f:.117f)+.065f*p.random.roll();
    p.retreat=0;p.reenter=roundTime+.73f;
    p.nextStep=p.reenter;
    think=fminf(think,p.counterAt-roundTime);
}
bool counterStep(float range){
    auto& p=practice;
    if(!p.counter)return false;
    if(!schooled()||a.swingSerial!=p.counter||roundTime>=p.reenter||b.swing||b.recoil>.22f||
       b.stun||b.broken||b.trauma.falling()||!b.armed()||b.gear.weaponBroken||b.prone()||
       b.knock||b.root||b.locked||nerve.withholding()||opening>0||a.trauma.falling()||a.knock){
        p.counter=0;return false;
    }
    if(roundTime<p.counterAt||b.recoil||!b.freeToAct()||b.cool)return true;
    if(b.breath<22||b.lung||range>2.38f+b.weaponBonus()||
       dot(b.face,(a.p-b.p).unit())<.81f)return false;
    const bool close=range<1.56f;
    const int action=close&&a.block&&b.canBlock()?Bash:b.intactPole()?
        (b.boundBy(a.p-b.p)?Slash:Thrust):b.weapon?Swing:
        (range>1.86f+b.weaponBonus()||a.move==Slash)?Thrust:Slash;
    if(!bodyAllows(b,action)||range>(action==Bash?1.47f:action==Thrust?2.38f:2.1f)+
       (action==Bash?0.f:b.weaponBonus()))return false;
    p.counter=0;study.feint=false;b.charging=0;
    b.target=action==Bash?Chest:a.block&&a.guardZone!=Leg&&!a.legLost?Leg:
        a.stun||a.broken?Head:action==Thrust?Chest:Arm;
    if(b.target==Arm&&a.rightArmLost&&a.severed)b.target=Chest;
    b.start(action,storyCharge(.53f),true);
    b.aimRivalPoint();
    b.cut=action==Bash?BladeLine::Free:action==Thrust?BladeLine::Point:
        b.target==Head?BladeLine::High:b.target==Leg?BladeLine::LowLeft:
        p.side>0?BladeLine::FromRight:BladeLine::FromLeft;
    b.wind=.244f+(1.f-ringSkill())*.122f+.067f*p.random.roll()+
        .16f*b.trauma.grip+.08f*b.trauma.dizzy+.17f*b.exhaustion();
    b.swing=b.wind+.38f;b.cool=b.swing+.214f+.12f*p.random.roll();
    think=b.wind+.14f;p.answerUntil=0;
    return true;
}
// The blade follows the real body through one turn. It is a punishable,
// stamina-heavy horizontal cut, not an area attack or a second damage event.
bool recoveringWheel()const{
    return !b.swing&&roundTime<practice.plantUntil&&liveDuel();
}
bool startWheel(float range){
    auto& p=practice;
    if(!schooled()||roundTime<2.6f||roundTime<p.wheelAt||!sureFooted()||
       b.intactPole()||b.gear.weaponBroken||b.breath<47||b.trauma.dizzy>.26f||
       !b.freeToAct()||b.cool||b.charging||b.recoil||b.stun||!b.armed()||
       opening||nerve.withholding()||a.trauma.falling()||a.prone()||
       range<1.18f||range>2.09f+b.weaponBonus()||dot(b.face,(a.p-b.p).unit())<.87f||
       !safeStep(b.face,.46f))return false;
    const int action=b.weapon?Swing:Slash;
    if(!bodyAllows(b,action))return false;
    b.target=Chest;b.start(action,storyCharge(.68f),true);
    b.wheel=p.side<0?-1:1;
    b.cut=b.wheel<0?BladeLine::FromRight:BladeLine::FromLeft;
    b.wind=.716f+.097f*p.random.roll()+.17f*b.trauma.grip+.1f*b.trauma.dizzy;
    b.swing=b.wind+.38f;b.cool=b.swing+.43f;
    b.breath-=8;
    think=b.wind+.24f;
    p.plantUntil=roundTime+b.swing+.365f;
    p.wheelAt=roundTime+6.7f+2.8f*p.random.roll();
    p.breakSequence(roundTime+.68f);
    return true;
}
// Work just inside the head of the pole on approach. After a missed cut
// make the pursuer chase briefly, then reclaim the line instead of fleeing.
bool playDistance(V& velocity,float range)const{
    const auto& p=practice;
    if(!schooled()||!sureFooted()||b.swing||b.evading()||b.locked||opening>0)return false;
    const bool pole=b.intactPole();
    const bool leaving=p.retreat>roundTime;
    const bool chase=!leaving&&p.reenter>roundTime;
    const bool recover=!followingThrough()&&(b.breath<24||b.guard<15||
        (b.cool>0&&p.resetUntil>roundTime));
    if(!pole&&!leaving&&!chase&&!recover)return false;
    const float gap=leaving?(pole?2.95f:2.52f):pole?(recover?2.84f:2.36f):
        chase?(b.weapon?1.45f:1.63f):2.39f;
    const float approach=cap(dot(a.stride,b.face)*-a.speed,0,4);
    const float drive=cap((range-gap)*5.6f-((pole||leaving)&&!chase?.53f*approach:0),
        leaving||recover?-3.34f:-2.69f,chase?4.32f:3.34f);
    const V flank=b.face.right()*p.side;
    const float crossSpeed=leaving?2.58f:recover?1.91f:chase?.65f:1.53f;
    for(float sign:{1.f,-1.f,0.f}){
        const V step=b.face*drive+flank*(sign*crossSpeed);
        if(step.len()>.05f&&safeStep(step.unit(),.96f)){
            velocity=step;return true;
        }
    }
    return false;
}
