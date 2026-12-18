#include "../Source/BBAEBIUS/Performance.h"
#include "../Source/BBAEBIUS/Footing.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#ifndef NOON_C01_BASELINE
#define BBAEBIUS_STRIDE_TEST
#include "../Source/BBAEBIUS/CastMotion.cpp"
#endif

using namespace Sand;
namespace {
struct Sample {V hip,sole[2],joint[2],ankle[2];float tip[2]{};};
V rotate(const float* q,V v){
    V b{q[0],q[1],q[2]};
    return v+cross(b,cross(b,v)+v*q[3])*2;
}
// A small FK fixture (cm). Use the team's 18 local rotations when installed.
// The fallback is a periodic test signal for source-only CI, never a game asset.
Sample read(const Performance& bank,int id,float phase){
    Sample out{};
    if(!bank.ready()){
        out.hip={6*sinf(Tau*phase*2),1.2f*cosf(Tau*phase),83-3*cosf(Tau*phase*2)};
        for(int i=0;i<2;i++){
            float u=Tau*(phase+(i?0.f:.5f));
            out.sole[i]={28*cosf(u+.48f),i?11.f:-11.f,16*cap(-sinf(u))};
        }
        return out;
    }
    Performance::Pose p;
    assert(bank.sample(id,phase,p));
    out.hip={p.translation[0],p.translation[1],p.translation[2]};
    for(int i=0;i<2;i++){
        const int j=i?8:15;
        const auto& r=p.rotation;
        auto ankle=[&](V v){return rotate(r[0],rotate(r[j],rotate(r[j+1],rotate(r[j+2],v))));};
        const V thigh={-.4f,i?14.3f:-14.3f,-1.6f};
        const V shin=V{3.8f,0,-37.9f}+rotate(r[j+1],{-3.4f,0,-37.5f});
        out.joint[i]=rotate(r[0],thigh);
        out.ankle[i]=rotate(r[0],rotate(r[j],shin));
        out.sole[i]=out.hip+out.joint[i]+out.ankle[i]+ankle({0,0,-12.48f});
        out.tip[i]=ankle({1,0,0}).z;
    }
    return out;
}
struct ContactStats {
    double cm=0,seconds=0;
    int intervals=0;
    float slip()const{return float(cm/seconds);}
    void add(float delta,float dt){cm+=delta;seconds+=dt;++intervals;}
};
struct Stats {
    ContactStats support[2],pivot;
    double acc2=0;
    int frames=0;
    float peak=0;
    float rms()const{return float(sqrt(acc2/frames));}
};
V xy(V v){return {v.x,v.y,0};}
Stats trial(const Performance& bank,int hz,int actor,int surface,bool fix){
    Stats result;
    FootCadence cadence;
    Footing::Foot sole[2];
#ifndef NOON_C01_BASELINE
    StrideWarp warp;
#else
    fix=false;
#endif
    V last[2]{},prevHip{},prevVel{};
    bool contacted[2]{};
    float phase=actor?.37f:.02f;
    Fighter f;
    const float dt=1.f/hz;
    V root{actor?2700.f:-1100.f,500,0};
    Footing::Patch patch;
    if(surface==2){
        for(int i=0;i<12;i++)
            patch.stones[patch.count++]={root.x+105.f*i,root.y+(i%2?11.f:-11.f),1,0,13,9,2.4f};
    }
    for(int frame=0;frame<8*hz;++frame){
        const float t=(frame+1)*dt;
        const float run=actor?5.62f:6.44f;
        f.speed=t<1?1.28f:t<2?1.28f+(run-1.28f)*(t-1):
            t<3.25f?run:t<4.75f?3.25f:t<5?3.25f*(5-t)*4:t<5.5f?0:2.3f;
        f.face=dir((actor?.25f:0.f)+cap((t-2.5f)/1.4f)*1.4f-cap(t-6)*1.8f);
        f.stride=t<3.25f?f.face:t<5.5f?f.face.right():f.face*(-1);
        root=root+f.stride*(100*f.speed*dt);
        const bool moving=f.speed>.12f;
        const float span=f.speed<1.6f?.755594f:f.speed<3.6f?.527487f:.486512f;
        phase=FootCadence::advance(phase,dt*cadence.rate(f,dt,span,moving),f,moving);
        PerformanceCue cue=PerformanceCue::actor(f,actor,moving,phase);
#ifndef NOON_C01_BASELINE
        if(fix)warp.step(true,root,f.face,cue,f.speed,dt);
#endif
        const auto sample=read(bank,f.speed>=3.6f?9:7,moving?cue.phase:0.f);
        V hip=moving?sample.hip:V{0,0,88};
#ifndef NOON_C01_BASELINE
        if(fix)hip=warp.pelvis(hip);
#endif
        const V velocity=(hip-prevHip)*float(hz);
        if(frame>2){
            const float acceleration=(velocity-prevVel).len()*.01f*hz;
            result.acc2+=sq(acceleration);++result.frames;
            result.peak=fmaxf(result.peak,acceleration);
        }
        prevHip=hip;prevVel=velocity;
        for(int i=0;i<2;i++){
            const V raw=sample.sole[i];
            V world=root+f.face*raw.x+f.face.right()*raw.y;
            // Signed clearance above a local 5% grade, or the same pebble patch.
            const float grade=surface==1?.05f:0;
            world.z=raw.z-grade*raw.x;
            float gap=world.z+fminf(-2*sample.tip[i],11*sample.tip[i])-patch.height(world.x,world.y);
#ifndef NOON_C01_BASELINE
            if(fix)world=world+warp.correction(i,world,gap);
#endif
            // The two non-stretching bone solves cannot reach beyond the
            // thigh plus shin. Project just as a fully extended chain would.
            auto reachable=[&](V wanted,bool warpGoal){
                if(!bank.ready())return wanted;
                V to=sample.ankle[i]+(sample.hip-hip);
                V leg=f.face*to.x+f.face.right()*to.y+Up*to.z;
                leg=leg+xy(wanted-root)-f.face*raw.x-f.face.right()*raw.y+
                    Up*(wanted.z-(raw.z-grade*raw.x));
#ifndef NOON_C01_BASELINE
                if(warpGoal)return wanted-leg+StrideWarp::reach(leg,75.62f);
#else
                (void)warpGoal;
#endif
                return wanted-leg*cap(1-75.74f/fmaxf(.01f,leg.len()));
            };
            if(fix&&moving)world=reachable(world,true);
            const Footing::Contact c{world.x,world.y,world.z,f.face.x,f.face.y,sample.tip[i]-grade,0,i?1.f:-1.f};
            sole[i].step(c,patch,dt);
            V pos=xy(reachable(world+V{sole[i].dx,sole[i].dy,sole[i].lift},false));
            assert(std::isfinite(pos.len())&&std::isfinite(sole[i].lift));
            const bool loaded=moving&&sole[i].load>.67f&&gap<1.5f&&t>.25f;
            if(loaded&&contacted[i]){
                float d=(pos-last[i]).len();
                result.support[i].add(d,dt);
                if((t>2.5f&&t<3.9f)||(t>6&&t<7))result.pivot.add(d,dt);
            }
            last[i]=pos;contacted[i]=loaded;
        }
    }
    return result;
}
}
int main(){
    Performance bank;
    std::ifstream input("Content/Field/Movement.bin",std::ios::binary);
    if(input){
        std::vector<std::uint8_t> bytes(std::istreambuf_iterator<char>{input},{});
        assert(bank.load(bytes.data(),bytes.size()));
        assert(bank.range[7].frames==65&&bank.range[9].frames==46);
    }
    std::printf("C01 source=%s\n",bank.ready()?"Movement.bin":"analytical fixture");
    for(int hz:{30,60,120}){
        double before[4]{},after[4]{};
        for(int actor:{0,1})for(int ground:{0,1,2}){
            auto a=trial(bank,hz,actor,ground,false),b=trial(bank,hz,actor,ground,true);
            for(int j=0;j<3;j++){
                const auto& old=j==2?a.pivot:a.support[j];
                const auto& now=j==2?b.pivot:b.support[j];
                assert(old.intervals>0&&now.intervals>0&&old.seconds>.18&&now.seconds>.18);
                if(j<2)assert(now.seconds>.85*old.seconds);
                before[j]+=old.slip();after[j]+=now.slip();
            }
            before[3]+=a.rms();after[3]+=b.rms();
            assert(std::isfinite(b.peak)&&b.peak>0);
            if(std::getenv("ARENA_C01_DETAIL"))
                std::printf("%d actor%d floor%d stance L/R %.2f,%.2f -> %.2f,%.2f s, slip L/R/turn %.1f %.1f %.1f -> %.1f %.1f %.1f peak accel %.1f -> %.1f\n",
                    hz,actor,ground,a.support[0].seconds,a.support[1].seconds,b.support[0].seconds,b.support[1].seconds,
                    a.support[0].slip(),a.support[1].slip(),a.pivot.slip(),b.support[0].slip(),b.support[1].slip(),b.pivot.slip(),a.peak,b.peak);
        }
        std::printf("C01 %d Hz L/R/turn cm/s %.2f/%.2f/%.2f -> %.2f/%.2f/%.2f hip m/s2 %.2f -> %.2f\n",
            hz,before[0]/6,before[1]/6,before[2]/6,after[0]/6,after[1]/6,after[2]/6,before[3]/6,after[3]/6);
        std::fflush(stdout);
        for(int j=0;j<4;j++)assert(after[j]<before[j]*.8);
    }
#ifndef NOON_C01_BASELINE
    StrideWarp gait;
    Fighter f;f.speed=4;f.face={1,0,0};
    auto c=PerformanceCue::actor(f,0,true,.6f);
    gait.step(true,{},f.face,c,4,.02f);
    gait.step(true,{8,0,0},f.face,c,4,.02f);
    assert(gait.live);
    for(auto d:{0.f,.3f}){
        gait.step(true,{20,0,0},f.face,c,4,d);
        assert(!gait.live);
    }
    gait.step(true,{},f.face,c,4,.02f);
    gait.step(true,{200,0,0},f.face,c,4,.02f);
    assert(!gait.live);
    gait.step(true,{199,0,0},f.face,c,4,.02f);
    assert(gait.live&&gait.reverse&&gait.cycle>=0&&gait.cycle<1);
    float previous=gait.cycle;
    gait.step(true,{199,0,0},f.face,c,4,.02f);
    assert(gait.cycle==previous); // held against a wall
    auto reach=StrideWarp::reach({35,20,-72},75);
    assert(reach.len()<=75.001f&&reach.z==-72);
    auto limp=c;limp.clip=8;
    gait.step(true,{},f.face,limp,2,.02f);
    assert(!gait.live);
    gait.step(false,{},f.face,c,4,.02f);
    assert(!gait.live&&gait.correction(0,{},0).len()==0);
#endif
}
