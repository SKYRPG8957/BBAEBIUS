#pragma once
// The rival watches visible movement. B1's ReadOpponent remains the sole
// history of committed attacks and defences. This state is local to a duel.
namespace Sand {
struct RivalPlan {
    unsigned seed=1,watchId=0;
    float sideDelay=0,reply=0,reaction=0,hold=0,resetRun=0;
    int evades=0,braces=0,replies=0;
    bool chargeSeen=false,watching=false,committed=false,firstSeen=false;
    void reset(unsigned next){
        *this=RivalPlan{};
        seed=next^0x46a9f821u;
    }
    float roll(){
        seed=1664525u*seed+1013904223u;
        return float(seed>>8)*(1.f/16777216.f);
    }
    static float lower(float t,float dt){return t>dt?t-dt:0;}
    void step(float dt){
        sideDelay=lower(sideDelay,dt);
        reply=lower(reply,dt);
        reaction=lower(reaction,dt);
        hold=lower(hold,dt);
        resetRun=lower(resetRun,dt);
    }
    // Watch one visible wind-up once. Do not sample the player's selected
    // body part or the next input. Returning true consumes this decision.
    template<class Duel> bool respond(Duel& g,float dt,float distance){
        step(dt);
        auto& a=g.a;
        auto& b=g.b;
        float skill=b.skill;
        float fatigue=b.trauma.fatigue;
        const auto towards=(b.p-a.p).unit();
        float closing=a.speed*dot(a.stride,towards);
        bool charge=a.mounted&&closing>5.5f&&distance<7.65f&&dot(a.face,towards)>.75f;
        if(charge)resetRun=.45f;
        else if(!resetRun)chargeSeen=false;
        bool ready=b.freeToAct()&&!b.prone()&&!b.hop&&!b.legLost&&!b.trauma.falling()
            &&!b.root&&!b.locked&&a.hp>0&&g.opening<=0;
        bool close=distance<(a.mounted?3.85f:3.09f);
        bool visible=close&&(a.charging>.07f||(a.swing>.38f&&!a.connected));
        if(!visible){
            watching=firstSeen=committed=false;
            reaction=0;
        }else if(!watching||(a.swing>0&&watchId!=a.swingId&&!firstSeen)){
            watching=true;watchId=a.swingId;firstSeen=a.swing<=0;
            committed=roll()<.06f+.63f*skill+.12f*g.veteran-.22f*fatigue;
            reaction=.39f-.19f*skill+.092f*roll()+.075f*fatigue;
        }
        if(!ready){
            if(b.broken||b.knock||b.stun||g.opening>0){reply=hold=0;}
            return false;
        }
        if(b.parry>0||b.guardTime>0||hold>0)return true;
        // A lateral step costs breath, is limited to one per approach and
        // requires enough open sand on at least one side.
        if(charge&&!chargeSeen&&skill>=.62f&&!sideDelay&&b.breath>=14&&
            distance<2.46f+closing*(.17f+.058f*skill)){
            chargeSeen=true;
            if(roll()<.15f+.47f*skill-.28f*fatigue){
                float sign=roll()<.5f?-1.f:1.f;
                auto direction=(b.face.right()*sign-b.face*.17f).unit();
                if((b.p+direction*2.14f).len()>g.radius()-.05f){
                    sign=-sign;direction=(b.face.right()*sign-b.face*.17f).unit();
                }
                if((b.p+direction*2.14f).len()<=g.radius()-.05f){
                    g.orbit=sign;
                    b.dodge=.32f;b.breath-=14;b.block=false;b.dashDir=direction;
                    sideDelay=3.f-1.15f*skill;reply=1.15f;g.think=.38f;
                    ++evades;
                    return true;
                }
            }
        }
        if(visible&&committed&&!reaction&&!b.severed&&b.guard>=15&&dot(b.face,towards)<-.42f){
            b.block=true;
            hold=.12f+.09f*skill;
            g.think=hold;
            committed=false;
            reply=hold+.57f;
            ++braces;
            return true;
        }
        return false;
    }
};
}

