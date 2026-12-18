#define BBAEBIUS_GRIP_TEST
#include "../Source/BBAEBIUS/Armory.inl"
#include "../Source/BBAEBIUS/StrikePath.h"
#include <cassert>
#include <cstdio>
#include <limits>

using namespace Sand;
namespace {
struct Load {School school;bool mace=false;};
constexpr Load kits[]={{School::Open},{School::Open,true},{School::Murmillo},{School::Secutor},
                       {School::Thraex},{School::Hoplomachus},{School::Retiarius}};
const V grip{.44f,.24f,1.1f},left{.41f,-.31f,1.10f},offset{.04f,-.02f,-.05f};
Fighter actor(Load kit,int move,bool tired=false){
    Fighter f;f.face={1,0,0};f.school=kit.school;f.weapon=kit.mace;
    if(tired){f.breath=2;f.trauma.grip=.85f;f.trauma.fatigue=1;f.rightArmInjury=.93f;}
    f.start(move,.25f,false);f.swing=.38f;
    return f;
}
StrikePath::Frame frame(const WeaponGrip& p,Load kit){
    StrikePath::Frame x;x.hand=p.origin-offset;
    auto& r=x.rig;
    FallingBlade::weapon(r,kit.school,kit.mace);
    auto map=[&](Segment& e){e.a=p.world(e.a);e.b=p.world(e.b);};
    map(r.blade);
    for(int i=0;i<r.extras;i++)map(r.extra[i]);
    return x;
}
void limits(){
    assert(WeaponGrip::mace(16,-1)&&WeaponGrip::mace(0,1)&&WeaponGrip::mace(0,4));
    assert(!WeaponGrip::mace(0,0)&&!WeaponGrip::mace(1,2));
    auto f=actor(kits[0],Slash);
    auto at=[&](V pivot,V other){return WeaponGrip::solve(f,AttackMotion::pose(f,0),false,pivot,other);};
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
    auto mace=WeaponGrip::solve(f,low,true,grip,grip+Up*.149f);
    assert(mace.ready&&dot(mace.z,low.axis)>.9999f);
    f=actor(kits[0],Slash);
    const auto slide=PerformanceCue::actor(f,0,false,0,true,.8f);
    auto shifted=WeaponGrip::motion(f,-1,slide);
    assert(shifted.line==AttackMotion::Line::Low);
    assert((shifted.axis-AttackMotion::pose(f,0,true,.8f).axis).len()<.00001f);
    f=actor(kits[0],Trip);
    assert((WeaponGrip::motion(f,1,PerformanceCue::actor(f,1,false,0)).axis-
            AttackMotion::pose(f,1,false).axis).len()<.00001f);
    f=actor(kits[0],Bash);assert(!at(grip,left).ready);
    f=actor(kits[0],Net);assert(!at(grip,left).ready);
    f=actor(kits[0],Slash);f.interrupt();assert(!at(grip,left).ready);
    f=actor(kits[0],Slash);f.finish(Condition::Immediate);assert(!at(grip,left).ready);
}
void shape(Load kit){
    Mesh m;primaryGear(m,kit.school,kit.mace);
    assert(m.size>0&&m.size%3==0);
    auto f=actor(kit,Slash);
    f.face=dir(2.31f);
    auto pose=WeaponGrip::solve(f,AttackMotion::pose(f,0),kit.mace,grip,grip+Up*.6f);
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
        const auto safe=WeaponGrip::solve(f,AttackMotion::pose(f,0),kit.mace,grip,other);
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
                const auto motion=WeaponGrip::motion(f,variant,cue);
                assert((motion.axis-AttackMotion::pose(f,variant,false,kick).axis).len()<.00001f);
                // A shove moves the wrist and component together.
                const V push=facing*(-.21f*cap((.38f-t)*5));
                auto p=WeaponGrip::solve(f,motion,kit.mace,grip+push,other+push);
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
    limits();
    for(auto kit:kits)shape(kit);
    for(int hz:{30,60,120})cycle(hz);
}
