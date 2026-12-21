#include "../Source/BBAEBIUS/CameraControl.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>
using namespace Sand;

static Game scene(){
    Game g{};
    g.field=g.playerCamera=true;
    g.round();
    g.a.p={-15,0,0};g.b.p={15,0,0};
    g.a.face={1,0,0};g.yaw=0;
    return g;
}
int main(){
    CameraControl c;
    c.input(true,false,0);
    assert(c.eyes&&c.distance==375);
    c.input(false,true,-1);
    assert(!c.eyes&&c.shoulder==-1&&c.distance==375);
    c.input(false,true,-1);
    assert(c.distance==409&&c.shoulder==1);
    for(int i=0;i<30;i++)c.input(false,false,-1);
    assert(c.distance==555);
    for(int i=0;i<30&&!c.eyes;i++)c.input(false,false,1);
    assert(c.eyes&&c.distance==118);
    c.input(true,false,0);
    assert(!c.eyes&&c.distance==118);
    int cases=0;
    for(float wall:{10.f,120.58f}){
        for(int i=0;i<41;i++){
            V anchor=dir(i*5.11f)*(wall-float(i)*.067f);anchor.z=1.31f;
            for(int j=0;j<73;j++){
                V arm=dir(j*.241f)*(j*.131f);
                arm.z=sinf(float(j))*(.1f+i*.17f);
                float t=CameraControl::fraction(anchor,arm,wall);
                assert(t>=0&&t<=1);
                V p=anchor+arm*t;
                assert(p.z>=.2198f&&hypotf(p.x,p.y)<=wall+.0003f);
                if(t<.998f){
                    V q=anchor+arm*(t+.002f);
                    assert(q.z<.22f||hypotf(q.x,q.y)>wall-.0001f);
                }
                cases++;
            }
        }
    }
    for(float hz:{30,60,120}){
        auto g=scene();
        g.lookAround=true;
        g.rotateView(Tau*.25f,-3);
        assert(g.elevation==-.69f);
        for(int i=0;i<hz*.5f;i++)g.tick(1.f/hz,Forward);
        assert(g.a.p.x>-14.4f&&fabsf(g.a.p.y)<.01f);
        g.lookAround=false;g.firstView=true;
        g.rotateView(0,-2);
        assert(g.elevation==-1.11f);
        g.tick(1.f/hz,0);
        assert(g.a.face.y>.999f);
        g.tick(1.f/hz,Focus);
        assert(g.focused&&g.elevation==0);
        g.rotateView(-.5f,.55f);
        assert(dot(g.forward(),(g.b.p-g.a.p).unit())>.999f&&g.elevation==0);
        g.tick(1.f/hz,0);
        g.tick(1.f/hz,Focus);
        assert(!g.focused);
    }
    std::printf("camera: wheel, two shoulders, %d boom samples, free look and lock at 30/60/120 Hz passed\n",cases);
}
