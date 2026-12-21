#include "../Source/BBAEBIUS/ArmoryVisit.h"
#include "../Source/BBAEBIUS/FolioControls.h"
#include "../Source/BBAEBIUS/CampaignLoadout.h"
#include "../Source/BBAEBIUS/LookTurn.h"
#include <cassert>
#include <cstdio>
using namespace Sand;
using namespace Sand::Shop;

static void purchase(int id,int form,int w,int h){
    Game g;
    g.extendedStory=true;g.selectSeries(Series::Story);
    g.phase=Reward;g.wait=5;g.purse.settle(g.boutId,1,false);
    Visit v;v.begin(g,0);v.enterRoom(g);v.openCatalog(g);
    v.stage=Visit::Inspect;v.blend=v.reach=1;
    auto point=[&](Market::Rect r){
        const float scale=fminf(w/1440.f,h/810.f);
        return Market::pointer(v.display,w*.5f+(r.x-720)*scale,h*.5f+(r.y-405)*scale,w,h);
    };
    auto click=[&](int command){v.advance(g,.015f,0,0,0,0,command);};
    const int tab=Market::page(id);
    click(point(Market::tab(tab)));
    int col=0;
    while(Market::family(tab,col)!=id){++col;assert(col<Market::count(tab));}
    const int choice=point(Market::cell(tab,col,form));
    assert(choice==Armorer::shelf(id,form));
    click(choice);click(choice);
    assert(v.shopping()&&v.display==id&&v.form==form&&g.purse.gold==100);
    assert(point(Market::Order)==Market::Buy&&point(Market::Back)==Market::Leave);
    click(point(Market::Upgrade));assert(!v.sold);
    const int price=g.purse.quote(id,form);
    click(point(Market::Order));
    if(price>100){
        assert(!v.sold&&g.purse.gold==100&&v.cue==Visit::Refuse);
        g.purse.gold=price;
        click(point(Market::Order));
    }
    assert(v.sold&&g.purse.has(id,form)&&g.purse.gold==(price>100?0:100-price));
    const int remaining=g.purse.gold;
    for(int i=0;i<180;++i)v.advance(g,1.f/60,Shove);
    assert(v.shopping()&&g.purse.gold==remaining);
    click(point(Market::Back));
    for(int i=0;i<56;++i)v.advance(g,1.f/60,0);
    assert(v.stage==Visit::Explore&&g.purse.gold==remaining);
    assert(v.stored(id));
    v.advance(g,.03f,0);v.position={-2.63f,1.97f,0};
    for(int i=0;i<30;++i)if(v.advance(g,.03f,Shove))break;
    assert(v.departed&&g.leaveArmory()&&!v.rested);
    fitPlayer(g);assert(g.purse.model(id)==form);
    if(id==Armorer::Helmet){
        const auto kit=CampaignKit::read(g.a.fittings.outfit(0));
        assert(!g.a.bareHead&&kit.helm==form+1&&kit.hand==0&&kit.board==0&&kit.coat==0);
        Fighter plain=g.a;plain.fittings.helm=0;
        plain.receive(Slash,Head,.33f,.17f);
        g.a.receive(Slash,Head,.33f,.17f);
        assert(g.a.hp>plain.hp);
    }
}
int main(){
    for(int width:{1024,1280,1920,2560,3440})
        for(int id:Visit::slots)for(int i=0;i<Armorer::forms(id);++i)purchase(id,i,width,1080);
    for(bool saved:{false,true})for(bool pages:{false,true}){
        Folio::StartBook b;b.flip(pages);
        for(int i=0;i<b.count(saved);++i){
            auto a=b.area(b.row(i));b.point(a.x,a.y,saved);
            assert(b.action(true,false,saved)==b.row(i)&&b.action(false,true,saved)==b.row(i));
            assert(!Folio::Exit.contains(a.x,a.y));
            b.move(1,saved);
        }
        assert(!b.selected);
    }
    for(int hz:{30,60,120}){
        for(int block:{0,int(Guard),int(Light)}){
            Game g;g.field=g.playerView=true;g.round();g.think=10;
            g.b.p={30,0,0};g.focused=true;
            for(int i=0;i<hz*6/10;++i)g.tick(1.f/hz,Back|block);
            assert(dot(g.a.face,g.forward())>.999f&&g.a.p.x<-1.65f);
            assert(dot(g.a.stride,g.a.face)<-.99f);
        }
    }
    assert(chargeLook(true,true)>0&&chargeLook(true,false)==0&&chargeLook(false,false)==1);
    puts("21 products x 5 viewports, head-only protection, menus, third-person retreat, charge look OK");
}
