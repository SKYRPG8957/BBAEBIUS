// Included inside Game. Training is continuous beyond the fifth rank. Use the
// complete itinerary, even after the small fixture counter has rolled over.
// Each gain costs more fights than the previous one. No damage multiplier.
float endlessSchool()const{
    if(!extendedStory||series!=Series::Infinite||boutNumber()<=5)return 0;
    const float bouts=float(boutNumber()-5);
    return bouts/(bouts+13.f);
}
bool combinationSchool()const{return hardStory()||endlessSchool()>=.26f;}
float command()const{return hardStory()?.79f:endlessSchool();}

static int presentation(const Fighter& seen){
    const auto line=seen.cut;
    if(seen.lowStrike()||line==BladeLine::LowLeft||line==BladeLine::LowRight)return Leg;
    if(line==BladeLine::Point||(seen.swing&&seen.move==Thrust))return seen.pointZone();
    return line==BladeLine::High||seen.posture.airborne()?Head:Chest;
}
static float presentedSide(BladeLine line,float prior){
    switch(line){
    case BladeLine::LowRight:case BladeLine::FromRight:
    case BladeLine::ChopRight:case BladeLine::RiseRight:return 1;
    case BladeLine::LowLeft:case BladeLine::FromLeft:
    case BladeLine::ChopLeft:case BladeLine::RiseLeft:return -1;
    default:return prior;
    }
}
// A guard's height is a pose, never an extra collision flag. The blade
// still has to meet the moving shield. Preserve an independent fear pose.
void setGuardHeight(float dt){
    if(!liveDuel())return;
    auto& pose=b.posture;
    const bool mobile=canLower(b)&&!pose.airborne()&&!pose.sliding();
    const bool lower=mobile&&b.block&&b.canBlock()&&b.guardZone==Leg&&!b.swing;
    pose.duck=mobile?cap(pose.duck+dt*(lower?7.1f:-5.8f)):0.f;
    pose.pose.duck=fmaxf(nerve.sink(),.76f*CombatStep::ease(pose.duck));
}
bool watchDraw(float range){
    auto& p=practice;
    auto& sight=p.sight;
    if(!a.charging||a.swing||a.mounted||easyStory()||!seesThreat(range)||
       !sureFooted()||b.breath<18||b.school==School::Slinger)return false;
    const int height=presentation(a);
    const float skill=ringSkill(),drill=command();
    const bool trained=schooled();
    if(!trained&&height!=Leg)return false;
    if(a.charging<.14f||a.chamber<.44f)return false;
    // Reassess an actual change of line only after the shoulders settle.
    // A feint just before release retains the old reply. The same random
    // choice is used for the entire draw at all update rates.
    if(!p.raised){
        if(a.charging<.237f-.071f*drill||a.chamber<.68f)return false;
        p.raised=true;
        sight={};sight.decision=p.random.roll();
    }
    if(sight.pending!=height||sight.axis!=a.cut){
        sight.pending=height;sight.axis=a.cut;
        sight.after=sight.guard<0?roundTime:roundTime+.114f-.061f*drill;
    }
    const bool heavy=a.charging>=.61f;
    if(sight.guard==height&&sight.line==a.cut&&(!heavy||sight.loaded))return false;
    if(roundTime<sight.after||a.chamber<.61f)return false;
    const bool correction=sight.guard>=0&&(sight.guard!=height||sight.line!=a.cut);
    sight.guard=height;sight.line=a.cut;sight.loaded=heavy;
    const bool low=height==Leg;
    const float chance=fminf(.993f,skill*(.75f+.21f*drill)+(low?.12f:0)+
        (heavy?.18f:0)+(p.repeats>=2?.11f:0)-.07f*correction);
    if(sight.decision>chance||range>a.reach()+.66f)return false;
    if(p.links){
        if(!combinationSchool()||(!low&&!p.repeats&&b.guard>34)||sight.decision>.68f)return false;
        p.breakSequence(roundTime);
    }
    const bool point=a.cut==BladeLine::Point||a.cut==BladeLine::High;
    if(!correction&&!heavy&&(point||a.cut==BladeLine::Free))
        p.side=p.random.roll()<.5f?1.f:-1.f;
    p.side=presentedSide(a.cut,p.side);
    if(nerve.pushing())nerve.settle(.52f);
    const bool shield=b.canBlock()&&b.guard>(heavy?23:16);
    const bool risk=low||heavy||p.repeats>=2;
    const bool leave=!shield||sight.decision<(low?.21f:heavy?.35f:.28f);
    // Step away from a sweep. Go across a thrust instead. A committed
    // evasion is reserved for the release unless a repeated swing is due.
    if(!sight.moved&&p.repeats>=2&&p.predict>0&&p.predict-roundTime<.15f&&
        p.predict>roundTime&&leave&&slipLine(point&&!low)){
        sight.moved=true;return true;
    }
    p.nextStep=roundTime+.58f;
    if(leave||!risk||range<1.47f){
        p.retreat=roundTime+(low?.42f:point?.32f:.47f);
        p.reenter=p.retreat+.32f;
    }else if(correction||heavy){
        p.retreat=p.reenter=0;
    }
    b.block=shield&&(risk||!leave);
    if(b.block)b.guardZone=height;
    think=fmaxf(think,heavy?.30f:.41f);
    return true;
}
// Avoid intact metal if a second line is already open. Learn this from
// missing equipment and visible wear, with a chance to finish a cracked
// fitting. Blunt attacks can already transmit impulse through the shell.
int exploitOpening(int action,int intended,float choice)const{
    if(!combinationSchool()||action==Trip||action==Bash||a.mounted||
       (action!=Slash&&action!=Thrust)||choice>.61f+.34f*command())return intended;
    if(a.block&&a.canBlock()){
        if(a.guardZone==Leg)return Head;
        if(!a.legLost)return Leg;
    }
    if(!a.headLost&&!a.lowStrike()&&(a.bareHead||a.armorBroken(Head))&&
       (choice<.45f||practice.links||a.broken||a.stun))return Head;
    int aim=intended;float weakness=.19f;
    for(int slot=0;slot<6;++slot){
        const int zone=slot==0?Head:slot==1?Chest:slot<4?Arm:Leg;
        const bool right=(slot&1)!=0;
        if((zone==Head&&a.lowStrike())||(zone==Arm&&a.lostArm(right))||
           (zone==Leg&&a.lostLeg(right)))continue;
        const float wear=a.armorWear(zone,right);
        if(wear>weakness){aim=zone;weakness=wear;}
    }
    return aim;
}
