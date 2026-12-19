#pragma once
#include "Prologue.h"

namespace Folio {
enum class Link {
    NoneHere, Exit, Resume, Cancel, Home, Again, InfiniteMode, ClassicMode, Start
};
enum class Page { Outside, Front, Pause, Manual, Confirm, Crown, Defeat };

// The result page is selected only after menu ownership is resolved. Never leave
// invisible manuscript buttons active behind a cutscene or a modal.
constexpr Page menu(bool cinematic,bool title,bool paused,bool help,bool confirm){
    if(cinematic)return Page::Outside;
    if(confirm)return Page::Confirm;
    if(help)return Page::Manual;
    if(paused)return Page::Pause;
    return title?Page::Front:Page::Outside;
}

// Keep presses made in a menu out of gameplay until their release.
// Preserve held movement already suppressed by the opening sequence.
constexpr int blocked(Page page,int previous,int keys,int attacks){
    return (previous&keys)|(page==Page::Outside?0:keys&attacks);
}

struct Area {
    float x,y,w,h;
    bool contains(float mx,float my) const {
        return mx>=x-w*.5f && mx<=x+w*.5f && my>=y-h*.5f && my<=y+h*.5f;
    }
};
constexpr Area modes[]={{340,436.5f,400,67},{340,506,400,60},{340,575,400,60}};
constexpr Link choices[]={Link::Start,Link::InfiniteMode,Link::ClassicMode};
constexpr Area Exit{420,699,164,52};
constexpr Area Resume{578,621,231,54},Home{859,621,229,54},Close{720,621,240,54};
constexpr Area Yes{593,465,206,51},No{850,465,201,51};
constexpr Area NewGame{720,570,362,62},Endless{559,570,340,62},Restart{890,570,276,62};

inline Link hit(Page page,float mx,float my,int w,int h){
    if(page==Page::Front&&Sand::Prologue::hit(mx,my,float(w),float(h)))return Link::Start;
    const float s=w/1440.f<h/810.f?w/1440.f:h/810.f;
    if(s<=0)return Link::NoneHere;
    mx=(mx-(w-1440*s)*.5f)/s;
    my=(my-(h-810*s)*.5f)/s;
    const auto over=[&](Area a){return a.contains(mx,my);};
    switch(page){
        case Page::Front:
            for(int i=1;i<3;i++)if(over(modes[i]))return choices[i];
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
