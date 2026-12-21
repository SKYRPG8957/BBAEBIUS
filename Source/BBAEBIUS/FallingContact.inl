// Included inside Sand::Game. Keep the latch with the fighter's roster
// identity, since a team target change resets both socket samplers.
struct FallStamp { unsigned bout=0; int sequence=0; };
FallStamp fallStamps[6]{}; // Minwoo and the five possible opposing slots.

static bool fallPartPresent(const Fighter& victim,int zone,bool right,bool foot){
    if(zone==Head)return !victim.headLost;
    if(zone==Arm)return !victim.lostArm(right);
    if(zone==Leg)return !victim.lostLeg(right)&&
        !(foot&&victim.ankle&&right==victim.rightFoot);
    return zone==Chest;
}
bool fallWindow(const Fighter& source,const Fighter& victim)const{
    const bool pair=(&source==&a && &victim==&b)||(&source==&b && &victim==&a);
    if(!pair||b.slot<0||b.slot>=5||!field||phase!=Fight||source.hp<=0||victim.hp<=0||
       source.swing>0||victim.dodge>.08f||source.mounted||victim.mounted||
       !source.armed()||source.passing||source.school==School::Slinger)return false;
    const auto& body=source.trauma;
    const auto& stamp=fallStamps[&source==&a?0:1+source.slot];
    return body.contact>0&&body.fallTime<=body.contact+.065f&&
        (stamp.bout!=boutId||stamp.sequence!=body.sequence);
}
bool fallGuard(const Fighter& victim){
    return victim.block&&!victim.broken&&victim.canBlock()&&!shieldFor(victim).active;
}
bool fallHit(Fighter& source,Fighter& victim,const Contact& hit){
    if(!fallWindow(source,victim)||!hit.valid()||!(hit.velocity>=1.16f&&hit.closing>=.39f)||
       !fallPartPresent(victim,hit.zone,hit.right,hit.foot))return false;
    if(hit.shield&&!fallGuard(victim))return false;

    const bool pole=source.school==School::Hoplomachus||source.school==School::Retiarius;
    // A fall is independent of the last commanded move. A broken shaft
    // can still hit, but there is no spear point to puncture with.
    const bool shaft=source.gear.weaponBroken&&WeaponRemnant::profile(source.school,source.weapon!=0).blunt;
    const int action=shaft?Swing:pole?Thrust:(source.weapon&&source.school==School::Open?Swing:Slash);
    const bool parried=hit.shield&&victim.parry>0;
    const float force=contactWeight(hit);
    const float entrySpeed=cap(hit.closing/3.f);
    const float load=.08f+.64f*entrySpeed*cap(hit.velocity/8.f)*(.61f+.39f*hit.blade);
    victim.push=(victim.p-source.p).unit();
    victim.trauma.transfer(victim.push,source.face,source.stride*source.speed,
                           victim.stride*victim.speed,cap(hit.closing/9.f),action==Swing);
    // Only the swept shield can block this contact. A raised shield does
    // not absorb a blow that actually passed underneath its rim.
    const unsigned PreviousTouch=victim.touchSerial;
    const float depth=victim.receive(action,hit.zone,source.power*force,load,
                                     hit.shield,int(hit.right),hit.foot,
                                     cap(hit.closing/fmaxf(hit.velocity,.01f)),hit.cover);
    if(depth<0)return false;
    // The falling edge is already a resolved sweep. Keep its real bone,
    // side, velocity and shield flag for the same consumers as a hand strike.
    if(victim.touchSerial!=PreviousTouch)
        victim.touches[victim.touchSerial%Fighter::TouchCount].measured=hit;
    impact=depth;
    fallStamps[&source==&a?0:1+source.slot]={boutId,source.trauma.sequence};
    if(depth>0){
        if(hit.foot&&action==Slash&&depth>.68f)victim.loseFoot(hit.right,true);
        if(victim.touchSerial!=PreviousTouch)victim.rememberCut(hit,cap(hit.closing/fmaxf(hit.velocity,.01f)));
        if(hit.foot&&!victim.prone()&&victim.hp>0&&depth>.31f&&entrySpeed>.41f)
            victim.topple(cap(depth+.19f));
        detach(victim,victim.push*((.7f+.7f*load)*victim.trauma.kick));
        if(victim.trauma.descending())victim.trauma.impulse=victim.trauma.impulse*victim.trauma.kick;
        contact(victim);
        if(&source==&a){++hits;exposed=hit.zone;opening=0;}
    }else if(parried){
        source.interrupt();source.stun=fmaxf(source.stun,.84f);source.cool=fmaxf(source.cool,.9f);
        if(&victim==&a){perfect=.78f;++parries;++roundParries;opening=1.4f;}
        else{countered=.88f;think=.08f;b.cool=0;}
    }

    const int struck=voiceBit(victim);
    contacts|=struck;
    if(!depth&&hit.shield)blocks|=struck;
    if(!depth&&parried)deflections|=struck;
    strikeSpeed[struck-1]=hit.velocity;
    sounds|=depth>0?Gasp|Hit:Clash;
    shake=.041f+.09f*force;cheer=.6f+depth;
    const bool lost=!fallPartPresent(victim,hit.zone,hit.right,hit.foot);
    lastContact=impactLook(action,hit.zone,depth,lost,victim.injury[hit.zone]);
    // The sweep already supplies a world point. Do not realign these drops
    // to a default left-hand or shin socket on the rendering pass.
    const int first=count;
    const int drops=lastContact.drops;
    burst(hit.point,!depth?2:drops?1:0,!depth?4:drops?drops:7);
    for(int j=0;j<lastContact.drops;++j){
        auto& particle=dust[(first+j)%360];
        particle.v=particle.v*lastContact.scatter+hit.relative.unit()*(.75f*depth);
        particle.size*=lastContact.scale;
    }
    return true;
}
