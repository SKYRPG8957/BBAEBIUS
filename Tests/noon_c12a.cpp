#define BBAEBIUS_GRIP_TEST
#include "../Source/BBAEBIUS/Armory.inl"
#define BBAEBIUS_EDGE_TEST
#include "../Source/BBAEBIUS/EdgeRig.inl"
#include "../Source/BBAEBIUS/BodyReaction.h"
#include "../Source/BBAEBIUS/StrikePath.h"
#include "../Source/BBAEBIUS/Footing.h"
#define BBAEBIUS_STRIDE_TEST
#include "../Source/BBAEBIUS/CastMotion.cpp"
#include <cassert>
#include <cstdio>
#include <limits>

using namespace Sand;
namespace {
constexpr V X{1,0,0},Y{0,1,0};
struct Arm {
    V root,elbow,wrist,offset,along;
    Arm(bool left,V hand,float yaw=0,float pitch=0){
        const float sign=left?-1.f:1.f;
        // A neutral wrist carries the palm forward from the elbow.
        const auto tilt=[&](V p){return GripFit::turn(GripFit::turn(p,Y,pitch-1.8f),Up,yaw);};
        wrist=hand;
        elbow=wrist+V{-23,sign*12,-14};
        root=elbow+V{-6,-sign*18,24};
        offset=tilt(CourtAct::palm(left)*100);
        along=tilt(X);
    }
    GripFit check(V target,float weight,bool left,bool braced=false)const{
        auto q=GripFit::fit(root,elbow,wrist,offset,along,target,weight,braced);
        const V initial=q.ready?q.joint:elbow;
        const V tip=q.ready?q.end:wrist;
        const float side=left?-1.f:1.f;
        q.tuck(root,elbow,wrist,offset,side);
        if(!q.ready)return q;
        assert(side*(q.joint.y-initial.y)<.0001f&&(q.end-tip).len()<.0001f);
        assert(fabsf((q.joint-root).len()-(elbow-root).len())<.001f);
        assert(fabsf((q.end-q.joint).len()-(wrist-elbow).len())<.001f);
        assert((q.joint-elbow).len()<=6.001f&&(q.end-wrist).len()<=offset.len()+.001f);
        assert(q.sweep>=0&&q.sweep+fabsf(q.roll)<=1.48f*weight+.0001f);
        const V pivot=wrist+offset,held=q.end+q.apply(offset);
        assert((held-pivot).len()<.001f&&MeasuredStrike::attached(held*.01f,pivot*.01f));
        assert(fabsf(q.apply(along).len()-1)<.0001f);
        const float before=dot(offset.unit(),(wrist-elbow).unit());
        const float after=dot(q.palm,(q.end-q.joint).unit());
        assert(after>=fminf(.5f,before)-.0013f);
        return q;
    }
};
void limits(){
    const V w{31,36,103};
    Arm a(false,w);
    const V r=a.root,e=a.elbow,p=a.offset;
    const float nan=std::numeric_limits<float>::quiet_NaN();
    for(float v:{0.f,-.1f,1.1f,nan})assert(!GripFit::fit(r,e,w,p,X,Y,v).ready);
    for(V d:{V{},X,X*(-1),Y*2,V{nan,0,0}})assert(!GripFit::fit(r,e,w,p,X,d,1).ready);
    assert(!GripFit::fit(r,e,w,{},X,Y,1).ready);
    assert(!GripFit::fit(r,e,w,p,{},Y,1).ready);
    assert(!GripFit::fit(r,r,w,p,X,Y,1).ready);
    assert(!GripFit::fit({},X*28,X*57,p,X,Y,1).ready);
    assert(!GripFit::fit({},X*28,X*.5f,p,X,Y,1).ready);
    assert(!GripFit::place(r,e,w,p,{},.4f).ready);
    for(float t:{0.f,-.1f,1.49f,nan})assert(!GripFit::place(r,e,w,p,Up,t).ready);
    auto rest=a.check(X,0,false);
    assert(rest.ready&&rest.joint.y<e.y-1&&(rest.end-w).len()<.0001f);
    assert((rest.apply(X)-X).len()<.0001f);
    int samples=0,turned=0;
    for(bool left:{false,true})for(int i=0;i<360;++i){
        const float u=Tau*i/360.f,side=left?-1.f:1.f;
        Arm arm(left,{33,side*28,111},.6f*sinf(u),.47f*cosf(u*2));
        const V target=(dir(u)+Up*(.8f*sinf(3*u))).unit();
        for(float weight:{0.f,.15f,.5f,.85f,1.f}){
            const auto q=arm.check(target,weight,left,left&&(i%2==1));
            ++samples;
            if(q.ready&&dot(q.apply(arm.along),target)>dot(arm.along,target)+.01f)++turned;
        }
    }
    assert(turned>samples/2);
    std::printf("C12a %d mirrored arms, %d directed improvements, lengths, pole and palm OK\n",samples,turned);
}
void shortArcs(){
    // Re-solving a short turn must keep the same palm and bone lengths
    // even with a partly protected offhand and a freely rolling wrist.
    int solved=0;
    for(bool left:{false,true})for(int i=0;i<120;++i){
        const float yaw=Tau*i/120;
        Arm a(left,{38,left?-31.f:31.f,117},.3f*sinf(yaw));
        const V axis=(dir(yaw)+Up*.3f).unit();
        for(float w:{.12f,.42f,1.f}){
            const float step=fminf(.5f,1.48f*w);
            auto q=GripFit::place(a.root,a.elbow,a.wrist,a.offset,axis,step);
            if(!q.ready)continue;
            q.finish(a.along,GripFit::turn(a.along,axis,step),w,1);
            q.tuck(a.root,a.elbow,a.wrist,a.offset,left?-1.f:1.f);
            assert(q.sweep+fabsf(q.roll)<=1.48f*w+.0001f);
            assert((q.end+q.apply(a.offset)-a.wrist-a.offset).len()<.001f);
            assert(fabsf((q.end-q.joint).len()-(a.wrist-a.elbow).len())<.001f);
            assert(fabsf((q.joint-a.root).len()-(a.elbow-a.root).len())<.001f);
            ++solved;
        }
    }
    assert(solved>600);
}
struct Pose {
    struct {
        struct Take {float GetPlayLength()const{return 2.3f;}} clip;
        bool IsValidIndex(int i)const{return i>=0&&i<=7;}
        Take* operator[](int){return &clip;}
    } Takes;
    int Current=0,Previous=0;
    float At=0,From=0,Mix=0,Weight=0,GuardLift=0,Stride=0;
    PerformanceCue Cue{};
    GripAim read(bool left,V axis)const{
        return GripAim::read(CourtAct::palm(left)*100,axis,left,Cue,Current,Previous,Mix,Stride);
    }
};
void eligibility(){
    Pose pose;
    for(int c:{0,5,16,20}){
        pose.Cue.clip=c;
        assert(!pose.read(false,X).offset.len()&&!pose.read(true,Y).offset.len());
    }
    pose.Cue={};pose.Cue.crawlStrike=true;
    assert(!pose.read(false,X).offset.len());
    pose.Cue={};pose.Cue.lostShieldArm=true;
    assert(!pose.read(true,Y).offset.len()&&pose.read(false,X).weight==1);
    pose.Cue={};pose.Current=9;
    assert(!pose.read(false,X).offset.len());
    pose.Current=1;pose.Cue={7,.2f,.75f,true};pose.Cue.mass=.3f;
    assert(pose.read(false,X).weight==1);
    pose.Current=7;pose.Previous=1;pose.Cue={};pose.Cue.guard.take=7;
    assert(pose.read(false,X).weight==1);
    pose.Current=5;pose.Cue={13,.1f,.5f};pose.Cue.attack=AttackMotion::Line::Point;
    auto live=pose.read(false,Y);
    assert(live.cutting&&live.weight==1&&dot(live.axis,Y)>.99999f&&!pose.read(true,X).braced);
    pose.Cue.attack=AttackMotion::Line::Shield;
    assert(!pose.read(false,Y).cutting);
    assert(!pose.read(false,{}).offset.len());
    pose.Mix=std::numeric_limits<float>::quiet_NaN();
    assert(!pose.read(true,X).offset.len());
}
void entrances(int hz){
    int n=0,walk=0,shield=0,points=0,returns=0;
    for(const auto& plan:BossEntrance::roster){
        Game g;g.field=g.playerView=true;g.selectSeries(Series::Story);
        g.level=plan.level;g.card=storyFixture(plan.level);g.prepareCard();
        BossEntrance intro;assert(intro.begin(g,false));
        Pose pose;
        bool extended=false,back=false;
        while(intro.active()){
            assert(intro.bind(pose));
            const auto right=pose.read(false,Y),left=pose.read(true,X);
            assert(!right.cutting&&!left.cutting&&left.braced&&left.weight==1&&right.offset.len()>7);
            if(pose.Current==BossEntrance::Lunge){
                assert(dot(right.axis,X)>.98f);
                if(pose.Cue.phase>=.32f){assert(right.weight==1);extended=true;}
            }else if(pose.Current==BossEntrance::Idle){
                back=true;
                if(pose.Mix==1)assert(right.weight==1&&dot(right.axis,Y)>.99999f);
            }else{
                assert(!right.weight);
                if(pose.Current==BossEntrance::Walk)++walk;
            }
            Arm(false,{31,36,103}).check(right.axis,right.weight,false);
            if(usesShield(g.b.school)){
                Arm(true,{36,-31,116},-.7f,.18f).check(left.axis,left.weight,true,left.braced);
                ++shield;
            }
            ++n;intro.advance(1.f/hz,false);
        }
        points+=extended;returns+=back;
        assert(!g.b.swing&&g.roundTime==0);
    }
    assert(points==2&&returns==8&&walk>0&&shield>0);
    std::printf("C12a %d Hz, 8 entrances, %d poses, %d shield grips, both points and returns OK\n",hz,n,shield);
}
void clearance(){
    int checked=0,held=0,free=0;
    const V pivot{.44f,.20f,1.15f};
    for(auto kit:{School::Murmillo,School::Thraex,School::Hoplomachus,School::Retiarius,School::Open}){
        Fighter f;f.face=X;f.school=kit;f.start(Thrust,.35f,true);
        const bool club=kit==School::Open;
        AttackMotion m=AttackMotion::pose(f,0);m.axis=X;
        for(float distance:{.08f,.24f,.47f,.65f,.72f,.94f,1.40f,1.62f,1.88f}){
            for(int i=0;i<90;++i){
                const float phase=Tau*i/90.f;
                const V other=pivot+X*distance+(Y*cosf(phase)+Up*sinf(phase))*(.08f+.005f*i);
                const auto before=BladeMount::solve(f,m,club,pivot,other);
                if(!before.ready)continue;
                const float weight=GripFit::room(pivot*100,other*100,before.z);
                assert(weight>=0&&weight<=1);
                Arm arm(true,other*100,.68f,-.28f);
                auto q=arm.check(Y,weight,true);
                const V wrist=q.ready?q.end*.01f:other;
                const auto after=BladeMount::solve(f,m,club,pivot,wrist);
                assert(after.ready&&dot(before.z,after.z)>.9999f&&dot(before.x,after.x)>.9999f);
                if(!weight){assert((wrist-other).len()<.00001f);++held;}
                if(weight==1)++free;
                ++checked;
            }
        }
    }
    assert(checked>3000&&held&&free);
    std::printf("C12a %d live axes stable, %d protected offhands, %d full reaches\n",checked,held,free);
}
}
int main(){
    limits();shortArcs();eligibility();clearance();
    for(int hz:{30,60,120})entrances(hz);
}
