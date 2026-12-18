#include "../Source/BBAEBIUS/ArmorerGoods.h"
#include "../Source/BBAEBIUS/ArmoryVisit.h"
#include "../Source/BBAEBIUS/DirectionLive.h"
#include "../Source/BBAEBIUS/PoleHookView.inl"
#define BBAEBIUS_GRIP_TEST
#include "../Source/BBAEBIUS/Armory.inl"
#undef BBAEBIUS_GRIP_TEST
#include <cassert>
#include <cstdio>

using namespace Sand;
namespace {
using Kit=School;
using Line=AttackMotion::Line;
using Mount=BladeMount;
void purchase(Game& g){
    g.field=g.playerView=g.extendedStory=true;
    g.series=Series::Story;
    g.restart();
    // Seed the two victories only. The normal settlement, catalogue and
    // replacement of the loaner must supply the player's actual spear.
    constexpr float dt=1.f/60;
    for(int i=0;i<2;++i){
        g.b.hp=0;g.tick(dt,0);
        for(int n=0;n<60;++n)g.tick(dt,0);
        assert(g.phase==Reward&&g.purse.gold==(i?208:100));
        if(i){
            Shop::Visit v;
            v.begin(g,0);v.openCatalog(g);v.enterRoom(g);
            auto hold=[&](int keys,int ticks){
                for(int j=0;j<ticks;++j)v.advance(g,dt,keys);
            };
            hold(Forward,56);
            for(int key:{Shove,Aim,Two}){hold(key,1);hold(0,52);}
            assert(v.stage==Shop::Visit::Inspect&&v.display==Armorer::Spear);
            hold(Shove,1);
            assert(v.sold&&v.needsBed()&&g.purse.weapon==Armorer::Spear&&g.purse.gold==73);
        }
        assert(g.leaveArmory());
        const auto old=g.a.gear.weaponId;
        Shop::fitPlayer(g);
        if(i)assert(g.a.gear.weaponId!=old);
    }
    assert(g.a.school==Kit::Hoplomachus&&!g.a.weapon&&g.a.issuedPrimary==WeaponRemnant::Kind::Spear);
}
void keys(int hz){
    Game g;purchase(g);
    g.b.root=g.think=90;
    DirectionLive direction;
    const float dt=1.f/hz;
    bool dipped=false;
    for(int n=0;n<2*hz;++n){
        int keys=Crouch|(n>=hz/4&&n<3*hz/4?Heavy:0);
        direction.input(g,keys,dt,0,0,true);
        g.tick(dt,keys);
        const auto& f=g.a;
        if(!PoleHook::eligible(f))continue;
        const auto clock=PerformanceCue::actor(f,0,false,0);
        const auto m=Mount::motion(f,-1,clock);
        assert(f.cut==BladeLine::Point&&m.line==Line::Point&&m.clip==13);
        if(fabsf(f.swing-AttackMotion::ContactAt)>.027f)continue;
        const auto grip=f.p+V{.50f,.21f,.75f};
        const auto mount=Mount::solve(f,m,false,grip,f.p+V{.35f,-.32f,.84f});
        assert(mount.ready&&fabsf(mount.world(Up*1.88f).z-.085f)<.0002f);
        assert(fabsf(f.reach()-2.99f-.24f*f.force)<.0001f);
        dipped=true;
    }
    assert(dipped&&g.a.swingSerial==1&&g.a.edgeClosed&&!g.hits&&!g.contacts);
}
int paths(){
    int poses=0;
    for(auto kit:{Kit::Hoplomachus,Kit::Retiarius})
    for(float yaw:{0.f,1.4f,-2.7f})for(float floor:{0.f,DeckZ})
    for(float gripZ:{.44f,.76f,1.13f})for(float charge:{0.f,.83f})
    for(bool slide:{false,true}){
        Fighter f;f.school=kit;f.face=dir(yaw);f.p={-2,4,floor};
        f.posture.pose.duck=slide?0:1;f.posture.pose.slide=slide?1:0;
        f.start(Thrust,charge,false,BladeLine::Point);
        const V side=f.face.right();
        const V grip=f.p+f.face*.56f+side*.23f+Up*gripZ;
        const V other=f.p+f.face*.42f-side*.26f+Up*gripZ;
        FallingBlade::Frame shape;
        FallingBlade::weapon(shape,kit,false);
        V last{};
        for(int i=0;i<=112;++i){
            f.swing=AttackMotion::ContactAt+f.wind*(1-i/40.f);
            if(i>40)f.swing=AttackMotion::ContactAt*(1-(i-40)/73.f);
            const auto m=Mount::motion(f,-1,{});
            const auto out=Mount::solve(f,m,false,grip,other);
            assert(out.ready&&(out.origin-grip).len()<.00001f);
            assert(fabsf(out.z.len()-1)<.0001f&&fabsf(dot(out.x,out.z))<.0001f);
            if(i)assert((last-out.z).len()<.11f);
            if(i==0||i==112)assert((out.z-m.axis).len()<.0001f);
            last=out.z;
            for(int j=0;j<=shape.extras;++j){
                const auto e=shape.edge(j);
                const Segment blade{out.world(e.a),out.world(e.b),e.radius};
                assert(fminf(blade.a.z,blade.b.z)-e.radius>=floor+.0179f);
                assert(closest(blade,{other,other,0}).dist2>=sq(Mount::Palm+e.radius));
            }
            if(i==40){
                const V tip=out.world(shape.blade.b)-f.p;
                if(kit==Kit::Hoplomachus)assert(fabsf(tip.z-.085f)<.0002f);
                else assert(tip.z<.16f); // clearTip protects both outer tines too
                assert(fabsf(dot(tip,side))<.012f);
                assert(!Mount::solve(f,m,false,grip,grip).ready);
            }
            ++poses;
        }
    }
    return poses;
}
void controls(){
    for(auto kit:{Kit::Open,Kit::Thraex,Kit::Murmillo,Kit::Secutor,Kit::Hoplomachus,Kit::Retiarius}){
        Fighter f;f.school=kit;f.face={1,0,0};
        f.start(Thrust,.6f,false,BladeLine::Point);f.swing=AttackMotion::ContactAt;
        const auto m=Mount::motion(f,-1,{});
        const V grip={.55f,.24f,.73f},palm={.3f,-.24f,.65f};
        for(int i=0;i<4;++i){
            f.posture.pose={};f.gear.weaponBroken=i==1;
            if(i==1||i==3)f.posture.pose.duck=1;
            if(i==2)f.posture.pose.jump=.92f;
            if(i==3&&PoleHook::pole(kit))continue;
            const auto out=Mount::solve(f,m,false,grip,palm);
            assert(out.ready&&(out.z-m.axis).len()<.0001f);
        }
        f.gear.weaponBroken=false;f.posture.pose.duck=1;
        f.start(Slash,.5f,false,BladeLine::LowLeft);f.swing=AttackMotion::ContactAt;
        const auto cut=Mount::motion(f,-1,{});
        const auto out=Mount::solve(f,cut,false,grip,palm);
        assert(cut.line==Line::Low&&out.ready&&!PoleHook::eligible(f));
        if(kit==Kit::Hoplomachus)assert(fabsf(out.world(Up*(1.88f*.88f)).z-.44f)<.0001f);
    }
}
}
int main(){
    for(int hz:{30,60,100,120,144})keys(hz);
    controls();
    std::printf("Low point, five input rates, %d held poses and unchanged controls passed\n",paths());
}
