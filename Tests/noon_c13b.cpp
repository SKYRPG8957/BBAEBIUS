// C13b. Bout 11 on UE 5.9, issue 29 comments 7854857425 and 7854905514.
// The shipped bracer, contact envelope and grip are tested here. The actual
// weighted skin triangles are checked separately on the team's motion data.
#define BBAEBIUS_GRIP_TEST
#include "../Source/BBAEBIUS/Armory.inl"
#define BBAEBIUS_EDGE_TEST
#include "../Source/BBAEBIUS/EdgeRig.inl"
#include "../Source/BBAEBIUS/Harness.h"
#include "../Source/BBAEBIUS/Footing.h"
#include "../Source/BBAEBIUS/LandingPose.h"
#include "../Source/BBAEBIUS/StrikePath.h"
#define BBAEBIUS_STRIDE_TEST
#include "../Source/BBAEBIUS/CastMotion.cpp"
#include <cassert>
#include <cstdio>
using namespace Sand;
namespace {
struct Sample {
    V wrist,elbow,shoulder; // millimetres in the displayed shield's frame
    float previous,delta;   // successive normal turns in degrees from the entrance replay
};
// F190..198. No component transforms from other parts of the scene needed.
constexpr Sample release[]={
    {{50.80f,67.06f,-18.86f},{-71.16f,358.51f,-34.13f},{191.46f,360.29f,-199.42f},4.8418f,4.6954f},
    {{57.31f,64.42f,-0.84f},{-60.74f,356.33f,-30.80f},{212.87f,351.60f,-177.14f},4.6954f,4.3924f},
    {{59.77f,60.56f,13.92f},{-52.88f,352.26f,-33.71f},{230.73f,342.11f,-159.27f},4.3924f,3.9672f},
    {{60.24f,56.56f,24.63f},{-45.91f,348.06f,-37.08f},{244.33f,333.30f,-145.92f},3.9672f,3.4572f},
    {{59.71f,53.33f,32.02f},{-40.98f,344.24f,-40.67f},{253.56f,326.28f,-136.71f},3.4572f,2.8942f},
    {{58.82f,50.85f,37.27f},{-38.51f,340.52f,-44.37f},{258.87f,321.59f,-131.04f},2.8942f,2.2997f},
    {{57.63f,49.31f,41.01f},{-38.30f,337.05f,-48.75f},{261.12f,319.10f,-128.29f},2.2997f,1.6827f},
    {{56.43f,48.65f,43.39f},{-39.61f,333.72f,-54.39f},{261.47f,318.10f,-127.92f},1.6827f,1.0405f},
    {{55.64f,48.52f,44.54f},{-40.92f,331.21f,-59.42f},{261.06f,317.55f,-129.60f},1.0405f,0.3593f},
};
constexpr float Height=50.37873f;
using B=BossEntrance;
V direction(float degrees){return GripFit::turn(Up,{1,0,0},degrees*Tau/360);}
GripAim grip(V normal,float mix,float height=Height,float strideScale=.85f){
    const PerformanceCue cue{};
    auto g=GripAim::read({0,0,8.62f},{0,-1,0},true,cue,B::Idle,B::Guard,mix,mix*strideScale);
    g.normal=normal;
    g.halfHeight=height;
    return g;
}
// Test every vertex of Harness::shieldArm against the 16 flat strips
// of towerShield(false), at different twists about the forearm axis.
float bandClearance(const Mesh& brace,V elbow,V wrist){
    const V v=Harness::Forearm;
    const V axis=V{v.x,-v.y,v.z}.unit(),line=(wrist-elbow).unit(),spin=cross(axis,line);
    const float angle=atan2f(spin.len(),dot(axis,line));
    float gap=100;
    for(int i=0;i<brace.size;++i){
        const V local=GripFit::turn(brace.data[i].p*100,spin.unit(),angle);
        for(int j=0;j<4;++j){
            const V p=elbow+GripFit::turn(local,line,Tau*j/(26*4));
            const float y=fabsf(p.y)/29.5f;
            if(y>1||fabsf(p.x)>49||p.x*p.x+p.y*p.y<13.5f*13.5f)continue;
            const float lo=floorf(y*8)*.125f,hi=lo+.125f;
            const float surface=14.4f-11.4f*(sq(lo)+(y-lo)*(lo+hi));
            gap=fminf(gap,surface-p.z);
        }
    }
    return gap;
}
void measured(){
    Mesh brace;
    Harness::shieldArm(brace,true);
    assert(brace.size==936);
    int frame=189,blocked=0;
    V priorTravel{};
    for(const auto& row:release){
        ++frame;
        const V a=row.shoulder*.1f,e=row.elbow*.1f,w=row.wrist*.1f;
        auto before=grip(direction(row.previous+row.delta),.4f);
        auto now=grip(direction(row.delta),.5f);
        // Express the previous advance in this row's displayed frame.
        before.rimTravel=GripFit::turn(priorTravel,{1,0,0},row.delta*Tau/360);
        now.trackRim(before,B::Idle,B::Guard,.5f,.5f,1.f/60);
        priorTravel=now.rimTravel;
        GripFit fit;
        fit.shelter(a,e,w,w*(-1),now.normal,Height,now.rimTravel);
        const V next=fit.ready?fit.joint:e;
        const V tip=fit.ready?fit.end:w;
        const float old=bandClearance(brace,e,w),gap=bandClearance(brace,next,tip);
        assert((old<0)==(frame>=192&&frame<=195));
        blocked+=old<0;
        const float depth=(next*.83f+tip*.17f).z;
        std::printf("F%d band gap %.3f -> %.3f mm, rim gap %.3f mm, elbow %.3f mm\n",
            frame,old*10,gap*10,(1.6f-5.5f-depth)*10,(next-e).len()*10);
        if(frame>=191&&frame<=197){
            // The short shield crosses the forearm nearer the wrist.
            // A 55 mm radius at 17% of the link is a local envelope.
            assert(depth+5.5f<=1.601f);
            assert(dot(next-e,now.normal)<0);
        }
        assert(gap>=-.001f);
        assert((tip-w).len()<.0001f);
        assert(fabsf((next-a).len()-(e-a).len())<.0003f);
        assert(fabsf((next-w).len()-(e-w).len())<.0003f);
        assert((next-e).len()<4.f);
    }
    assert(frame==198&&blocked==4);
}
void boundaries(){
    constexpr float dt=1.f/60;
    auto prior=grip(direction(5),.4f),now=grip(Up,.5f);
    auto off=[](GripAim a,GripAim b,int current,int previous,float blend,float weight,float delta){
        b.trackRim(a,current,previous,blend,weight,delta);
        assert(b.rimTravel.len()==0);
    };
    now.trackRim(prior,B::Idle,B::Guard,.5f,.5f,dt);
    assert(now.rimTravel.len()>.08f);
    off(prior,now,B::Guard,B::Idle,.5f,.5f,dt);
    off(prior,now,B::Idle,B::Walk,.5f,.5f,dt);
    off(prior,now,B::Idle,B::Guard,.5f,.4f,dt);
    off(prior,grip(Up,.5f,Height,.8f),B::Idle,B::Guard,.5f,.5f,dt);
    off(prior,now,B::Idle,B::Guard,1,0,dt);
    for(float d:{-.01f,0.f,.051f})off(prior,now,B::Idle,B::Guard,.5f,.5f,d);
    for(float height:{0.f,25.2f,35.f,43.f,52.f}){
        auto a=grip(direction(5),.4f,height),b=grip(Up,.5f,height);
        off(a,b,B::Idle,B::Guard,.5f,.5f,dt);
        off(a,now,B::Idle,B::Guard,.5f,.5f,dt);
    }
    off({},now,B::Idle,B::Guard,.5f,.5f,dt);
    off(grip(direction(38),.4f),now,B::Idle,B::Guard,.5f,.5f,dt);
    auto detached=prior;detached.weight=0;
    off(detached,now,B::Idle,B::Guard,.5f,.5f,dt);
    auto passive=prior;passive.braced=false;
    off(passive,now,B::Idle,B::Guard,.5f,.5f,dt);
}
void rigid(){
    int turns=0,adjusted=0;
    for(int hz:{24,30,60,120})for(float rate:{1.f,.25f})for(float side:{-1.f,1.f}){
        GripAim last=grip(Up,.15f);
        for(int i=1;i<=16;++i){
            const float dt=rate/hz,t=i/17.f;
            const float delta=side*dt*(295.f-15.f*i);
            last.normal=direction(delta);
            auto now=grip(Up,t);
            now.trackRim(last,B::Idle,B::Guard,t,1-t,dt);
            assert(dot(now.rimTravel,direction(-delta)-Up)>=0);
            GripFit fixed;
            const V a{23,34*side,-16},e{-5,35*side,-5.8f},w{6,6*side,1.4f};
            fixed.ready=true;fixed.joint=e;fixed.end=w;
            fixed.axis=Up;fixed.palm=(w*(-1)).unit();fixed.roll=.15f;fixed.sweep=-.2f;
            auto test=fixed;
            test.shelter(a,e,w,w*(-1),Up,Height,now.rimTravel);
            assert((test.end-w).len()<.0001f);
            for(V v:{w,V{1,0,0},V{0,1,0},Up})assert((test.apply(v)-fixed.apply(v)).len()<.0001f);
            assert(fabsf((test.joint-a).len()-(e-a).len())<.0003f);
            assert(fabsf((test.joint-w).len()-(e-w).len())<.0003f);
            assert(test.joint.z<=e.z+.001f&&e.z-test.joint.z<=5.001f);
            auto away=fixed;
            away.shelter(a,e,w,w*(-1),Up,Height,direction(delta)-Up);
            assert((away.joint-e).len()<.0001f);
            adjusted+=(test.joint-e).len()>.0001f;
            ++turns;last=now;
        }
    }
    assert(turns==256&&adjusted>0&&adjusted<turns);
    std::printf("C13b %d turns, %d adjustments, two link lengths and grip locked\n",turns,adjusted);
}
} // namespace
int main(){
    measured();boundaries();rigid();
}
