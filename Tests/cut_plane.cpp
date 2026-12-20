#include "../Source/BBAEBIUS/RunSave.h"
#include "../Source/BBAEBIUS/CollapseCue.h"
#include <cstdio>
#include <cassert>
using namespace Sand;

static Contact sample(int type,int bone,bool right,float u){
    Contact hit;
    hit.time=.4f;hit.zone=type;hit.bone=bone;hit.right=right;
    hit.velocity=9;hit.closing=8;
    hit.point={.02f,0,1-u*.3f};hit.relative={-9,0,0};
    hit.section({{0,0,1-.675f*.02f},{0,0,.7f+.675f*.02f},.02f},{0,-1,.22f});
    assert(fabsf(hit.along-u)<.0001f);
    hit.foot=bone==11||bone==18;
    return hit;
}
static void strike(Fighter& f,Contact c,int move=Slash){
    f.armor=0;f.injury[c.zone]=f.rightArmInjury=f.remainingLegInjury=1.4f;
    f.push={-1,.4f,0};
    auto prev=f.touchSerial;
    const float depth=f.receive(move,c.zone,1.75f,.94f,false,int(c.right),c.foot,.94f);
    assert(depth>.68f&&f.touchSerial==prev+1);
    f.touches[f.touchSerial%Fighter::TouchCount].measured=c;
    if(c.foot&&move==Slash)f.loseFoot(c.right,true);
    f.rememberCut(c,.94f);
}
int main(){
    int hits=0;
    for(int slot=0;slot<4;slot++)for(int part=0;part<3;++part)for(float u:{.07f,.26f,.58f,.81f,.98f}){
        Game g;Shop::Visit room;
        g.field=g.extendedStory=g.playerView=true;g.selectSeries(Series::Story);g.round();
        auto& f=g.b;f.hp=f.maxHp=145;f.face={1,0,0};
        const int bone=CutPlane::start(slot)+part;
        const int zone=slot<2?Arm:Leg;
        const auto c=sample(zone,bone,slot%2,u);
        strike(f,c);
        assert(f.cuts[slot].bone==bone&&f.cuts[slot].sane(slot));
        assert(fabsf(f.cuts[slot].along-(part==2?0.f:u))<.001f);
        assert(f.cuts[slot].width(slot)>.02f);
        for(int j=0;j<CutPlane::Count;++j)if(j!=slot)assert(!f.cuts[j].bone);
        const auto before=f.touchSerial;
        assert(f.receive(Slash,zone,3,1,false,slot%2,c.foot)<0&&before==f.touchSerial);
        const int missing=slot%2;
        if(zone==Arm)assert(f.lostArm(missing)&&!f.lostArm(!missing));
        else assert(part==2?(f.ankle&&f.rightFoot==missing&&!f.legLost):f.lostLeg(missing));
        // Additional hits cannot overwrite a permanent cut through the history ring.
        for(unsigned j=0;j<Fighter::TouchCount+2;++j)f.note(Chest,Bash,false,false,.01f);
        const auto bytes=RunSave::encode(g,room,121);
        Game copy;RunSave::Info stamp;
        assert(!bytes.empty()&&RunSave::decode(bytes.data(),bytes.size(),copy,room,stamp));
        const auto& restored=copy.b.cuts[slot];
        assert(restored.bone==bone&&restored.along==f.cuts[slot].along&&
               (restored.normal-f.cuts[slot].normal).len()<.0001f);
        f.cuts[slot].bone=78;assert(!RunSave::safeFighter(f));
        ++hits;
    }
    Fighter alive;alive.hp=alive.maxHp=140;
    const auto belly=sample(Chest,2,false,.2f);
    strike(alive,belly);assert(alive.hp>0&&!alive.cuts[CutPlane::Waist].bone);
    for(int m:{Slash,Thrust,Smash}){
        Fighter f;f.hp=2;strike(f,belly,m);
        assert(!f.hp&&bool(f.cuts[CutPlane::Waist].bone)==(m==Slash));
    }
    Fighter crushed;crushed.hp=2;strike(crushed,belly,Smash);
    assert(!crushed.hp&&crushed.trauma.descending());
    CollapseCue stagger;
    assert(stagger.step(crushed,0,false)&&!stagger.age);
    crushed.trauma.low=.84f;
    assert(stagger.step(crushed,.08f,false)&&stagger.drop>0);
    CollapseCue prone;
    assert(!prone.step(crushed,.02f,false));
    crushed.trauma.low=.05f;crushed.launch=crushed.trauma.sequence;
    assert(!prone.step(crushed,.02f,false));
    auto grazing=belly;grazing.plane={0,1,0};
    assert(!CutPlane::measure(CutPlane::Waist,grazing).bone);
    auto high=belly;high.along=.83f;
    assert(!CutPlane::measure(CutPlane::Waist,high).bone);
    auto shield=belly;shield.shield=true;
    assert(!CutPlane::measure(CutPlane::Waist,shield).bone);
    CombatStep::Pose folded,crouched,sliding,landing;
    folded.fold(1,0);crouched.duck=1;sliding.slide=1;landing.land=1;
    CollapseSupport support;
    assert(support.capture(true,folded)&&support.depth==54&&support.travel(14)==3.5f);
    assert(!support.capture(false,folded)&&support.travel(14)==14);
    assert(support.capture(true,sliding)&&support.depth==53);
    assert(!support.capture(true,{})&&support.depth==0);
    CombatStep::Pose brokenPose;
    brokenPose.duck=NAN;
    assert(!support.capture(true,brokenPose)&&support.travel(31)==31);
    brokenPose.duck=100;
    assert(support.capture(true,brokenPose)&&support.depth==54);
    for(int hz:{30,60,90,120,240})for(int z:{Chest,Head,Arm,Leg}){
        Fighter f;f.hp=0;f.face={1,0,0};f.push={-1,-.35f,0};
        auto& hit=f.note(z,Slash,false,false,1);hit.finalBlow=true;
        CollapseCue cue;float last=0;int frames=0;
        while(cue.step(f,1.f/hz,false)){
            assert(cue.drop>=last&&cue.drop<=31.1f&&cue.weight<=1&&cue.stagger<=0);
            last=cue.drop;assert(++frames<hz);
        }
        assert(frames>5&&last>12&&fabsf(float(frames)/hz-cue.span)<1.01f/hz);
        for(auto pose:{folded,crouched,sliding,landing}){
            CollapseCue low;
            assert(support.capture(true,pose));
            const float depth=pose.drop();
            f.posture={}; // the result screen has already cleared the inputs
            float prior=depth;
            assert(low.step(f,0,false)&&support.travel(low.drop)==0);
            while(low.step(f,1.f/hz,false)){
                const float drop=depth+support.travel(low.drop);
                assert(drop>=prior&&drop<=62&&support.depth==depth);
                assert(support.travel(low.drop)<=low.drop);
                prior=drop;
            }
            assert(prior>depth&&low.span==cue.span);
            assert(!support.capture(true,{})&&support.travel(last)==last);
        }
        f.ankle=true;cue={};assert(!cue.step(f,.01f,false));
        f.ankle=false;f.headLost=true;assert(!cue.step(f,.01f,false));
        f.headLost=false;assert(!cue.step(f,.01f,true));
    }
    std::printf("%d cut positions survive save, waist thresholds, 20 standing and 80 low falls OK\n",hits);
}
