#include "../Source/BBAEBIUS/RunSave.h"
#include "../Source/BBAEBIUS/CampaignLoadout.h"
#include <cassert>
#include <cstdio>
using namespace Sand;
using Visit=Shop::Visit;

static void confirm(Game& g,Visit& v){
    auto bytes=RunSave::encode(g,v,745);
    if(bytes.empty()){
        std::printf("INVALID phase %d level %d series %d card %d:%d hp %.1f %.1f safe %d %d lane %d %d failure %d\n",
            g.phase,g.level,int(g.series),g.card.stage,g.card.rank,g.a.hp,g.b.hp,
            RunSave::safeFighter(g.a),RunSave::safeFighter(g.b),
            RunSave::safeFighter(g.lanes[0].ally),RunSave::safeFighter(g.lanes[0].rival),g.scriptedOpponent);
        std::fflush(stdout);
    }
    assert(!bytes.empty()&&bytes.size()<=RunSave::MaxBytes);
    Game a;Visit b;RunSave::Info stamp;
    V posts[2]{};a.posts=posts;
    assert(RunSave::decode(bytes.data(),bytes.size(),a,b,stamp));
    assert(a.posts==posts&&a.series==g.series&&a.boutId==g.boutId&&stamp.sequence==745&&stamp.level==g.level);
    assert(a.purse.models==g.purse.models&&a.purse.masks==g.purse.masks&&a.purse.levels==g.purse.levels&&
           a.purse.gold==g.purse.gold&&a.purse.boughtBout==g.purse.boughtBout);
    assert(a.a.hp==g.a.hp&&a.b.hp==g.b.hp&&a.a.p.x==g.a.p.x&&a.b.p.y==g.b.p.y);
    assert(a.b.rightArmLost==g.b.rightArmLost&&a.b.touchSerial==g.b.touchSerial&&a.b.legLost==g.b.legLost);
    assert(a.b.gear.shieldBroken==g.b.gear.shieldBroken&&a.a.gear.weaponWear==g.a.gear.weaponWear);
    assert(!a.a.held&&!a.sounds&&!a.prev&&!a.pendingAttack&&a.a.fittings.helm==g.a.fittings.helm);
    if(g.phase==Reward){
        assert(b.stage==v.stage&&b.rested==v.rested&&b.sold==v.sold&&b.bout==v.bout&&b.yaw==v.yaw);
        assert(a.purse.paidBout==a.boutId);auto gold=a.purse.gold;
        a.purse.settle(a.boutId,a.level,false);assert(gold==a.purse.gold);
    }
    auto reject=[&](std::size_t n){
        a.level=532;stamp.sequence=9876;
        assert(!RunSave::decode(bytes.data(),n,a,b,stamp)&&a.level==532&&stamp.sequence==9876);
    };
    reject(0);reject(17);reject(bytes.size()-1);reject(RunSave::MaxBytes+1);
    bytes[bytes.size()/2]^=1;reject(bytes.size());
    bytes[bytes.size()/2]^=1;
    bytes[4]++;reject(bytes.size());
}

int main(){
    for(auto series:{Series::Story,Series::Infinite,Series::Classic})for(int level=1;level<=25;++level){
        Game g;Visit v;
        g.field=g.extendedStory=g.playerView=true;
        g.selectSeries(series);g.level=level;g.round();confirm(g,v);
        g.b.rightArmLost=true;g.a.gear.weaponWear=.63f;
        for(int i=0;i<18;++i)g.tick(.015f,Forward|Light);
        confirm(g,v);
        g.phase=Reward;g.wait=6;
        g.purse.settle(g.boutId,level,g.card.teams());
        v.begin(g,0);v.openCatalog(g);v.enterRoom(g);confirm(g,v);
        const int id=level%2?Armorer::Helmet:Armorer::Spear,form=level%2?1:3;
        assert(g.purse.order(g.boutId,id,1,g.upgrades,form));
        v.begin(g,0);v.openCatalog(g);v.enterRoom(g);confirm(g,v);
        if(g.series==Series::Story){
            v.position={-3.f,.85f,0};v.next(Visit::Night);v.elapsed=.5f;confirm(g,v);
        }
        g.phase=Defeat;assert(RunSave::encode(g,v,42).empty());
        g.phase=Fight;g.trainingPell=true;assert(RunSave::encode(g,v,42).empty());
    }
    std::puts("75 battles, injuries, optional rest, purchases, reward replay and damaged save rejection OK");
}
