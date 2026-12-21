#include "../Source/BBAEBIUS/SceneVoices.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
#include <set>
#include <vector>
using namespace Sand;
using S=SceneVoices;
using Room=S::Space;
using ShopView=Shop::Visit;
static std::vector<unsigned char> fixture(){
    std::vector<unsigned char> b={'B','V','O','1',128,187,0,0,0,0,0,0,0,0,0,0};
    unsigned n=0,total=0;
    auto put=[&](size_t p,unsigned v,int width=4){for(int k=0;k<width;++k)b.at(p+k)=(v>>(k*8))&255;};
    auto add=[&](int id,const std::string& key){
        const auto p=b.size();b.resize(p+22);
        const unsigned frames=id==420?135000:id==421?69500:id>=440?112000:800;
        put(p,id);put(p+4,89);put(p+12,frames);put(p+16,unsigned(key.size()),2);
        put(p+20,id>=420?1:0,2);
        b.insert(b.end(),key.begin(),key.end());
        if(id>=420)b.push_back('x'); // Synthetic subtitle, no team recordings.
        b.insert(b.end(),frames*2,13);
        put(8,++n);total+=frames;put(12,total);
    };
    add(402,"intro.king");add(403,"intro.oath");add(404,"gate.call");
    for(int i=410;i<=413;++i)add(i,"king.urge");
    add(57,"shop.helm");add(59,"shop.greet");add(420,"shop.arrive");add(421,"shop.ask");
    for(int i:{0,1,2,4,5}){
        add(430+i,"shop.pitch."+std::to_string(i));add(440+i,"shop.sale."+std::to_string(i));
    }
    for(int n:{1,2,5,11,12,22,32,35,45})add(450+n,"shop.short."+std::to_string(n));
    return b;
}

