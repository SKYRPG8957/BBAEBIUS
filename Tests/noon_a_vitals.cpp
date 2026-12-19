#include "../Source/BBAEBIUS/DuelVitals.h"
#include <cassert>
#include <cstdio>
using namespace Sand;
int main(){
    Game g;DuelVitals hud;
    g.field=g.playerView=g.extendedStory=true;g.series=Series::Story;g.level=2;g.round();
    hud.read(g);
    assert(hud.player.hp==1&&hud.rival.hp==1);
    g.time+=.2f;g.b.hp*=.5f;
    hud.read(g);
    const auto& r=hud.rival;
    assert(r.tail(g.time)==1&&r.hp==.5f&&r.tail(g.time+1)==.5f);
    assert(r.tail(g.time+.29f)>.5f&&r.tail(g.time+.29f)<1);
    g.time+=.29f;g.b.slot+=1;hud.read(g);assert(r.tail(g.time)==.5f);
    const int gold=g.purse.gold;
    for(int i=0;i<=18;++i){
        g.level=i?i:1;g.round();hud.read(g);assert(r.tail(g.time)==r.hp);
        for(int k:{-10,0,20,60,100,130}){
            g.a.breath=float(k);g.a.guard=float(k);g.b.hp=g.b.maxHp*k*.01f;
            g.a.gear.shieldBroken=k<0;g.a.gear.shieldWear=1.f-k*.01f;
            hud.read(g);int calls=0;
            auto rect=[&](float x,float y,float w,float h,DuelVitals::Paint color){
                assert(x>=-720&&x+w<=2161&&y>=0&&y+h<=775&&w>0&&h>0&&color.a>=0&&color.a<=1);
                ++calls;
            };
            auto line=[&](float a,float b,float c,float d,DuelVitals::Paint,float size){
                assert(a>20&&a<1090&&c>20&&c<1090&&b>23&&b<771&&d>23&&d<771&&size>0);
                ++calls;
            };
            hud.draw(storyBoss(i),rect,line);assert(calls<135);
            assert(hud.player.breath>=0&&hud.player.breath<=1&&hud.rival.hp>=0&&hud.rival.hp<=1);
            if(k<0)assert(hud.player.broken&&!hud.player.shield&&hud.player.integrity==0);
        }
    }
    g.b.severed=true;g.b.gear.shieldBroken=true;g.b.hp=0;
    hud.read(g);assert(r.lost&&r.broken&&!r.shield&&r.integrity==0);
    g.time=0;g.b.hp=g.b.maxHp;hud.read(g);assert(r.tail(g.time)==1);
    assert(g.purse.gold==gold);
    puts("18 duels: echo, handoff, state bounds, damaged and lost shield OK");
}
