#include "../Source/BBAEBIUS/Pell.h"
#include <cassert>
#include <cstdio>

using namespace Sand;
namespace {
void mesh(void(*create)(Mesh&),float floor,float ceiling){
    Mesh m;
    create(m);
    assert(m.data&&m.size>600&&m.size%3==0&&m.size<400000);
    float low=9.f,high=-9.f;
    for(int i=0;i<m.size;++i){
        const auto& p=m.data[i];
        assert(std::isfinite(p.p.len())&&std::isfinite(p.n.len())&&p.p.len()<2.5f);
        low=fminf(low,p.p.z);high=fmaxf(high,p.p.z);
    }
    assert(fabsf(low-floor)<.08f&&fabsf(high-ceiling)<.08f);
    std::printf("%d triangles [%.3f, %.3f] m\n",m.size/3,low,high);
}
struct Stroke { float y,z,dy,dz; int zone,bone; };
void trace(const Stroke& s,int hz){
    FallingBlade sweep;
    FallingBlade::Frame f;
    const V foot{.725f,-1.384f,.03f};
    Pell::collect(f,foot);
    assert(f.count==6);
    int hits=0;
    // Sweep at a known velocity, including the pitch of a diagonal.
    for(int i=0;i<=hz/2;++i){
        f.time=float(i)/hz;
        const float a=(f.time-.25f)*4.f;
        const V p=foot+V{0,s.y+s.dy*a,s.z+s.dz*a};
        f.blade={p-Pell::X*.91f,p+Pell::X*.17f,.033f};
        Contact c;
        if(sweep.sample(f,1.f/hz,c)){
            assert(c.valid()&&c.zone==s.zone&&c.bone==s.bone&&!c.shield&&!c.foot);
            assert(c.right==(s.bone==6));
            assert(c.closing>1.f&&c.time>=0.f&&c.time<=1.f);
            ++hits;
        }
    }
    assert(hits==int(s.bone!=0));
}
void pad(int hz){
    constexpr float wind=.24f;
    assert(fabsf(Pell::angle(.38f,wind))<.0001f);
    assert(Pell::angle(.38f+wind,wind)>1.3f);
    assert(Pell::angle(0,wind)<-1.3f);
    int crossings=0;
    float last=1.39f;
    for(int i=0;i<hz;++i){
        const float left=.38f+wind-float(i)/hz;
        const float angle=Pell::angle(left,wind);
        assert(std::isfinite(angle)&&fabsf(angle)<1.75f);
        if(last>0&&angle<=0){
            ++crossings;
            assert(left<=.38001f&&left+1.f/hz>=.37999f);
        }
        last=angle;
    }
    assert(crossings==1);
}
}
int main(){
    mesh(Pell::base,0,.91f);mesh(Pell::figure,.8f,1.86f);
    mesh(Pell::rotor,Pell::Hub-.11f,Pell::Hub+.50f);
    const Stroke cases[]={
        {0,1.194f,1,0,Chest,3},{0,1.194f,-1,0,Chest,3},
        {0,1.66f,0,-1,Head,4},
        {-.4f,Pell::Shoulder,.7f,-.7f,Arm,6},{.4f,Pell::Shoulder,-.7f,-.7f,Arm,13},
        {0,.52f,1,0,Leg,1},{0,2.14f,1,0,-1,0}};
    for(int hz:{10,24,30,60,120,144,240}){
        for(const auto& s:cases)trace(s,hz);
        pad(hz);
    }
    std::puts("Pell: head, arms, chest, post, miss and padded bar at 10-240 Hz");
}
