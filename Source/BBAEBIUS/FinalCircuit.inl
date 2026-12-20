// Inside Game. A fixture describes the venue, while the purse and the
// optional contract remain local to this run. Never change a saved replay.
enum class Bill { None, Sand, Sprint, Crossing, Counter, Lances, Hunt, Cohorts, Tempest, Duel, Champion };
struct Circuit {
    Bill bill=Bill::None;
    int bounty=0,paid=0;
    unsigned hits=0;
    float deadline=0,chainTime=-9.f,flashUntil=0;
    int lastSlot=-1,lastAction=-1,lastZone=-1,chain=0;
    bool rider=false;
} circuit;

float laurel(const Fighter& attacker,const Fighter& target,int action,int zone)const{
    if(&attacker!=&a||series!=Series::Infinite||!trials.discipline||target.mounted||action==Net)return 1;
    if(trials.discipline==1)return opening>0&& &target==&b?1.28f:1.f;
    const bool different=action!=circuit.lastAction||zone!=circuit.lastZone;
    return circuit.lastSlot==target.slot&&different&&roundTime-circuit.chainTime<=2.25f?1.18f:1.f;
}
void recordLaurel(const Fighter& target,int action,int zone,float bonus){
    if(series!=Series::Infinite||!trials.discipline)return;
    circuit.lastSlot=target.slot;circuit.lastAction=action;circuit.lastZone=zone;circuit.chainTime=roundTime;
    if(bonus>1){
        circuit.flashUntil=roundTime+1.1f;
        if(trials.discipline==2)circuit.chain=circuit.chain<99?circuit.chain+1:99;
    }else circuit.chain=0;
}
void arrangeCard(){
    circuit={};
    if(!field||!extendedStory)return;
    if(longStory()){
        // First learn with four allies. Later, meet a lone mounted spearman.
        circuit.rider=card.teams()||level==12;
        return;
    }
    if(series!=Series::Infinite)return;
    const auto n=boutNumber(),lap=(n-1)/10;
    // Keep the first and tenth fights as bookends. Rotate the interior
    // independently of the six-school deck, including after int rollover.
    constexpr Bill program[]={Bill::Sprint,Bill::Crossing,Bill::Counter,Bill::Lances,
                              Bill::Hunt,Bill::Cohorts,Bill::Tempest,Bill::Duel};
    const int slot=int((n-1)%10);
    circuit.bill=slot==0?Bill::Sand:slot==9?Bill::Champion:program[(slot-1+3*(lap%8))%8];
    switch(circuit.bill){
        case Bill::Sprint:circuit.deadline=32.f;circuit.bounty=65;break;
        case Bill::Crossing:card.venue=Venue::Bridge;circuit.bounty=55;break;
        case Bill::Counter:card.school=School::Secutor;circuit.bounty=85;break;
        case Bill::Lances:card.school=lap%2?School::Murmillo:School::Hoplomachus;
            circuit.rider=true;circuit.bounty=90;break;
        case Bill::Hunt:card.school=lap%2?School::Retiarius:School::Slinger;
            circuit.deadline=40.f;circuit.bounty=70;break;
        case Bill::Cohorts:card.venue=Venue::Teams;card.school=School::Retiarius;
            circuit.rider=true;circuit.bounty=100;break;
        case Bill::Tempest:card.school=School::Thraex;circuit.bounty=85;break;
        case Bill::Duel:card.school=lap%2?School::Hoplomachus:School::Murmillo;
            circuit.bounty=100;break;
        case Bill::Champion:{
            constexpr School champions[]={School::Secutor,School::Hoplomachus,School::Thraex,
                                          School::Retiarius,School::Murmillo};
            card.school=champions[lap%5];
            circuit.bounty=150;break;
        }
        default:break;
    }
}

void reconcileContract(){
    // The player's explicit wager takes precedence over the scheduled venue.
    if(trials.active==8||trials.active==9){
        circuit.bill=Bill::None;circuit.rider=false;circuit.bounty=0;circuit.deadline=0;
    }
    if(circuit.bill==Bill::Tempest&&trials.active!=7&&
       (trials.active==6||climate.forced==Climate::Clear||climate.forced==Climate::Winter))circuit.bill=Bill::Duel;
}
bool wonBounty()const{
    if(circuit.bounty<=0||a.hp<=0||b.hp>0||standing(false)>0)return false;
    switch(circuit.bill){
        case Bill::Sprint:case Bill::Hunt:return roundTime<=circuit.deadline;
        case Bill::Counter:return roundParries>0;
        case Bill::Lances:return a.mounted&&opposing.hits==3;
        case Bill::Cohorts:return standing(true)>=2;
        case Bill::Tempest:return circuit.hits>=2;
        case Bill::Duel:return a.hp>=.5f*a.maxHp;
        case Bill::Champion:case Bill::Crossing:return true;
        default:return false;
    }
}
void tuneCard(){
    if(!extendedStory||!field||!card.ranked())return;
    if(longStory()){
        // Fixed budgets, independent of player purchases. Give the first
        // two wounds breathing room, then scale the guards between bosses.
        struct Budget {float life,damage,ward;};
        constexpr Budget plan[]={
            {.98f,.932f,.12f},{1.04f,.955f,.13f},{1.13f,1.085f,.11f},{1.11f,.99f,.14f},
            {1.25f,1.17f,.13f},{1.09f,1.01f,.16f},{1.00f,.91f,.08f},{1.03f,.96f,.12f},
            {1.16f,1.04f,.14f},{1.15f,1.06f,.16f},{1.21f,1.09f,.19f},{1.13f,1.02f,.13f},
            {1.24f,1.11f,.16f},{1.29f,1.17f,.19f},{1.20f,1.13f,.17f},{1.21f,1.12f,.21f},
            {1.26f,1.16f,.215f},{1.32f,1.185f,.26f}};
        static_assert(sizeof(plan)/sizeof(*plan)==NoonLength);
        const auto& p=plan[level<1?0:level>NoonLength?NoonLength-1:level-1];
        b.hp=b.maxHp*=p.life;b.power*=p.damage;b.armor=p.ward;
        if(!circuit.rider&&b.rank<5){
            // Equipment gains start to compound after the fifth purse.
            // Grow pressure there without scaling against the player's kit.
            const float later=cap((level-3)/7.f);
            if(b.school==School::Secutor&&storyBoss(level)){
                b.power*=1.055f;b.armor+=.024f;
            }else{
                b.power*=1.055f+.116f*later;
                b.armor+=.022f+.042f*later;
            }
        }
    }else if(series==Series::Infinite){
        if(circuit.bill==Bill::Champion){b.hp=b.maxHp*=1.14f;b.power*=1.07f;}
        if(circuit.bill==Bill::Counter)b.guardZone=Arm;
        if(card.teams()){
            // Five independent duels, no sudden jump to four master finishers.
            for(auto& lane:lanes){
                const int grade=card.rank>3?card.rank-1:card.rank;
                train(lane.rival,grade,lane.rival.school,lane.rival.slot);
                train(lane.ally,grade>2?3:2,lane.ally.school,lane.ally.slot);
            }
        }
    }
    if(circuit.rider&&!card.bridge()){
        b.mounted=a.mounted;
        const float offset=boutId&1?-.72f:.72f;
        b.p.y=offset;a.p.y=-offset;parked=a.p;
        enemyYaw=atan2f(b.face.y,b.face.x);enemyPark=b.p;
        passSide=offset>0?1.f:-1.f;
    }
}
