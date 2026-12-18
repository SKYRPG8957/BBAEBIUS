#define BBAEBIUS_SLIDE_TEST
#include "../Source/BBAEBIUS/GroundPose.inl"
#undef BBAEBIUS_SLIDE_TEST
#include <cassert>
#include <cstdio>

namespace {
using C=FGripClearance;
using V=C::V;
struct Pair {C::Arm arm; C::Leg leg;};
// Measured positions in cm from Arc1, crouch frames 67 through 73.
const Pair track[]={
    {{{3.161f,23.615f,99.510f},{-0.256f,34.277f,70.567f},{18.761f,33.709f,45.298f},{21.117f,32.140f,37.154f}},
     {{25.998f,21.219f,42.894f},{1.985f,21.622f,13.893f}}},
    {{{3.625f,23.589f,99.239f},{4.764f,34.045f,70.043f},{26.203f,30.998f,46.987f},{28.638f,28.554f,39.085f}},
     {{26.101f,21.398f,43.116f},{2.350f,21.977f,13.903f}}},
    {{{4.049f,23.608f,98.941f},{9.654f,33.290f,69.995f},{32.676f,27.246f,49.164f},{34.382f,24.492f,41.174f}},
     {{26.192f,21.552f,43.329f},{2.691f,22.259f,13.918f}}},
    {{{4.322f,23.696f,98.633f},{12.746f,31.521f,69.809f},{36.825f,22.641f,51.319f},{37.965f,21.356f,42.870f}},
     {{26.268f,21.674f,43.538f},{3.024f,22.451f,13.925f}}},
    {{{4.905f,23.832f,98.036f},{13.284f,30.856f,68.993f},{37.185f,20.261f,51.189f},{38.996f,20.336f,42.759f}},
     {{26.358f,21.770f,43.829f},{3.422f,22.561f,13.977f}}},
    {{{3.021f,25.655f,97.384f},{12.423f,34.939f,69.305f},{38.465f,22.127f,56.729f},{41.049f,22.987f,48.549f}},
     {{26.035f,22.695f,48.088f},{9.509f,23.192f,14.259f}}},
    {{{1.289f,26.947f,96.641f},{11.279f,37.390f,69.179f},{38.143f,22.108f,62.449f},{42.450f,23.639f,55.138f}},
     {{24.719f,23.637f,51.037f},{15.350f,23.867f,14.568f}}},
};
}

int main(){
    float maxSide=0;
    V last{};
    for(int i=0;i<7;++i){
        auto pair=track[i];
        const auto arm=pair.arm;
        const auto out=C::room(arm,pair.leg);
        assert(bool(out.travel)==(i<6));
        if(out.travel){
            pair.arm.elbow=out.elbow;
            pair.arm.wrist=out.wrist;
            pair.arm.palm=arm.palm+(out.wrist-arm.wrist);
            assert(out.travel<11);
            assert(std::fabs((out.elbow-arm.shoulder).len()-(arm.elbow-arm.shoulder).len())<.002f);
            assert(std::fabs((out.wrist-out.elbow).len()-(arm.wrist-arm.elbow).len())<.002f);
        }
        auto clearance=[&](V d){return C::gap(pair.arm.elbow+d,pair.arm.wrist+d,pair.arm.palm,pair.leg);};
        assert(clearance({})>1.3f);
        if(i==5){
            // An independent final grip fit can still roll the forearm.
            // The socket remains fixed while the cuff approaches the knee.
            const V e=pair.arm.elbow,w=pair.arm.wrist,p=pair.arm.palm;
            assert(C::gap(e+V{-.5f,-.2f,-.2f},w+V{-.4f,-.7f,.4f},p,pair.leg)>0);
        }
        if(i)maxSide=std::fmax(maxSide,std::fabs(last.y-pair.arm.palm.y));
        last=pair.arm.palm;
    }
    assert(maxSide<6);
    std::printf("PASS 7 crouch frames, max grip side step %.2f cm, reserve for final roll\n",maxSide);
}