// Walk to the counter as soon as the room opens. Browse while the seller
// speaks, try an unaffordable item, then buy another without waiting.
static void counter(const std::vector<unsigned char>& bank,int hz){
    Game g;g.field=g.playerView=g.extendedStory=true;g.series=Series::Story;g.round();
    S s;assert(s.voices.load(bank.data(),bank.size()));
    s.begin(g,Room::Fight,false,false,90,100);
    g.phase=Reward;g.wait=4;g.purse.settle(g.boutId,1,false);
    ShopView v;v.begin(g,0);v.enterRoom(g);v.openCatalog(g);
    auto tick=[&](int keys=0){
        v.advance(g,1.f/hz,keys);
        s.begin(g,Room::Lodge,false,false,90,100);s.merchant(v,&g.purse);
        s.voices.mix(nullptr,48000/hz);
    };
    auto id=[&](){return s.voices.caption().id;};
    auto awaitCue=[&](unsigned previous,unsigned target){
        for(int i=0;i<12*hz&&id()!=target;++i){
            assert(!id()||id()==previous);tick();
        }
        assert(id()==target&&!s.voices.caption().text.empty());
    };
    tick();assert(id()==420);
    for(int n=0;!v.atCounter();++n){assert(n<hz);tick(Forward);}
    const auto arriving=s.voices.caption();
    tick(Shove);assert(v.stage==ShopView::Approach);
    for(int n=0;v.stage==ShopView::Approach;++n){assert(n<hz);tick();}
    tick(Two);
    assert(v.shopping()&&v.display==Armorer::Mace&&id()==420&&s.voices.caption().remaining<arriving.remaining);
    awaitCue(420,421);
    const auto question=s.voices.caption();
    s.begin(g,Room::Lodge,true,false,90,100);s.merchant(v,&g.purse);s.mix(nullptr,48000,false);
    assert(id()==421&&s.voices.caption().remaining==question.remaining);
    tick(Aim);tick();tick(Two);
    assert(v.shopping()&&v.display==Armorer::Spear&&id()==421&&s.voices.caption().remaining<question.remaining);
    awaitCue(421,435);
    assert(v.display==Armorer::Spear&&v.stage==ShopView::Inspect);
    tick(Shove);assert(id()==485&&g.purse.gold==100&&!v.sold);
    for(int repeat=0;repeat<4;++repeat){
        auto prior=s.voices.caption();
        for(int i=0;i<hz/5;++i)tick();
        tick(Shove);
        auto after=s.voices.caption();
        assert(after.id==485&&after.text==prior.text&&after.remaining<prior.remaining);
        assert(g.purse.gold==100&&!g.purse.boughtBout);
    }
    tick(Aim);assert(!id()); // The previous shortfall no longer applies.
    awaitCue(0,430);tick(Shove);
    assert(v.sold&&g.purse.gold==15&&id()==440&&!s.voices.caption().text.empty());
    assert(!s.askPending&&!s.pitchPending);
    for(int n=0;n<3*hz;++n){
        tick(n%2?Shove:0);
        assert(!id()||id()==440);
        assert(g.purse.tier(Armorer::Sword)==1&&g.purse.gold==15);
    }
    assert(!id()&&v.shopping());
    tick(Back);for(int i=0;i<hz;++i)tick();
    assert(v.stage==ShopView::Explore&&g.purse.gold==15);
    std::printf("%d Hz arrival, question, browsing, repeated refusal and single receipt OK\n",hz);
}
int main(int argc,char** argv){
    auto b=fixture();
    if(argc>1){
        std::ifstream f(argv[1],std::ios::binary);assert(f);
        b.assign(std::istreambuf_iterator<char>(f),{});
    }
    S s;Game g;g.field=g.playerView=true;g.series=Series::Story;g.round();
    assert(s.voices.load(b.data(),b.size()));
    auto room=[&](Room r,bool pause=false){s.begin(g,r,pause,false,90,100);};
    std::set<unsigned> heard;
    auto expect=[&](unsigned id){
        auto cue=s.voices.caption();
        if(cue.id!=id)fprintf(stderr,"expected %u heard %u\n",id,cue.id);
        assert(cue.id==id);
        if(id)heard.insert(id);
    };
    auto finish=[&](){s.voices.mix(nullptr,48000*12);};
    room(Room::Contract);s.entrance(S::Shot::King);expect(402);
    s.entrance(S::Shot::Oath);expect(403);s.entrance(S::Shot::Seal);expect(0);
    g.entry.reset(true);room(Room::Gate,true);expect(0);
    room(Room::Gate);expect(404);g.entry.moving=true;room(Room::Gate);expect(404);
    finish();room(Room::Gate);expect(0);
    g.entry.reset(false);g.roundTime=4;room(Room::Fight);
    for(int k=0;k<4;++k){
        s.urge("clock");auto cue=s.voices.caption();
        assert(cue.id>=410&&cue.id<=413);expect(cue.id);s.mix(nullptr,48000*6,false);
    }
    assert(heard.size()==7);
    for(int id:{0,1,2,4,5}){
        ++g.boutId;room(Room::Lodge);
        ShopView v;v.begin(g,0);v.display=id;
        auto speak=[&](){s.merchant(v,&g.purse);};
        speak();expect(420);finish();
        v.stage=ShopView::Approach;speak();finish();
        v.stage=ShopView::Inspect;speak();expect(421);finish();speak();expect(430+id);
        v.stage=ShopView::Exchange;speak();expect(0);
        v.stage=ShopView::Inspect;speak();expect(430+id);
        v.stage=ShopView::Handover;v.sold=true;v.cue=ShopView::Coins;speak();expect(440+id);
        v.stage=ShopView::Withdraw;v.cue=ShopView::Slide;speak();expect(440+id);
        v.stage=ShopView::Depart;speak();expect(0);
    }
    for(int n:{1,2,5,11,12,22,32,35,45,3,0}){
        ++g.boutId;room(Room::Lodge);
        ShopView v;v.display=Armorer::Mace;v.cue=ShopView::Refuse;v.stage=ShopView::Inspect;
        const int cash=g.purse.gold=g.purse.price(v.display)-n;
        s.merchant(v,&g.purse);
        if(n&&n!=3){
            expect(450+n);s.voices.mix(nullptr,400);
            const auto left=s.voices.caption().remaining;
            s.merchant(v,&g.purse);expect(450+n);
            assert(s.voices.caption().remaining==left);
            finish();s.merchant(v,&g.purse);expect(450+n);
        }else assert(s.voices.caption().id<450);
        assert(g.purse.gold==cash);
    }
    assert(heard.size()==28);
    ++g.boutId;room(Room::Lodge);
    ShopView helm;helm.display=Armorer::Helmet;helm.stage=ShopView::Inspect;
    auto sample=[&](){s.merchant(helm,&g.purse);};
    sample();sample();expect(57);
    // With 90 gold the 95-gold model must quote a five-gold deficit,
    // even though the basic helmet would be affordable.
    helm.form=1;g.purse.gold=90;helm.cue=ShopView::Refuse;sample();expect(455);
    helm.cue=ShopView::Slide;helm.form=0;sample();expect(0);
    helm.cue=ShopView::Coins;helm.stage=ShopView::Handover;sample();expect(442);
    for(int hz:{30,60,120})counter(b,hz);
    printf("28 new cues including 5 wares, 5 purchases, 9 exact deficits and 4 royal alternates OK\n");
}
