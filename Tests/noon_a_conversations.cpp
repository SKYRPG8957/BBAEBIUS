#include "../Source/BBAEBIUS/SceneVoices.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <map>
#include <set>
#include <string>
#include <vector>
using namespace Sand;
using Room=ArenaBus::Space;
using NMove=DuelNerve::Move;
using Data=std::vector<unsigned char>;
static unsigned word(const Data& b,size_t p,int n=4){
    unsigned v=0;
    for(int j=0;j<n;++j)v|=unsigned(b.at(p+j))<<(8*j);
    return v;
}
static Data fixture(){
    Data b={'B','V','O','1',128,187,0,0,0,0,0,0,0,0,0,0};
    auto write=[&](size_t p,unsigned v,int n=4){for(int j=0;j<n;++j)b.at(p+j)=(v>>(8*j))&255;};
    unsigned id=0;
    for(std::string key:{"title.welcome","story.start","rival.fear","rival.plead","shop.origin",
        "shop.armor","boss.02","herald.02","mentor.yield","hero.press","rival.heavy","rival.heavy","rival.hit","hero.first"}){
        size_t p=b.size();b.resize(p+22);
        write(p,++id);write(p+4,46);write(p+12,1000);write(p+16,unsigned(key.size()),2);
        b.insert(b.end(),key.begin(),key.end());b.insert(b.end(),2000,17);
    }
    write(8,id);write(12,id*1000);
    return b;
}
static void rotation(const Data& b){
    DialogueBank v;
    assert(v.load(b.data(),b.size()));
    std::map<std::string,std::set<unsigned>> events;
    size_t p=16;
    for(unsigned i=0;i<word(b,8);++i){
        auto n=word(b,p+16,2);
        events[std::string((const char*)&b.at(p+22),n)].insert(word(b,p));
        p+=22+n+word(b,p+18,2)+word(b,p+20,2)+2*word(b,p+12);
    }
    assert(p==b.size());
    size_t seen=0;
    for(auto& pair:events){
        auto& ids=pair.second;
        size_t count=ids.size();
        for(size_t i=0;i<count;++i){
            v.resetScene(true);assert(v.play(pair.first));
            assert(ids.erase(v.caption().id)==1);
            ++seen;v.mix(nullptr,48000*60);assert(!v.active());
        }
    }
    assert(seen==v.count());
    printf("BVO1 %zu takes selectable through %zu keys\n",seen,events.size());
}
static Game setup(int level){
    Game g;
    g.series=Series::Story;g.field=g.playerView=g.extendedStory=true;
    g.climate.forced=Climate::Clear;g.level=level;g.round();
    g.a.p={0,0,g.a.p.z};g.b.p={1.92f,0,g.b.p.z};
    return g;
}
static void rooms(const Data& b){
    SceneVoices s;assert(s.voices.load(b.data(),b.size()));
    auto g=setup(1);
    auto room=[&](Room r,bool pause=false){s.begin(g,r,pause,false,80,100);};
    auto is=[&](std::string_view key){
        if(s.voices.caption().event!=key)fprintf(stderr,"expected %s received %s\n",std::string(key).c_str(),std::string(s.voices.caption().event).c_str());
        assert(s.voices.caption().event==key);
    };
    room(Room::Title,true);is("");room(Room::Title);is("title.welcome");
    s.voices.stop();room(Room::Title);is("");
    room(Room::Fight);is("story.start");s.voices.stop();
    g.nerve.enter(NMove::Flee,1.68f);g.nerve.age=.24f;
    room(Room::Fight,true);s.exchange(g);is("");
    room(Room::Fight);s.exchange(g);is("rival.fear");
    g.nerve.enter(NMove::Fold,4.35f);g.nerve.age=.15f;s.exchange(g);is("rival.plead");
    auto cap=s.voices.caption();room(Room::Fight,true);s.mix(nullptr,800,false);
    assert(s.voices.caption().remaining==cap.remaining);
    room(Room::Fight);s.mix(nullptr,800,true);
    assert(s.voices.caption().remaining<cap.remaining);
    s.voices.stop();s.exchange(g);is("");
    g.b.hp=0;g.nerve.enter(NMove::Press,2);g.nerve.age=.29f;s.exchange(g);is("");
    room(Room::Lodge);Shop::Visit v;
    v.stage=Shop::Visit::Approach;s.merchant(v);is("shop.origin");s.voices.stop();
    v.stage=Shop::Visit::Inspect;v.age=6;v.elapsed=1.55f;v.display=Armorer::Cuirass;
    s.merchant(v);is("shop.armor");s.voices.stop();
    v.age=12;s.merchant(v);is("");
    g.level=2;g.round();room(Room::Boss);s.introduce(2);is("boss.02");
    room(Room::Fight);g.round();room(Room::Boss);s.introduce(2);is("herald.02");
    room(Room::Fight);g.nerve.enter(NMove::Fold,3);g.nerve.age=.25f;s.exchange(g);is("rival.plead");
    g.phase=Reward;g.b.trauma.ending=Condition::Incapacitated;room(Room::Result);is("");
    Spectacle c{};c.bout=g.boutId;c.sequence=1;c.available=1;
    c.events[1]={1,g.boutId,Spectacle::Reaction::Victory,0,-1,-1,{},"",1};
    s.audience(c,[](const auto&){});is("mentor.yield");s.voices.stop();
    s.audience(c,[](const auto&){});is("");
}
static void live(const Data& b,int hz,bool fold,bool strike){
    SceneVoices s;assert(s.voices.load(b.data(),b.size()));
    auto g=setup(1);
    s.begin(g,Room::Fight,false,false,90,100);s.voices.stop();
    if(fold)g.b.hp=g.b.maxHp*.30f;
    if(strike){
        // The fear cue requires a penetrating blow. Intact mail absorbs the slash.
        g.b.armorDamage[Fighter::armorIndex(Chest,false)]=255;
        g.a.p={-.88f,0,0};g.b.p={.88f,0,0};g.yaw=0;
        g.a.face={1,0,0};g.b.face={-1,0,0};
        g.think=1.36f;g.b.stun=.62f;
    }else g.b.receive(Slash,Chest,fold?.90f:1.f,fold?.67f:.99f);
    int count=0;unsigned previous=0;
    for(int k=0;k<hz*5;++k){
        if(strike&&k==hz*3/10){
            g.a.target=Chest;g.a.start(Slash,fold?.67f:.99f,false);
        }
        g.tick(1.f/hz,0);s.begin(g,Room::Fight,false,false,90,100);
        s.contact(g);s.exchange(g);
        const auto cue=s.voices.caption();
        if(g.b.touchSerial)assert(cue.event!="hero.first");
        if(cue.event==(fold?"rival.plead":"rival.fear")&&cue.id!=previous){
            ++count;assert(g.b.hp>0&&g.nerve.move==(fold?NMove::Fold:NMove::Flee));
            printf("%d Hz at %.3f s %s take %u\n",hz,g.roundTime,std::string(cue.event).c_str(),cue.id);
        }
        previous=cue.id;s.voices.mix(nullptr,48000/hz);
    }
    assert(count==1);
}
int main(int argc,char** argv){
    Data b=fixture();
    if(argc>1){
        std::ifstream f(argv[1],std::ios::binary);assert(f);
        b.assign(std::istreambuf_iterator<char>(f),{});
    }
    rotation(b);rooms(b);
    for(int hz:{30,60,120})for(bool fold:{false,true})for(bool strike:{false,true})live(b,hz,fold,strike);
}
