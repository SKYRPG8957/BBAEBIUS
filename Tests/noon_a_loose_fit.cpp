#define BBAEBIUS_CALIGA_GEOMETRY_ONLY
#include "../Source/BBAEBIUS/Armory.inl"
#undef BBAEBIUS_CALIGA_GEOMETRY_ONLY
#include <cassert>
#include <cstdio>
#include <limits>

using namespace Sand;
namespace {
using F=LooseFit;
using Frame=F::Frame;
float gap(const F& f,V p){
    const V q=f.box.point(p);
    float d=fmaxf(fabsf(q.z)-f.half.z,fmaxf(fabsf(q.x)-f.half.x,fabsf(q.y)-f.half.y));
    for(int i=0;i<f.count;++i)d=fminf(d,sqrtf(closest(f.caps[i],{q,q,0}).dist2)-f.caps[i].radius);
    return d;
}
void arm(){
    // Bend through a continuum of poses, including the 38 cm chord of
    // the ground thrust test. Rotate the entire branch in world space.
    for(int n=0;n<256;++n){
        const V d=dir(Tau*n/256.f),y=d.right();
        const float a=(n%16)*.15f,b=(n/16)*.31f;
        const V start{1.2f,-3.4f,.9f};
        const V z=d*sinf(b)+Up*cosf(b),x=cross(y,z);
        const Frame top{start,x,y,z};
        const V bend=start-z*.3103f;
        const V down=x*sinf(a)-z*cosf(a);
        const Frame end{bend+down*.3163f,cross(y,down*(-1)),y,down*(-1)};
        const auto f=F::fit(top,bend,end,true,false,false);
        assert(f.box.valid()&&f.count==4&&f.count<=F::Limit);
        assert(gap(f,start)<0&&gap(f,bend)<0&&gap(f,end.origin)<0);
        for(int j=0;j<=30;++j){
            assert(gap(f,mix(start,bend,j/30.f))<0);
            assert(gap(f,mix(bend,end.origin,j/30.f))<0);
        }
        if(n%16==12){
            assert((end.origin-start).len()<.396f);
            assert(gap(f,mix(start,end.origin,.5f))>.05f);
        }
        const V fingers[]={{.016f,.036f,-.1568f},{.088f,.055f,-.056f},{-.030f,.024f,-.091f}};
        for(auto p:fingers){
            const V hand=F::place(end,p);
            assert(gap(f,hand)<.010f&&hand.z>=f.bottom()-.010f);
        }
        for(int i=0;i<f.count;++i){
            const auto& s=f.caps[i];
            assert(s.radius>.02f&&(s.b-s.a).len()>.01f);
            assert(F::place(f.box,s.a).z-s.radius>=f.bottom()-.00001f);
            assert(F::place(f.box,s.b).z-s.radius>=f.bottom()-.00001f);
        }
    }
}
void shoe(bool right){
    Mesh m;
    ArenaCaliga::make(m,!right);
    assert(m.size>1000);
    Frame hip,ankle;
    hip.origin={.1f,.2f,.9f};
    const V knee=hip.origin+V{.038f,0,-.379f};
    ankle.origin=knee+V{-.034f,0,-.375f};
    auto leg=F::fit(hip,knee,ankle,false,false,right);
    auto foot=F::fit(ankle,{},ankle,false,true,right);
    assert(leg.count==4&&foot.count==0&&foot.half.z>.12f);
    assert(gap(leg,knee)<0&&gap(leg,ankle.origin)<0);
    float minH=10,maxGap=-10;
    for(int i=0;i<m.size;++i){
        V p=F::place(ankle,m.data[i].p);
        minH=fminf(minH,p.z);
        maxGap=fmaxf(maxGap,gap(leg,p));
        assert(gap(foot,p)<=.0001f);
    }
    std::printf("side %d shoe vertices %d worst %.2f mm, sole %.2f mm\n",int(right),m.size,
                1000*maxGap,1000*(minH-leg.bottom()));
    assert(maxGap<.018f);
    assert(fabsf(minH-leg.bottom())<.008f&&fabsf(minH-foot.bottom())<.008f);
}
}

int main(){
    arm();shoe(false);shoe(true);
    Frame base,tip;
    tip.origin={.3f,0,.3f};
    assert(F::fit(base,{},tip,true,false,false).half.z==0);
    assert(F::fit(base,{0,0,3},tip,true,false,false).half.z==0);
    tip.origin.x=std::numeric_limits<float>::quiet_NaN();
    assert(F::fit(base,{0,0,.3f},tip,true,false,false).half.z==0);
    base.z=base.x;
    assert(F::fit(base,{},base,false,true,true).half.z==0);
}
