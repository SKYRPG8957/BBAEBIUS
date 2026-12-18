#include "../Source/BBAEBIUS/Performance.h"
#include "../Source/BBAEBIUS/BodyReaction.h"
#include "../Source/BBAEBIUS/StrikePath.h"
#include "../Source/BBAEBIUS/Footing.h"
#define BBAEBIUS_STRIDE_TEST
#include "../Source/BBAEBIUS/CastMotion.cpp"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <limits>

using namespace Sand;
namespace {
HitMotion read(int zone,int side,float age,float force,bool foot=false){
    Fighter f;
    f.hp=500;f.face={1,0,0};f.push={-1,0,0};
    const float depth=f.receive(Slash,zone,force,.65f,false,side,foot);
    f.decay(age);
    Contact c;c.time=.5f;c.relative=f.push*5;c.zone=zone;c.right=side;c.foot=foot;
    auto pose=BodyReaction::derive(f,age,cap(.36f-age));
    pose.refine(f,HitMark::measured(c,depth));
    assert(pose.active&&pose.reaction.active&&pose.reaction.side==side);
    return pose.reaction;
}
int masks(int hz){
    const float dt=1.f/hz;
    int frames=0;
    for(int base=0;base<=7;++base)for(int side:{0,1})for(float force:{.2f,1.f}){
        const int hit=side?8:15,other=side?15:8;
        const auto first=read(Arm,side,.11f,force);
        HurtBlend b;
        for(int i=1;i<=int(.35f*hz);++i){
            b.step(first,9,base,.29f,cap(i*dt*16),dt,.08f);
            assert(b.base==base&&b.entering&&!b.leaving&&b.at==.29f);
            assert(b.weight(hit)>0&&b.weight(hit)<first.hurt&&b.weight(other)<.2f*b.weight(hit));
            assert(b.weight(9)==b.weight(18)&&b.weight(1)<b.weight(2));
            for(int j:{0,19,64})assert(b.weight(j)==1);
            ++frames;
        }
        const auto reverse=read(Arm,1-side,.11f,1);
        for(int i=0;i<hz/5;++i){
            const auto prior=b;
            b.step(reverse,9,base,.29f,1,dt,.08f);
            for(int j=1;j<=18;++j)assert(fabsf(b.weight(j)-prior.weight(j))<=7*dt+.00001f);
            ++frames;
        }
        assert(b.weight(other)>b.weight(hit));
        const auto end=b;
        // The outgoing hurt take must use exactly the mask of the last
        // incoming frame, including a reversal after a second contact.
        for(int i=0;i*dt*8<1;++i){
            b.step(reverse,0,9,.71f,i*dt*8,dt,0);
            assert(!b.entering&&b.leaving&&b.base==base&&b.at==.29f);
            for(int j=1;j<=18;++j)assert(b.weight(j)==end.weight(j));
            ++frames;
        }
        b.step(reverse,0,9,.71f,1,dt,0);
        assert(!b.leaving&&b.base<0&&b.weight(hit)==1);
        for(int take:{8,10,-1,19}){
            b.step(first,9,take,0,.8f,dt,0);
            assert(!b.entering&&!b.leaving);
        }
        float forearm=0,prior=0;
        for(int i=0;i<=hz;++i){
            const float phase=float(i)/hz;
            b.step(first,9,base,.2f,cap(phase*.36f*16),dt,phase);
            assert(b.lower>=prior&&b.lower<=1);
            if(phase>=.67f||side)assert(b.lower==1);
            assert(b.weight(other)>=forearm&&b.weight(other)<=1);
            if(phase<=.56f)assert(b.weight(other)<.30f);
            prior=b.lower;forearm=b.weight(other);
        }
        assert(forearm>.84f);
        b.clear();
        for(int k=0;k<6;++k){
            b.step(first,9,base,.2f,1,dt,.2f);
            const float bad=std::numeric_limits<float>::quiet_NaN();
            b.step(k==0?HitMotion{}:first,9,base,k==1?bad:0,k==2?bad:1,k==3?bad:k==4?.2f:dt,k==5?bad:.2f);
            assert(!b.entering&&!b.leaving&&b.base<0);
        }
    }
    return frames;
}
struct Stats {
    float error=0,drift=0;
    int arms=0,legs=0,clamped=0;
    void solve(V p,V mid,V tip,V root,V goal,V pole,float bias,bool leg){
        HitLimb fit;
        assert(fit.solve(p,mid,tip,root,goal,pole,bias));
        float a=(mid-p).len(),b=(tip-mid).len();
        const float d=(goal-root).len(),nearest=cap(d,fabsf(a-b)+.001f,a+b);
        const float err=fmaxf(fabsf((fit.joint-root).len()-a),fabsf((fit.end-fit.joint).len()-b));
        error=fmaxf(error,err);
        const float gap=(fit.end-goal).len();
        assert(err<.001f&&fabsf(gap-fabsf(d-nearest))<.001f);
        if(fabsf(d-nearest)>.001f)++clamped;
        else drift=fmaxf(drift,gap);
        if(leg)++legs;else ++arms;
    }
};
void limits(){
    HitLimb fit;
    const float bad=std::numeric_limits<float>::quiet_NaN();
    assert(!fit.solve({},{},{0,0,55},{},{0,0,49},{1,0,0}));
    assert(!fit.solve({},{0,0,25},{0,0,55},{},{},{1,0,0}));
    assert(!fit.solve({},{0,0,25},{0,0,55},{},{0,bad,49},{1,0,0}));
    assert(!fit.solve({},{0,0,25},{0,0,55},{},{0,0,49},Up));
    assert(fit.solve({},{0,0,25},{0,0,55},{},{0,0,49},{1,0,0}));
    assert(fit.joint.x>0&&fabsf(fit.end.z-49)<.001f);
    assert(fit.solve({},{0,0,25},{0,0,55},{},{0,0,95},{1,0,0}));
    assert(fabsf(fit.end.z-55)<.001f);
    assert(fit.solve({},{0,0,25},{0,0,55},{},{0,0,.2f},{1,0,0}));
    assert(fabsf(fit.end.z-5.001f)<.001f);
}
void reach(Stats& s){
    for(int side:{0,1})for(float age:{.11f,.20f,.31f})for(float force:{.25f,1.f}){
        const auto hit=read(Arm,side,age,force),leg=read(Leg,side,age,force,true);
        const float sign=side?1.f:-1.f;
        const auto hand=hit.hand[side];
        const V p{0,sign*23,135},hip{0,sign*14,88};
        assert(hand.back>0&&hand.out>0&&leg.shift*sign<0&&leg.hipRoll*sign<0);
        assert(HitLimb::handOffset(hit.hand[1-side],1-side,p).len()==0);
        assert(HitLimb::handOffset({1,2,3},side,{0,0,55}).z==0);
        for(int i=-72;i<=72;++i)for(float scale:{.85f,1.f,1.15f}){
            const float a=i*.014f;
            const V elbow=p+V{sinf(a),0,-cosf(a)}*(31*scale);
            const V wrist=elbow+V{sinf(a+.51f),0,-cosf(a+.51f)}*(31.7f*scale);
            const V offset=HitLimb::handOffset(hand,side,wrist);
            assert(offset.x<0&&offset.y*sign>0);
            s.solve(p,elbow,wrist,p,wrist+offset,{-.25f,sign*.74f,-1},0,false);
            for(int foot:{0,1}){
                const V knee=hip+V{sinf(a*.4f+.23f),0,-cosf(a*.4f+.23f)}*(38*scale);
                const V ankle=knee+V{sinf(a*.4f-.23f),0,-cosf(a*.4f-.23f)}*(37.7f*scale);
                const V root=hip+V{0,leg.shift,-leg.sink+(foot?14.f:-14.f)*sinf(leg.hipRoll)};
                s.solve(hip,knee,ankle,root,ankle,{1,foot?.1f:-.1f,0},foot==side?.14f:.05f,true);
            }
        }
    }
}
V rotated(const float* q,V d){
    const V axis{q[0],q[1],q[2]};
    return d+cross(axis,cross(axis,d)+d*q[3])*2;
}
void bank(){
    std::ifstream file("Content/Field/Movement.bin",std::ios::binary);
    if(!file){std::puts("C10b Movement.bin absent, capture check skipped");return;}
    std::vector<std::uint8_t> bytes(std::istreambuf_iterator<char>{file},{});
    Performance perf;
    assert(perf.load(bytes.data(),bytes.size()));
    Stats s;
    int keys=0;
    for(int id=0;id<Performance::Clips;++id){
        const int last=perf.range[id].frames-1;
        for(int i=0;i<=last;++i){
            Performance::Pose p;
            assert(perf.sample(id,float(i)/last,p));
            ++keys;
            // Probe every measured rotation on fixed, game-scale segment
            // vectors. These probes do not assume measured joint positions.
            for(int side:{0,1})for(bool leg:{false,true}){
                const int root=leg?(side?9:16):(side?6:13);
                const float sign=side?1.f:-1.f;
                const auto* q=p.rotation[root-1];
                const V a=leg?V{3.8f,0,-37.9f}:V{-3.7f,sign*8.2f,-29.7f};
                const V b=leg?V{-3.4f,0,-37.5f}:V{12.2f,sign*2.2f,-29.1f};
                const V hinge=rotated(q,a);
                const V end=hinge+rotated(q,rotated(p.rotation[root],b));
                s.solve({},hinge,end,leg?V{0,-sign*2,-3}:V{},leg?end:end+V{-5,sign*2,-7},
                        leg?V{1,sign*.1f,0}:V{-.25f,sign*.74f,-1},leg?.09f:0,leg);
            }
        }
    }
    assert(s.legs==keys*2&&s.arms==s.legs);
    std::printf("C10b BMC1 %d keys %d chains limited %d max segment %.6f cm\n",
        keys,s.arms+s.legs,s.clamped,s.error);
}
}
int main(){
    limits();bank();
    Stats s;reach(s);
    assert(s.arms==5220&&s.legs==10440&&s.clamped>0&&s.drift<.001f);
    std::printf("C10b arms %d legs %d limited %d segment %.6f cm reachable %.6f cm\n",
        s.arms,s.legs,s.clamped,s.error,s.drift);
    for(int hz:{30,60,120})std::printf("C10b %d Hz %d blend samples\n",hz,masks(hz));
}
