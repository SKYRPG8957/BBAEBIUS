#pragma once
#include "Prologue.h"

namespace Folio {
enum class Link { NoneHere, Level, Sound, Help, Exit, Resume, Cancel, Home, Again, Sword, Armour, Helm };
enum class Page { Outside, Front, Pause, Manual, Confirm, Prize, Crown, Defeat };

struct Area {
    float x,y,w,h;
    bool contains(float mx,float my) const {
        return mx>=x-w*.5f && mx<=x+w*.5f && my>=y-h*.5f && my<=y+h*.5f;
    }
};
constexpr Area Level{224,512,180,44},Sound{199,728,116,38},Help{487,728,126,38},Exit{1341,753,134,46};
constexpr Area Resume{578,621,231,54},Home{859,621,229,54},Close{720,621,240,54};
constexpr Area Yes{593,465,206,51},No{850,465,201,51};
constexpr Area NewGame{720,570,334,64},Endless{585,570,248,54},Restart{855,570,236,54};
constexpr Area prize(int i){return {444.f+276.f*i,449,255,222};}
constexpr Link awards[]={Link::Sword,Link::Armour,Link::Helm};

inline Link hit(Page page,float mx,float my,int w,int h){
    const float s=w/1440.f<h/810.f?w/1440.f:h/810.f;
    if(s<=0)return Link::NoneHere;
    mx=(mx-(w-1440*s)*.5f)/s;
    my=(my-(h-810*s)*.5f)/s;
    const auto over=[&](Area a){return a.contains(mx,my);};
    switch(page){
        case Page::Front:
            if(over(Level))return Link::Level;
            if(over(Sound))return Link::Sound;
            if(over(Help))return Link::Help;
            if(over(Exit))return Link::Exit;
            break;
        case Page::Confirm:
            if(over(Yes))return Link::Resume;
            if(over(No))return Link::Cancel;
            break;
        case Page::Pause:
            if(over(Resume))return Link::Resume;
            if(over(Home))return Link::Home;
            break;
        case Page::Manual:if(over(Close))return Link::Resume;break;
        case Page::Prize:
            for(int i=0;i<3;i++)if(over(prize(i)))return awards[i];
            break;
        case Page::Crown:
            if(over(Endless))return Link::Resume;
            if(over(Restart))return Link::Again;
            break;
        case Page::Defeat:if(over(NewGame))return Link::Again;break;
        default:break;
    }
    return Link::NoneHere;
}
}
