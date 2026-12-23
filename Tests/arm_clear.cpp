#include "../Source/BBAEBIUS/ArmClear.h"
#include <cassert>
#include <cstdio>
#include <random>
using namespace Sand;
using P=ArmClear::P3;
static ArmClear upright(){
    ArmClear c;
    c.hips={{0,0,86},{1,0,0},{0,1,0},{0,0,1}};c.chest={{0,0,104},{1,0,0},{0,1,0},{0,0,1}};
    c.skull={{0,0,150},{1,0,0},{0,1,0},{0,0,1}};return c;
}
static ArmClear::Arm pose(P s,P w,float side){ // the plain two-link solve that ignores the body
    const float A=28.5f,B=28.5f;P d=w-s;float D=std::min(d.len(),A+B-.2f);const P n=d.unit();
    const float X=(D*D+A*A-B*B)/(2*D);P pole{-.25f,side*.74f,-1};pole=pole-n*pole.dot(n);
    return {s,s+n*X+pole.unit()*sqrtf(std::max(0.f,A*A-X*X)),s+n*D};
}
int main(){ setvbuf(stdout,nullptr,_IONBF,0);
    const auto c=upright();
    assert(c.gap({0,0,120})<-8&&c.gap({40,0,120})>10&&c.gap({0,0,160})<-8);
    std::mt19937 r(7);auto F=[&](float a,float b){return std::uniform_real_distribution<float>(a,b)(r);};
    int tried=0,wasBad=0,bad=0;
    for(int k=0;k<4000;++k)for(float side:{1.f,-1.f}){
        const P s{0,side*19.8f,133};P w{F(14,52),side*F(-22,34),F(92,176)};
        w=w+c.lift(w,3.8f);
        assert(c.gap(w)>3.f);
        auto a=pose(s,w,side);
        if((w-s).len()>56)continue;
        const float before=c.overlap(a);const P e=c.elbow(a);
        assert(std::fabs((e-s).len()-28.5f)<.02f&&std::fabs((a.wrist-e).len()-28.5f)<.05f);
        const float after=c.overlap({s,e,a.wrist});
        if(after>1.5f&&bad<14)std::printf("  w %.0f %.0f %.0f reach %.0f before %.1f after %.1f\n",w.x,side*w.y,w.z,(w-s).len(),before,after);
        ++tried;wasBad+=before>1.5f;bad+=after>1.5f;
        assert(after<=before+.8f);
    }
    std::printf("arm clear: %d poses, %d overlapped, %d after\n",tried,wasBad,bad);
    assert(bad*8<wasBad);
    int moved=0;bad=0;float far=0;
    for(int k=0;k<4000;++k)for(float side:{1.f,-1.f}){
        const P h{0,side*19.8f,133},w{F(6,52),side*F(-24,34),F(92,176)};
        if((w-h).len()>56||c.gap(w)<-6)continue;
        const auto a=c.solve(h,w,{-.25f,side*.74f,-1},28.5f,28.5f);
        assert(std::fabs((a.elbow-h).len()-28.5f)<.05f&&std::fabs((a.wrist-a.elbow).len()-28.5f)<.05f);
        const float shift=(a.wrist-w).len();moved+=shift>1;far=std::max(far,shift);
        if(c.overlap(a)>1.5f)++bad;
    }
    std::printf("free hands: %d moved, farthest %.1f cm, %d still touching\n",moved,far,bad);
    assert(bad<20);
    // A swing from over the head to the floor never snaps the elbow.
    P last{};
    for(int i=0;i<=600;++i){
        const float t=i/600.f;P w{20+30*sinf(3.14f*t),-4+14*t,176-90*t};w=w+c.lift(w,3.8f);
        const auto a=pose({0,-19.8f,133},w,-1);const P e=c.elbow(a);
        if(i)assert((e-last).len()<2.2f);
        last=e;
    }
    return 0;
}
