#pragma once
#include "Performance.h"
#include "InterludeScripts.h"

namespace Sand {
// Short story pages between bouts. This only owns a clock and what to show.
// The match has not started yet, and nothing here writes to it.
struct Intermission {
    struct Shot { const char* script; float from,length; }; // seconds into the scene file
    struct Page {
        int level;Shot shots[2];
        const char* cue;float speak;          // key in the voice bank, seconds into the page
        const wchar_t *ko,*en;float write;    // a silent line of narration
    };
    static constexpr float Fade=.42f;
    static constexpr Page pages[]={
        {4,{{InterludeScripts::wake,.4f,4.2f},{InterludeScripts::urn,0,4.9f}},"shop.rest",5.0f,
            L"콜로세움 지하, 네 번째 아침.",L"Beneath the Colosseum. The fourth morning.",.7f},
        {11,{{InterludeScripts::hands,0,4.0f},{InterludeScripts::chest,1.9f,4.1f}},"",0,
            L"떠나던 날, 할머니의 숄은 아직 따뜻했다.",L"The day he left, her shawl was still warm.",4.3f},
        {18,{{InterludeScripts::steps,0,7.4f},{nullptr,0,0}},"shop.steps",3.7f,L"",L"",0},
    };
    static constexpr int Count=int(sizeof(pages)/sizeof(pages[0]));
    int index=-1;
    unsigned bout=0;bool met=false;
    unsigned told=0;
    double time=0;
    bool call=false;
    bool active()const{return index>=0;}
    const Page& page()const{return pages[index<0?0:index];}
    float duration()const{return page().shots[0].length+page().shots[1].length;}
    int shot()const{return page().shots[1].script&&time>=page().shots[0].length?1:0;}
    const Shot& showing()const{return page().shots[shot()];}
    float sceneTime()const{return showing().from+float(time)-(shot()?page().shots[0].length:0);}
    bool begin(const Game& g){
        if(active()||(met&&g.boutId==bout)||!g.longStory()||!g.field||!g.playerView||g.phase!=Fight||
           g.roundTime!=0||g.a.hp<=0||g.b.hp<=0||g.entry.holding())return false;
        bout=g.boutId;met=true;
        for(int i=0;i<Count;++i)if(pages[i].level==g.level&&!(told&1u<<i)){
            told|=1u<<i;index=i;time=0;call=false;return true;
        }
        return false;
    }
    void cancel(){index=-1;call=false;}
    void advance(float dt,bool skip){
        call=false;
        if(!active())return;
        if(skip){cancel();return;}
        if(!(dt>0)||!std::isfinite(dt))return;
        const double before=time;
        time+=fminf(dt,.12f);
        call=page().cue[0]&&before<page().speak&&time>=page().speak;
        if(time>=duration())cancel();
    }
    // Black at both ends and a short dip where the two shots meet.
    float black()const{
        if(!active())return 0;
        const float t=float(time),end=duration();
        float v=fmaxf(1-t/Fade,1-(end-t)/Fade);
        if(page().shots[1].script)v=fmaxf(v,1-fabsf(t-page().shots[0].length)/.20f);
        return cap(v);
    }
    float narration()const{
        if(!active()||!page().ko[0])return 0;
        const float t=float(time)-page().write;
        return cap(t/.5f)*cap((3.4f-t)/.5f);
    }
};
}
