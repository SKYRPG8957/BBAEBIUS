#pragma once
#include "Duel.h"

namespace Sand {
// Return a recording key only. Existing audio priority and cooldowns
// arbitrate it. The director has no write access to combat or its RNG.
struct BoutDialogue {
    enum class Role { Open, Marcus, Celadus, Urbicus, Hilarus, Flamma, Last };
    static int boss(const Game& g){
        if(g.series!=Series::Story)return 0;
        if(g.longStory())return storyBoss(g.level)?g.level:0;
        return g.card.bout==2?(g.level==10?11:g.level):0;
    }
    static Role role(int level){
        switch(level){
            case 2:return Role::Marcus;
            case 4:return Role::Celadus;
            case 6:case 16:return Role::Urbicus;
            case 8:case 13:return Role::Hilarus;
            case 11:return Role::Flamma;
            case 18:return Role::Last;
            default:return Role::Open;
        }
    }
    // A herald on a rematch uses the trimmed name only. The old
    // five-duel ordinal would contradict the eighteen-fight campaign.
    static const char* herald(int level){
        switch(role(level)){
            case Role::Marcus:return "herald.02";
            case Role::Celadus:return "herald.04";
            case Role::Urbicus:return "herald.06";
            case Role::Hilarus:return "herald.08";
            case Role::Flamma:case Role::Last:return "herald.11";
            default:return "";
        }
    }
    static const char* meet(const Game& g,bool replay){
        if(replay)return "hero.retry";
        switch(role(boss(g))){
            case Role::Marcus:return "mentor.open";
            case Role::Celadus:return "show.open";
            case Role::Urbicus:return "scout.far";
            case Role::Hilarus:return "round.center";
            case Role::Flamma:return "hammer.open";
            case Role::Last:return "final.open";
            default:break;
        }
        if(g.series==Series::Classic)return g.level==1?"classic.goal":g.finale()?"round.final":"round.start";
        if(g.series==Series::Infinite)return g.level==1?"round.rule":"round.start";
        if(g.card.teams())return "round.salute";
        switch(g.level){
            case 1:return "hero.first";
            case 3:return "crowd.bet";
            case 5:return "round.center";
            case 9:return "round.salute";
            case 12:return "round.rule";
            case 17:return "round.final";
            default:return "round.start";
        }
    }
    static const char* wound(const Game& g,bool hero){
        const auto& f=hero?g.a:g.b;
        if(f.hp<=0||f.headLost||f.mounted)return "";
        if(hero){
            if(f.lastZone==Leg&&f.lastSide==1&&!f.legLost&&!f.prone())return "hero.rightfoot";
            if(f.lastZone==Head&&f.hp<f.maxHp*.4f)return "hero.angry";
            return "";
        }
        if(f.lastZone==Arm&&f.trauma.kind==InjuryKind::Internal)return "rival.bone";
        const bool low=f.hp<.26f*f.maxHp;
        switch(role(boss(g))){
            case Role::Marcus:return low&&g.a.move==Thrust?"mentor.last":"mentor.hurt";
            case Role::Celadus:return low?"show.last":f.lastZone==Head?"show.head":"show.hurt";
            case Role::Hilarus:return low?"net.last":"";
            case Role::Flamma:return low?"hammer.last":"hammer.hurt";
            case Role::Last:return "final.hurt";
            default:return low?"rival.wounded":"";
        }
    }
    static const char* swing(const Game& g,bool hero){
        const Fighter& f=hero?g.a:g.b;
        if(!f.swing||f.headLost||f.hp<=0||f.prone()||f.knock||f.trauma.falling())return "";
        if(hero){
            if(f.move==Bash)return "hero.bash";
            if(f.hp<f.maxHp*.23f&&f.force>.65f)return "hero.comeback";
            if(f.target==Leg||f.lowStrike())return "hero.low";
            if(f.target==Head)return "hero.high";
            if(f.move==Smash||f.force>.55f)return "hero.heavy";
            if(g.b.broken>0||g.b.stun>0)return "hero.open";
            if(f.move==Thrust)return "hero.thrust";
            return f.target==Chest&&(f.swingSerial%3)==0?"hero.body":"hero.strike";
        }
        switch(role(boss(g))){
            case Role::Celadus:return f.move==Thrust?"show.thrust":"show.swing";
            case Role::Flamma:return "hammer.swing";
            case Role::Last:return "final.swing";
            default:break;
        }
        if(f.target==Leg||f.move==Trip)return "rival.low";
        return f.force>.53f||f.move==Smash?"rival.heavy":"rival.strike";
    }
    static const char* guard(const Game& g,bool hero,int knocks){
        if(!hero){
            if(g.a.cut==BladeLine::FromRight&&knocks>=2)return "rival.right";
            return "rival.guard";
        }
        if(role(boss(g))==Role::Flamma){
            if(knocks==1)return "hammer.crack";
            if(knocks==2)return "hammer.two";
            if(knocks==3)return "hammer.three";
        }
        return "hero.guard";
    }
    static const char* nerves(const Game& g){
        using N=DuelNerve::Move;
        const auto part=role(boss(g));
        if(g.b.hp<=0||g.b.headLost||g.b.trauma.falling()||g.b.prone()||g.b.mounted)return "";
        switch(g.nerve.move){
            case N::Fold:return part==Role::Marcus?"mentor.yield":"rival.plead";
            case N::Flee:return "rival.fear";
            case N::GiveGround:return g.b.hp<g.b.maxHp*.46f?"rival.wounded":"hero.press";
            case N::Bait:return part==Role::Urbicus?"scout.far":"rival.dare";
            case N::Press:return part==Role::Last?"final.call":"rival.heavy";
            case N::Riposte:return "rival.parry";
            default:return "";
        }
    }
};
}
