#define BBAEBIUS_SHIELD_SUPPORT_ONLY
#include "../Source/BBAEBIUS/ShieldBody.inl"
#undef BBAEBIUS_SHIELD_SUPPORT_ONLY
#include <cassert>
#include <cstdio>
#include <limits>

namespace {
using namespace Sand;
using L=FShieldLanding;
struct Plane {
    V velocity{};
    L::Surface operator()(V v)const{
        return {v.z-.10f,{v.x,v.y,.10f},velocity};
    }
};
float fall(int hz,int site,float weight){
    Fighter f;f.push={1,0,0};f.topple(.85f);
    const int initial=f.trauma.sequence;
    const float hp=f.hp,dt=1.f/hz;
    L sensor;
    float energy=0;
    int count=0;
    for(int i=0;i<=2*hz;++i){
        const float s=i*dt;
        L::Pose p;p.mask=1u<<site;
        p.joint[site]={-.34f+s*2,0,.48f-s*2.3f};
        if(sensor.follow(f,p,dt)){
            auto hit=sensor.collide(43,p,{0,0,.10f},weight,dt,Plane{});
            if(hit.site>=0){
                ++count;
                assert(hit.site==site&&hit.t>=0&&hit.t<=1);
                assert(hit.point.z==.1f&&hit.impulse.z==0&&hit.impulse.x>0);
                assert(hit.impulse.len()<=1.75f*weight+.0001f);
                energy=hit.impulse.len();
                assert(sensor.collide(43,p,{0,0,.1f},weight,dt,Plane{}).site<0);
            }
            sensor.last=p;
        }
        f.decay(dt);
        assert(f.hp==hp&&f.trauma.sequence==initial&&!f.touchSerial);
    }
    assert(count==1&&!f.knock&&!f.trauma.falling());
    return energy;
}
void invalid(){
    Fighter f;
    assert(!L::active(f,.01f));
    f.topple(.80f);
    assert(L::active(f,.01f)&&!L::active(f,.2f)&&!L::active(f,0));
    f.mounted=true;assert(!L::active(f,.01f));
    f.mounted=false;f.hp=0;assert(!L::active(f,.01f));
    f.hp=70;assert(L::mask(f)==63);
    f.ankle=true;assert(L::mask(f)==47);
    f.rightFoot=true;assert(L::mask(f)==31);
    f.ankle=false;f.legLost=true;assert(L::mask(f)==43);
    f.bothLegsLost=true;assert(L::mask(f)==3);
    f.bothLegsLost=f.legLost=false;
    L sensor;
    L::Pose p;p.mask=4;p.joint[2]={-.04f,0,.21f};
    assert(!sensor.follow(f,p,.04f));
    assert(!sensor.follow(f,p,.04f));
    sensor.last=p;
    p.joint[2]={.05f,0,.14f};
    auto blocked=[&](V c,float mass,Plane plane){return sensor.collide(5,p,c,mass,.04f,plane).site<0;};
    assert(blocked({4,0,0},4.35f,{}));
    assert(blocked({},0,{}));
    assert(blocked({},4.35f,Plane{{2.25f,0,0}}));
    L passing=sensor;
    const auto brake=passing.collide(4,p,{},4.35f,.04f,Plane{{3.f,0,0}});
    assert(brake.site==2&&brake.impulse.x<0&&3+brake.impulse.x/4.35f>0);
    assert(blocked({},4.35f,Plane{{0,0,-4.f}}));
    assert(blocked({},4.35f,Plane{{0,0,std::numeric_limits<float>::infinity()}}));
    auto direct=p;
    direct.joint[2].x=sensor.last.joint[2].x;
    assert(sensor.collide(8,direct,{},4.35f,.04f,Plane{}).site<0);
    auto skip=p;skip.mask=0;
    assert(sensor.collide(8,skip,{},4.35f,.04f,Plane{}).site<0);
    skip=p;skip.joint[2].x=5;
    assert(sensor.collide(8,skip,{},4.35f,.04f,Plane{}).site<0);
    skip.joint[2].x=std::numeric_limits<float>::quiet_NaN();
    assert(sensor.collide(8,skip,{},4.35f,.04f,Plane{}).site<0);
    assert(!sensor.count);
    for(unsigned id=18;id<28;++id)assert(sensor.collide(id,p,{},4.35f,.04f,Plane{}).site==2);
    assert(sensor.count==10&&sensor.collide(28,p,{},4.35f,.04f,Plane{}).site<0);
    f.trauma.sequence++;
    assert(!sensor.follow(f,p,.04f)&&!sensor.count);
}
}
int main(){
    for(int joint=0;joint<6;++joint)for(float kg:{4.35f,7.9f}){
        float a=fall(30,joint,kg),b=fall(60,joint,kg),c=fall(120,joint,kg);
        assert(fabsf(a-b)<.001f&&fabsf(b-c)<.001f);
    }
    invalid();
    std::puts("ShieldLanding: 36 falls, 6 regions, independent directions, masks and release limits.");
}
