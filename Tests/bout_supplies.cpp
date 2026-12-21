#include "../Source/BBAEBIUS/RunSave.h"
#include "../Source/BBAEBIUS/CampaignLoadout.h"
#include "../Source/BBAEBIUS/SupplyGoods.h"
#include <cassert>
#include <cstdio>

using namespace Sand;
using namespace Sand::Shop;
using Kit=BoutSupplies;
static void restore(Game& g,Visit& v){
    const auto data=RunSave::encode(g,v,351);
    Game after;Visit room;RunSave::Info info;
    assert(RunSave::decode(data.data(),data.size(),after,room,info));
    assert(after.packed.mask==g.packed.mask&&after.a.supplies.mask==g.a.supplies.mask);
    assert(g.purse.gold==after.purse.gold&&info.gold==g.purse.gold);
    if(g.phase==Reward)assert(v.supplies==room.supplies&&v.supply==room.supply);
    g=after;v=room;
}
static void use(){
    Fighter plain,ready;ready.supplies.mask=15;
    plain.start(Thrust,.6f,false);ready.start(Thrust,.6f,false);
    assert(fabsf((100-ready.breath)-.80f*(100-plain.breath))<.001f);
    assert(plain.power==ready.power&&plain.reach()==ready.reach());
    plain.shieldImpact(Slash,Arm,.6f,.4f,false,false,false);
    ready.shieldImpact(Slash,Arm,.6f,.4f,false,false,false);
    assert(fabsf((100-ready.guard)-.75f*(100-plain.guard))<.001f);
    plain.bleed=ready.bleed=4;
    plain.decay(.1f);ready.decay(.1f);
    assert(plain.hp<100&&fabsf((100-ready.hp)-.70f*(100-plain.hp))<.001f);
    assert(plain.warmth==ready.warmth);
    Game g;
    g.a.supplies=ready.supplies;g.a.breath=10;g.tick(.01f,Dodge);
    assert(g.a.evading()&&g.a.breath<1);
    g.restart();g.a.breath=10;g.tick(.01f,Dodge);
    assert(!g.a.evading()&&!g.a.supplies.mask);
}
static void cycle(Series series,int w,int h){
    Game g;Visit v;
    g.extendedStory=g.field=g.playerView=true;g.selectSeries(series);
    g.b.hp=0;g.tick(.01f,0);
    assert(g.phase==Reward);g.wait=4;
    v.begin(g,0);v.enterRoom(g);v.openCatalog(g);v.next(Visit::Inspect);v.reach=1;v.blend=1;
    auto send=[&](int command){return v.advance(g,.02f,0,0,0,0,command);};
    auto click=[&](Market::Rect box){
        const float s=fminf(w/1440.f,h/810.f);
        send(Market::pointer(v.display,w*.5f+(box.x-720)*s,h*.5f+(box.y-405)*s,w,h,v.supplies));
    };
    click(Market::tab(Market::PrepTab));
    assert(v.supplies&&v.shopping()&&!v.hasProduct());
    const int paid=g.purse.gold;
    assert(!g.packed.pack(-1,g.purse.gold)&&!g.packed.pack(Kit::Count,g.purse.gold));
    click(Market::service(Kit::Wrap));
    assert(v.supply==Kit::Wrap&&g.purse.gold==paid);
    click(Market::Order);assert(g.purse.gold==paid-65&&v.cue==Visit::Coins&&!v.sold);
    restore(g,v);
    click(Market::Order);assert(g.purse.gold==paid-65&&v.cue==Visit::Refuse);
    click(Market::service(Kit::Laces));click(Market::Order);
    assert(!g.packed.has(Kit::Laces)&&v.cue==Visit::Refuse&&g.purse.gold==paid-65);
    click(Market::Upgrade);assert(g.purse.gold==paid-65);
    g.purse.gold=400;
    v.advance(g,.02f,One);v.advance(g,.02f,Shove);
    for(int i=0;i<30;++i)v.advance(g,.02f,Shove);
    assert(g.purse.gold==360&&g.packed.has(Kit::Resin));
    click(Market::tab(0));assert(!v.supplies);
    click(Market::Order);assert(v.sold&&g.purse.boughtBout==g.boutId);
    int gold=g.purse.gold;assert(gold<360);
    for(int i=0;i<200;++i)v.advance(g,.02f,0);
    v.position={-1.6f,0,0};
    v.advance(g,.02f,Shove);
    for(int i=0;i<55;++i)v.advance(g,.02f,0);
    assert(!v.supplies&&v.shopping()&&v.sold&&g.purse.gold==gold);
    click(Market::tab(1));assert(!v.supplies&&v.tab()==1);
    click(Market::tab(Market::PrepTab));assert(v.supplies);
    click(Market::service(Kit::Strap));click(Market::Order);
    click(Market::service(Kit::Laces));click(Market::Order);
    assert(g.purse.gold==gold-135&&g.packed.mask==15u);
    restore(g,v);
    click(Market::Back);assert(v.stage==Visit::Withdraw);
    assert(!v.prepare(g)&&g.purse.gold==gold-135);
    assert(g.leaveArmory());fitPlayer(g);
    assert(g.phase==Fight&&!g.packed.mask&&g.a.supplies.mask==15u&&!g.b.supplies.mask);
    restore(g,v);
    auto invalid=g;invalid.a.supplies.mask=16;
    assert(RunSave::encode(invalid,v,352).empty());
    g.nextBout();assert(!g.a.supplies.mask&&!g.packed.mask);
    g.restart();assert(!g.a.supplies.mask&&!g.packed.mask&&!g.purse.gold);
}
static void counter(){
    Mesh m;
    for(int type=0;type<Kit::Count;++type){
        supplyItem(m,type);
        assert(m.size>500&&m.size<50000&&m.size%3==0);
        float low=2,high=0;
        for(int i=0;i<m.size;++i){
            const auto p=m.data[i].p;
            assert(fabsf(p.x)<.16f&&fabsf(p.y)<.36f);
            assert(m.data[i].n.len()>.90f&&std::isfinite(p.z));
            low=fminf(low,p.z);high=fmaxf(high,p.z);
        }
        assert(fabsf(low-Pad)<.0001f&&high<Pad+.25f&&high>Pad+.039f);
    }
    supplyItem(m,-1);assert(!m.size);
}
int main(){
    counter();
    for(auto mode:{Series::Story,Series::Infinite,Series::Classic}){
        cycle(mode,1280,720);cycle(mode,1024,768);cycle(mode,3440,1440);
    }
    use();
    std::puts("Four supplies, input, one-match lifetime, equipment order, save and replay OK");
}
