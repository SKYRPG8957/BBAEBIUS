#define BBAEBIUS_GRIP_TEST
#include "../Source/BBAEBIUS/Armory.inl"
#include "../Source/BBAEBIUS/CourtPerformance.h"
#include "../Source/BBAEBIUS/BossEntrance.h"
#include "../Source/BBAEBIUS/StrikePath.h"
#include <cassert>
#include <cstdio>
#include <limits>

using namespace Sand;
namespace {
struct Load {School school;bool mace=false;};
constexpr Load kits[]={{School::Open},{School::Open,true},{School::Murmillo},{School::Secutor},
                       {School::Thraex},{School::Hoplomachus},{School::Retiarius}};
const V grip{.44f,.24f,1.1f},left{.41f,-.31f,1.10f},offset=CourtAct::palm(false);
Fighter actor(Load kit,int move,bool tired=false){
    Fighter f;f.face={1,0,0};f.school=kit.school;f.weapon=kit.mace;
    if(tired){f.breath=2;f.trauma.grip=.85f;f.trauma.fatigue=1;f.rightArmInjury=.93f;}
    f.start(move,.25f,false);f.swing=.38f;
    return f;
}
StrikePath::Frame frame(const BladeMount& p,Load kit){
    StrikePath::Frame x;x.hand=p.origin-offset;
    auto& r=x.rig;
    FallingBlade::weapon(r,kit.school,kit.mace);
    auto map=[&](Segment& e){e.a=p.world(e.a);e.b=p.world(e.b);};
    map(r.blade);
    for(int i=0;i<r.extras;i++)map(r.extra[i]);
    return x;
}
void limits(){
    assert(BladeMount::mace(16,-1)&&BladeMount::mace(0,1)&&BladeMount::mace(0,4));
    assert(!BladeMount::mace(0,0)&&!BladeMount::mace(1,2));
    auto f=actor(kits[0],Slash);
    auto at=[&](V pivot,V other){return BladeMount::solve(f,AttackMotion::pose(f,0),false,pivot,other);};
    const auto a=at(grip,left);
    assert(a.ready&&(a.z-V{1,0,0}).len()<.00001f);
    for(int zone:{Head,Leg,Chest,Arm}){
        f.target=zone;
        auto p=at(grip,left);
        assert(p.ready&&(p.world(Up*1.14f)-a.world(Up*1.14f)).len()<.00001f);
    }
    assert(!at(grip,grip).ready&&!at(grip,grip+Up*.04f).ready);
    f.severed=true;
    assert(at(grip,grip).ready);
    f.severed=false;
    V nan{0,std::numeric_limits<float>::quiet_NaN(),0};
    assert(!at(nan,left).ready&&!at(grip,nan).ready);
    f.throwing=Throw::Stone;assert(!at(grip,left).ready);
    f=actor({School::Slinger},Slash);assert(!at(grip,left).ready);
    // A left wrist near the thin haft cannot hit the head 69 cm farther up.
    f=actor(kits[1],Trip);
    const auto low=AttackMotion::pose(f,1);
    auto mace=BladeMount::solve(f,low,true,grip,grip+Up*.149f);
    assert(mace.ready&&dot(mace.z,low.axis)>.9999f);
    f=actor(kits[0],Slash);
    const auto slide=PerformanceCue::actor(f,0,false,0,true,.8f);
    auto shifted=BladeMount::motion(f,-1,slide);
    assert(shifted.line==AttackMotion::Line::Low);
    assert((shifted.axis-AttackMotion::pose(f,0,true,.8f).axis).len()<.00001f);
    f=actor(kits[0],Trip);
    assert((BladeMount::motion(f,1,PerformanceCue::actor(f,1,false,0)).axis-
            AttackMotion::pose(f,1,false).axis).len()<.00001f);
    f=actor(kits[0],Bash);assert(!at(grip,left).ready);
    f=actor(kits[0],Net);assert(!at(grip,left).ready);
    f=actor(kits[0],Slash);f.interrupt();assert(!at(grip,left).ready);
    f=actor(kits[0],Slash);f.finish(Condition::Immediate);assert(!at(grip,left).ready);
}
// The court fitter is used from the same translation unit as the weapon.
void attachment(){
    WeaponGrip::Arm arm{};
    arm.shoulder={.004f,.239f,1.349f};
    arm.elbow={-.033f,.321f,1.052f};
    arm.wrist={.089f,.343f,.761f};
    arm.palmOffset=offset;
    const V pivot=arm.wrist+offset;
    const V old=arm.wrist+V{.04f,-.02f,-.05f};
    assert((old-pivot).len()>.042f);
    for(auto kit:kits){
        Fighter f=actor(kit,Slash);
        const auto p=BladeMount::solve(f,AttackMotion::pose(f,0),kit.mace,pivot,left);
        assert(p.ready);
        for(V start:{old,p.origin}){
            const auto fit=CourtAct::grip(arm,start,p.z,false);
            assert(fit.accepted&&(fit.origin-pivot).len()<=.003f);
        }
        // Near the handle the wide head and the end of the curve cannot
        // reach a wrist behind the grip. The shaft still needs clearance.
        assert(BladeMount::solve(f,AttackMotion::pose(f,0),kit.mace,pivot,pivot-f.face*.081f).ready);
        assert(!BladeMount::solve(f,AttackMotion::pose(f,0),kit.mace,pivot,pivot-f.face*.070f).ready);
        V prior{};
        for(int i=-20;i<=20;i++){
            const V wrist=pivot+V{.21f,-.004f,i*.006f};
            auto p2=BladeMount::solve(f,AttackMotion::pose(f,0),kit.mace,pivot,wrist);
            assert(p2.ready&&(!prior.len()||dot(prior,p2.z)>.98f));
            prior=p2.z;
        }
    }
}
struct IntroRig {
    struct {
        struct Take {float GetPlayLength()const{return 2.3f;}} take;
        bool IsValidIndex(int i)const{return i>=0&&i<=BossEntrance::Guard;}
        Take* operator[](int){return &take;}
    } Takes;
    int Current=0,Previous=0;
    float At=0,From=0,Mix=1,Weight=0,GuardLift=0,Stride=0;
    PerformanceCue Cue{};
};
void introductions(int hz){
    int bosses=0,poses=0;
    for(const auto& plan:BossEntrance::roster){
        Game g;g.field=g.playerView=true;g.selectSeries(Series::Story);
        g.level=plan.level;g.card=storyFixture(plan.level);g.prepareCard();
        BossEntrance e;assert(e.begin(g,false));
        const V start=g.b.p;
        IntroRig rig;
        bool walked=false,held=false,returned=false;
        V last{},priorX{};
        while(e.active()){
            const auto f=e.frame(g).rival;
            assert(e.bind(rig)&&!f.swing);
            const float w=BladeMount::showcase(f,g.style(),rig);
            assert(BladeMount::showcase(f,-1,rig)==0);
            auto armed=f;armed.swing=.38f;
            assert(BladeMount::showcase(armed,g.style(),rig)==0);
            if(rig.Current==BossEntrance::Idle){
                assert(fabsf(w-(1-rig.Mix))<.00001f);
                returned|=w==0;
            }else if(rig.Current==BossEntrance::Walk){
                assert(w==1&&!held);walked=true;
                auto moving=rig;moving.Cue=PerformanceCue::actor(f,g.style(),true,.3f);
                assert(BladeMount::showcase(f,g.style(),moving)==0);
            }else{
                assert(walked&&rig.Current==plan.action&&w==1);held=true;
                auto fighting=rig;fighting.Cue.guard.take=BossEntrance::Guard;
                assert(BladeMount::showcase(f,g.style(),fighting)==0);
            }
            const V side=f.face.right();
            const V pivot=f.p+f.face*.46f+side*.36f+Up*1.1f;
            const V free=pivot-side*.75f;
            // Synthetic wrist sweep through the forward limit, in the
            // turning actor's frame. No team mesh or FBX is required here.
            const V hand=(f.face*(.60f*cosf(float(e.time)*2.3f))+Up-side*.23f).unit();
            const auto p=BladeMount::present(f,pivot,hand,free,w,rig.Stride);
            const bool pole=f.school==School::Retiarius||f.school==School::Hoplomachus;
            V axis=pole?f.face*.75f+side*.30f+Up*.36f:
                        f.face*.8f+side*.33f+Up*(-.47f+rig.Stride*.82f);
            axis=axis.unit();
            if(w>0){
                assert(p.ready&&(p.world({})-pivot).len()<.00001f&&fabsf(dot(p.x,p.z))<.00001f);
                if(priorX.len())assert(dot(priorX,p.x)>.82f);
                priorX=p.x;
                const auto contacts=frame(p,{f.school,f.weapon!=0}).rig;
                for(int i=0;i<=contacts.extras;i++){
                    const auto edge=contacts.edge(i);
                    assert(dot(edge.b-f.p,f.face)>.099f&&edge.b.z>.3f);
                    assert(closest(edge,{free,free,0}).dist2>=sq(.053f+edge.radius));
                }
                if(w==1&&dot(hand,f.face)>0)assert(dot(p.z,hand)>.99999f);
                axis=p.z;
            }else assert(!p.ready);
            if(last.len())assert(dot(last,axis)>.82f);
            last=axis;++poses;
            e.advance(1.f/hz,false);
        }
        assert(walked&&held&&returned&&g.roundTime==0&&(start-g.b.p).len()==0);
        assert(!e.bind(rig)&&!e.begin(g,false));
        BossEntrance skip;assert(skip.begin(g,false));skip.advance(.1f,true);
        assert(!skip.active()&&!skip.bind(rig)&&!skip.frame(g).rival.swing);
        ++bosses;
    }
    Fighter f;f.face={1,0,0};
    for(V a:{V{0,1,0},V{0,-1,0},V{-1,0,0}}){
        const auto p=BladeMount::present(f,grip,a,left+Up*.65f,1,.61f);
        assert(p.ready&&p.x.len()>.99f&&fabsf(dot(p.x,p.z))<.00001f);
    }
    // Exact side-on orientation is valid, except when it cuts the other hand.
    assert(!BladeMount::present(f,grip,{0,-1,0},left,1,.61f).ready);
    assert(!BladeMount::present(f,grip,{},left,1,.61f).ready);
    assert(!BladeMount::present(f,grip,f.face,left,0,.61f).ready);
    assert(bosses==8);
    std::printf("C08a %dHz bosses %d, intro poses %d, guard return and skip OK\n",hz,bosses,poses);
}
void shape(Load kit){
    Mesh m;primaryGear(m,kit.school,kit.mace);
    assert(m.size>0&&m.size%3==0);
    auto f=actor(kit,Slash);
    f.face=dir(2.31f);
    auto pose=BladeMount::solve(f,AttackMotion::pose(f,0),kit.mace,grip,grip+Up*.6f);
    assert(pose.ready);
    const auto rig=frame(pose,kit).rig;
    float tip[3]={10,10,10},reach=0,worst=1,maxRotationError=0;
    float shaftMin=2,shaftMax=-2;
    for(int j=0;j<m.size;j+=3){
        const V a=pose.world(m.data[j].p),b=pose.world(m.data[j+1].p),c=pose.world(m.data[j+2].p);
        const V normal=cross(b-a,c-a);
        const V localNormal=cross(m.data[j+1].p-m.data[j].p,m.data[j+2].p-m.data[j].p);
        assert(normal.len()>1.e-10f&&localNormal.len()>1.e-10f);
        for(int k=j;k<j+3;k++){
            const V local=m.data[k].p,p=pose.world(local);
            // Rod normals interpolate around the circumference, including
            // six-sided tapers. Preserve each vertex's authored angle.
            const V n=m.data[k].n,w=pose.world(n)-grip;
            assert(n.len()>1.e-8f&&fabsf(w.len()-n.len())<.00001f);
            const float before=dot(localNormal,n)/(localNormal.len()*n.len());
            const float after=dot(normal,w)/(normal.len()*w.len());
            worst=fminf(worst,before);maxRotationError=fmaxf(maxRotationError,fabsf(after-before));
            assert(fabsf((p-grip).len()-local.len())<.00001f);
            if(local.x*local.x+local.y*local.y<sq(.035f)){
                shaftMin=fminf(shaftMin,local.z);shaftMax=fmaxf(shaftMax,local.z);
            }
            reach=fmaxf(reach,local.z);
            for(int part=0;part<=rig.extras;part++)
                tip[part]=fminf(tip[part],(p-rig.edge(part).b).len());
        }
    }
    assert(shaftMin<-.1f&&shaftMax>.1f);
    for(int i=0;i<=rig.extras;i++)assert(tip[i]<.05f);
    std::printf("C08 kit=%d mace=%d triangles=%d reach=%.3fm tip-to-mesh=%.2fmm min normal dot %.4f delta %.6f\n",
        int(kit.school),kit.mace,m.size/3,reach,1000*tip[0],worst,maxRotationError);
    std::fflush(stdout);
    assert(worst>0&&maxRotationError<.001f);
    // Place the off hand exactly on each cutting section, including the bend
    // of the sica and both trident prongs. Check the corrected finite sections.
    for(int j=0;j<=rig.extras;j++){
        const V other=rig.edge(j).at(.72f);
        const auto safe=BladeMount::solve(f,AttackMotion::pose(f,0),kit.mace,grip,other);
        assert(safe.ready&&(safe.origin-grip).len()<.00001f);
        const auto fixed=frame(safe,kit).rig;
        for(int k=0;k<=fixed.extras;k++){
            const auto e=fixed.edge(k);
            assert(closest(e,{other,other,0}).dist2>=sq(.053f+e.radius-.00001f));
        }
    }
}
void cycle(int hz){
    int count=0,body=0,block=0,miss=0;
    float drift=0,roll=0;
    for(auto kit:kits)for(int variant:{0,1})for(bool tired:{false,true})
        for(int move:{Slash,Thrust,Swing,Smash,Trip})for(int result:{0,1,2}){
            Fighter f=actor(kit,move,tired);
            const float dt=1.f/hz;
            const V facing=dir(variant?3.14f:-1.56f);
            f.face=facing;
            const V other=grip-facing.right()*.55f;
            auto pose=[&](float t){
                f.swing=t;
                const float kick=result?AttackMotion::rebound(.38f-t,.92f,result==2):0;
                const auto cue=PerformanceCue::actor(f,variant,false,0,false,kick);
                const auto motion=BladeMount::motion(f,variant,cue);
                assert((motion.axis-AttackMotion::pose(f,variant,false,kick).axis).len()<.00001f);
                // A shove moves the wrist and component together.
                const V push=facing*(-.21f*cap((.38f-t)*5));
                auto p=BladeMount::solve(f,motion,kit.mace,grip+push,other+push);
                assert(p.ready&&fabsf(p.z.len()-1)<.00001f&&fabsf(p.x.len()-1)<.00001f);
                assert(fabsf(dot(p.x,p.z))<.00001f);
                drift=fmaxf(drift,(p.world({})-(grip+push)).len());
                return p;
            };
            V prior{};bool first=true;
            for(float t=f.wind+.38f;t>0;t-=dt){
                auto p=pose(t);++count;
                if(!first)roll=fmaxf(roll,(prior-p.x).len());
                prior=p.x;first=false;
            }
            if(move!=Slash)continue;
            auto target=frame(pose(.38f),kit).rig.blade.at(.75f);
            if(!result)target=target+Up*3;
            StrikePath s;StrikePath::Action action;
            action.active=true;action.victim=1;action.guarding=result==2;
            int hits=0;
            auto sample=[&](float t){
                auto r=frame(pose(t),kit);
                r.rig.body[r.rig.count++]={{target,target,.055f},result==2?-2:2,Chest,false,false,result==2};
                return r;
            };
            for(float t=.48f;t>.28f;t-=dt){
                auto v=sample(t),w=sample(t-dt);StrikePath::Hit h;
                if(s.sample(action,v,w,dt,h)){
                    ++hits;assert(h.touch.shield==action.guarding);
                }
            }
            assert(hits==(result?1:0));
            if(!result)++miss;else if(action.guarding)++block;else ++body;
        }
    std::printf("C08 %dHz %d poses, grip shift %.6fmm, peak X step %.3f, hit/guard/miss %d/%d/%d\n",
        hz,count,1000*drift,roll,body,block,miss);
    assert(drift<.00001f&&roll<.9f&&body==28&&block==28&&miss==28);
}
}
int main(){
    limits();attachment();
    for(auto kit:kits)shape(kit);
    for(int hz:{30,60,120}){cycle(hz);introductions(hz);}
}
