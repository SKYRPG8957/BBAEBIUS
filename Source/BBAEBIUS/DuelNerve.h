#pragma once
#include <cmath>

namespace Sand {
// A reaction to completed contacts and visible movement, never to input.
// All timers use simulation seconds. This state owns no health, damage,
// equipment, immunity, attack or reward clocks.
struct DuelNerve {
    enum class Temper { Wary, Bold, Hot, Patient };
    enum class Move { Watch, GiveGround, Flee, Fold, Turn, Press, Bait, Riposte };
    struct View {
        float range=0,health=1,breath=1,guard=1,playerHealth=1;
        float hit=0,guardLoad=0,success=0;
        bool mobile=true,ready=true,opening=false,menace=false;
        bool parried=false,deflected=false,disarmed=false,room=true;
    };
    Temper temper=Temper::Bold;
    Move move=Move::Watch;
    unsigned changes=0;
    int rank=1,side=1,burst=0;
    float fear=0,heat=0,age=0,duration=0,quiet=0,recent=0,delay=0;
    float lastRange=-1,closing=0,limit=0,challenge=0,breather=0;
    bool folded=false,loss=false,cornered=false;
    static float sat(float x){return std::fmin(1.f,std::fmax(0.f,x));}
    static float ease(float x){x=sat(x);return x*x*(3-2*x);}
    static float decay(float v,float dt){return std::fmax(0.f,v-dt);}
    void reset(int tier,unsigned variant){
        *this=DuelNerve{};
        rank=tier<1?1:tier>5?5:tier;
        side=(variant&1)?1:-1;
        temper=rank>=5?Temper::Patient:rank==1?Temper::Wary:
            (variant%4==0?Temper::Hot:variant%4==1?Temper::Bold:
             rank>=4?Temper::Patient:Temper::Wary);
    }
    bool retreat()const{return move==Move::GiveGround||move==Move::Flee||move==Move::Bait;}
    bool pushing()const{return move==Move::Press||move==Move::Riposte;}
    bool withholding()const{return retreat()||move==Move::Fold||move==Move::Turn;}
    float sink()const{
        if(move!=Move::Fold)return 0;
        return ease(age/.59f)*ease((duration-age)/.75f);
    }
    void enter(Move next,float span){
        if(next!=move)++changes;
        move=next;age=0;duration=span;burst=0;
    }
    void settle(float pause){
        enter(Move::Watch,0);
        quiet=pause;challenge=0;
    }
    void recover(){
        // Face the player again before the next ordinary decision.
        enter(Move::Turn,.48f);fear*=.38f;heat*=.4f;
    }
    void attacked(){
        if(pushing()&&burst>0&&!--burst){
            heat=0;breather=3.2f;settle(1.25f);
        }
    }
    void step(float dt,const View& v){
        if(!(dt>0))return;
        const bool cautious=temper==Temper::Wary;
        const bool hot=temper==Temper::Hot;
        const bool patient=temper==Temper::Patient;
        const bool lost=v.disarmed&&!loss;
        loss|=v.disarmed;
        const bool danger=v.hit>0||v.guardLoad>.6f||lost||v.parried;
        // Bounded filter, so even a very short final substep cannot
        // manufacture a charge when float positions round to one point.
        if(lastRange>=0)closing+=(std::fmax(-8.f,std::fmin(8.f,(lastRange-v.range)/dt))-closing)*sat(dt*9.f);
        lastRange=v.range;
        const float priorDelay=delay,priorFear=fear,calmRate=cautious?.052f:.082f;
        age+=dt;
        quiet=decay(quiet,dt);recent=decay(recent,dt);delay=decay(delay,dt);breather=decay(breather,dt);
        fear=decay(fear,dt*calmRate);
        heat=decay(heat,.11f*dt);
        if(danger){
            recent=2.8f;
            // A new hard blow can end a charge. It never cancels a committed swing.
            fear=sat(fear+(.31f+.54f*v.hit)*(v.hit>0)+.45f*v.guardLoad+.36f*v.parried+
                .47f*lost+.19f*sat(1-v.guard*3));
            heat=sat(heat+(hot?.44f:-.32f)*v.hit);
            delay=rank>=4?.105f:.19f;
        }
        const bool success=v.success>0||v.deflected;
        if(success){
            heat=sat(heat+.29f+.44f*v.success+.19f*v.deflected);
            fear=decay(fear,.35f);
        }
        if(!v.mobile){
            if(move!=Move::Watch)settle(.08f);
            challenge=0;closing=0;return;
        }
        if(move==Move::Fold){
            if(age>=duration)recover();
            return;
        }
        if(move==Move::Turn){if(age>=duration)settle(1.25f);return;}
        if(pushing()){
            if(v.breath<.18f||v.range>6.f||age>=duration||v.parried||v.hit>.26f){
                breather=2.7f;heat=0;settle(danger?.08f:1.3f);
            }else return;
        }
        if(retreat()){
            if(move==Move::Bait&&v.opening&&v.ready&&v.range<3.8f&&age>.18f){
                enter(Move::Riposte,1.5f);burst=1;return;
            }
            if(!v.room||age>=duration||v.range>=limit){
                cornered=!v.room;
                recover();return;
            }
            if(!danger)return;
            settle(0);
        }
        if(v.range<3.2f&&v.range>1.16f)challenge+=dt;
        else challenge=decay(challenge,dt*2);
        if(!v.ready||delay>0)return;
        // Exhausted, wounded novices can lose their nerve once. They remain
        // alive and vulnerable. The usual hit, collapse and KO rules still win.
        // Sample fear when the reaction delay expired, not at the end of
        // the frame that crossed it. The clock still advances by the full
        // step. A fresh success or deflection must retain its calming effect.
        const float pressure=priorDelay>0&&!success?decay(priorFear,priorDelay*calmRate):fear;
        const float stress=pressure+.34f*sat(1-v.health)+.26f*sat(1-v.breath*2);
        if(!folded&&rank<4&&recent>0&&v.range<4.8f&&
           (v.health<(rank==1?.34f:.22f)||(v.disarmed&&v.health<.44f))&&
           stress>(rank==1?.77f:1.01f)){
            folded=true;fear=0;heat=0;enter(Move::Fold,rank==1?4.35f:3.35f);return;
        }
        if(quiet>0||v.range>5.4f)return;
        const bool crowded=v.range<2.55f&&(closing>2.2f||v.menace);
        if(recent>0&&v.range<3.7f&&stress>(patient?1.07f:hot?.94f:cautious?.39f:.61f)){
            side=-side;
            if(!v.room){
                // At a rail, guard and turn instead of running against it.
                cornered=true;recover();return;
            }
            cornered=false;
            const bool run=rank<4&&v.breath>.21f&&stress>(cautious?.80f:1.01f);
            limit=v.range+(run?4.25f:1.35f);
            enter(run?Move::Flee:Move::GiveGround,run?1.68f:.78f);return;
        }
        if(crowded&&cautious&&v.room&&challenge>.15f){
            side=-side;limit=v.range+1.02f;enter(Move::GiveGround,.66f);return;
        }
        if(v.breath<.35f)return;
        if(!breather&&v.range<3.8f&&(heat>=(hot?.38f:.58f)||
           (hot&&challenge>.82f)||(v.opening&&v.playerHealth<.32f&&rank>1))){
            enter(Move::Press,hot?5.35f:3.85f);burst=hot?3:2;return;
        }
        if(patient&&v.room&&!v.opening&&v.range<2.9f&&challenge>.42f){
            side=-side;limit=v.range+.86f;enter(Move::Bait,.74f);
        }
    }
};
}
