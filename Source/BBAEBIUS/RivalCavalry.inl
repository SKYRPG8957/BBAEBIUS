// Included in Game. Both principals use the same gait, footing, attack and
// ejection rules. A horse is never transferred to a different fighter slot.
MountState opposing;
V enemyPark{};
float enemyYaw=0,passSide=1,passTime=0;
bool enemyRest=false;
void (*horsePairContact)(Game&)=nullptr;
bool enemyHorseVisible()const{return field&&!card.bridge()&&(b.mounted||opposing.fled);}
float enemyHorseSpeed()const{return b.mounted?b.speed:opposing.fled?opposing.escapeSpeed:0;}
static float seatWeight(const Fighter& rider,const MountState& animal){
    if(rider.mounted)return 1;
    if(!animal.fled)return 0;
    const float u=cap(animal.escapeAge/.42f);
    return 1-u*u*(3-2*u);
}
void unseat(Fighter& rider,MountState& animal,V incoming){
    const bool other=&rider==&b;
    V& velocity=other?drift:travel;
    (other?enemyPark:parked)=rider.p;
    (other?enemyRest:parkedHorse)=false;
    (other?enemyYaw:horseYaw)=atan2f(rider.face.y,rider.face.x);
    animal.fled=true;
    animal.escapeSpeed=fminf(10,fmaxf(0,dot(velocity,rider.face)));
    const V side=rider.face.right()*(dot(incoming,rider.face.right())<0?-1.f:1.f);
    const V away=(rider.face-side*.65f).unit();
    const V exit=(away-rider.p*(1.14f/radius())).unit();
    animal.refuge=(exit.len()>.5f?exit:away*(-1.f))*(radius()-5.f);
    rider.mounted=false;velocity={};
    if(other){think=.85f;opposing.intent={};passTime=0;study.feet.cancel();}
    else {pendingAttack=0;bufferTime=dashBuild=0;mountDelay=.9f;}
    rider.push=(side+rider.face*cap(rider.speed/Gallop)*.5f).unit();
    if(rider.hp>0){
        rider.topple(.52f);rider.trauma.impulse=rider.push*5.1f;
    }
    rider.speed=0;
}
bool mountHit(Fighter& victim,V incoming,bool frontal,int action){
    const bool other=&victim==&b;
    if((!other&& &victim!=&a)||victim.hp<=0)return false;
    auto& animal=other?opposing:mount;
    if(animal.fled)return animal.escapeAge==0&&(!other||victim.slot==0);
    if(!victim.mounted||victim.guarding(frontal)||victim.dodge>.08f)return false;
    ++animal.hits;animal.startled=.46f;
    if(action==Net)animal.snare=1.f;
    V& velocity=other?drift:travel;
    velocity=velocity*.69f;
    sounds|=Hit;shake=.15f;impact=.38f;
    burst(victim.p-incoming*.39f+Up*.95f,0,9);
    if(animal.hits>=3)unseat(victim,animal,incoming);
    return true;
}
    void advanceOne(MountState& animal,V& center,float& heading,bool& resting,float dt,bool other){
        animal.startled=fmaxf(0,animal.startled-dt);
        animal.brake=fmaxf(0,animal.brake-dt);
        animal.snare=fmaxf(0,animal.snare-dt);
        if(!animal.fled)return;
        animal.escapeAge+=dt;
        if(resting)return;
        const V path=animal.refuge-center;
        const float gap=path.len();
        V want=path.unit();
        // Steer before making contact. The fleeing horse cannot score hits.
        auto avoid=[&](const Fighter& f){
            V to=f.p-center;
            const float forward=dot(to,want),side=dot(to,want.right());
            if(f.hp>0&&forward>0&&forward<6&&fabsf(side)<1.65f)
                want=(want+want.right()*((side<0?1.f:-1.f)*(1-fabsf(side)/1.65f)*(1-forward/6))).unit();
        };
        if(animal.escapeAge>.5f)avoid(other?b:a);
        avoid(other?a:b);
        if(card.teams())for(const auto& lane:lanes){avoid(lane.ally);avoid(lane.rival);}
        const V front=dir(heading);
        const float turn=atan2f(dot(want,front.right()),dot(want,front));
        heading+=cap(turn,-dt*3.6f,dt*3.6f);
        const float goal=fminf(12.f,sqrtf(16*gap))*cap(dot(front,want));
        animal.escapeSpeed+=cap(goal-animal.escapeSpeed,-20*dt,13*dt);
        const V next=center+dir(heading)*fminf(gap,animal.escapeSpeed*dt);
        if(next.len()<radius()-2.f||next.len()<center.len())center=next;
        else animal.escapeSpeed=0;
        if(gap<.06f){animal.escapeSpeed=0;resting=true;}
    }

