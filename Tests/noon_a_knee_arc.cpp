#define BBAEBIUS_GRIP_TEST
#include "../Source/BBAEBIUS/Armory.inl"
#include <cassert>
#include <cstdio>
#include <initializer_list>
using namespace Sand;
int main(){
    struct Frame{V knee,foot,hand,axis;};
    // Measured hip-relative samples from the 60 Hz Win64 crouch and dry slide.
    const Frame samples[]={
        {{0.25848f,0.20439f,0.42425f}, {0.01272f,0.21053f,0.13904f}, {0.05846f,0.32946f,0.38135f}, {0.96387f,-0.25987f,0.05847f}},
        {{0.25897f,0.21024f,0.42665f}, {0.01603f,0.21244f,0.13897f}, {0.12710f,0.34461f,0.35988f}, {0.86806f,-0.48999f,0.07986f}},
        {{0.25998f,0.21219f,0.42894f}, {0.01985f,0.21622f,0.13893f}, {0.21117f,0.32140f,0.37154f}, {0.73983f,-0.66933f,0.06824f}},
        {{0.35034f,0.19895f,0.50189f}, {0.28601f,0.15286f,0.13376f}, {0.28828f,0.22725f,0.43082f}, {0.98750f,0.01461f,-0.15695f}},
        {{0.29753f,0.25256f,0.48096f}, {0.42115f,0.17562f,0.13371f}, {0.11488f,0.33584f,0.20686f}, {0.86349f,-0.48377f,0.14268f}},
        {{0.32593f,0.24443f,0.43301f}, {0.54443f,0.17457f,0.13442f}, {0.18137f,0.30755f,0.21379f}, {0.70902f,-0.69199f,0.13577f}},
        {{0.36618f,0.21738f,0.31281f}, {0.69795f,0.19712f,0.13589f}, {0.30987f,0.32375f,0.30089f}, {0.62371f,-0.78012f,0.04895f}},
        {{0.35214f,0.22634f,0.29235f}, {0.69437f,0.21133f,0.13604f}, {0.36671f,0.30973f,0.37360f}, {0.60231f,-0.79792f,-0.02352f}},
    };
    FallingBlade::Frame shape;
    FallingBlade::weapon(shape,School::Open,false);
    float lowest=10;
    for(int yaw=0;yaw<16;++yaw)for(float floor:{0.f,DeckZ})for(auto s:samples){
        const V front=dir(.3926990817f*yaw),root={11.1f,-2.67f,floor};
        auto turn=[&](V v){return front*v.x+front.right()*v.y+Up*v.z;};
        const V hand=root+turn(s.hand),axis=turn(s.axis).unit();
        const Segment legs[2]={
            {root+turn({.03f,-.18f,.39f}),root+turn({-.18f,-.26f,.13f}),.065f},
            {root+turn(s.knee),root+turn(s.foot),.065f}};
        auto d=BladeMount::passKnee(front,hand,axis,shape.blade,legs);
        assert(fabsf(d.len()-1)<.0001f&&fabsf(d.z-axis.z)<.0001f);
        assert((BladeMount::passKnee(front,hand,axis,shape.blade,nullptr)-axis).len()==0);
        for(const auto& leg:legs){
            const Segment e{hand+d*shape.blade.a.z,hand+d*shape.blade.b.z,shape.blade.radius};
            assert(fabsf((e.b-e.a).len()-(shape.blade.b-shape.blade.a).len())<.0001f);
            float gap=sqrtf(closest(e,leg).dist2)-leg.radius-e.radius;
            assert(gap>.0079f);
            lowest=fminf(lowest,gap);
        }
        const auto past=hand+front*.92f;
        assert((BladeMount::passKnee(front,past,axis,shape.blade,legs)-axis).len()<.00001f);
    }
    printf("256 pivot samples, minimum shin clearance %.2f mm\n",lowest*1000);
}
