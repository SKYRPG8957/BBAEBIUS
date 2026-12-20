#pragma once
#include <cmath>

namespace Sand {

enum class Series { Classic, Story, Infinite };
enum class StoryDifficulty : unsigned char { Easy, Normal, Hard };
enum class School { Open, Murmillo, Thraex, Hoplomachus, Retiarius, Secutor, Slinger };
enum class Venue { Arena, Teams, Bridge };
enum class Throw { None, CastNet, Stone };

struct Encounter {
    int stage=1, bout=1, rank=1;
    School school=School::Open;
    Venue venue=Venue::Arena;
    int prestige=0;
    bool teams()const{return venue==Venue::Teams;}
    bool bridge()const{return venue==Venue::Bridge;}
    bool ranked()const{return school!=School::Open;}
    bool mounted()const{return !bridge()&&(teams()||prestige>=5);}
    bool closer()const{return rank==5;}
    // Late opponents improve continuously without accelerating beyond a readable windup.
    float mastery()const{return std::log1p(.12f*prestige);}
};
constexpr Encounter StoryCard[]={
    {1,1,1,School::Murmillo},    {1,2,1,School::Thraex},
    {2,1,2,School::Hoplomachus}, {2,2,2,School::Secutor},
    {3,1,3,School::Retiarius},   {3,2,3,School::Murmillo},
    {4,1,3,School::Retiarius,Venue::Teams},
    {4,2,4,School::Retiarius,Venue::Bridge},
    {5,1,5,School::Hoplomachus}, {5,2,5,School::Secutor}
};
constexpr int StoryLength=int(sizeof(StoryCard)/sizeof(StoryCard[0]));
// Opt-in schedule. CP01's fixture, length and five-entry style arrays must
// move together in the common client; never use the new stage as an index.
struct StoryRound {
    Encounter card;
    int style;
    bool boss;
};
inline constexpr StoryRound NoonStory[]={
    {{ 1,1,1,School::Secutor},   0,false}, {{ 1,2,2,School::Murmillo},   0,true},
    {{ 2,1,1,School::Thraex},    1,false}, {{ 2,2,2,School::Thraex},     1,true},
    {{ 3,1,1,School::Murmillo},  0,false}, {{ 3,2,3,School::Hoplomachus},2,true},
    {{ 4,1,2,School::Retiarius,Venue::Teams},  3,false},
    {{ 4,2,4,School::Retiarius,Venue::Bridge}, 3,true},
    {{ 5,1,3,School::Thraex},    1,false},
    {{ 6,1,3,School::Murmillo},  0,false}, {{ 6,2,4,School::Secutor},    4,true},
    {{ 7,1,3,School::Hoplomachus},2,false},{{ 7,2,4,School::Retiarius},  3,true},
    {{ 8,1,3,School::Secutor},   0,false},
    {{ 9,1,4,School::Thraex},    1,false}, {{ 9,2,5,School::Thraex},     2,true},
    {{10,1,4,School::Murmillo},  3,false}, {{10,2,5,School::Secutor},    4,true}
};
inline constexpr int NoonLength=int(sizeof(NoonStory)/sizeof(NoonStory[0]));
inline constexpr const StoryRound& storyRound(int level){
    return NoonStory[level<1?0:level>NoonLength?NoonLength-1:level-1];
}
inline constexpr Encounter storyFixture(int level){return storyRound(level).card;}
inline constexpr int storyStyle(int level){return storyRound(level).style;}
inline constexpr bool storyBoss(int level){
    return level>0&&level<=NoonLength&&storyRound(level).boss;
}
inline constexpr bool storyFinale(int level){return level==NoonLength;}
static_assert(NoonLength==18&&storyFixture(7).venue==Venue::Teams&&
              storyFixture(8).venue==Venue::Bridge&&storyBoss(NoonLength));

constexpr School TeamAllies[4]={School::Murmillo,School::Thraex,School::Hoplomachus,School::Secutor};
constexpr School TeamRivals[4]={School::Secutor,School::Secutor,School::Murmillo,School::Murmillo};
constexpr float DeckZ=3.6f, DeckX=12.f, DeckY=2.35f;
inline Encounter fixture(Series series,int level){
    if(series==Series::Classic)return {};
    int n=level<1?1:level;
    if(series==Series::Story)return StoryCard[n>StoryLength?StoryLength-1:n-1];
    int rank=n>=10?5:n>=7?4:n>=5?3:n>=3?2:1;
    constexpr School rotation[]={School::Murmillo,School::Thraex,School::Secutor,School::Hoplomachus,School::Retiarius};
    // Keep the opening ten bouts and the first slinger at eleven. Give
    // slingers their own slot instead of deleting all later Murmillos.
    constexpr School elite[]={School::Slinger,School::Thraex,School::Secutor,
                              School::Hoplomachus,School::Retiarius,School::Murmillo};
    const School school=n>10?elite[(n-11)%6]:rotation[(n-1)%5];
    return {rank,n,rank,school,Venue::Arena,n>10?n-10:0};
}
struct Discipline {
    float skill,initiative,guardChance,think,windup,recovery,charge,pace;
};
constexpr Discipline Ranks[]={
    {.13f,.30f,.09f,.94f,.77f,.99f,.16f,1.28f},
    {.34f,.53f,.23f,.67f,.64f,.78f,.34f,1.75f},
    {.66f,.78f,.39f,.43f,.53f,.63f,.51f,2.17f},
    {.87f,.90f,.61f,.33f,.42f,.48f,.74f,2.54f},
    {.98f,1.f,.84f,.18f,.35f,.38f,.97f,2.85f}
};
inline const Discipline& rankRules(int rank){
    return Ranks[rank<=1?0:rank>=5?4:rank-1];
}
inline bool usesShield(School type){
    return type!=School::Retiarius&&type!=School::Slinger;
}
inline float weaponLength(School type){
    switch(type){
        case School::Hoplomachus:return .64f;
        case School::Retiarius:return .53f;
        case School::Thraex:return -.18f;
        case School::Slinger:return -.42f;
        default:return 0;
    }
}
inline float blockCost(School type){
    switch(type){
        case School::Murmillo:return .65f;
        case School::Secutor:return .78f;
        case School::Thraex:return 1.26f;
        case School::Hoplomachus:return 1.14f;
        default:return 1.f;
    }
}
} // namespace Sand
