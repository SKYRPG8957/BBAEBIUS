#define BBAEBIUS_GRIP_TEST
#include "../Source/BBAEBIUS/Armory.inl"
#include "../Source/BBAEBIUS/PrivateBattle.h"
#include "../Source/BBAEBIUS/PrivateSnapshot.h"
#include "../Source/BBAEBIUS/RunSave.h"
#include <cassert>
#include <cstdio>
#include <limits>
using namespace Sand;
namespace {
Game aim(bool pole,float angle,bool first,int hz){
    Game g;g.field=g.traceMelee=g.extendedStory=g.playerView=true;
    g.series=Series::Story;g.restart();g.think=60;
    g.firstView=first;g.b.p={2.09f,0,0};g.a.p={};g.a.face={1,0,0};g.yaw=0;
    if(pole)g.a.school=School::Hoplomachus;
    g.elevation=.06f;g.tick(1.f/hz,pole?Light:Heavy);
    assert(g.a.held&&g.a.pointPitch==0);
    g.elevation=angle;
    for(int i=0;i<hz/6;++i)g.tick(1.f/hz,pole?Light:Heavy);
    g.tick(1.f/hz,0);
    assert(g.a.move==Thrust&&g.a.swing&&g.a.cut==BladeLine::Point);
    const float pitch=g.a.pointPitch;
    g.elevation=-angle;g.tick(1.f/hz,0);
    assert(g.a.pointPitch==pitch);
    return g;
}
float axis(bool pole,bool first,float angle,int hz){
    auto g=aim(pole,angle,first,hz);
    auto& f=g.a;
    f.swing=.38f;
    const auto m=AttackMotion::pose(f,0);
    assert(m.line==AttackMotion::Line::Point&&f.target==f.pointZone());
    const auto grip=pole?SpearReach::read(f,m.line,0):SpearReach::sword(f,0);
    const V wrist=mix(V{.62f,.16f,1.22f},grip.wrist*.01f,grip.weight);
    const auto mounted=BladeMount::solve(f,BladeMount::fromPalm(f,m,wrist),false,wrist,{.35f,-.35f,1.22f});
    assert(mounted.ready&&fabsf(mounted.z.len()-1)<.001f);
    const float pitch=f.pointPitch;
    Shop::Visit v;Game after;RunSave::Info meta;
    const auto bytes=RunSave::encode(g,v,7);
    assert(RunSave::decode(bytes.data(),bytes.size(),after,v,meta)&&after.a.pointPitch==pitch);
    f.interrupt();assert(!f.pointPitch&&!f.swing);
    f.start(Slash,.5f,false,BladeLine::FromLeft);assert(!f.pointPitch);
    return mounted.z.z;
}
void remote(){
    using namespace Sand::Custom;
    Fighter received[20]{};
    int sound[20]={},source[20]{};
    unsigned char buffer[Snapshot::Capacity];float t=0;Climate sky;
    Room room;Battle match;Input input[MaxPlayers]{};
    room.open();
    for(int i=0;i<MaxPlayers;++i){
        int seat=-1;source[i]=-1;
        if(i)assert(room.join(seat)==Error::Ok&&seat==i);
        assert(room.apply(i,Action::Weapon,i%2?2:0)==Error::Ok);
        if(i)assert(room.apply(i,Action::Ready,1)==Error::Ok);
        input[i].keys=i%2?Light:Heavy;
        input[i].yaw=room.seats[i].team?Tau*.5f:0;
        input[i].elevation=i<10?.53f:-.22f;
    }
    assert(room.apply(0,Action::Start)==Error::Ok);
    for(int i=0;i<180;++i)room.tick(1.f/60);
    match.start(room);match.step(room,input,1.f/60);
    for(auto& i:input)i.keys=0;
    match.step(room,input,1.f/60);
    auto& players=match.fighters;
    for(int i=0;i<20;++i){
        const auto& f=players[i];
        assert(f.swing&&f.move==Thrust&&f.target==(i<10?Leg:Head));
    }
    const unsigned all=(1u<<20)-1;
    const int n=Snapshot::encode(buffer,sizeof(buffer),players,sky,t,all,sound,source);
    assert(n==42+240*20&&Snapshot::decode(buffer,n,received,sky,t,all,sound,source));
    for(int i=0;i<20;++i){
        assert(fabsf(received[i].pointPitch-players[i].pointPitch)<.0046f);
        assert(received[i].target==players[i].target);
    }
}
}
int main(){
    for(bool pole:{false,true})for(bool first:{false,true})for(int hz:{30,60,120}){
        float up=axis(pole,first,-.21f,hz),middle=axis(pole,first,.06f,hz),down=axis(pole,first,.53f,hz);
        assert(up>middle+.19f&&down<middle-.30f);
        assert(axis(pole,first,.30f,hz)>down+.06f);
    }
    Fighter f;f.aimPoint(std::numeric_limits<float>::quiet_NaN());assert(!f.pointPitch);
    f.mounted=true;f.aimPoint(.51f);assert(!f.pointPitch);
    remote();
    std::puts("Thrust pitch: two cameras, two grips, continuous sweep, save, cancellation and 20 seats OK");
}
