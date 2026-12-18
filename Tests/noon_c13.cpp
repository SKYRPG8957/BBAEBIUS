// C13. Check the actual bracer profile in Harness.h, in component cm.
// Motion samples below are analytic two-link fixtures, never UE screenshots.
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
constexpr V ForwardAxis{1,0,0},SideAxis{0,1,0};
struct ArmSample {
    V shoulder,elbow,wrist,pivot;
    V offset()const{return pivot-wrist;}
    void swivel(V axis,float angle){
        auto turn=[&](V a){return GripFit::turn(a,axis,angle);};
        shoulder=turn(shoulder);elbow=turn(elbow);wrist=turn(wrist);pivot=turn(pivot);
    }
};
struct Count {
    int samples=0,corrected=0,inside=0,outside=0;
    float palmError=0,wristError=0,lengthError=0,step=0;
    V prior{};
};
void invariant(Count& c,const ArmSample& raw,const GripFit& a,const GripFit& b,V normal){
    const auto tip=a.ready?a.end:raw.wrist,joint=a.ready?a.joint:raw.elbow;
    const auto next=b.ready?b.end:raw.wrist,after=b.ready?b.joint:raw.elbow;
    assert(std::isfinite(after.x+after.y+after.z));
    const float first=fabsf((joint-raw.shoulder).len()-(after-raw.shoulder).len());
    const float second=fabsf((tip-joint).len()-(next-after).len());
    c.lengthError=fmaxf(c.lengthError,fmaxf(first,second));
    assert(first<.0003f&&second<.0003f);
    c.wristError=fmaxf(c.wristError,(tip-next).len());
    assert((tip-next).len()<.0001f);
    for(V point:{raw.offset(),ForwardAxis,SideAxis,Up}){
        const auto from=a.ready?a.apply(point):point,to=b.ready?b.apply(point):point;
        c.palmError=fmaxf(c.palmError,(to-from).len());
        assert((to-from).len()<.0001f);
    }
    assert(dot(after-joint,normal)<.0002f);
    ++c.samples;
    if((after-joint).len()>.0001f)++c.corrected;
}
// Surface of scutum(), including the compressed outer section; towerShield()
// has a different half width and curls only along local Y.
float depth(V pos,V normal,V across,float height){
    const float z=dot(pos,normal),y=fabsf(dot(pos,across));
    float r=(pos-normal*z).len();
    if(r<=13.5f)return -100;
    if(height>42){
        const float half=height>52?33.f:29.5f;
        if(y>half+1.4f)return -100;
        return z-(14.4f-11.4f*sq(fminf(1,y/half)));
    }
    if(r>height)return -100;
    if(height<30)r=13.5f+(r-13.5f)*21.5f/11.7f;
    return z-(13.2f-.005f*r*r);
}
float band(const Mesh& brace,V joint,V wrist,V pivot,V normal,V across,float h){
    const V raw={Harness::Forearm.x,-Harness::Forearm.y,Harness::Forearm.z};
    const V axis=raw.unit(),toward=(wrist-joint).unit(),spin=cross(axis,toward);
    const float angle=atan2f(spin.len(),dot(axis,toward));
    float worst=-100;
    for(int i=0;i<brace.size;i+=3){
        const V point=GripFit::turn(brace.data[i].p*100,spin.unit(),angle);
        worst=fmaxf(worst,depth(joint+point-pivot,normal,across,h));
    }
    return worst;
}
void run(int hz,float slow){
    Count c;
    Mesh brace;
    Harness::shieldArm(brace,true);
    assert(brace.size>0);
    // Two different reach arcs. With a loose grip the elbow can lead the
    // hand by almost 20 cm in depth, even with an exactly seated palm.
    const ArmSample rest{{3,-28,134},{7,-46,110},{35,-32,113},{37.5f,-26,107.5f}};
    const ArmSample heavy{{5,-23,127},{27,-43,118},{35,-18,135},{42.5f,-14,133.5f}};
    const float dt=slow/hz;
    for(const auto& home:{rest,heavy})for(float h:{35.f,25.2f,49.f,56.f})
    for(float yaw:{0.f,3.14159265f}){
        c.prior={};
        const V shoulder=home.shoulder,line=(home.wrist-shoulder).unit();
        const V center=shoulder+line*dot(home.elbow-shoulder,line);
        for(int j=0;j<=int(1/dt+.5f);j++){
            float t=dt*j;
            const float braceUp=sq(sinf(Tau*.5f*t));
            auto arm=home;
            arm.elbow=center+GripFit::turn(home.elbow-center,line,braceUp*.78f);
            const V f=mix(V{.49f,-1,0},V{1,-.15f,.24f},braceUp).unit();
            const V normal=GripFit::turn(f,Up,yaw),across=cross(Up,normal).unit();
            arm.swivel(Up,yaw);
            const auto apply=[&](GripFit source){
                auto fit=source;
                fit.shelter(arm.shoulder,arm.elbow,arm.wrist,arm.offset(),normal,h);
                invariant(c,arm,source,fit,normal);
                return fit;
            };
            const auto safe=apply({});
            const auto corrected=safe.ready?safe.joint:arm.elbow;
            const float before=band(brace,arm.elbow,arm.wrist,arm.pivot,normal,across,h);
            const float after=band(brace,corrected,arm.wrist,arm.pivot,normal,across,h);
            if(before>0)++c.inside;
            if(after>0)++c.outside;
            if(j)c.step=fmaxf(c.step,(corrected-c.prior).len());
            c.prior=corrected;
            // Preserve the complete C12a rotation and wrist as well.
            auto worn=GripFit::fit(arm.shoulder,arm.elbow,arm.wrist,arm.offset(),
                GripFit::turn(ForwardAxis,Up,yaw),across,1,true);
            worn.tuck(arm.shoulder,arm.elbow,arm.wrist,arm.offset(),-1);
            apply(worn);
        }
    }
    std::printf("C13 %d Hz %.2fx %d samples %d elbows, cuff in front %d -> %d, max step %.3f cm, length %.6f wrist %.6f palm %.6f cm\n",
        hz,slow,c.samples,c.corrected,c.inside,c.outside,c.step,c.lengthError,c.wristError,c.palmError);
    assert(c.inside>0&&c.outside==0&&c.corrected>0);
    assert(c.step<dt*380+.002f);
}
void released(){
    const V a{3,-28,134},e{7,-46,110},w{35,-32,113},o{2.5f,6,-5.5f};
    const V n=V{.49f,-1,0}.unit();
    GripFit held;
    held.shelter(a,e,w,o,n,35);
    assert(held.ready);
    for(int pass=0;pass<3;++pass){
        GripFit fresh;
        fresh.shelter(a,e,w,o,pass==1?V{}:n,pass==1?0:35);
        if(pass==1)assert(!fresh.ready);
        else assert(fresh.ready&&(fresh.joint-held.joint).len()<.001f);
    }
    GripFit invalid;
    invalid.shelter(a,e,w,o,n,0);
    invalid.shelter(a,e,w,o,{},35);
    invalid.shelter(a,e,w,{},n,35);
    invalid.shelter(a,e,a,o,n,35);
    invalid.shelter(a,e,w,o,n*(-1),35);
    assert(!invalid.ready);
}
} // namespace
int main(){
    released();
    for(int hz:{30,60,120})for(float speed:{1.f,.25f})run(hz,speed);
}
