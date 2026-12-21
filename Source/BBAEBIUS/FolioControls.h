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
// The title and its second page share a single layout for drawing and hit tests.
// This avoids inactive game modes intercepting the first click on the title.
struct StartBook {
    enum Choice { Nothing=-1, NewRun, ContinueSave, Story, Multiplayer, Training, Infinite, Classic, Back, Manual, Automatic, Easy, Normal, Hard };
    bool open=false,loading=false,choosing=false;
    bool keyboard=false;
    float lastX=-1,lastY=-1;
    int selected=0;
    Choice over=Nothing;
    constexpr int count(bool saved)const{return choosing?4:loading?3:open?6:saved?2:1;}
    constexpr Choice row(int i)const{
        if(choosing)return i==3?Back:Choice(int(Easy)+i);
        if(loading)return i==2?Back:Choice(int(Manual)+i);
        return Choice((open?int(Story):int(NewRun))+i);
    }
    static constexpr Area area(Choice entry){
        switch(entry){
            case NewRun:return {340,431,388,72};
            case ContinueSave:return {340,519,388,70};
            case Story:return {340,387,382,63};
            case Multiplayer:return {340,456,382,63};
            case Training:return {340,525,382,63};
            case Infinite:return {227,594,202,51};
            case Classic:return {453,594,202,51};
            case Easy:return {340,392,382,58};
            case Normal:return {340,460,382,58};
            case Hard:return {340,528,382,58};
            case Manual:return {340,398,445,90};
            case Automatic:return {340,514,445,90};
            case Back:return {340,645,200,41};
            default:return {-1,-1,0,0};
        }
    }
    void move(int delta,bool saved){
        keyboard=true;over=Nothing;
        const int n=count(saved);
        selected=(selected+n+delta)%n;
    }
    void flip(bool value){open=value;loading=choosing=false;selected=0;over=Nothing;keyboard=true;}
    void pickDifficulty(){flip(false);choosing=true;selected=1;}
    void point(float x,float y,bool saved,bool click=false){
        if(click||lastX!=x||lastY!=y)keyboard=false;
        lastX=x;lastY=y;over=Nothing;
        if(keyboard)return;
        for(int i=0;i<count(saved);++i)if(area(row(i)).contains(x,y))over=row(i);
    }
    Choice action(bool mouse,bool enter,bool saved)const{
        return mouse?over:enter&&selected>=0&&selected<count(saved)?row(selected):Nothing;
    }
};
constexpr Area modes[]={{340,436.5f,400,67},{340,506,400,60},{340,575,400,60}};
constexpr Link choices[]={Link::Start,Link::InfiniteMode,Link::ClassicMode};
constexpr Area Exit{420,699,164,52};
constexpr Area Resume{578,621,231,54},Home{859,621,229,54},Close{720,621,240,54};
constexpr Area Yes{593,465,206,51},No{850,465,201,51};
constexpr Area NewGame{224,616,270,62},DefeatHome{479,616,198,62};
constexpr Area Endless{559,570,340,62},Restart{890,570,276,62};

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
        case Page::Defeat:
            if(over(NewGame))return Link::Again;
            if(over(DefeatHome))return Link::Home;
            break;
        default:break;
    }
    return Link::NoneHere;
}
}
