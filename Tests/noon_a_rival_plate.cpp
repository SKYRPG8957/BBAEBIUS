#include "../Source/BBAEBIUS/DuelVitals.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <limits>
#include <vector>
using namespace Sand;

struct Bounds {
    float low=2000,high=-2000,life=-1,guard=-1;
    std::vector<std::array<float,9>> player;
};
static Bounds capture(const DuelVitals& hud,bool boss){
    using Paint=DuelVitals::Paint;
    Bounds b;
    auto record=[&](float x,float y,float u,float v,float w,Paint p){
        if(y>600){b.player.push_back({x,y,u,v,w,p.r,p.g,p.b,p.a});return;}
        if(x<0&&u>1440)return; // Full-width sky gradient, not part of the crest.
        b.low=fminf(b.low,fminf(x,u)-w*.5f);
        b.high=fmaxf(b.high,fmaxf(x,u)+w*.5f);
    };
    hud.draw(boss,[&](float x,float y,float w,float h,Paint p){
        if(y==66-(boss?6:5)&&h==(boss?12:10)&&p.r==DuelVitals::Ruby.r)b.life=w;
        if(y==76&&h==2)b.guard=w;
        record(x,y,x+w,y+h,0,p);
    },[&](float x,float y,float u,float v,Paint p,float w){record(x,y,u,v,w,p);});
    assert(b.low>=40&&b.high<=1400&&!b.player.empty());
    const float width=hud.plate.span(boss),center=hud.plate.center();
    assert(fabsf((b.low+b.high)*.5f-center)<.01f);
    assert(fabsf(b.life-width*hud.rival.hp)<.01f);
    assert(fabsf(b.guard-(width-8)*hud.rival.guard)<.01f);
    return b;
}

int main(){
    Game g;
    g.field=g.playerView=g.extendedStory=true;
    g.series=Series::Story;g.level=2;g.round();
    g.b.guard=44;g.b.hp*=.65f;
    DuelVitals hud;hud.read(g);
    // Exercise guard and damage echo independently of the rival assigned to this stage.
    hud.rival.shield=true;hud.rival.broken=false;hud.rival.echo=.95f;hud.rival.when=g.time;
    int checked=0;
    for(bool boss:{false,true}){
        auto& p=hud.plate;
        p={};
        const auto original=capture(hud,boss);
        assert(p.center()==720&&p.span(boss)==(boss?478:354));
        // CP07Camera View168/178/198/220. Bounds include the outer metal tips.
        for(float x:{694.f,537.f,787.f,851.f}){
            p.avoid(boss,x,40,x+2,103);
            const auto docked=capture(hud,boss);
            assert(original.low<x&&original.high>x);
            assert(docked.high<x-26||docked.low>x+28);
            assert(docked.player==original.player);
        }
        for(int h:{30,60,120,200,300})for(int y=10-h;y<120;y+=5)
        for(int x=-20;x<=1460;x+=4){
            p.avoid(boss,float(x),float(y),float(x+3),float(y+h));
            const float reach=cap(h*.41f,26.f,148.f);
            const float half=p.span(boss)*.5f+(boss?76:50);
            assert(p.center()-half>=40&&p.center()+half<=1400);
            if(y+h>=12&&y<=112)
                assert(p.center()+half<=x-reach||p.center()-half>=x+3+reach);
            ++checked;
        }
        // Shoulder changes close to the reticle must not flip the dock.
        for(int x:{680,760}){
            p={};p.avoid(boss,float(x),40,720,108);
            const int side=p.side;
            assert(side==(x<720?1:-1));
            for(int i=0;i<200;++i){
                p.avoid(boss,i%2?697:752,40,720,108);
                assert(p.side==side);
            }
        }
        float previous=0;
        for(int y=250;y>30;--y){
            p.avoid(boss,720,float(y),720,float(y+42));
            assert(p.shift>=previous&&p.shift-previous<.014f);
            previous=p.shift;
        }
        assert(previous==1);
        p.avoid(boss,720,40,720,std::numeric_limits<float>::infinity());
        assert(!p.side&&p.center()==720);
        p.avoid(boss,720,40,720,110);
        p.avoid(boss,std::numeric_limits<float>::quiet_NaN(),40,720,110);
        assert(!p.side&&p.center()==720);
    }
    for(int change:{0,1,2}){
        hud.plate.avoid(true,720,40,720,110);
        assert(hud.plate.center()!=720);
        g.time+=.1f;hud.read(g);assert(hud.plate.center()!=720);
        if(change==0)++g.b.slot;
        if(change==1)++g.boutId;
        if(change==2)g.time=0;
        hud.read(g);
        assert(hud.plate.center()==720&&!hud.plate.side);
    }
    printf("PASS %d rival positions, crest bounds, player HUD, side stability and reset\n",checked);
}
