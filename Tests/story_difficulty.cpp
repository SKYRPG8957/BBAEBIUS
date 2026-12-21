#include "../Source/BBAEBIUS/RunSave.h"
#include "../Source/BBAEBIUS/FolioControls.h"
#include <cassert>
#include <cstdio>
#include <cmath>

namespace {
using namespace Sand;
using Mode=StoryDifficulty;
constexpr Mode Modes[]={Mode::Easy,Mode::Normal,Mode::Hard};
Game bout(Mode mode,int round=1,unsigned seed=1){
    Game g;
    g.field=g.playerView=g.extendedStory=true;
    g.series=Series::Story;g.difficulty=mode;g.level=round;g.rng.seed=seed;
    g.climate.forced=Climate::Clear;g.round();
    g.roundTime=2;g.think=0;
    g.a.p={0,0,0};g.b.p={1.72f,0,0};
    g.practice.random.seed=seed;
    return g;
}
void menu(){
    using Book=Folio::StartBook;
    for(bool saved:{true,false}){
        Book b;b.flip(true);b.point(340,392,saved);
        assert(b.action(true,false,saved)==Book::Story);
        b.pickDifficulty();b.point(340,392,saved); // stationary cursor after click
        assert(b.action(false,true,saved)==Book::Normal&&!b.open&&!b.loading);
        b.move(1,saved);assert(b.action(false,true,saved)==Book::Hard);
        b.move(1,saved);assert(b.action(false,true,saved)==Book::Back);
        assert(b.count(saved)==4);
        for(int i=0;i<b.count(saved);++i){
            const auto choice=b.row(i);const auto hit=b.area(choice);
            b.point(hit.x,hit.y,saved,true);assert(b.action(true,false,saved)==choice);
            b.point(hit.x+hit.w,hit.y,saved);assert(b.action(true,false,saved)==Book::Nothing);
        }
        b.flip(b.choosing);assert(b.open&&!b.choosing&&b.row(b.selected)==Book::Story);
    }
}
void parity(){
    for(int level=1;level<=NoonLength;++level){
        const auto normal=bout(Mode::Normal,level);
        for(auto mode:Modes){
            auto g=bout(mode,level);
            assert(g.b.maxHp==normal.b.maxHp&&g.b.armor==normal.b.armor&&g.a.maxHp==normal.a.maxHp);
            assert(g.a.power==1&&g.b.power==1&&g.a.guard==g.b.guard);
            if(g.card.teams())for(auto& lane:g.lanes)assert(lane.ally.power==1&&lane.rival.power==1);
            for(int action:{Slash,Thrust,Swing,Smash,Bash})for(int zone:{Chest,Arm,Leg,Head}){
                // Same armour, kit, incidence and preparation. Compare both directions.
                Fighter lhs=g.a,rhs=g.b;
                lhs.mounted=rhs.mounted=false;
                lhs.school=rhs.school=School::Open;lhs.armor=rhs.armor=.17f;
                lhs.weapon=rhs.weapon=action==Swing||action==Smash;
                lhs.move=rhs.move=action;lhs.hp=rhs.hp=100;
                lhs.receive(action,zone,g.mountedPower(rhs,rhs.face),.55f,true,1);
                rhs.receive(action,zone,g.mountedPower(lhs,lhs.face),.55f,true,1);
                assert(std::fabs(lhs.hp-rhs.hp)<.0001f&&lhs.hp<100);
            }
        }
    }
    Game g;assert(g.difficulty==Mode::Normal);
    g.extendedStory=true;g.difficulty=Mode::Hard;
    g.selectSeries(Series::Infinite);assert(!g.hardStory()&&!g.easyStory());
    g.selectSeries(Series::Classic);assert(!g.hardStory()&&!g.easyStory());
}
void afterContact(){
    auto g=bout(Mode::Hard,3);
    g.b.start(Slash,.57f,true);
    g.b.swing=.34f;g.b.cool=.57f;g.b.target=Chest;
    g.observeMelee(g.b,g.a,.3f);
    g.observeMelee(g.b,g.a,.3f);
    assert(g.practice.links==1&&g.followingThrough());
    auto early=g;assert(!early.rivalTurn(1.72f));
    early.b.swing=0;early.rivalTurn(1.72f);assert(!early.b.swing);
    auto check=g;
    check.observeMelee(check.a,check.b,.18f);assert(!check.followingThrough());
    for(int type=0;type<6;++type){
        auto x=g;
        switch(type){
        case 0:x.b.stun=.3f;break;
        case 1:x.b.breath=19;break;
        case 2:x.roundTime+=1.3f;break;
        case 3:x.b.gear.weaponBroken=true;break;
        case 4:x.b.rightArmLost=true;break;
        case 5:x.nerve.enter(DuelNerve::Move::Flee,1);break;
        }
        assert(!x.followingThrough());
    }
    g.b.swing=g.b.cool=0;g.roundTime+=.59f;
    assert(g.rivalTurn(1.72f)&&g.b.swing>0&&g.b.wind>=.235f&&g.b.target!=Chest);
    auto parry=g;parry.observeMelee(parry.b,parry.a,0,true);
    assert(!parry.followingThrough()&&!parry.practice.links);
    auto miss=g;miss.observeMelee(miss.b,miss.a,-1);
    assert(!miss.followingThrough()&&!miss.practice.links);
    g.observeMelee(g.b,g.a,.22f);
    assert(g.practice.links==2);
    g.b.swing=g.b.cool=g.think=0;g.roundTime+=.91f;
    assert(g.rivalTurn(1.72f)&&g.b.swing>0&&g.b.cool-g.b.swing>.43f);
    g.observeMelee(g.b,g.a,.22f);
    assert(g.practice.links==0&&g.practice.resetUntil>g.roundTime);
}
void journal(){
    for(auto mode:Modes){
        auto g=bout(mode,7);Shop::Visit v;
        g.b.power=1.79f;g.lanes[0].rival.power=1.52f;
        auto data=RunSave::encode(g,v,891);
        assert(!data.empty()&&data[4]==3);
        RunSave::Info info;Game loaded;
        assert(RunSave::decode(data.data(),data.size(),loaded,v,info));
        assert(loaded.difficulty==mode&&info.difficulty==mode);
        assert(loaded.b.power==1&&loaded.lanes[0].rival.power==1);
        loaded.restart();assert(loaded.difficulty==mode);
        RunSave::Bytes tail;
        RunSave::Archive<false> sizes{&tail};
        RunSave::extras(sizes,g,v);
        const size_t endV2=data.size()-4-tail.size(),appendix=endV2-17;
        auto seal=[&](){
            auto hash=RunSave::digest(data.data(),data.size()-4);
            for(int k=0;k<4;++k)data[data.size()-4+k]=std::uint8_t(hash>>(8*k));
        };
        for(auto offset:{0,1}){
            auto old=data[appendix+offset];data[appendix+offset]=9;seal();
            loaded.level=141;info.level=15;
            assert(!RunSave::decode(data.data(),data.size(),loaded,v,info)&&loaded.level==141&&info.level==15);
            data[appendix+offset]=old;
        }
        data.resize(endV2+4);data[4]=2;seal();
        assert(RunSave::decode(data.data(),data.size(),loaded,v,info));
        assert(loaded.difficulty==mode&&info.difficulty==mode&&!loaded.packed.mask);
        data.resize(appendix+4);data[4]=1;seal();
        assert(RunSave::decode(data.data(),data.size(),loaded,v,info));
        assert(loaded.difficulty==Mode::Normal&&info.difficulty==Mode::Normal&&loaded.b.power==1);
        assert(loaded.level==7&&info.sequence==891&&loaded.lanes[0].rival.power==1);
    }
}
void pressure(int hz){
    int started[3]={},linked[3]={},hits[3]={};
    float wind[3]={},side[3]={};
    for(auto mode:Modes){
        int i=int(mode);
        for(int round:{1,3,4,6,9,10,15,18})for(unsigned seed=1;seed<=12;seed++){
            auto g=bout(mode,round,seed*7927u);
            assert(g.liveDuel());
            unsigned last=0;
            for(int tick=0;tick<hz*9&&g.phase==Fight;++tick){
                g.tick(1.f/hz,0);
                if(g.b.swingSerial!=last){
                    last=g.b.swingSerial;++started[i];
                    wind[i]+=g.b.wind;
                    if(g.practice.links)++linked[i];
                }
                side[i]+=std::fabs(dot(g.b.face.right(),g.drift))/hz;
            }
            hits[i]+=int(g.a.touchSerial);
        }
        std::printf("%dHz %d attacks=%d in-combo=%d contacts=%d wind=%.3fs sidestep=%.1fm\n",
            hz,i,started[i],linked[i],hits[i],wind[i]/started[i],side[i]);
    }
    std::fflush(stdout);
    assert(started[0]<started[1]&&started[1]<started[2]);
    assert(!linked[0]&&!linked[1]&&linked[2]>50);
    assert(hits[0]<hits[1]&&hits[1]<hits[2]);
    assert(wind[0]/started[0]>wind[1]/started[1]);
}
}
int main(){
    menu();parity();afterContact();journal();
    for(int rate:{30,60,120})pressure(rate);
}
