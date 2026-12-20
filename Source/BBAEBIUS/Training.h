#pragma once
#include "CampaignLoadout.h"

namespace Sand {
// Drive a separate, unsaved Game. The caller runs before -> DirectionLive
// input -> Game::tick -> measured weapon sample -> after exactly once a frame.
struct Training {
    enum class Lesson { Walk, Right, Left, High, Diagonal, Reverse, Block, Escape, Spar, Complete, Rack };
    Lesson step=Lesson::Walk;
    bool active=false;
    int misses=0;
    float success=0,elapsed=0,walked=0;
    inline static constexpr V Anchor{.725f,0,0};
    static constexpr float Start=2.65f,Reach=1.45f,Approach=Start-Reach;

    // Gestures describe travel. The blade line names the starting shoulder.
    static constexpr BladeLine desired(Lesson lesson){
        switch(lesson){
            case Lesson::Right:return BladeLine::FromLeft;
            case Lesson::Left:return BladeLine::FromRight;
            case Lesson::High:return BladeLine::High;
            case Lesson::Diagonal:return BladeLine::ChopLeft;
            case Lesson::Reverse:return BladeLine::ChopRight;
            default:return BladeLine::Free;
        }
    }
    // The rack loans all available primaries inside the disposable practice game.
    // Number taps select a family and subsequent taps cycle its forms.
    int loan=-1,form=0,shelfHeld=0;
    bool atRack()const{return active&&step==Lesson::Rack;}
    void begin(Game& g){
        *this=Training{};
        active=true;
        g.series=Series::Classic;g.level=1;g.endless=g.veteran=false;
        g.playerView=g.field=true;g.requestEntry=false;
        g.climate.forced=Climate::Clear;
        g.restart();
        place(g);
    }
    void before(Game& g,int& keys,float dt){
        if(!active)return;
        observing=false;
        if(!(dt>0)||!std::isfinite(dt)){keys=0;return;}
        dt=fminf(dt,.1f);
        g.scriptedOpponent=true;g.think=10;g.orbit=0;
        g.b.p=Anchor;g.b.face={-1,0,0};g.b.speed=0;
        g.b.block=false;g.b.parry=0;
        if(incapacitated(g)){retry(g);keys=0;return;}
        const int shelf=keys&(One|Two|Three);
        const int tap=shelf&~shelfHeld;
        shelfHeld=shelf;
        if((step==Lesson::Complete||step==Lesson::Walk||atRack())&&tap&&!(shelf&(shelf-1))){
            const int item=tap==One?Armorer::Sword:tap==Two?Armorer::Mace:Armorer::Spear;
            form=item==loan?(form+1)%Armorer::forms(item):0;
            loan=item;step=Lesson::Rack;misses=0;
            latched=keys;keys=0;fresh(g);return;
        }
        if(step==Lesson::Complete){keys=0;return;}
        // Discard held buttons on entry, not their next deliberate press.
        latched&=keys;
        keys&=~latched;
        if(success>0||resetIn>0){
            latched|=keys&(Light|Heavy|Dodge|Shove);
            keys=0;
            if(success>0){
                success=fmaxf(0,success-dt);
                if(success<=.00001f){
                    success=0;step=Lesson(int(step)+1);elapsed=0;misses=0;
                    if(step!=Lesson::Complete)fresh(g);
                }
            }else{
                resetIn=fmaxf(0,resetIn-dt);
                if(resetIn<=.00001f)fresh(g);
            }
            return;
        }
        elapsed+=dt;
        const int motion=Forward|Back|Sand::Left|Sand::Right;
        if(atRack()){
            // No next lesson to advance into. Let the player change distance,
            // plant a foot and return the blade exactly as in a bout.
            keys&=motion|Creep|Light|Heavy|Focus|Guard|Dodge|PassGrip|Crouch|Jump;
            return;
        }
        if(step==Lesson::Walk)keys&=motion|Creep;
        else{
            g.focused=true;
            if(step==Lesson::Block)keys&=Guard;
            else if(step==Lesson::Escape)keys&=Dodge|((keys&Dodge)?motion:0);
            else keys&=Light|Heavy|Focus;
        }
        moving=(keys&motion)!=0;
        if(drill()&&!instructor&&elapsed>=.8f&&g.b.freeToAct()){
            // Bash uses the game's own reach, shield, parry and dodge
            // checks. No timed award for having pressed a key.
            g.b.target=Chest;
            g.b.start(Bash,.1f,true);
            instructor=g.b.swingSerial;
        }
        position=g.a.p;
        priorSwing=g.a.swingSerial;
        priorContact=g.a.touchSerial;
        priorTarget=g.b.touchSerial;
        priorHits=g.hits;
        evadeWindow=fmaxf(0,g.a.dodge-.08f);
        untilContact=fmaxf(0,g.b.swing-.38f);
        observing=true;
    }
    void after(Game& g,float dt){
        if(!active||!observing)return;
        observing=false;
        if(incapacitated(g)){retry(g);return;}
        if(!(dt>0)||!std::isfinite(dt))return;
        dt=fminf(dt,.1f);
        if(step==Lesson::Walk){
            const float distance=(g.a.p-position).len();
            if(moving&&distance>0&&distance<=dt*7.f+.01f){
                // Only close range counts. Moving away or circling in place
                // must not teleport the trainee across the yard into a strike.
                const float gap=(g.a.p-Anchor).len();
                walked=cap(Start-gap,0.f,Approach);stuck=0;
                if(gap<=Reach+.0001f){walked=Approach;success=.6f;}
            }else if(moving){
                stuck+=dt;
                if(stuck>=1.f)retry(g);
            }else stuck=0;
            return;
        }
        if(step>=Lesson::Right&&step<=Lesson::Reverse){
            if(g.a.swingSerial!=priorSwing){
                if(!(g.traceMelee&&g.a.swing>0&&g.a.move==Slash&&g.a.cut==desired(step))){
                    miss();return;
                }
                attempt=g.a.swingSerial;
            }
            if(!attempt)return;
            const auto& touch=g.b.touch(g.b.touchSerial);
            if(g.a.swingSerial==attempt&&g.a.edgeClosed&&g.hits>priorHits&&
               g.b.touchSerial!=priorTarget&&touch.straw&&touch.measured.valid()&&touch.depth>0)success=.6f;
            else if(!g.a.swing)miss();
            return;
        }
        if(drill()){
            if(!instructor)return;
            const bool fired=(g.swishes&2)&&g.b.swingSerial==instructor&&g.b.move==Bash;
            if(fired){
                const bool touched=g.a.touchSerial!=priorContact;
                const bool defended=touched&&(g.blocks&1)&&g.a.touch(g.a.touchSerial).guarded;
                const bool evaded=!touched&&g.a.evading()&&
                    (g.a.dodge>.08f||evadeWindow>untilContact);
                if(step==Lesson::Block?defended:evaded)success=.6f;
                else miss();
            }else if(!g.b.swing||elapsed>2.5f)miss();
            return;
        }
        if(step==Lesson::Spar){
            // A swipe, a nearby weapon or an unswept range hit cannot pass.
            const auto& hit=g.b.touch(g.b.touchSerial);
            if(g.traceMelee&&g.a.edgeDriven&&g.a.edgeClosed&&g.hits>priorHits&&
               g.b.touchSerial!=priorTarget&&hit.serial==g.b.touchSerial&&
               hit.straw&&hit.measured.valid()&&hit.depth>0&&!hit.guarded)success=.6f;
            else if(g.a.swingSerial&&g.a.edgeClosed&&!g.a.swing)miss();
        }
    }
private:
    bool moving=false,observing=false;
    float resetIn=0,stuck=0,evadeWindow=0,untilContact=0;
    unsigned attempt=0,instructor=0,priorSwing=0,priorContact=0,priorTarget=0;
    int priorHits=0,latched=0;
    V position{};
    bool drill()const{return step==Lesson::Block||step==Lesson::Escape;}
    static bool incapacitated(const Game& g){
        return g.phase!=Fight||g.a.hp<=0||g.b.hp<=0||g.a.headLost||g.b.headLost||
            g.a.legLost||g.a.ankle||g.a.severed||g.a.rightArmLost||g.b.severed||g.b.rightArmLost||g.a.root>0||
            g.a.stun>0||g.a.broken>0||g.a.prone()||g.b.prone()||g.a.knock>0;
    }
    void place(Game& g){
        elapsed=resetIn=stuck=success=0;attempt=instructor=0;
        if(step==Lesson::Walk)walked=0;
        g.scriptedOpponent=true;g.think=10;g.orbit=0;g.prev=0;
        g.purse={};g.hits=g.parries=0;
        g.freeLook=false;g.focused=step!=Lesson::Walk;
        // Same reach and timing as the match. Only the contact response is replaced.
        g.trainingPell=true;g.trainingRack=atRack();
        if(atRack()){
            g.purse.levels[loan]=1;
            g.purse.masks[loan]=static_cast<unsigned char>(1u<<form);
            g.purse.wear(loan,form);
            g.upgrades[0]=1;
            Shop::fitPlayer(g);
        }
        g.a.power=.16f;g.b.power=.08f;
        const float distance=step==Lesson::Walk?Start:atRack()&&loan==Armorer::Spear?2.36f:
            step!=Lesson::Spar?Reach:
            misses%3==1?1.32f:misses%3==2?1.57f:Reach;
        g.a.p=Anchor-V{distance,0,0};g.b.p=Anchor;
        g.a.face={1,0,0};g.b.face={-1,0,0};
        g.trackEnemy();g.clearAudioEvents();
    }
    void fresh(Game& g){g.round();place(g);}
    void retry(Game& g){++misses;fresh(g);}
    void miss(){++misses;resetIn=.55f;}
};
} // namespace Sand
