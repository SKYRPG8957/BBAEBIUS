#define BBAEBIUS_GRIP_TEST
#include "../Source/BBAEBIUS/Armory.inl"
#include "../Source/BBAEBIUS/ShieldHull.h"
#include <cassert>
#include <cstdio>
#include <vector>
using namespace Sand;

static void cut(){
    for(float yaw:{-.71f,0.f,1.28f,2.23f}){
        Fighter f;
        f.p={-4,8,.11f};f.face=dir(yaw);f.mounted=true;
        f.start(Slash,.28f,false);
        f.saddleAim={.17f,false};
        const auto side=f.face.right();
        const V pivot=f.p+f.face*.94f+side*.40f+Up*1.99f;
        const V guard=f.p+f.face*.46f-side*.41f+Up*1.94f;
        V last{};
        for(int n=0;n<=60;++n){
            f.swing=.54f-n*.008f;
            const auto motion=BladeMount::motion(f,0,{});
            const auto held=BladeMount::solve(f,motion,false,pivot,guard);
            assert(held.ready&&fabsf(held.z.len()-1)<.00001f);
            assert((held.origin-pivot).len()<.00001f&&fabsf(dot(held.x,held.z))<.0001f);
            if(n)assert((held.z-last).len()<.16f);
            last=held.z;
            for(int i=0;i<=14;++i){
                const V local=held.world(Up*(1.14f*i/14))-f.p;
                if(dot(local,f.face)<1.73f)assert(dot(local,side)>.298f);
            }
            if(n==20){
                const V point=held.world(Up*1.14f)-f.p;
                assert(point.z>1.35f&&point.z<1.56f);
                assert(dot(point,f.face)>1.9f&&dot(point,side)<.43f);
                std::printf("cut yaw=%.2f reach=%.3f tip=%.3f flank=%.3f\n",yaw,
                            dot(point,f.face),point.z,dot(point,side));
            }
        }
        f.swing=.38f;f.saddleAim.high=true;
        const auto motion=BladeMount::motion(f,0,{});
        auto peer=BladeMount::solve(f,motion,false,pivot,guard);
        assert(peer.ready&&(peer.z-motion.axis).len()<.0001f);
        f.saddleAim.high=false;f.mounted=false;
        auto walking=BladeMount::solve(f,motion,false,pivot,guard);
        assert(walking.ready&&(walking.z-motion.axis).len()<.0001f);
    }
}
struct Point{float X,Z;};
static void sand(){
    Mesh m;
    int checked=0;
    float minimum=100;
    for(auto role:{School::Open,School::Thraex,School::Hoplomachus,School::Secutor,School::Murmillo}){
        for(bool distant:{true,false}){
            m.size=0;secondaryGear(m,role,1,distant);
            ShieldHull body;body.fit(m);
            std::vector<Point> points;
            for(auto p:body.points)points.push_back({p.x*100,p.z*100});
            for(float cm:{11.f,16.f,23.f,32.f,48.f,60.f,80.f}){
                for(float pose:{-.28f,0.f,.19f}){
                    const float tilt=BladeMount::shieldTilt(cm,pose,points);
                    assert(tilt>=pose&&tilt<1.52f);
                    if(cm>=80)assert(tilt==pose);
                    for(int i=0;i<m.size;++i){
                        const V p=m.data[i].p;
                        const float height=cm+100*(p.x*cosf(tilt)+p.z*sinf(tilt));
                        minimum=fminf(minimum,height);
                    }
                    ++checked;
                }
            }
        }
        Fighter f;f.school=role;
        for(bool club:{true,false}){
            FallingBlade::Frame model;FallingBlade::weapon(model,role,club);
            for(float z:{.15f,.35f,.57f,.83f,1.3f}){
                const V axis=BladeMount::clearTip(f,club,z,V{.7f,.3f,-.58f});
                assert(fabsf(axis.len()-1)<.0001f);
                for(int j=0;j<=model.extras;++j){
                    const auto section=model.edge(j);
                    for(auto p:{section.a,section.b}){
                        const float bottom=z+p.z*axis.z-fabsf(p.y)-section.radius;
                        assert(bottom>.014f);
                    }
                }
            }
        }
    }
    std::printf("held shields %d cases, lowest real vertex %.3f cm\n",checked,minimum);
    std::fflush(stdout);
    assert(checked==210&&minimum>1.2f);
}
int main(){cut();sand();}
