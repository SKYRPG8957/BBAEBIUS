#pragma once
#include "GateEntrance.h"

namespace Sand {

// First story selection only. The movie owns input up to begin(), then this
// sequence owns position and presentation. Game::tick resumes on the next frame.
struct StoryEntrance {
    enum class Shot { Play, King, Oath, Seal, Prepare, Horn, Through, Rival, Minwoo, Centre };
    static constexpr float TableX=-112.30f;
    static constexpr float Answer=3.70f, Sign=7.08f, Chamber=9.38f;
    static constexpr float Call=12.22f, Release=Call+.26f, Walk=Release+1.65f;
    static constexpr float Opponent=18.48f, Hero=21.32f, End=24.16f;
    Shot shot=Shot::Play;
    double time=0;
    V homeA{},homeB{};
    GateEntrance walkIn;
    int calls=0,stops=0,stamps=0;
    bool horn=false,seal=false,skipped=false;
    // Later dawns start at the same west gate. A rider meets the horse
    // outside, after the cut. Do not change the card or issue combat inputs.
    bool returning=false,mountAtCut=false;
    V heading{};
    unsigned shown=0;
    static constexpr float Across=Walk+1.44f;
    float age()const{return float(time);}
    bool active()const{return shot!=Shot::Play;}
    bool court()const{return shot==Shot::King||shot==Shot::Oath||shot==Shot::Seal;}
    bool corridor()const{return shot==Shot::Prepare||shot==Shot::Horn||shot==Shot::Through;}
    static float ease(float t){return ArenaStory::Entry::ease(t);}
    static float pulse(float t,float start,float peak,float fall,float end){
        return ease((t-start)/(peak-start))*(1-ease((t-fall)/(end-fall)));
    }
    float blackout()const{
        if(!active())return 0;
        const float t=age();
        return fmaxf(1-ease(fabsf(t-Chamber)/.44f),1-ease(fabsf(t-(returning?Across:Opponent))/.38f));
    }
    bool begin(Game& game){
        if(active()||game.series!=Series::Story||game.level!=1||game.phase!=Fight||
           game.roundTime>0||!game.field||!game.playerView)return false;
        *this=StoryEntrance{};
        homeA=game.a.p;homeB=game.b.p;
        // L2 starts at the last few metres after a match cut from the tunnel.
        if(!walkIn.begin(1,game,homeA-game.a.face*4.4f,homeB-game.b.face*4.4f))return false;
        shot=Shot::King;
        game.a.p={TableX-.67f,0,0};
        game.clearAudioEvents();
        return true;
    }
    bool revisit(Game& g){
        if(active()||!g.longStory()||g.level<=1||g.level>NoonLength||
           g.phase!=Fight||g.roundTime>0||!g.field||!g.playerView||
           g.boutId==shown||g.a.hp<=0||g.b.hp<=0)return false;
        *this=StoryEntrance{};
        returning=true;shown=g.boutId;
        homeA=g.a.p;homeB=g.b.p;heading=g.a.face;mountAtCut=g.a.mounted;
        g.a.mounted=false;g.a.face={1,0,0};g.a.p={ArenaStory::Entry::Start,0,0};
        g.entry.reset(true);g.clearAudioEvents();
        time=Chamber;shot=Shot::Prepare;
        return true;
    }
    void finish(Game& game){
        if(returning){game.a.face=heading;game.a.mounted=mountAtCut;}
        game.a.p=homeA;game.b.p=homeB;
        game.a.speed=game.b.speed=game.a.step=game.b.step=0;
        game.a.stride=game.b.stride={};
        game.entry.reset(false);
        game.clearAudioEvents();
        game.prev=0;shot=Shot::Play;horn=seal=false;walkIn.cancel();
    }
    static void place(Game& g,Fighter& f,V target,float dt,bool cut){
        const V motion=target-f.p;
        f.p=target;
        f.speed=cut||dt<=0?0:motion.len()/dt;
        f.stride=f.speed>.001f?motion.unit():V{};
        const int previous=int(f.step*2/Tau);
        f.step+=dt*f.speed*3.45f;
        const int next=int(f.step*2/Tau);
        if(next!=previous){
            const int bit=g.voiceBit(f);
            g.steps|=bit;
            if(next&1)g.rightStep|=bit;
        }
    }
    void advance(Game& g,float dt,bool skip,bool pause=false){
        horn=seal=false;
        if(!active())return;
        g.clearAudioEvents();
        if(pause)return;
        if(skip){skipped=true;finish(g);return;}
        if(!(dt>0)||!std::isfinite(dt))return;
        const double before=time;
        time+=dt;
        const float t=age();
        if(before<Sign+.91f&&time>=Sign+.91f){seal=true;++stamps;}
        if(before<Call&&time>=Call){horn=true;++calls;}
        if(time<Chamber){
            shot=t<Answer?Shot::King:t<Sign?Shot::Oath:Shot::Seal;
            return;
        }
        if(before<Chamber)g.entry.reset(true);
        if(time>=Release&&before<Opponent){
            g.entry.moving=true;
            const double from=fmax(before,double(Release));
            const double to=fmin(time,double(Opponent));
            g.entry.tick(g.a.p.x,float(to-from));
            stops=g.entry.impacts;
        }
        if(returning&&time>=Across){finish(g);return;}
        if(time<Opponent){
            shot=t<Call?Shot::Prepare:t<Walk?Shot::Horn:Shot::Through;
            const float x=ArenaStory::Entry::Start+11.2f*ease((t-Walk)/(Opponent-Walk));
            place(g,g.a,{x,0,0},dt,before<Chamber);
            return;
        }
        g.entry.reset(false);
        if(time<End){
            shot=t<Hero?Shot::Rival:Shot::Minwoo;
            place(g,g.a,walkIn.state().a,dt,true);place(g,g.b,walkIn.state().b,dt,true);
            return;
        }
        shot=Shot::Centre;
        const auto frame=walkIn.step(time-fmax(before,double(End)),false);
        if(frame.controls){finish(g);return;}
        place(g,g.a,frame.a,dt,before<Opponent);
        place(g,g.b,frame.b,dt,before<Opponent);
    }
};

} // namespace Sand
