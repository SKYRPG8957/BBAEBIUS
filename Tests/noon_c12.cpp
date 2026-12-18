#define BBAEBIUS_GRIP_TEST
#include "../Source/BBAEBIUS/Armory.inl"
#define BBAEBIUS_EDGE_TEST
#include "../Source/BBAEBIUS/EdgeRig.inl"
#include <cassert>
#include <cstdio>
#include <limits>

using namespace Sand;
namespace {
float degrees(V a,V b){
    return atan2f(cross(a,b).len(),dot(a,b))*360.f/Tau;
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
};
constexpr School expected[]={School::Murmillo,School::Thraex,School::Hoplomachus,School::Retiarius,
                             School::Secutor,School::Retiarius,School::Thraex,School::Secutor};
void introductions(int hz){
    int count=0,poses=0,guards=0;
    for(const auto& plan:BossEntrance::roster){
        Game g;g.field=g.playerView=true;g.selectSeries(Series::Story);
        g.level=plan.level;g.card=storyFixture(plan.level);g.prepareCard();
        BossEntrance intro;assert(intro.begin(g,false));
        assert(count<8&&g.b.school==expected[count]);
        const auto kit=g.b.school;
        FallingBlade::Frame local;FallingBlade::weapon(local,kit,g.b.weapon!=0);
        assert(local.extras==((kit==School::Thraex||kit==School::Retiarius)?2:0));
        assert(usesShield(kit)==(kit!=School::Retiarius));
        if(usesShield(kit)){
            ++guards;
            for(int i=0;i<9;i++)assert(FallingBlade::guard(kit,i).radius>0);
        }
        Pose pose;V last{};
        bool walk=false,hold=false,back=false;
        while(intro.active()){
            const auto f=intro.frame(g).rival;assert(intro.bind(pose));
            const V front=f.face,side=front.right();
            const V pivot=f.p+side*.32f+front*.40f+Up*1.1f,other=pivot-side*.7f;
            // A synthetic socket, independent of the untracked team motions.
            const V hand=(front*.45f+side*.26f+Up*(.8f+.12f*sinf(float(intro.time)*4))).unit();
            const float show=BladeMount::showcase(f,g.style(),pose);
            const float point=BladeMount::point(pose,show);
            const auto grip=BladeMount::carry(f,pivot,hand,other,show,pose.Stride,pose.Weight,point);
            assert(grip.ready&&MeasuredStrike::attached(pivot,grip.origin));
            assert(fabsf(dot(grip.z,grip.x))<.00001f);
            if(pose.Current==BossEntrance::Walk)walk=true;
            else if(pose.Current==BossEntrance::Idle)back|=show==0;
            else hold=true;
            if(point>0){
                assert(plan.action==BossEntrance::Lunge&&dot(grip.z,hand)>.7999f);
                if(point==1)assert(dot(grip.z,front)>.8f);
            }else if(show==1)assert(dot(grip.z,hand)>.99999f);
            else assert(degrees(grip.z,hand)<56);
            if(last.len())assert(degrees(last,grip.z)<12);
            for(int i=0;i<=local.extras;++i){
                const auto e=local.edge(i);
                assert(dot(grip.world(e.b)-f.p,front)-e.radius>.099f);
                const Segment span{grip.world(e.a),grip.world(e.b),e.radius};
                assert(closest(span,{other,other,0}).dist2>=sq(e.radius+BladeMount::Palm));
            }
            last=grip.z;++poses;intro.advance(1.f/hz,false);
        }
        assert(walk&&hold&&back&&g.roundTime==0&&!g.b.swing);
        ++count;
    }
    assert(count==8&&guards==6);
    std::printf("C12 %d Hz, %d bosses, %d intro frames, %d shields\n",hz,count,poses,guards);
}
void guardAndStrike(int hz){
    const float dt=1.f/hz;
    for(auto school:{School::Open,School::Thraex,School::Murmillo,School::Secutor,
                     School::Hoplomachus,School::Retiarius}){
        Fighter f;f.face=dir(2.31f);f.school=school;
        const V front=f.face,side=front.right();
        const V pivot=side*.3f+front*.4f+Up*1.1f,other=pivot-side*.84f;
        const V hand=(front*.74f+Up*.61f+side*.28f).unit();
        auto carry=[&](float stride,float brace){return BladeMount::carry(f,pivot,hand,other,0,stride,brace);};
        if(usesShield(school)){
            V before{};float stride=.85f,lift=0;
            for(int j=0;j<2*hz;j++){
                f.block=j>=hz/2&&j<3*hz/2;
                stride=cap(stride+dt*(f.block?-15.f:5.f),0,.85f);
                lift=cap(lift+dt*(f.block?18.f:-6.f));
                const auto out=carry(stride,lift);
                assert(out.ready&&(out.origin-pivot).len()<.00001f);
                if(before.len())assert(degrees(before,out.z)<42);
                if(lift==1)assert(dot(out.z,(Up+front*.22f-side*.3f).unit())>.99999f);
                before=out.z;
            }
        }
        for(int move:{Slash,Thrust,Swing,Smash})for(bool tired:{false,true}){
            Fighter live=f;
            if(tired){live.breath=4;live.trauma.grip=.74f;live.trauma.fatigue=.9f;}
            live.start(move,.35f,true);
            const auto first=AttackMotion::pose(live,0);
            for(float speed:{.48f,.54f,.61f,.85f}){
                const V palm=(front*.58f-side*.39f+Up*.71f).unit();
                auto rest=BladeMount::carry(f,pivot,palm,other,0,speed,0);
                assert(rest.ready&&degrees(rest.z,first.axis)<43.3f);
            }
            int contacts=0;
            for(;live.swing>0;live.swing=fmaxf(0,live.swing-dt)){
                assert(!BladeMount::carry(live,pivot,hand,other,1,.85f,1).ready);
                auto motion=BladeMount::motion(live,0,PerformanceCue::actor(live,0,false,0));
                const auto mount=BladeMount::solve(live,motion,false,pivot,other);
                if(fabsf(live.swing-AttackMotion::ContactAt)<dt){
                    ++contacts;
                    assert(mount.ready&&MeasuredStrike::attached(pivot,mount.origin));
                    assert(dot(motion.axis,mount.z)>=.9999f);
                    if(move==Thrust){
                        assert(motion.line==AttackMotion::Line::Point&&dot(front,mount.z)>.99f);
                        FallingBlade::Frame frame;FallingBlade::weapon(frame,school,false);
                        for(int i=0;i<=frame.extras;++i){
                            auto edge=frame.edge(i);
                            if(school==School::Hoplomachus||school==School::Retiarius)
                                assert(dot(mount.world(edge.b)-pivot,front)>1.65f);
                        }
                    }
                }
            }
            assert(contacts>0);
        }
        assert(!carry(0,0).ready);
        f.severed=true;assert(!carry(.85f,0).ready);f.severed=false;
        f.mounted=true;assert(!carry(.85f,0).ready);f.mounted=false;
        f.charging=.4f;assert(!carry(.85f,0).ready);f.charging=0;
        f.throwing=Throw::CastNet;assert(!carry(.85f,0).ready);f.throwing=Throw::None;
        const float nan=std::numeric_limits<float>::quiet_NaN();
        assert(!carry(nan,0).ready&&!carry(.85f,nan).ready);
        assert(!BladeMount::carry(f,pivot,{},other,1,.61f,0).ready);
        FallingBlade::Frame frame;FallingBlade::weapon(frame,school,false);
        const auto blocked=pivot+hand*((frame.blade.a.z+frame.blade.b.z)*.5f);
        assert(!BladeMount::carry(f,pivot,hand,blocked,1,.61f,0).ready);
        f.finish(Condition::Immediate);assert(!carry(.85f,0).ready);
    }
}
void slingMesh(){
    Mesh original,handle,line;
    primaryGear(original,School::Slinger,false);
    primaryGear(handle,School::Slinger,false);
    SlingCast::split(handle,line);
    assert(handle.size>0&&line.size>0&&handle.size%3==0&&line.size%3==0);
    assert(handle.size+line.size==original.size);
    int linen=0,pouch=0;
    for(int i=0;i<original.size;++i){
        const bool loose=i>=handle.size;
        const auto v=loose?line.data[i-handle.size]:handle.data[i];
        const auto a=original.data[i];
        const V p=loose?v.p+Up*SlingCast::Eye:v.p;
        assert((p-a.p).len()<.000001f&&(v.n-a.n).len()==0&&v.color==a.color);
        if(!loose)assert(v.color==Leather&&v.p.z<=.141f);
        else if(v.color==Linen){++linen;assert(v.p.z>-.006f);}
        else{++pouch;assert(v.color==Leather&&v.p.z>.47f);}
    }
    assert(linen&&pouch);
    SlingCast::split(handle,line);
    assert(handle.size+line.size==original.size);
}
void release(int hz){
    Game g;g.field=true;g.selectSeries(Series::Infinite);g.level=11;g.round();
    g.a.p={};g.b.p={10,0,0};g.exposedFor=1;
    g.choose(g.b,g.a,g.distance(),g.think,true);
    Fighter& f=g.b;assert(f.school==School::Slinger&&f.throwing==Throw::Stone);
    const float dt=1.f/hz;
    const V rest=SlingCast::direction(f);
    V last=rest;
    int throws=0;float peak=0,step=0;
    for(int i=0;i<3*hz&&f.swing>0;i++){
        const bool winding=f.throwing==Throw::Stone;
        f.decay(dt);g.advanceMissile(dt);g.strike(f,g.a,dt);
        const V axis=SlingCast::direction(f);
        assert(fabsf(axis.len()-1)<.00001f&&dot(axis,f.face.right())>.3f);
        peak=fmaxf(peak,degrees(last,axis));
        if(winding&&f.throwing==Throw::None){
            ++throws;step=degrees(last,axis);
            assert(g.missile.type==Throw::Stone&&g.missile.time==0);
            assert(axis.z>.8f&&dot(axis-last,f.face)>.01f);
        }
        last=axis;
    }
    assert(throws==1&&step*hz<560&&peak*hz<640&&degrees(rest,last)<.001f);
    f.start(Swing,.1f,true);f.swing=.19f;f.throwWait=1;
    assert(degrees(rest,SlingCast::direction(f))<.001f);
    f.throwing=Throw::Stone;f.interrupt();
    assert(degrees(rest,SlingCast::direction(f))<.001f);
    std::printf("C12 %d Hz, stone release %.3f degrees, peak %.3f\n",hz,step,peak);
}
void stonePath(){
    Game g;
    g.b.school=School::Slinger;g.b.p={10,0,0};g.b.face={-1,0,0};
    g.b.start(Swing,.7f,true);g.b.throwing=Throw::Stone;g.castMissile(g.b,g.a);
    const auto shot=g.missile;
    const V pouch=shot.start+V{-.5f,-.2f,.36f};
    SlingCast::Flight visual,missing;
    const V delta=visual.offset(g,pouch,true);
    assert((shot.start+delta-pouch).len()<.00001f);
    // Repeated render passes and changes to the wrist after release cannot
    // pull an airborne projectile back to the pouch.
    assert((visual.offset(g,pouch+Up,true)-delta).len()<.00001f);
    assert(!missing.offset(g,pouch,false).len()&&!missing.offset(g,pouch,true).len());
    for(int j=1;j<100;j++){
        g.advanceMissile(shot.flight*.01f);
        const float u=g.missile.time/shot.flight;
        const auto centre=g.missile.p+visual.offset(g,{},false);
        assert((centre-mix(pouch,shot.goal,u)-Up*(4*u*(1-u)*1.05f)).len()<.00001f);
        assert((g.missile.start-shot.start).len()==0&&(g.missile.goal-shot.goal).len()==0);
    }
    g.missile.time=shot.flight;assert(!visual.offset(g,pouch,true).len());
    g.missile=shot;g.missile.time=.10f;assert(!visual.offset(g,pouch,true).len());
    g.missile=shot;assert((visual.offset(g,pouch,true)-delta).len()<.00001f);
    ++g.boutId;assert(!visual.offset(g,pouch+Up*3,true).len());
    ++g.boutId;assert(!visual.offset(g,{0,0,std::numeric_limits<float>::quiet_NaN()},true).len());
    g.missile.type=Throw::CastNet;assert(!visual.offset(g,pouch,true).len());
}
}
int main(){
    slingMesh();stonePath();
    for(int hz:{30,60,120}){introductions(hz);guardAndStrike(hz);release(hz);}
}
