#include "../Source/BBAEBIUS/PrivateSession.h"
#include "../Source/BBAEBIUS/ReturnGesture.h"
#include "../Source/BBAEBIUS/GripRelay.h"
#include <cassert>
#include <cstdio>
#include <memory>
using namespace Sand;
using namespace Sand::Custom;
using L=BladeLine;
namespace {
constexpr float dt=Session::Step;
void route(Session& from,Session& to){
    auto& q=from.links[0].tx;
    while(q.size()){
        const int n=q.size()>83?83:q.size();
        assert(to.receive(0,q.data(),n)==Fault::None);
        q.pop(n);
    }
}
struct Pair {
    Session server,guest;
    Fighter& source=server.battle.fighters[1];
    Fighter& remote=guest.battle.fighters[1];
    Fighter& target=server.battle.fighters[0];
    bool caught=false,seen=false,returning=false,atRest=false;
    explicit Pair(int weapon){
        server.host(728615);
        assert(server.attach(0));
        guest.join(728615);
        route(guest,server);server.advance(0,{});route(server,guest);
        assert(guest.command(Action::Weapon,weapon)==Error::Ok);
        route(guest,server);server.advance(0,{});route(server,guest);
        assert(guest.command(Action::Ready,1)==Error::Ok);
        route(guest,server);
        assert(server.command(Action::Start)==Error::Ok);
        for(int n=0;n<30;++n){server.advance(.1f,{});route(server,guest);}
        assert(guest.fighting()&&guest.local==1);
        assert(source.weapon==(weapon==1));
        source.p={1.33f,0,0};target.p={};
        step({},4);
    }
    void step(Input in,int ticks=1){
        for(int i=0;i<ticks;++i){
            in.yaw=Tau*.5f;
            guest.advance(dt,in);route(guest,server);
            server.advance(dt,{});route(server,guest);
            assert(guest.fighting()&&server.fighting());
            assert(guest.failed==Fault::None&&server.failed==Fault::None);
            if(remote.passing){
                seen=true;
                const auto r=GripRelay::read(remote);
                assert(r.moving&&!remote.swing&&!remote.hasShield()&&r.axis.len()>.99f);
                assert(r.left==(remote.passPhase>=Fighter::Catch));
                if(r.left)caught=true;
            }else if(remote.leftGrip)atRest=true;
            if(remote.riposte&&remote.swing>0){
                returning=true;
                assert(remote.returnRay.len()>.99f&&remote.swingSerial==2);
                assert(remote.cut==L::FromLeft);
            }
        }
    }
};
void test(bool blunt,int fault){
    auto match=std::make_unique<Pair>(int(blunt));
    auto& p=*match;
    auto& f=p.source;
    Game view;view.firstView=true;
    ReturnGesture gesture;
    Input in;in.keys=Light;in.line=L::FromRight;in.firstPerson=true;
    p.step(in,12);
    view.a=p.remote;
    gesture.draw(view,L::FromRight);
    p.step({},1);
    assert(f.swingSerial==1&&f.swing&&f.edgeDriven);
    for(int i=0;i<40&&p.remote.swing>.37f;++i)p.step({});
    view.a=p.remote;
    bool consume=false;
    const auto request=gesture.request(view,0,dt,25,0,consume);
    assert(request==1&&consume&&!gesture.request(view,0,dt,25,0,consume));
    assert(p.target.touchSerial==1&&f.swingSerial==1);
    in={};in.firstPerson=true;
    in.line=fault==1?L::ChopLeft:L::FromLeft;
    in.returnOf=fault==2?99u:request;
    if(fault==3)in.cancel=true;
    if(fault==4)in.keys=Guard;
    if(fault==5)p.step({},18);
    if(fault==6)f.breath=3;
    if(fault==7)f.gear.weaponBroken=true;
    if(fault==8)f.returnDenied=true;
    p.step(in);
    p.step({},126);
    assert(!f.passing&&!f.swing&&!f.held);
    assert(f.swingSerial==(fault?1u:2u)&&p.target.touchSerial==f.swingSerial);
    assert(p.returning==!fault);
    assert(p.caught==(blunt&&!fault)&&p.seen==p.caught&&p.atRest==p.caught);
    assert(p.remote.leftGrip==f.leftGrip&&f.leftGrip==p.caught);
    assert(p.remote.swingSerial==f.swingSerial);
}
void injury(bool before){
    auto match=std::make_unique<Pair>(1);
    auto& p=*match;auto& f=p.source;
    Input pass;pass.keys=PassGrip;
    p.step(pass);p.step({},before?4:25);
    assert(f.leftGrip!=before&&f.passing);
    for(int i=0;i<2;++i)assert(f.receive(Slash,Arm,1,1,false,1)>0);
    assert(f.rightArmLost&&!f.severed&&!f.passing);
    p.step({},71);
    assert(p.remote.rightArmLost&&p.remote.armed()==!before);
    assert(p.remote.canBlock()==before);
    Input in;in.keys=Light;in.line=L::FromLeft;
    p.step(in,10);p.step({},47);
    assert(f.swingSerial==unsigned(!before)&&p.target.touchSerial==unsigned(!before));
    assert(p.remote.armed()==f.armed()&&p.remote.leftGrip==f.leftGrip);
}
}
int main(){
    for(bool mace:{false,true})for(int i=0;i<=8;++i)test(mace,i);
    injury(true);injury(false);
    std::puts("Host and guest: cut, pass, return, 16 invalid requests and right-hand loss either side of catch passed.");
}