void advanceHorse(float dt){
    advanceOne(mount,parked,horseYaw,parkedHorse,dt,false);
    advanceOne(opposing,enemyPark,enemyYaw,enemyRest,dt,true);
}
void rideRival(float dt){
    const V line=a.p-b.p;
    const float d=line.len();
    const V front=b.face;
    const V aim=line.unit();
    const float alignment=dot(front,aim);
    const float approachSpeed=fmaxf(0,dot(drift-a.stride*a.speed,aim));
    const bool longPoint=b.school==School::Hoplomachus||b.school==School::Retiarius;
    const float reach=(a.mounted?3.04f:2.05f)+b.weaponBonus();
    const float timing=easyStory()?1.25f:hardStory()?.86f:1.f;
    const float wind=(.51f-.033f*b.rank)*timing+.11f*b.exhaustion();
    const auto footing=mountGround(climate.water,climate.ice,0,1,false);
    // Commit before reaching the shoulder. Passing a missed blow carries
    // the horse forward, leaving a visible opening before it can wheel back.
    passTime=fmaxf(0,passTime-dt);
    if(!scriptedOpponent&&b.freeToAct()&&think<=0&&passTime==0){
        b.block=false;
        if(alignment>.46f&&d<reach+fminf(8.f,(easyStory()?.40f:hardStory()?.81f:.64f)*wind*approachSpeed)&&!b.cool){
            b.target=b.rank>=4&&rng.roll()<.36f?Head:Chest;
            b.start(longPoint&&alignment>.81f?Thrust:Slash,storyCharge(.32f+.082f*b.rank),true);
            b.wind=wind;b.swing=wind+.38f;b.cool=b.swing+timing*(1.04f-.083f*b.rank);
            think=b.swing+.16f;
        }else if(a.swing>.38f&&d<4.1f&&b.canBlock()&&b.guard>18&&
                 rng.roll()<rankRules(b.rank).guardChance/timing){
            b.block=true;think=.28f;
        }else think=.085f;
    }
    if(!b.freeToAct())b.block=false;
    if(d<3.8f&&alignment<-.14f&&passTime==0&&b.speed>3.9f){
        passTime=.58f*timing;passSide=-passSide;
    }
    const V lead=a.stride*(fminf(a.speed,8.f)*cap((d-3.f)*.032f,0,.34f)/timing);
    const float shoulder=(a.mounted?1.75f:.78f)*cap((d-1.85f)/2.4f);
    V want=(line+lead+aim.right()*(passSide*shoulder)).unit();
    const float speed=8.8f+.93f*b.rank;
    float pace=cap((d-(a.mounted?2.32f:1.72f))*2.15f,-1.8f,speed);
    if(alignment<.05f)pace=0;
    if(passTime>0){want=front;pace=6.9f;}
    if(b.p.len()>radius()-6.f&&dot(b.p,front)>0){want=(b.p*(-1)).unit();pace=1.8f;passTime=0;}
    if(opposing.brake>0)pace=fminf(pace,3.f);
    if(opposing.snare||roundTime<.42f||opposing.startled>.23f||scriptedOpponent)pace=0;
    const auto step=rideMotion(b,front,dot(drift,front),want,pace,footing,dt,1.10f);
    b.face=step.front;enemyYaw=atan2f(step.front.y,step.front.x);
    drift=b.face*step.speed;
    walk(b,(front+b.face).unit()*(dt>0?step.distance/dt:0),dt);
}
void separateRiders(){
    if(!a.mounted)chargeContact(b,a,opposing,drift,0);
    V line=b.p-a.p;
    const float dist=line.len(),gap=a.mounted?1.76f:1.57f;
    if(dist<gap&&a.hp>0&&!a.prone()){
        const V axis=dist>.001f?line.unit():b.face*(-1);
        a.p=a.p-axis*((gap-dist)*.5f);
        b.p=b.p+axis*((gap-dist)*.5f);
    }
}
