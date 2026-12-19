#pragma once
#include <cmath>
#include "PrivateIdentity.h"

namespace Sand::Custom {
inline constexpr int MaxPlayers=20, TeamSize=10, WeaponCount=3;
static_assert(MaxPlayers==2*TeamSize);

enum class Stage:unsigned char {Lobby,Countdown,Playing,Results,Loading};
enum class Action:unsigned char {Team,Weapon,Ready,Weather,Ban,Start,Return,Kick,Limit,Prepared,Cancel,Character,Variant};
enum class Error:unsigned char {Ok,Full,Busy,Denied,Invalid,TeamFull,Banned,LastWeapon,NotReady,EmptyTeam,Unbalanced};

struct Seat {
    bool present=false,ready=false;
    int team=0,weapon=0;
    int hero=0,variant=0;
    Alias alias{};
};

// The host owns this state. The transport supplies an authenticated seat, never
// an actor ID chosen by a client. A room without seat zero is closed.
struct Room {
    Stage stage=Stage::Lobby;
    Seat seats[MaxPlayers]{};
    int weather=0,limit=TeamSize,winner=-1;
    unsigned bans=0,round=0;
    float countdown=0;
    bool waitForPlayers=false;

    void open(bool synchronize=false){
        *this=Room{};waitForPlayers=synchronize;
        seats[0].present=true;seats[0].hero=Minwoo;
    }
    int count(int team)const{
        if(team!=0&&team!=1)return 0;
        int n=0;
        for(const auto& s:seats)if(s.present&&s.team==team)++n;
        return n;
    }
    bool allowed(int weapon)const{
        return weapon>=0&&weapon<WeaponCount&&!(bans&(1u<<weapon));
    }
    Error join(int& slot){
        slot=-1;
        if(stage!=Stage::Lobby||!seats[0].present)return Error::Busy;
        const int a=count(0),b=count(1);
        if(a>=limit&&b>=limit)return Error::Full;
        const int weapon=firstWeapon(bans);
        if(weapon<0)return Error::LastWeapon;
        for(int i=1;i<MaxPlayers;++i)if(!seats[i].present){
            seats[i]={true,false,a<=b?0:1,weapon,Minwoo};
            slot=i;
            return Error::Ok;
        }
        return Error::Full;
    }
    Error canStart()const{
        if(stage!=Stage::Lobby||!seats[0].present)return Error::Busy;
        const int a=count(0),b=count(1);
        if(!a||!b)return Error::EmptyTeam;
        if(a>limit||b>limit)return Error::TeamFull;
        for(int i=0;i<MaxPlayers;++i){
            const auto& s=seats[i];
            if(!s.present)continue;
            if((s.team!=0&&s.team!=1)||!validLoadout(s.hero,s.variant)||!s.alias.valid())return Error::Invalid;
            if(!allowed(s.weapon))return Error::Banned;
            if(i&&!s.ready)return Error::NotReady;
        }
        return Error::Ok;
    }
    Error apply(int actor,Action what,int value=0){
        if(!occupied(actor)||static_cast<unsigned>(what)>static_cast<unsigned>(Action::Variant))
            return Error::Invalid;
        if(what==Action::Prepared){
            if(stage!=Stage::Loading)return Error::Busy;
            if(value!=0)return Error::Invalid;
            seats[actor].ready=true;
            for(const auto& s:seats)if(s.present&&!s.ready)return Error::Ok;
            seats[0].ready=false;
            stage=Stage::Countdown;countdown=3;
            return Error::Ok;
        }
        if(actor!=0&&what!=Action::Team&&what!=Action::Weapon&&what!=Action::Ready&&
           what!=Action::Character&&what!=Action::Variant)
            return Error::Denied;
        if(what==Action::Cancel){
            if(stage!=Stage::Loading&&stage!=Stage::Countdown)return Error::Busy;
            if(value!=0)return Error::Invalid;
            lobby();return Error::Ok;
        }
        if(what==Action::Return){
            if(stage!=Stage::Results)return Error::Busy;
            if(value!=0)return Error::Invalid;
            lobby();
            return Error::Ok;
        }
        if(stage!=Stage::Lobby)return Error::Busy;
        Seat& s=seats[actor];
        switch(what){
        case Action::Team:
            if(value!=0&&value!=1)return Error::Invalid;
            if(s.team==value)return Error::Ok;
            if(count(value)>=limit)return Error::TeamFull;
            s.team=value;
            clearReady();
            break;
        case Action::Weapon:
            if(value<0||value>=WeaponCount)return Error::Invalid;
            if(!allowed(value))return Error::Banned;
            if(s.weapon!=value){s.weapon=value;s.ready=false;}
            break;
        case Action::Character:
            if(!validLoadout(value,s.variant))return Error::Invalid;
            if(s.hero!=value){s.hero=value;s.ready=false;}
            break;
        case Action::Variant:
            if(!validLoadout(s.hero,value))return Error::Invalid;
            if(s.variant!=value){s.variant=value;s.ready=false;}
            break;
        case Action::Ready:
            if(!actor)return Error::Denied;
            if(value!=0&&value!=1)return Error::Invalid;
            s.ready=value==1;
            break;
        case Action::Weather:
            if(value<0||value>2)return Error::Invalid;
            if(weather!=value){weather=value;clearReady();}
            break;
        case Action::Ban:{
            if(value<0||value>=WeaponCount)return Error::Invalid;
            const unsigned next=bans^(1u<<value);
            const int fallback=firstWeapon(next);
            if(fallback<0)return Error::LastWeapon;
            bans=next;
            for(auto& seat:seats)if(seat.present&&!allowed(seat.weapon))seat.weapon=fallback;
            clearReady();
            break;
        }
        case Action::Limit:
            if(value<1||value>TeamSize)return Error::Invalid;
            if(count(0)>value||count(1)>value)return Error::TeamFull;
            if(limit!=value){limit=value;clearReady();}
            break;
        case Action::Kick:
            if(!value)return Error::Denied;
            if(!occupied(value))return Error::Invalid;
            leave(value);
            break;
        case Action::Start:{
            if(value!=0)return Error::Invalid;
            const Error state=canStart();
            if(state!=Error::Ok)return state;
            if(waitForPlayers){stage=Stage::Loading;clearReady();}
            else{stage=Stage::Countdown;countdown=3.f;}
            break;
        }
        default:return Error::Invalid;
        }
        return Error::Ok;
    }
    void leave(int slot){
        if(!occupied(slot))return;
        if(!slot){*this=Room{};return;}
        seats[slot]={};
        if(stage==Stage::Countdown||stage==Stage::Loading)lobby();
        // In play, only the simulation decides a win or simultaneous draw.
    }
    void tick(float dt){
        if(stage!=Stage::Countdown||!(dt>0)||!std::isfinite(dt))return;
        countdown-=dt;
        // Absorb the small rounding residue of three seconds of float ticks.
        if(countdown>.0001f)return;
        countdown=0;
        stage=Stage::Playing;
        ++round;
    }
    void finish(int winningTeam){
        if(stage!=Stage::Playing||winningTeam<0||winningTeam>2)return;
        winner=winningTeam;
        stage=Stage::Results;
    }

private:
    bool occupied(int slot)const{
        return slot>=0&&slot<MaxPlayers&&seats[slot].present;
    }
    static int firstWeapon(unsigned mask){
        for(int i=0;i<WeaponCount;++i)if(!(mask&(1u<<i)))return i;
        return -1;
    }
    void clearReady(){
        for(auto& s:seats)s.ready=false;
    }
    void lobby(){
        stage=Stage::Lobby;
        winner=-1;
        countdown=0;
        clearReady();
    }
};
} // namespace Sand::Custom
