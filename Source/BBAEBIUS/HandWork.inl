// Inside Fighter. A weapon stays with the hand which caught it. Losing that
// arm does not teleport a fallen weapon across the body. "severed" remains
// the left arm for replay compatibility. legLost means either leg is missing.
    bool rightArmLost=false,rightLegFirst=false;
    bool leftGrip=false,passing=false,passFromLeft=false;
    bool riposte=false,returnDenied=false;
    float passPhase=0,rightDelay=0;
    BladeLine followLine=BladeLine::Free;
    float followCharge=0;
    V returnRay{}; // previous exit in the current fighter's local basis
    static constexpr float PassTime=.56f,Catch=.5f;
    bool lostArm(bool right)const{return right?rightArmLost:severed;}
    bool lostLeg(bool right)const{return bothLegsLost||(legLost&&rightLegFirst==right);}
    bool armed()const{return !lostArm(!leftGrip);}
    bool slung()const{return passing||leftGrip;}
    bool handFree()const{
        return hp>0&&!headLost&&!severed&&!rightArmLost&&!shieldDelay&&!rightDelay&&
            !stun&&!broken&&!knock&&!dodge&&!root&&!locked&&!recoil&&!mounted&&!prone()&&
            !legLost&&!hop&&!posture.busy()&&!trauma.falling()&&trauma.ending==Condition::Active;
    }
    bool canPass()const{
        return weapon&&school==School::Open&&!gear.weaponBroken&&handFree()&&!passing&&
            !block&&!held&&breath>=14.f;
    }
    void stopPass(){
        passing=false;passPhase=0;followLine=BladeLine::Free;
    }
    bool beginPass(BladeLine next=BladeLine::Free,float charge=0){
        if(!canPass()||(next==BladeLine::Free&&(swing||cool)))return false;
        if(next==BladeLine::Free)returnRay={};
        passFromLeft=leftGrip;passing=true;passPhase=0;
        followLine=next;followCharge=charge;
        // No active edge or guard lives inside the exchange.
        swing=charging=chamber=parry=0;cut=BladeLine::Free;edgeClosed=true;
        riposte=false;returnDenied=true;
        cool=PassTime;
        return true;
    }
    void advancePass(float dt){
        if(!passing)return;
        if(!handFree()||gear.weaponBroken||!weapon||school!=School::Open){
            stopPass();return;
        }
        passPhase=cap(passPhase+dt/PassTime);
        if(passPhase>=Catch)leftGrip=!passFromLeft;
        if(passPhase<1)return;
        const auto next=followLine;
        stopPass();cool=0;
        if(next!=BladeLine::Free&&breath>=14.f+9.f*followCharge){
            start(Swing,followCharge,false,next);
            riposte=true;
        }
    }
    // One return only. No thrust reversal, stance change or missed overhead
    // recovery can refund the cost of the opening attack.
    bool returnable()const{
        if(!swing||!edgeDriven||riposte||returnDenied||!armed()||gear.weaponBroken||
           hp<=0||headLost||stun||dodge||block||knock||recoil||broken||locked||root||
           mounted||prone()||hop||posture.busy()||trauma.falling()||passing||
           trauma.ending!=Condition::Active||throwing!=Throw::None)return false;
        if(weapon)return move==Swing&&canPass();
        return move==Slash&&school!=School::Hoplomachus&&school!=School::Retiarius&&
            school!=School::Slinger;
    }
    float returnPower()const{return cap(.25f+.49f*force,.28f,.66f);}
    bool canReturn(BladeLine next)const{
        return next!=BladeLine::Free&&next==DirectionInput::opposite(cut)&&
            returnable()&&swing<=.225f&&swing>=.033f&&
            breath>=(weapon?14.f:9.f)+9.f*returnPower()+3.f;
    }
    bool returnStroke(BladeLine next,V exit){
        if(!canReturn(next))return false;
        const float powerBack=returnPower();
        const V front=face.unit();
        returnRay={dot(exit,front),dot(exit,front.right()),exit.z};
        if(weapon)return beginPass(next,powerBack);
        start(Slash,powerBack,false,next);
        chamber=1; riposte=true;
        // The blade is already on the correct side. Only skip the draw.
        const float saved=fminf(.061f,fmaxf(0,wind-.128f));
        wind-=saved;swing-=saved;cool-=saved;
        return true;
    }
