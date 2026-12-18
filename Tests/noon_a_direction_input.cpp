#include "../Source/BBAEBIUS/DirectionInput.h"
#include "../Source/BBAEBIUS/CameraTuning.h"
#include <cassert>
#include <cstdio>
#include <limits>
#include <initializer_list>

using namespace Sand;
using L=BladeLine;
using D=DirectionInput;

int main(){
    for(int rate: {30,60,90,120,144,240}){
        D d;
        const float dt=1.f/rate;
        for(int i=int(L::High);i<=int(L::FromLeft);++i){
            const auto line=L(i);
            const auto v=D::axis(line);
            assert(std::abs(std::hypot(v.x,v.y)-1.f)<.00001f);
            for(bool first: {false,true}){
                d.reset();
                const int frames=(rate+9)/10;
                D::Result a;
                for(int n=0;n<frames;++n){
                    a=d.step(dt,.067f*v.x/frames,.067f*v.y/frames,first,!first,false);
                    assert(!a.recenter&&a.capture==!first);
                }
                assert(a.line==line&&a.show);
                for(int n=0;n<rate;++n){
                    a=d.step(dt,0,0,first,!first,true);
                    assert(a.line==line&&a.capture);
                }
                a=d.step(dt,0,0,first,false,false);
                assert(!a.capture&&!a.recenter&&a.show==first);
                if(!first)assert(a.line==L::Free);
            }
        }
        d.reset();
        assert(!d.step(dt,.2f,0,false,false,true).capture);
        auto tap=d.step(dt,.001f,0,false,true,false);
        assert(tap.capture&&!tap.show&&!tap.recenter);
        assert(d.step(dt,0,0,false,false,false).recenter);
        assert(!d.step(dt,0,0,false,false,false).recenter);
        for(int n=0;n<rate/3;++n)d.step(dt,0,0,false,true,false);
        assert(!d.step(dt,0,0,false,false,false).recenter);
        d.step(dt,0,0,false,true,true);
        assert(!d.step(dt,0,0,false,false,false).recenter);
        d.step(dt,.12f,0,true,false,false);
        assert(d.step(dt,0,0,true,false,true).line==L::FromRight);
        assert(d.step(dt,-.12f,0,true,false,true).line==L::FromLeft);
        for(int n=0;n<rate/2;++n)d.step(dt,0,0,true,false,false);
        assert(d.step(dt,0,0,true,false,false).line==L::Free);
        d.step(dt,.2f,0,true,false,false);
        d.step(dt,0,0,true,true,false);
        assert(d.step(dt,0,0,true,false,false).recenter);
        d.step(dt,.04f,0,false,true,false);
        assert(!d.step(dt,0,0,true,false,false).recenter);
        d.step(dt,0,0,false,true,false);d.reset();
        assert(!d.step(dt,0,0,false,false,false).recenter);
    }
    D d;
    CameraTuning tune;
    for(bool flip:{false,true}){
        tune.flipY=flip;
        auto mouse=tune.look(0,22,false);
        d.reset();
        assert(d.step(.01f,mouse.yaw,-mouse.pitch,true,false,false).line==(flip?L::LowRight:L::High));
    }
    d.reset();
    assert(d.step(.01f,.005f,.005f,true,false,true).line==L::Free);
    assert(d.step(.01f,.025f,.035f,true,false,true).line==L::FromRight);
    assert(d.step(.01f,-.002f,0,true,false,true).line==L::FromRight);
    assert(d.step(.01f,-.015f,.01f,true,false,true).line==L::High);
    assert(!d.step(.01f,std::numeric_limits<float>::quiet_NaN(),0,true,false,true).capture);
    assert(d.step(.01f,0,0,true,false,true).line==L::Free);
    std::puts("A direction input: five lines, tap/hold, recenter, feint, 30..240 Hz passed");
}
