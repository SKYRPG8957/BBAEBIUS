// Included inside Sand::Game. The shop is allowed to skip a trial. A choice
// belongs to this visit and only the next fight, never to the equipment save.
struct TrialState {
    int pending=-1,active=-1;
    bool answered=false;
    // A champion trains one discipline for the next ten fights. Scope the
    // lifetime to the 64-bit ordinal so a replay or rollover cannot extend it.
    int discipline=0;
    unsigned long long through=0;
} trials;
int trialBonus=0;
unsigned long long circuitBase=0;
unsigned long long boutNumber()const{return circuitBase+unsigned(level);}
unsigned long long totalWins()const{
    return boutNumber()-1+(phase==Champion||phase==Reward);
}

int trialOffer()const{
    if(series!=Series::Infinite||phase!=Reward||level<1||trials.answered||
       purse.paidBout!=boutId)return -1;
    const auto n=boutNumber();
    if(extendedStory&&n%10==0)return 5;
    if(n%5!=1&&n%5!=3)return -1;
    const auto visit=(n/5)*2+(n%5==3);
    // Change the first event of each new circuit without consecutive repeats.
    return int((visit+2*(visit/5))%5);
}
int addPrize(int amount){
    const int room=Armorer::MaxGold-purse.gold;
    const int credit=room<amount?room:amount;
    purse.gold+=credit;
    return credit;
}
bool chooseTrial(int choice){
    const int offer=trialOffer();
    if(offer<0||choice<0||choice>2)return false;
    trials.answered=true;
    if(offer==5){
        trials.discipline=choice==2?0:1+choice;
        trials.through=boutNumber()+10;
        return true;
    }
    if(choice==2)return true;
    trials.pending=2*offer+choice;
    if(trials.pending==4)addPrize(45);
    return true;
}
void beginTrial(){
    trialBonus=0;
    if(series!=Series::Infinite||boutNumber()>trials.through)trials.discipline=0;
    trials.active=series==Series::Infinite?trials.pending:-1;
    trials.pending=-1;
    trials.answered=false;
    switch(trials.active){
        case 2:card.school=School::Thraex;break;
        case 3:card.school=School::Hoplomachus;break;
        case 8:card.venue=Venue::Bridge;break;
        case 9:card.venue=Venue::Arena;break;
        default:break;
    }
}
void seasonTrial(){
    const int setting=climate.forced;
    if(circuit.bill==Bill::Tempest&&setting<0)climate.forced=Climate::Storm;
    if(trials.active==6)climate.forced=Climate::Clear;
    if(trials.active==7)climate.forced=Climate::Storm;
    climate.season(level);
    climate.forced=setting;
}
void trainForTrial(){
    switch(trials.active){
        case 0:a.hp=a.maxHp*=1.12f;a.power*=.92f;break;
        case 1:a.hp=a.maxHp*=.92f;a.power*=1.12f;break;
        case 4:a.hp=a.maxHp*=.88f;break;
        default:break;
    }
}
void settleVictory(){
    if(purse.paidBout==boutId)return;
    purse.settle(boutId,level,card.teams());
    // Keep the shop receipt and the one-time prize separate. A guarded
    // contact does not count as a wound, but actual HP loss does.
    if(trials.active==5&&hurtHero==0&&a.hp>=a.maxHp)trialBonus=addPrize(120);
    if(trials.active==8)trialBonus=addPrize(65);
    if(wonBounty())circuit.paid=addPrize(circuit.bounty);
}
float weaponMultiplier(int tier)const{
    // Keep the first five upgrades intact. The next eight add one more
    // effective tier; even a maxed weapon cannot buy thousands of free hits.
    const float extra=float(tier)-5.f;
    if(series!=Series::Infinite||extra<=0)return 1.f+.19f*float(tier);
    return 1.f+.19f*(5.f+2.f*extra/(8.f+extra));
}
float armorReserve(int tier)const{
    if(tier<=6)return 0;
    const float extra=float(tier)-6.f;
    return series==Series::Infinite?12.f*extra/(1.f+.18f*extra):12.f*extra;
}
void nextBout(){
    // Keep stage, class and weather cycles intact when passing INT_MAX.
    // The public ordinal continues in 64 bits. level remains a safe index
    // for the many existing int-based encounter adapters.
    if(level==2147483647){level-=30;circuitBase+=30;}
    ++level;
    round();
}
