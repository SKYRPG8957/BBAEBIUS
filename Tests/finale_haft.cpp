#define BBAEBIUS_GRIP_TEST
#include "../Source/BBAEBIUS/Armory.inl"
#include "../Source/BBAEBIUS/CourtPerformance.h"
#define BBAEBIUS_EDGE_TEST
#include "../Source/BBAEBIUS/EdgeRig.inl"
#include "../Source/BBAEBIUS/ImpactCadence.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

using namespace Sand;
namespace {
using Frame=GearStress::Frame;
using Rebound=ImpactCadence::Deflection;
using Pose=MeasuredStrike::Pose;
using Result=StrikePath::Hit;
constexpr V Forward{1,0,0},Left{0,1,0};
struct Pass {
    School kit=School::Open;
    bool hammer=false,raised=true,parry=false,shaft=true;
    float bodyY=-.235f;
    bool underShaft=false;
    Pose at(float t)const{
        Pose p;
        p.weaponId=36;p.bodyId=45;p.shieldId=60;
        p.remaining=.43f-t;
        p.motion.line=AttackMotion::Line::RightCut;
        p.motion.lead=p.motion.follow=.092f;
        p.grip={{0,.3f-6*t,1.35f},Left,Up,Forward};
        p.frame.hand=p.grip.origin;
        p.shield={{.21f,-.144f,1.35f},Up,Forward,Left};
        p.guardKit=School::Murmillo;
        const bool mace=kit==School::Open;
        p.weapon=GearStress::weaponFor(kit,mace);
        auto& frame=p.frame.rig;
        MeasuredStrike::handShape(frame,kit,mace,false,hammer);
        for(int j=0;j<=frame.extras;++j){
            auto& edge=j?frame.extra[j-1]:frame.blade;
            edge=Rebound::world(p.grip,edge);
        }
        if(shaft)p.frame.haft=Rebound::world(p.grip,FallingBlade::haft(kit,mace));
        for(int i=0;i<9;++i)
            frame.body[frame.count++]={Rebound::world(p.shield,FallingBlade::guard(p.guardKit,i)),
                -2-i,Arm,false,false,true};
        // Include a near forearm under the handle and a separate, exposed
        // target in the head's path. Pole shafts can also bruise a forearm.
        const float x=underShaft?.32f:mace?.83f:1.60f;
        frame.body[frame.count++]={{{x,bodyY,1.20f},{x,bodyY,1.46f},.046f},3,Chest};
        return p;
    }
    Result strike(int hz)const{
        StrikePath::Action a;
        a.active=true;a.bout=7;a.owner=1;a.victim=2;a.swing=4;a.power=.7f;
        a.guarding=raised;a.parry=parry;a.pole=kit==School::Hoplomachus||kit==School::Retiarius;
        const float dt=1.f/hz;
        MeasuredStrike track;
        Result hit{};
        for(int j=0;j*dt<.131f;++j){
            if(!track.sample(a,20+j,at(j*dt),dt,hit))continue;
            assert(hit.touch.valid()&&hit.touch.time>=0&&hit.touch.time<=1);
            const auto gear=track.takeGear(20+j,50,51);
            assert(gear.touch.valid()==hit.touch.shield);
            if(hit.touch.shield){
                assert(gear.weaponId==50&&gear.shieldId==51&&gear.kit==School::Murmillo);
                assert(gear.parry==parry);
                assert(!track.takeGear(20+j,50,51).touch.valid());
            }
            Result next;
            assert(!track.sample(a,21+j,at((j+1)*dt),dt,next));
            return hit;
        }
        return {};
    }
};
void drawThroughRim(int hz,bool shield){
    // The heel of the head passes the target while drawing back. Its next
    // crossing is a forward point hit, not a duplicate of the pullback.
    auto grip=[&](float x,float remaining){
        Pose p;
        p.weaponId=35;p.bodyId=38;p.remaining=remaining;
        p.motion.line=AttackMotion::Line::Point;
        p.motion.lead=p.motion.follow=.087f;
        p.grip={{x,0,1.25f},Left,Up,Forward};
        p.frame.hand=p.grip.origin;
        auto& rig=p.frame.rig;
        MeasuredStrike::handShape(rig,School::Hoplomachus,false,false);
        rig.blade=Rebound::world(p.grip,rig.blade);
        p.frame.haft=Rebound::world(p.grip,FallingBlade::haft(School::Hoplomachus,false));
        rig.body[rig.count++]={{{1.67f,0,1.1f},{1.67f,0,1.45f},.034f},
                               shield?-3:2,shield?Arm:Chest,false,false,shield};
        return p;
    };
    StrikePath::Action a;
    a.active=a.thrust=a.pole=true;a.guarding=shield;
    a.owner=1;a.victim=2;a.bout=a.swing=1;a.power=.51f;
    const float dt=1.f/hz;
    Result hit;
    MeasuredStrike track;
    const int steps=hz/12;
    int hits=0;
    for(int i=-steps;i<=steps;++i){
        const float x=-.34f+.70f*fabsf(float(i)/steps);
        if(!track.sample(a,steps+i+1,grip(x,.38f-i*dt),dt,hit))continue;
        assert(i>0&&hit.touch.shield==shield&&!hit.haft&&hit.bladeVelocity.x>0);
        ++hits;
    }
    assert(hits==1);
}
void measurePoint(int hz,int form,float distance,float charge){
    Fighter f;
    f.school=School::Hoplomachus;f.fittings.hand=form;
    f.face=Forward;f.p={};f.chamber=cap(charge/.21f);
    f.start(Thrust,charge,false,BladeLine::Point);
    StrikePath::Action a;
    a.active=a.thrust=a.pole=true;
    a.bout=9;a.owner=1;a.victim=2;a.swing=f.swingSerial;a.power=charge;
    MeasuredStrike track;
    int hits=0;
    const float dt=1.f/hz;
    for(int i=0;f.swing>.19f;++i,f.swing-=dt){
        Pose p;
        p.weaponId=31;p.bodyId=32;p.remaining=f.swing;
        p.motion=AttackMotion::pose(f,0);
        const auto cue=SpearReach::read(f,p.motion.line,0);
        const V palm=mix(V{.19f,.27f,1.13f},cue.wrist*.01f,cue.weight);
        const auto mount=BladeMount::solve(f,BladeMount::fromPalm(f,p.motion,palm),false,
                                           palm,{.32f,-.38f,1.18f});
        assert(mount.ready);
        p.frame.hand=palm;
        p.grip={palm,mount.x,cross(mount.z,mount.x),mount.z};
        auto& rig=p.frame.rig;
        MeasuredStrike::handShape(rig,f.edgeSchool(),false,false);
        for(int k=0;k<=rig.extras;++k){
            auto& part=k?rig.extra[k-1]:rig.blade;
            part=Rebound::world(p.grip,part);
        }
        p.frame.haft=Rebound::world(p.grip,FallingBlade::haft(f.edgeSchool(),false));
        rig.body[rig.count++]={{{distance,0,1.09f},{distance,0,1.42f},.18f},2,Chest};
        Result result;
        if(!track.sample(a,8+i,p,dt,result))continue;
        assert(!result.haft&&result.touch.valid()&&result.touch.zone==Chest&&result.touch.closing>0);
        ++hits;
    }
    assert(hits==int(distance<3.f));
}
void rushPoint(int hz){
    Game g;g.field=g.playerView=true;g.restart();g.traceMelee=true;
    g.b.root=g.think=9;g.a.school=School::Hoplomachus;
    g.a.p={};g.a.face={1,0,0};g.b.p={2.6f,0,0};g.yaw=0;
    for(int i=0;i<hz/8;++i)g.tick(1.f/hz,Light);
    assert(g.a.held==Light&&g.a.cut==BladeLine::Point);
    g.b.p={-1.3f,0,0};g.tick(1.f/hz,Light);
    assert(g.a.cut==BladeLine::Point);
    const auto drawn=SpearReach::read(g.a,AttackMotion::Line::Point,0);
    g.b.p={1.33f,0,0};g.tick(1.f/hz,Light);
    assert(g.a.heldMove()==Slash&&g.a.cut==BladeLine::FromRight);
    const auto inside=SpearReach::read(g.a,AttackMotion::Line::RightCut,0);
    assert((inside.wrist-drawn.wrist).len()<.01f&&inside.weight>=drawn.weight-.001f);
    g.b.p={1.91f,0,0};g.tick(1.f/hz,Light);
    assert(g.a.heldMove()==Slash&&!g.a.swingSerial);
    g.tick(1.f/hz,0);
    assert(g.a.swingSerial==1&&g.a.swing&&g.a.move==Slash);
}
void poleStrike(int hz,int form,int range){
    Game g;g.field=g.playerView=g.traceMelee=true;g.restart();g.traceMelee=true;
    auto& f=g.a;auto& t=g.b;
    f.school=School::Hoplomachus;f.fittings.hand=form;
    f.face={1,0,0};t.face={-1,0,0};f.p={};t.p={range==0?1.25f:2.36f,0,0};
    f.held=Light;f.cut=f.poleLine(f.boundBy(t.p-f.p),BladeLine::Free);f.charging=.54f;
    assert(f.heldMove()==(range==0?Slash:Thrust));
    const auto pre=AttackMotion::pose(f,0);
    f.start(f.heldMove(),f.charging,false,f.cut);f.swing=.38f;f.edgeDriven=true;
    assert(pre.line==AttackMotion::pose(f,0).line);
    Pass p;p.kit=f.edgeSchool();p.raised=false;p.underShaft=!range;p.bodyY=.125f;
    const auto hit=p.strike(hz);
    assert(hit.haft==!range&&hit.touch.valid());
    auto rejected=g;rejected.b.dodge=.23f;
    assert(!rejected.measuredHit(rejected.a,rejected.b,g.boutId,f.swingSerial,hit.touch,hit.haft));
    assert(!rejected.b.touchSerial);
    assert(g.measuredHit(f,t,g.boutId,f.swingSerial,hit.touch,hit.haft));
    assert(t.touchSerial==1&&t.touch(1).action==(range?Thrust:Swing));
    assert(t.touch(1).measured.bone==hit.touch.bone&&g.hits==1);
    ImpactCadence::BluntStop stop;
    stop.begin(g,f,t,hit.touch,1.f/hz);
    assert(stop.active(g,f,t)==!range&&stop.shaft==!range);
    // Same measured contact as the fight. The shaft check cannot also
    // trigger a point stop, and point recoil cannot generate another hit.
    const V shell{1.6f,0,1.24f},axis{1,0,0};
    ImpactCadence::PointStop plate,hide;
    plate.begin(g,f,t,shell,axis,true);
    hide.begin(g,f,t,shell,axis,false);
    assert(plate.active(g,f,t)==bool(range)&&hide.active(g,f,t)==bool(range));
    if(range){
        const float hp=t.hp,dt=1.f/hz;
        SpearReach hand{{64,15,123},1};
        auto other=hand;
        const float slip=plate.follow(g,f,t,shell+axis*.182f,axis,dt,hand);
        const float soft=hide.follow(g,f,t,shell+axis*.182f,axis,dt,other);
        assert(slip>soft&&soft>0&&slip<.182f&&hand.wrist.x<64);
        assert(hand.wrist.y==15&&hand.wrist.z==123);
        assert(fabsf(.182f-slip-plate.give)<1.e-5f);
        auto cancelled=plate;
        auto old=f.swingSerial;
        ++f.swingSerial;
        assert(!cancelled.follow(g,f,t,shell,axis,dt,hand)&&!cancelled.swing);
        f.swingSerial=old;
        cancelled=plate;f.gear.weaponBroken=true;
        assert(!cancelled.follow(g,f,t,shell,axis,dt,hand)&&!cancelled.swing);
        f.gear.weaponBroken=false;
        cancelled=plate;
        assert(!cancelled.follow(g,f,t,shell,axis,NAN,hand)&&!cancelled.swing);
        cancelled=plate;
        assert(!cancelled.follow(g,f,t,{NAN,0,0},axis,dt,hand)&&!cancelled.swing);
        for(int i=0;i<hz/2;++i){
            hand={{64,15,123},1};
            const float give=plate.follow(g,f,t,shell+axis*(i<hz/12?.51f:-.1f),axis,dt,hand);
            assert(give>=0&&give<=.58f&&hand.wrist.x>=8&&hand.wrist.x<=64);
        }
        assert(!plate.swing&&!plate.slip&&hand.wrist.x==64&&t.hp==hp);
    }
    if(!range){
        assert(!t.locked&&!t.lung&&t.stun&&!t.severed&&!t.legLost);
        // Allow just the orientation to settle past the final active frame.
        // No new sweep or damage, and no correction on a new command.
        f.swing=0;stop.age=.38f;stop.entry=Forward;
        assert(stop.active(g,f,t));
        f.held=Light;assert(!stop.active(g,f,t));f.held=0;
        f.block=true;assert(!stop.active(g,f,t));f.block=false;
        f.interrupt();assert(!stop.active(g,f,t));
    }
    assert(!g.measuredHit(f,t,g.boutId,f.swingSerial,hit.touch,hit.haft));
    assert(t.touchSerial==1);
}
void compare(int hz,School kit,bool hammer){
    Pass p;
    p.kit=kit;p.hammer=hammer;
    const auto catchHit=p.strike(hz);
    assert(catchHit.touch.shield&&catchHit.haft&&catchHit.kind==StrikePath::Kind::Guard);
    assert(catchHit.touch.bone<0&&catchHit.touch.closing>4);
    p.parry=true;
    assert(p.strike(hz).kind==StrikePath::Kind::Parry);
    p.parry=false;
    p.raised=false;
    const auto unguarded=p.strike(hz);
    assert(unguarded.touch.valid()&&!unguarded.touch.shield&&!unguarded.haft);
    p.underShaft=true;p.bodyY=.125f;
    const auto body=p.strike(hz);
    if(kit==School::Open)assert(!body.touch.valid());
    else{
        assert(body.touch.valid()&&body.haft&&!body.touch.shield&&body.kind==StrikePath::Kind::SideCut);
        assert(body.touch.velocity>5&&body.touch.closing>4.f);
    }
    p.raised=true;
    const auto first=p.strike(hz);
    assert(kit==School::Open?first.touch.shield:!first.touch.shield&&first.haft);
    p.bodyY=-.235f;
    assert(p.strike(hz).touch.shield);
    p.underShaft=false;p.bodyY=.125f;
    const auto early=p.strike(hz);
    assert(early.touch.valid()&&!early.touch.shield&&!early.haft);
    p.shaft=false;p.bodyY=-.235f;
    const auto control=p.strike(hz);
    assert(control.touch.valid()&&!control.touch.shield);
}
void bentElbow(int hz){
    for(bool right:{true,false}){
        Fighter f;f.school=School::Hoplomachus;f.face=Forward;
        f.start(Slash,.55f,false,right?BladeLine::FromRight:BladeLine::FromLeft);
        const auto line=right?AttackMotion::Line::RightCut:AttackMotion::Line::LeftCut;
        float prior=0;int peak=0;
        for(int j=0;float(j)/hz<f.wind+.38f;++j){
            f.swing=f.wind+.38f-float(j)/hz;
            const auto reach=SpearReach::read(f,line,0);
            assert(reach.weight>=0&&reach.weight<=1);
            assert(fabsf(reach.weight-prior)<=24.f/hz);
            if(reach.weight>.99f){
                assert(reach.wrist.x>=32&&reach.wrist.x<=44.01f);
                assert(reach.wrist.z>=108&&reach.wrist.z<=112.01f);
                ++peak;
            }
            prior=reach.weight;
        }
        assert(peak&&prior==0);
        f.swing=.38f;
        const auto at=SpearReach::read(f,line,0),kick=SpearReach::read(f,line,1);
        assert(at.weight>.99f&&kick.wrist.x<at.wrist.x);
        f.gear.weaponBroken=true;assert(!SpearReach::read(f,line,0).weight);
        f.gear.weaponBroken=false;f.mounted=true;assert(!SpearReach::read(f,line,0).weight);
        f.mounted=false;f.hop=.2f;assert(!SpearReach::read(f,line,0).weight);
        f.hop=0;f.interrupt();assert(!SpearReach::read(f,line,0).weight);
    }
}
void looseBoard(int hz,bool reverse){
    Game g;g.field=g.playerView=true;g.restart();g.traceMelee=true;
    auto& f=reverse?g.b:g.a;
    auto& t=reverse?g.a:g.b;
    f.school=School::Hoplomachus;t.school=School::Murmillo;
    g.equipGear(f,reverse?2:1);g.equipGear(t,reverse?1:2);
    f.p={};f.face=Forward;t.p=Forward*1.23f;t.face=Forward*(-1);
    f.start(Slash,.42f,false,BladeLine::FromRight);f.swing=.38f;f.edgeDriven=true;
    // A stale parry timer on a lowered arm must not interrupt the striker.
    t.block=false;t.parry=.02f;
    Pass p;p.kit=f.school;p.raised=g.polePanel(f,t);
    const auto hit=p.strike(hz);
    assert(p.raised&&hit.haft&&hit.touch.shield);
    const float life=t.hp,balance=t.guard,air=t.breath;
    auto attempt=[&](Game& trial,Contact c){
        return trial.measuredHit(reverse?trial.b:trial.a,reverse?trial.a:trial.b,
                                 g.boutId,f.swingSerial,c,hit.haft);
    };
    auto trial=g;
    (reverse?trial.a:trial.b).gear.shieldBroken=true;
    assert(!attempt(trial,hit.touch));
    trial=g;trial.shieldFor(reverse?trial.a:trial.b).active=true;
    assert(!attempt(trial,hit.touch));
    trial=g;(reverse?trial.a:trial.b).severed=true;
    assert(!attempt(trial,hit.touch));
    trial=g;(reverse?trial.b:trial.a).gear.weaponBroken=true;
    assert(!attempt(trial,hit.touch));
    trial=g;trial.trainingPell=true;
    assert(!attempt(trial,hit.touch));
    // A clean evasion stays clean. Late contact during the vulnerable
    // return stops the step, just as for a strike on the body.
    trial=g;
    auto& evade=reverse?trial.a:trial.b;
    evade.dodge=.18f;evade.evade.duration=.52f;
    assert(!attempt(trial,hit.touch)&&evade.evading()&&evade.guard==balance);
    trial=g;
    evade.dodge=.04f;evade.evade.duration=.52f;
    assert(attempt(trial,hit.touch)&&!evade.evading()&&!evade.evade.duration&&evade.guard<balance);
    auto fake=hit.touch;fake.bone=14;
    assert(!attempt(g,fake)&&!f.edgeClosed&&!t.touchSerial);
    trial=g;
    auto& braced=reverse?trial.a:trial.b;
    braced.block=true;braced.parry=0;
    assert(attempt(trial,hit.touch)&&braced.guard<balance&&braced.breath==air);
    assert(attempt(g,hit.touch));
    assert(t.touchSerial==1&&t.touch(1).guarded&&!t.touch(1).parried&&t.touch(1).measured.shield);
    assert(t.hp==life&&t.guard<braced.guard&&t.breath<air&&t.shieldDelay>0);
    assert(t.recoil>braced.recoil&&!t.block&&f.edgeClosed&&f.returnDenied&&!f.stun);
    assert(!attempt(g,hit.touch)&&!g.hits&&g.blocks&&!g.deflections);
    assert(t.touchSerial==1);
}
void afterBlock(bool reverse){
    Game g;g.field=g.playerView=g.traceMelee=true;g.restart();
    auto& a=reverse?g.b:g.a;
    auto& b=reverse?g.a:g.b;
    a.school=b.school=School::Open;
    g.equipGear(a,reverse?2:1);g.equipGear(b,reverse?1:2);
    a.p={};a.face=Forward;b.p=Forward*1.23f;b.face=Forward*(-1);
    a.move=Swing;a.swing=.31f;a.edgeDriven=a.edgeClosed=true;
    b.block=true;b.fittings.board=1;
    assert(g.braceGap(1.23f,.02f)==1.04f);
    b.recoil=.15f;
    auto& hit=b.note(Arm,Swing,false,false,.8f);
    hit.guarded=true;
    assert(g.braceGap(1.23f,.02f)==1.04f);
    hit.measured.time=.25f;hit.measured.shield=true;
    for(int hz:{30,60,90,120,240}){
        const float dt=1.f/hz;
        float gap=1.23f;
        for(int j=0;j<hz/6;++j){
            const float next=g.braceGap(gap,dt);
            assert(next>=gap&&next<=1.50f&&next-gap<=1.8f*dt+.0001f);
            gap=next;
        }
        assert(fabsf(gap-1.50f)<.0001f);
    }
    b.face=Left;
    assert(g.braceGap(1.23f,.02f)==1.04f);
    b.face=Forward*(-1);
    b.fittings.board=2;
    assert(g.braceGap(1.46f,.02f)<1.31f);
    b.gear.shieldBroken=true;
    assert(g.braceGap(1.23f,.02f)==1.04f);
    b.gear.shieldBroken=false;
    b.recoil=0;
    assert(g.braceGap(1.23f,.02f)==1.04f);
}
void wristRoom(School kit){
    WristStop stop;
    const V palm{68,.25f,130};
    assert(stop.correction(palm).len()==0);
    stop.outward=Forward*(-1);
    const Frame guard{{.80f,0,1.3f},Up,Left,Forward*(-1)};
    for(int i=0;i<9;++i){
        const auto s=Rebound::world(guard,FallingBlade::guard(kit,i));
        stop.boards[i]={s.a*100,s.b*100,s.radius*100};
    }
    const V shift=stop.correction(palm);
    const float centre=80.f-100*(FallingBlade::guard(kit,4).a.z+FallingBlade::guard(kit,4).radius)-9.f;
    assert(fabsf(shift.x+palm.x-centre)<.01f&&shift.y==0&&shift.z==0);
    assert(stop.correction(palm+shift).len()<.005f);
    assert(stop.correction(palm-Forward*40).len()==0);
    assert(stop.correction(palm+Up*79).len()==0);
    assert(stop.correction(palm+Left*55).len()==0);
    assert((stop.correction(palm+Up*48).len()>0)==(kit==School::Murmillo));
    stop.outward=Forward;
    assert(stop.correction(palm).len()==0);
}
void shieldClearance(int pick,bool pole){
    Game g;g.field=g.playerView=g.traceMelee=true;g.restart();
    auto& a=g.a;auto& b=g.b;
    a.school=pole?School::Hoplomachus:School::Open;
    a.fittings.hand=2;a.p={};a.face=Forward;
    b.school=School::Open;b.fittings.board=pick;b.p=Forward*1.4f;b.face=Forward*(-1);
    a.swing=.37f;a.swingSerial=3;a.move=Slash;
    a.edgeClosed=a.edgeDriven=b.block=true;
    const Frame raw{{.22f,.065f,1.23f},Left,Up,Forward};
    Frame blade=raw,board{{.77f,0,1.32f},Up,Left,Forward*(-1)};
    const auto handle=FallingBlade::haft(a.edgeSchool(),!pole);
    auto room=[&](Segment part){
        const Segment h=Rebound::world(blade,part);
        float gap=10;
        for(int i=0;i<9;++i){
            const Segment strip=Rebound::world(board,FallingBlade::guard(b.boardSchool(),i));
            gap=fminf(gap,sqrtf(closest(h,strip).dist2)-h.radius-strip.radius);
        }
        return gap;
    };
    assert(room(handle)<0);
    ImpactRoute::Pulse pulse;
    pulse.guarded=true;pulse.force=.9f;
    pulse.action=pole?Swing:Smash;
    Contact c;
    c.time=.32f;c.closing=c.velocity=6;c.shield=true;
    c.point={.623f,.06f,1.25f};c.normal=Forward*(-1);c.relative=Forward*6;
    Rebound recoil;recoil.begin(g,a,b,pulse,c,.016f);
    if(pole){
        auto point=pulse;point.action=Thrust;
        Rebound steel;steel.begin(g,a,b,point,c,.016f);
        assert(recoil.shaft&&!steel.shaft&&recoil.bounce>0&&recoil.bounce<steel.bounce);
        assert(recoil.ring>0&&recoil.ring<steel.ring);
    }
    assert(recoil.solve(g,a,b,!pole,raw.origin-Left*.35f,blade,board));
    assert(room(handle)>.0008f&&(raw.origin-blade.origin).len()<.0001f);
    recoil.age=.31f;
    assert(recoil.active(g,a,b)==pole);
    if(pole){
        // Formerly the last direction disappeared during recovery, making
        // the shaft teleport through the board and back in two frames.
        b.block=false;
        const V prior=blade.z;
        blade=raw;
        assert(recoil.solve(g,a,b,false,raw.origin-Left*.35f,blade,board));
        assert(room(handle)>.0008f&&dot(prior,blade.z)>.86f);
        a.swing=0;assert(!recoil.active(g,a,b));
        a.swing=.37f;b.block=true;
    }
    FallingBlade::Frame shape;FallingBlade::weapon(shape,a.edgeSchool(),!pole,true);
    assert(shape.extras==(pole?2:1));
    for(int i=0;i<=shape.extras;++i)assert(room(shape.edge(i))>.0008f);
    // A shield in the wind-up changes only the visible pose. Slide from
    // clear to a shallow penetration, then check both faces and the shaft.
    a.edgeClosed=false;
    const float hp=b.hp;const unsigned seq=b.touchSerial;
    auto gap=[&](){
        float dist=room(handle);
        for(int j=0;j<=shape.extras;++j)dist=fminf(dist,room(shape.edge(j)));
        return dist;
    };
    const Frame angled=Rebound::turn(raw,Up);
    blade=angled;
    assert(gap()>0);
    assert(!Rebound::brush(g,a,b,!pole,raw.origin-Left*.35f,blade,board));
    bool found=false;
    for(int deg=89;deg>=0;--deg){
        const float u=Tau*deg/360.f;
        blade=Rebound::turn(raw,Forward*cosf(u)+Up*sinf(u));
        if(gap()>=-.002f)continue;
        found=true;
        Frame frozen=blade;
        b.block=false;
        assert(Rebound::brush(g,a,b,!pole,raw.origin-Left*.35f,blade,board)==pole);
        if(pole)assert(gap()>.0008f&&!a.edgeClosed&&b.touchSerial==seq);
        else assert((frozen.z-blade.z).len()<.0001f);
        blade=frozen;
        b.block=true;
        assert(Rebound::brush(g,a,b,!pole,raw.origin-Left*.35f,blade,board));
        assert(gap()>.0008f&&(raw.origin-blade.origin).len()<.0001f);
        assert(!a.edgeClosed&&b.touchSerial==seq&&b.hp==hp);
        // Recovery continues after the contact and after the timed recoil.
        // Removing overlap must never open a second damage window.
        a.edgeClosed=true;
        blade=frozen;
        assert(Rebound::brush(g,a,b,!pole,raw.origin-Left*.35f,blade,board));
        assert(gap()>.0008f&&a.edgeClosed&&b.touchSerial==seq&&b.hp==hp);
        a.swing=0;
        blade=frozen;
        assert(!Rebound::brush(g,a,b,!pole,raw.origin-Left*.35f,blade,board));
        break;
    }
    assert(found);
}
}
int main(){
    for(int hz:{30,60,90,120,144,240}){
        rushPoint(hz);
        drawThroughRim(hz,false);drawThroughRim(hz,true);
        for(int form=0;form<4;++form)for(float range:{1.79f,1.89f,2.06f,2.36f,3.25f})
            for(float charge:{.04f,.51f,1.f})measurePoint(hz,form,range,charge);
        bentElbow(hz);
        looseBoard(hz,false);looseBoard(hz,true);
        compare(hz,School::Open,false);
        compare(hz,School::Open,true);
        for(int form=0;form<4;++form)for(int far=0;far<2;++far)poleStrike(hz,form,far);
        compare(hz,School::Hoplomachus,false);
        compare(hz,School::Retiarius,false);
    }
    assert(!FallingBlade::haft(School::Open,false).radius);
    assert(!FallingBlade::haft(School::Thraex,false).radius);
    for(int shape=1;shape<=3;++shape)
        for(bool pole:{false,true})shieldClearance(shape,pole);
    for(auto kit:{School::Open,School::Murmillo,School::Thraex})wristRoom(kit);
    afterBlock(false);afterBlock(true);
    Fighter actor;
    Fighter::Touch tap;tap.zone=Head;
    actor.school=School::Hoplomachus;actor.bareHead=true;
    assert(ImpactRoute::surface(actor,tap,{})==ImpactRoute::Surface::Flesh);
    actor.bareHead=false;actor.school=School::Open;actor.fittings.coat=3;
    assert(ImpactRoute::surface(actor,tap,{})==ImpactRoute::Surface::Armor);
    std::puts("Ordered shaft, shield and body contacts 30-240 Hz, ordered blocks, parries, fitted shield response and helmet sounds passed");
}
