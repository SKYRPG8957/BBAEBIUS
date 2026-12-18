// Included from Duel.h inside Sand after Fighter.
// Observations come only from swings which have reached the contact window.
// The pre-attack posture and decisions are written to the normal fighter state.
struct RivalPlan {
    ReadOpponent reader;
    float memory=0,sideDelay=0,reply=0,fake=0,rest=0,tempo=0;
    int rank=0,previous=-1,repeats=0,attempts=0,answers=0,evades=0,feints=0;
    int weapon=-1,other=-1;
    bool spear=false,observing=false,brace=false;
    float reaction=0,defend=0;
    unsigned checkedSwing=0;
    int guards=0,parries=0;
    void reset(int level,int own,int foe,unsigned seed){
        *this=RivalPlan{};
        rank=level;
        tempo=level<=5?(level-1)*.25f:1.f+.35f*(level-5)/(level+2.f);
        spear=(level-1)%5==3;
        weapon=own;other=foe;
        reader.beginRound(seed^0x46a9f821u,own,foe);
    }
    void equip(int own,int foe){
        if(own!=weapon||foe!=other){
            weapon=own;other=foe;reader.setWeapons(own,foe);
            observing=brace=false;reaction=defend=0;
            memory=reply=fake=0;previous=-1;repeats=0;
        }
    }
    void swung(double now,int move,int target){
        if(!reader.recordAttack(now,move,target))return;
        repeats=target==previous&&memory>0?repeats+1:1;
        previous=target;
        memory=3.5f;
    }
    static float lower(float t,float dt){return t>dt?t-dt:0;}
    float decisionTime(float sample)const{return .48f-.30f*tempo+sample*(.36f-.17f*tempo);}
    float openingTime()const{return .73f-.37f*tempo;}
    float recovery()const{return .62f-.29f*tempo;}
    void tick(float dt){
        sideDelay=lower(sideDelay,dt);reply=lower(reply,dt);
        fake=lower(fake,dt);rest=lower(rest,dt);memory=lower(memory,dt);
        if(!memory){previous=-1;repeats=0;}
    }
    template<class Duel> void decide(Duel& g,float dt,float distance){
        auto& a=g.a;auto& b=g.b;
        tick(dt);
        defend=lower(defend,dt);
        // A visible wind-up can be watched even when recovering from a swing.
        // Sample a single response for each threat, never per simulation step.
        if(distance>4.4f||(!a.charging&&a.swing<=.38f)){
            observing=brace=false;reaction=0;
        }else if(!observing){
            observing=true;
            float watch=rank<=2?.79f:rank==3?.85f:rank==4?.86f:.955f;
            brace=g.rng.roll()<watch-.2f*b.trauma.fatigue;
            reaction=.29f-.13f*tempo+.10f*g.rng.roll();
        }
        reaction=lower(reaction,dt);
        equip(b.disarmed?-1:spear?2:b.weapon,a.disarmed?-1:a.mounted?2:a.weapon);
        if(!b.freeToAct()||b.hp<=0||a.hp<=0){
            if(b.broken||b.knock||b.stun){reply=fake=0;}
            return;
        }
        if(dot(b.face,(a.p-b.p).unit())<.68f){
            b.block=false;g.think=fmaxf(.055f,g.think);return;
        }
        if(distance>6.f){b.block=false;g.think=.18f;return;}
        if(g.opening>0){b.block=false;reply=fake=0;return;}
        bool watching=brace&&!reaction&&!b.prone()&&!b.severed&&b.guard>=15&&
            distance<(a.mounted?3.95f:3.12f)&&!fake&&dot(b.face,(a.p-b.p).unit())>.4f;
        if(watching&&!b.parry){
            // Set the guard before contact. A committed strike gives the defender
            // one opportunity to time a deflection, with an ordinary cooldown.
            if(!b.block)++guards;
            b.block=true;
            b.guardZone=previous>=0?previous:Head;
            defend=.19f;
            g.think=.21f;
            if(a.swing>.38f&&a.swing<=.498f&&checkedSwing!=a.swingId){
                checkedSwing=a.swingId;
                float chance=rank<=2?.74f:rank==3?.80f:rank==4?.86f:.95f;
                if(!g.readCooldown&&!b.cool&&g.rng.roll()<chance-.25f*b.trauma.fatigue){
                    b.parry=.145f;
                    g.readCooldown=2.2f-.84f*tempo;
                    ++parries;
                }
                reply=1.05f;
            }
            return;
        }
        if(g.countered>0&&b.block&&!b.parry){reply=.92f;defend=0;}
        if(defend>0||g.think>0||b.parry>0||fake>0)return;
        float roll=g.rng.roll();
        g.orbit=g.rng.roll()<.5f?1:-1;
        g.think=decisionTime(g.rng.roll());
        bool mobile=!b.prone()&&!b.legLost&&!b.root&&!b.locked&&b.breath>=14;
        bool shield=!b.prone()&&!b.severed&&b.guard>=15;
        bool ready=!b.cool&&!b.prone()&&!b.disarmed;
        bool counter=reply>0;
        int style=g.style();
        bool rush=a.mounted&&a.speed>5.5f&&distance<5.4f&&rank>=4;
        bool repeated=rank>=2&&repeats>=2&&memory>0;
        float pressure=tempo<1?tempo:1;
        auto advice=reader.suggestFor(g.roundTime,b,g.opening>0);
        bool switchGuard=advice.tactic==ReadOpponent::Tactic::SwitchGuard;
        bool known=rank>=3&&previous>=0&&memory>1.7f;
        bool evade=mobile&&ready&&!sideDelay&&rank>=2&&!counter&&
            ((rush&&roll<.62f)||(distance<3.1f&&repeated&&roll<.17f+.13f*pressure));
        if(evade){
            b.dodge=.32f;b.breath-=14;b.block=false;
            b.dashDir=(b.face.right()*g.orbit-b.face*.23f).unit();
            sideDelay=3.f-1.3f*pressure;
            reply=1.17f;g.think=.36f;
            ++evades;return;
        }
        float reach=b.prone()?1.65f:spear&&!b.disarmed?3.12f:2.18f;
        if(distance>reach+.65f&&!rush){
            b.block=false;g.think=.07f;return;
        }
        if(shield&&rank>=2&&repeated&&!b.cool&&!g.readCooldown&&
           g.countered<=0&&distance<reach+.32f&&roll<.32f+.25f*pressure){
            // The last two releases went to the same area. Show the covered
            // line, then respond. A change of line can bypass the actual mesh.
            b.guardZone=previous;b.block=true;
            defend=.235f;reply=.94f;g.think=.24f;
            ++answers;++guards;
            return;
        }
        if(!counter&&shield&&rank>=2&&(switchGuard||rush||
            (repeated&&roll<.56f+.34f*pressure)||(known&&roll<.5f*pressure))){
            b.block=true;
            b.guardZone=switchGuard?advice.zone:previous>=0?previous:Head;
            g.think=.43f+.27f*pressure;
            if(rank>=3&&!g.readCooldown&&repeated&&roll<.34f+.36f*pressure){
                b.parry=.15f;g.readCooldown=2.3f-.58f*tempo;
            }
            reply=g.think+.9f;
            ++answers;
            return;
        }
        if(distance>reach){b.block=false;g.think=.08f;return;}
        if(!counter&&rank>=3&&ready&&!rest&&
           (advice.tactic==ReadOpponent::Tactic::Feint||(rank>=5&&roll<.23f))){
            fake=.25f;rest=3.6f-.6f*tempo;
            g.think=.28f;reply=1.18f;b.block=false;
            ++feints;return;
        }
        if(!counter&&shield&&roll<(rank==1?.12f:.24f)){
            b.guardZone=known?previous:Chest;b.block=true;return;
        }
        if(b.cool>0){g.think=.09f;return;}
        b.block=false;
        b.target=int(g.rng.roll()*4);
        if(counter&&rank>=2){
            // Vary the answer to a repeated high cut. Never read a pending input.
            float choice=g.rng.roll();
            if(previous==Head&&!a.legLost&&choice<.48f)b.target=Leg;
            else if(choice<.75f)b.target=Chest;
            else b.target=previous==Arm?Head:Arm;
        }
        if(a.mounted&&rank>=4)b.target=attempts%3==1?Arm:Chest;
        if((a.severed&&b.target==Arm)||(a.bothLegsLost&&b.target==Leg))b.target=Chest;
        int move=b.weapon?Swing:Slash;
        if(g.rng.roll()<.46f)++move;
        if(spear||(!b.weapon&&counter&&rank>=2))move=Thrust;
        else if(style==2&&distance<1.55f&&!b.severed&&g.rng.roll()<.45f)move=Bash;
        else if(!b.weapon&&rank>=3&&attempts%3==2)move=Thrust;
        if(b.prone()){move=b.weapon?Swing:Slash;b.target=Leg;}
        if(b.disarmed&&b.severed)return;
        float charge=counter?.18f+.25f*tempo:g.rng.roll()*.67f+.11f;
        b.start(move,charge,true);
        if(!b.swing)return;
        ++attempts;
        reply=0;
        float hold=rank>=3&&!counter&&attempts%3==2?.22f:0.f;
        b.wind=.13f*b.fatigueAtRelease+(counter&&rank==1?.66f:openingTime())+.12f*charge+hold+.13f*b.trauma.grip+.10f*b.trauma.dizzy+(b.prone()?.12f:0.f);
        b.swing=b.wind+.38f;
        b.cool=b.swing+recovery()+.165f*b.fatigueAtRelease;
        g.think=b.swing+.04f;
    }
};
