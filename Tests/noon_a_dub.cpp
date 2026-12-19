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
    unsigned n=0;
    auto put=[&](size_t p,unsigned v,int width=4){for(int k=0;k<width;++k)b.at(p+k)=(v>>(k*8))&255;};
    auto add=[&](int id,const std::string& key){
        const auto p=b.size();b.resize(p+22);
        put(p,id);put(p+4,89);put(p+12,800);put(p+16,unsigned(key.size()),2);
        b.insert(b.end(),key.begin(),key.end());b.insert(b.end(),1600,13);
        put(8,++n);put(12,n*800);
    };
    add(402,"intro.king");add(403,"intro.oath");add(404,"gate.call");
    for(int i=410;i<=413;++i)add(i,"king.urge");
    add(59,"shop.greet");add(420,"shop.arrive");add(421,"shop.ask");
    for(int i:{0,1,2,4,5}){
        add(430+i,"shop.pitch."+std::to_string(i));add(440+i,"shop.sale."+std::to_string(i));
    }
    for(int n:{1,2,5,11,12,22,32,35,45})add(450+n,"shop.short."+std::to_string(n));
    return b;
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
        if(n&&n!=3)expect(450+n);else assert(s.voices.caption().id<450);
        assert(g.purse.gold==cash);
    }
    assert(heard.size()==28);
    printf("28 new cues including 5 wares, 5 purchases, 9 exact deficits and 4 royal alternates OK\n");
}
