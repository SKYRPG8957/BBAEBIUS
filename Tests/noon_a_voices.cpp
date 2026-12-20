#include "../Source/BBAEBIUS/SceneVoices.h"
#include <cassert>
#include <cstdio>
#include <vector>
#include <string>
using namespace Sand;
using S=SceneVoices;
using Space=S::Space;
using R=S::Reaction;
using Shot=S::Shot;
struct Blob {
    std::vector<unsigned char> data={'B','V','O','1',128,187,0,0,0,0,0,0,0,0,0,0};
    unsigned count=0;
    void put(size_t pos,unsigned n,int width=4){
        for(int k=0;k<width;++k)data[pos+k]=(n>>(8*k))&255;
    }
    void add(const std::string& k){
        size_t o=data.size();
        data.resize(o+22);
        put(o,++count);put(o+4,50);put(o+12,800);put(o+16,unsigned(k.size()),2);
        put(o+18,3,2);put(o+20,3,2);
        data.insert(data.end(),k.begin(),k.end());
        std::string who="왕말";
        data.insert(data.end(),who.begin(),who.end());
        data.insert(data.end(),1600,13);
        put(8,count);put(12,count*800);
    }
};
int main(){
    Blob b;
    for(auto k:{"intro.king","intro.oath","intro.prepare","intro.rival","intro.minwoo","boss.02",
               "boss.announce","shop.greet","shop.sale","shop.insufficient","combat.parry","combat.block",
               "hero.chest","hero.arm","hero.leg","hero.head","rival.hit","rival.spent","hero.spent",
               "horse.flee","crowd.throw","crowd.jeer","crowd.counter","crowd.cheer","result.victory","result.defeat",
               "hero.strike","rival.strike","ride.mount","hero.last","hero.bleed","crowd.storm",
               "ending.summit","ending.ash","ending.wind","ending.sorry"})b.add(k);
    while(b.count<300)b.add("king.urge");
    S s;Game g;g.boutId=9;
    auto now=[&](Space p){s.begin(g,p,false,false,100,100);};
    assert(s.voices.load(b.data.data(),b.data.size())&&s.voices.count()==300);
    auto is=[&](std::string_view event){assert(s.voices.caption().event==event);};
    now(Space::Contract);s.entrance(Shot::King);is("intro.king");
    auto head=s.voices.caption();s.mix(nullptr,50,false);
    s.entrance(Shot::King);assert(s.voices.caption().remaining<head.duration);
    s.entrance(Shot::Oath);is("intro.oath");s.entrance(Shot::Seal);is("");
    now(Space::Arrival);s.entrance(Shot::Prepare);is("intro.prepare");
    s.entrance(Shot::Horn);is("");s.entrance(Shot::Rival);is("intro.rival");
    s.entrance(Shot::Minwoo);is("intro.minwoo");
    now(Space::Boss);s.introduce(2);is("boss.02");
    now(Space::Gate);is("");now(Space::Boss);s.introduce(13);is("boss.announce");
    now(Space::Fight);
    Spectacle crowd{};crowd.bout=g.boutId;
    int landed=0;
    bool hold=false;
    auto poll=[&](){s.audience(crowd,[&](const auto&){++landed;},hold);};
    auto send=[&](R kind){
        unsigned serial=++crowd.sequence;
        crowd.events[serial%Spectacle::History]={serial,g.boutId,kind,0,-1,-1,{},"fallback",1};
        crowd.available=1;poll();
    };
    send(R::Jeer);is("crowd.jeer");send(R::Landing);poll();assert(landed==1);
    send(R::King);is("king.urge");assert(s.king());
    std::int16_t block[1600]={};s.mix(block,800,false);
    assert(block[650]>1000&&s.voices.caption().text=="말");
    auto first=s.voices.caption().id;s.mix(nullptr,100000,false);assert(!s.king());
    send(R::King);assert(s.voices.caption().id!=first);
    ++g.boutId;crowd.bout=g.boutId;now(Space::Fight);assert(!s.king());
    g.contacts=1;g.a.lastZone=Arm;s.contact(g);is("hero.arm");
    s.voices.stop();g.contacts=2;s.contact(g);is("rival.hit");
    s.voices.stop();g.b.hp=0;s.contact(g);is("");
    g.contacts=0;g.a.breath=12;s.contact(g);is("hero.spent");
    s.voices.stop();s.contact(g);is("");
    // Live audience reactions continue over the killing take, but the
    // announcer waits, speaks once and never leaks past an interrupted win.
    now(Space::Result);hold=true;send(R::Victory);is("");
    send(R::Landing);assert(landed==2);is("");
    s.begin(g,Space::Result,true,false,100,100);hold=false;poll();is("");
    now(Space::Result);poll();is("result.victory");
    s.voices.stop();poll();is("");
    hold=true;send(R::Victory);is("");assert(s.pendingWinner);
    now(Space::Lodge);hold=false;poll();is("");assert(!s.pendingWinner);
    Shop::Visit v;now(Space::Lodge);
    v.stage=Shop::Visit::Approach;s.merchant(v);is("shop.greet");
    v.stage=Shop::Visit::Inspect;v.cue=Shop::Visit::Refuse;s.merchant(v);is("shop.insufficient");
    v.stage=Shop::Visit::Handover;v.cue=Shop::Visit::Coins;s.merchant(v);is("shop.sale");
    now(Space::Epilogue);is("");now(Space::Title);is("");
    g.phase=Fight;g.b.hp=100;g.a.breath=99;g.time=14;
    now(Space::Fight);
    ++g.a.swingSerial;g.a.swing=.35;g.a.move=Slash;s.exchange(g);is("hero.strike");
    s.voices.stop();s.exchange(g);is("");
    g.time+=4;s.exchange(g);is("");
    g.a.bleed=2;s.exchange(g);is("hero.bleed");
    s.voices.stop();g.time+=6;s.exchange(g);is("");
    g.a.mounted=true;s.exchange(g);is("ride.mount");
    s.voices.stop();g.a.hp=0;g.time+=6;g.climate.bolt=1;s.exchange(g);is("");
    now(Space::Epilogue);
    s.finale(false,1.1);is("");
    s.finale(true,.8);is("ending.summit");s.finale(true,3.4);is("ending.ash");
    s.finale(true,6.2);is("ending.wind");s.finale(true,13.2);is("");
    s.finale(true,18.8);is("ending.sorry");s.finale(true,20.9);is("");
    now(Space::Title);is("");
    Blob locked;
    for(int i=1;i<=300;i++)
        locked.add(i==291?"hero.summit":i==292||i==293?"ending.summit":
                   i==296||i==298?"ending.ash":i==299?"ending.wind":"other");
    assert(s.voices.load(locked.data.data(),locked.data.size()));
    g.boutId=20;now(Space::Epilogue);s.storyFinal=true;
    s.finale(true,.63);assert(s.voices.caption().id==293);
    assert(!s.farewell(.49)&&s.farewell(.53)>0&&!s.farewell(.57));
    const auto gesture=s.farewell(.53);
    s.mix(nullptr,200,false);
    assert(gesture==s.farewell(.53));
    const auto remaining=s.voices.caption().remaining;
    s.finale(true,.87);assert(s.voices.caption().remaining==remaining);
    s.finale(true,3.41);assert(s.voices.caption().id==298);
    s.finale(true,6.20);assert(s.voices.caption().id==299);
    s.finale(true,14.2);assert(!s.voices.active());
    std::puts("300 synthetic BVO1 rows: one-shot cues, skip, role, wound, promotion, rotation, subtitles and merchant passed");
}
