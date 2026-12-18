#include "../Source/BBAEBIUS/Performance.h"
#include "../Source/BBAEBIUS/Footing.h"
#include "../Source/BBAEBIUS/CourtPerformance.h"
#define BBAEBIUS_STRIDE_TEST
#include "../Source/BBAEBIUS/CastMotion.cpp"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>

using namespace Sand;
using Lift=SaddleAction::Lift;
static BodyReaction knocked(){
    Fighter f;
    f.topple(.52f);
    auto body=BodyReaction::derive(f,0,0);
    assert(body.active&&body.low&&body.shieldArm&&body.leftHeight==28);
    return body;
}
static void conditions(){
    auto body=knocked();
    SaddleAction action;
    Lift fit;
    auto test=[&](float alpha=1.f){
        return action.shield(body,alpha,{0,-24,64},{-13,-35,38},{-10,-38,8},
            {-11,-38,1},{0,0,22},{-3,0,40},{23,-33,48},{38,-33,9},fit);
    };
    assert(!test());
    action.step(body,0,28,.5f,9,.55f,0,.5f);
    assert(action.landing()&&test());
    assert(fit.wrist.z>47&&fit.wrist.y<-54);
    const V target=fit.wrist;
    // Computing the projected grip must not change the airborne state.
    assert(action.landing()&&test()&&(fit.wrist-target).len()<.0001f);
    assert(!test(0)&&test(.35f));
    assert((fit.wrist-mix(V{-10,-38,8},target,.5f)).len()<.001f);
    body.support.usable[0].palm=false;assert(!test());
    body=knocked();body.shieldArm=false;assert(!test());
    body=knocked();body.support.usable[0].knee=false;assert(!test());
    body=knocked();body.support.usable[0].sole=false;assert(!test());
    body=knocked();body.leftHeight=9;assert(!test());
    body=knocked();body.leftHeight=40;assert(!test());
    body=knocked();body.low=false;assert(!test());
    body=knocked();body.active=false;assert(!test());
    body=knocked();body.settled=.1f;assert(!test());
    body=knocked();
    assert(!action.shield(body,1,{0,-23,130},{0,-37,100},{24,-44,92},
        {24,-44,86},{0,0,88},{0,0,106},{0,-14,49},{0,-14,11},fit));
}

// Portrait24 rest offsets in cm, checked against the 19 RIG rows emitted by
// the native ride capture. Compute only the left chain needed by the fix.
struct Capture {
    const Performance::Pose& p;
    V centre{p.translation[0],p.translation[1],p.translation[2]};
    static constexpr int parent[]={0,0,1,2,3,2,5,6,7,1,9,10,2,12,13,14,1,16,17};
    V rotate(int id,V v)const{
        while(id){
            const auto& q=p.rotation[id-1];
            const V axis{q[0],q[1],q[2]};
            const V pair=cross(axis,v)*2;
            v=v+pair*q[3]+cross(axis,pair);
            id=parent[id];
        }
        return v;
    }
    V spine=centre+rotate(1,{0,0,17.4f});
    V collar=spine+rotate(2,{2.1f,-3.2f,33.6f});
    V arm=collar+rotate(12,{-1.7f,-20.7f,-4.3f});
    V elbow=arm+rotate(13,{-3.7f,-8.2f,-29.7f});
    V wrist=elbow+rotate(14,{12.2f,-2.2f,-29.1f});
    V palm=rotate(15,CourtAct::palm(true)*100);
    V thigh=centre+rotate(1,{-.4f,-14.3f,-1.6f});
    V knee=thigh+rotate(16,{3.8f,0,-37.9f});
    V ankle=knee+rotate(17,{-3.4f,0,-37.5f});

    V correct(const SaddleAction& action,const BodyReaction& body,V& joint)const{
        Lift fit;
        if(!action.shield(body,.96f,arm,elbow,wrist,wrist+palm,centre,spine,knee,ankle,fit)){
            joint=elbow;
            return wrist+palm;
        }
        // Same triangle as AnimationCore with stretching disabled.
        const float a=(elbow-arm).len(),b=(wrist-elbow).len(),d=(fit.wrist-arm).len();
        assert(d>fabsf(a-b)&&d<a+b);
        const V aim=(fit.wrist-arm).unit(),bend=fit.bend-arm;
        const V pole=(bend-aim*dot(aim,bend)).unit();
        const float x=(d*d+a*a-b*b)/(2*d);
        joint=arm+aim*x+pole*sqrtf(fmaxf(0,a*a-x*x));
        assert(fabsf((joint-arm).len()-a)<.001f&&fabsf((joint-fit.wrist).len()-b)<.001f);
        return fit.wrist+palm;
    }
};
static void library(const char* path){
    std::ifstream source(path,std::ios::binary);
    std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(source),{}};
    Performance bank;
    assert(bank.load(bytes.data(),bytes.size()));
    const auto body=knocked();
    SaddleAction action;
    action.ejected=true;
    for(int clip=0;clip<6;++clip){
        const int count=bank.range[clip].frames;
        float before=200,after=200,move=0,bend=0;
        V last{},hinge{};
        for(int i=0;i<count;++i){
            Performance::Pose raw;
            assert(bank.sample(clip,float(i)/(count-1),raw));
            const Capture sample{raw};
            V joint;
            const auto grip=sample.correct(action,body,joint);
            before=fminf(before,(sample.wrist+sample.palm).z);
            after=fminf(after,grip.z);
            if(i){
                move=fmaxf(move,(grip-last).len());
                bend=fmaxf(bend,(joint-hinge).len());
            }
            const V front=V{.49f,-1,0}.unit();
            auto gap=[&](V point,float minimum){
                const V d=grip-point;
                if(std::hypot(d.z,dot(front.right(),d))<35)assert(dot(front,d)>minimum);
            };
            gap(sample.centre,21);gap(sample.spine,24);gap(sample.knee,12);gap(sample.ankle,10);
            assert(joint.z>7);
            last=grip;hinge=joint;
        }
        std::printf("BMC1 take %d frames=%d min grip %.2f -> %.2f cm, max step %.2f elbow %.2f cm\n",
            clip,count,before,after,move,bend);
        assert(after>39&&move<5.2f&&bend<9);
    }
}
int main(int argc,char** argv){
    conditions();
    if(argc==2)library(argv[1]);else assert(argc==1);
}
