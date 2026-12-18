#include "../Source/BBAEBIUS/StirrupFit.h"
#include <cstdint>
#include <cstring>
#include "../Source/BBAEBIUS/Footing.h"
#include <cassert>
#include <cstdio>

using namespace Sand;
namespace {
// The plate's long edge in War Horse bind space is along X. The old
// contact marker alone says nothing about its direction or the barrel.
V bootForward(float side,float pitch=.047f){
    const float yaw=side*.076f;
    return {cosf(yaw)*cosf(pitch),sinf(yaw)*cosf(pitch),-sinf(pitch)};
}
V bootRight(float side){
    return {-sinf(side*.076f),cosf(side*.076f),0};
}
V oldMark(float side){return {2.43f,side*36.91f,SaddleFit::Tread+SaddleFit::Shortening};}
bool acrossFoot(V edge,V forward){
    return fabsf(dot(edge.unit(),forward))<.001f;
}
bool beyondCoat(float side,V inner){return side*inner.y>28.1f;}
bool original(float side){
    const V mark=oldMark(side);
    const V edge{19.764f,0,0};
    const V upper{2.43f,side*36.90553f,83.04525f+SaddleFit::Shortening};
    return acrossFoot(edge,bootForward(side))&&(upper-mark).len()<.001f;
}
bool turnedOnly(float side){
    const V f=bootForward(side),r=bootRight(side);
    const V inner=oldMark(side)-r*(9.882f*side)-f*2.835f;
    return acrossFoot(r*19.764f,f)&&beyondCoat(side,inner);
}

using Fit=StirrupFit;
using Status=Fit::Status;
using Pose=Fit::Pose;
constexpr float Eps=.0003f;
struct Reading {V hip,mark,top;float pitch,roll;};
// Local cm and rad. Rounded contact readings, mirrored for the opposite side.
// Idle 0, Walk 48, Trot 33, Gallop 15, Graze 8, Rear 85 and the tightest leg.
constexpr Reading samples[]={
    {{-.4f,14.300f,171.100f},{2.430f,36.910f,93.650f},{0,36.500f,128.869f},.047f,0},
    {{-.332f,14.673f,169.109f},{2.525f,35.912f,91.219f},{.009f,36.278f,126.503f},.047f,-.0169f},
    {{-.354f,14.683f,166.499f},{2.454f,35.939f,89.979f},{.008f,36.282f,123.884f},.045f,-.017f},
    {{.178f,14.300f,165.079f},{3.854f,36.910f,87.376f},{.069f,36.500f,122.850f},.0442f,0},
    {{3.085f,14.300f,170.353f},{1.483f,36.910f,93.061f},{1.589f,36.500f,128.238f},.0742f,0},
    {{-42.8f,14.300f,185.633f},{18.896f,36.910f,132.885f},{-16.812f,36.500f,152.486f},-.3509f,0},
    {{-.394f,14.265f,170.321f},{2.536f,36.997f,91.799f},{0,36.518f,128.127f},.0418f,.0015f}
};
Fit::Sample frame(Reading a,float side){
    const V x=bootForward(side,a.pitch),y=bootRight(side),z=cross(x,y);
    const V lateral=y*cosf(a.roll)+z*(side*sinf(a.roll));
    a.hip.y*=side;a.mark.y*=side;a.top.y*=side;
    return {a.mark,a.hip,a.top,{x,lateral,cross(x,lateral)},38.09f,37.654f,side>0};
}
void verify(const Fit::Sample& input,const Pose& pose){
    const auto& b=input.boot;
    const float s=input.right?1.f:-1.f;
    const V origin=Fit::bindTop(s);
    const V edge=pose.iron(origin+V{9.882f,0,0})-pose.iron(origin-V{9.882f,0,0});
    assert(acrossFoot(edge,b.forward)&&fabsf(edge.len()-19.764f)<Eps);
    assert((pose.iron(origin)-pose.plate).len()<Eps);
    assert((pose.iron(origin+Up*16.443f)-pose.crown()).len()<Eps);
    const V ball=pose.ankle+b.rotate({9.25f,0,-12.48f});
    assert((pose.plate-ball).len()<Eps);
    using Sole=Footing::Sole;
    int flat=0;
    for(int r=0;r<Sole::Rows;r++){
        const float x=Sole::x(r);
        if(x>6.415f&&x<12.085f&&Sole::curve(x)==0){
            assert(Sole::y(r,0,s)<0&&Sole::y(r,Sole::Cols-1,s)>0);
            ++flat;
        }
    }
    assert(flat>=4);
    for(float x:{-10.042f,10.042f})for(float y:{-2.835f,2.835f})for(float z:{-1.782f,0.f,16.443f}){
        const V p=pose.iron(origin+V{x,y,z});
        assert(s*p.y>=input.inside-Eps&&beyondCoat(s,p));
        assert(dot(p-pose.ankle,b.forward)>=6.415f-Eps); // heel stays behind the bar
        assert(fabsf((p-ball).len()-V{x,y,z}.len())<Eps);
    }
    const float reach=(pose.ankle-input.hip).len();
    assert(reach<=input.thigh+input.calf-.05f+Eps&&reach>=fabsf(input.thigh-input.calf)+.1f);
    assert(fabsf((pose.crown()-input.anchor).len()-Fit::Chord)<Eps);
    assert(fabsf(dot(pose.crown()-input.anchor,pose.bow))<Eps);
    // Seven section centres on the existing leather. Use the same points
    // as the material, checking length and distortion as well as both ends.
    float total=0;
    V previous=pose.crown();
    for(float t:{.16f,.32f,.48f,.64f,.8f,1.f}){
        V centre{};
        if(t==1)centre=pose.anchor;
        else{
            const V bind{2.43f-2.432f*t,s*(37.47253f-.97234f*t),98.35425f+30.433f*t};
            centre=pose.leather(bind,{});
            const V dx{2.42228f,0,.19355f},dy{0,.567f,0};
            const V w=pose.leather(bind+dx,{})-pose.leather(bind-dx,{});
            const V h=pose.leather(bind+dy,{})-pose.leather(bind-dy,{});
            assert(fabsf(w.len()-4.86f)<.002f&&fabsf(h.len()-1.134f)<.002f);
            assert(fabsf(dot(w,h))<.002f);
        }
        total+=(centre-previous).len();
        previous=centre;
    }
    assert(fabsf(total-Fit::Span)<.002f);
    assert(fabsf((pose.knee-input.hip).len()-input.thigh)<Eps);
    assert(fabsf((pose.knee-pose.ankle).len()-input.calf)<Eps);
    assert(pose.knee.y*s>40);
    const V upper{-2.427f,s*37.07f,128.693f},current=input.anchor+V{.2f,.1f,.4f};
    assert((pose.leather(upper,current)-current).len()==0);
    V mean{};
    for(float k:{-1.f,1.f})for(float w:{-1.f,1.f}){
        const V v{2.43f+k*2.42228f,s*(37.47253f+w*.567f),98.35425f+k*.19355f};
        const V end=pose.leather(v,current);
        assert(fabsf(dot(end-pose.crown(),b.up))<Eps);
        mean=mean+end*.25f;
    }
    assert((mean-pose.crown()).len()<Eps);
}
void rejects(){
    const auto start=frame(samples[0],1);
    Pose saved;
    assert(Fit::solve(start,saved)==Status::Ready);
    auto fail=[&](const Fit::Sample& a,Status reason){
        Pose p=saved;
        assert(Fit::solve(a,p)==reason);
        assert((p.plate-saved.plate).len()==0&&(p.ankle-saved.ankle).len()==0);
        assert((p.crown()-saved.crown()).len()==0&&(p.anchor-saved.anchor).len()==0);
        assert((p.knee-saved.knee).len()==0);
    };
    Fit::Sample b=start;
    b.thigh=b.calf=3;fail(b,Status::Leg);
    b=start;b.anchor.y=5;fail(b,Status::Leather);
    b=start;b.hip.z+=90;fail(b,Status::Leg);
    b=start;b.bearing.x+=50;fail(b,Status::Travel);
    b=start;b.anchor.z=b.hip.z;fail(b,Status::Invalid);
    b=start;b.inside=52;fail(b,Status::Leather);
    b=start;b.boot.right=b.boot.forward;fail(b,Status::Invalid);
    b=start;b.boot.right=b.boot.right*(-1);b.boot.up=b.boot.up*(-1);fail(b,Status::Invalid);
    // Supply external binary32 samples. Fast math can fold a nonfinite
    // literal out of the test before the transform ever receives it.
    for(volatile std::uint32_t raw:{0x7fc00000u,0x7f800000u,0xff800000u}){
        const std::uint32_t bits=raw;
        auto corrupt=[&](float& v){std::memcpy(&v,&bits,sizeof bits);};
        b=start;corrupt(b.bearing.z);fail(b,Status::Invalid);
        b=start;corrupt(b.boot.up.x);fail(b,Status::Invalid);
        b=start;corrupt(b.hip.y);fail(b,Status::Invalid);
        b=start;corrupt(b.anchor.z);fail(b,Status::Invalid);
        b=start;corrupt(b.calf);fail(b,Status::Invalid);
        b=start;corrupt(b.inside);fail(b,Status::Invalid);
    }
    b=start;b.inside=-1;fail(b,Status::Invalid);
    b=start;b.right=false;fail(b,Status::Invalid);
}
}
int main(){
    int total=0;
    for(float side:{-1.f,1.f}){
        assert(!original(side)&&!turnedOnly(side));
        auto id=[](V v){return v;};
        assert((Fit::anchor(side>0,id,id)-V{0,side*36.50019f,128.86938f}).len()<Eps);
        for(const auto& r:samples){
            const auto a=frame(r,side);
            Pose p;
            assert(Fit::solve(a,p)==Status::Ready);
            verify(a,p);
            if(r.pitch<0)assert((p.plate-a.bearing).x<-8.f);
            ++total;
        }
        // A controlled rocking sweep, separate from the measured readings.
        for(int hz:{30,60,120}){
            Pose prev;
            float peak=0;
            for(int i=0;i<=2*hz;i++){
                auto a=frame(samples[0],side);
                a.anchor.z+=2.5f*sinf(Tau*i/hz);
                Pose p;
                assert(Fit::solve(a,p)==Status::Ready);
                if(i)peak=fmaxf(peak,(p.ankle-prev.ankle).len());
                verify(a,p);prev=p;++total;
            }
            assert(peak>0&&peak*hz<18);
        }
    }
    rejects();
    std::printf("C15: %d seated solves, plate, heel, arch, strap, leg lengths and conflicts OK\n",total);
}
