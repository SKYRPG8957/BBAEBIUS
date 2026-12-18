#define BBAEBIUS_GRIP_TEST
#include "../Source/BBAEBIUS/Armory.inl"
#include <cassert>
#include <cstdio>
#include <initializer_list>

using namespace Sand;
int main(){
    int checked=0;
    for(int weapon:{0,1})for(int pose:{0,1,2})for(int heading=0;heading<8;++heading)
    for(float level:{0.f,DeckZ}){
        Fighter f{};
        f.face=dir(heading*.785398f);f.p={1,-4,level};
        f.weapon=weapon;
        const bool jump=pose==2;
        if(jump)f.posture.pose.jump=1;
        else if(pose)f.posture.pose.slide=1;
        else f.posture.pose.duck=1;
        f.start(weapon?Swing:Slash,.21f,false,jump?BladeLine::High:BladeLine::LowLeft);
        const auto side=f.face.right();
        const auto p=f.p+f.face*.41f+side*.27f+Up*(jump?2.07f:pose?.34f:.64f);
        const V guard=f.p+f.face*.35f-side*.32f+Up*(jump?1.7f:.54f);
        FallingBlade::Frame model;
        FallingBlade::weapon(model,f.school,weapon);
        V last{};
        for(int k=0;k<=50;++k){
            f.swing=AttackMotion::ContactAt+(.1f-.004f*k);
            auto m=BladeMount::motion(f,0,{});
            auto g=BladeMount::solve(f,m,weapon,p,guard);
            assert(g.ready&&(g.origin-p).len()<.00001f&&fabsf(g.z.len()-1)<.0001f);
            if(k)assert((g.z-last).len()<.12f);
            last=g.z;
            const auto edge=model.blade;
            auto tip=g.world(edge.b);
            assert(tip.z>=level+edge.radius+.017f);
            if(k==25){
                if(!jump)assert(tip.z>level+.22f&&tip.z<level+.53f);
                else assert(tip.z>level+1.95f&&fabsf(dot(tip-f.p,side))<.07f);
            }
            ++checked;
        }
        f.posture={};f.swing=.38f;
        auto m=BladeMount::motion(f,0,{});
        auto g=BladeMount::solve(f,m,weapon,p,guard);
        assert(g.ready&&(g.z-m.axis).len()<.0001f);
    }
    std::printf("Step edge: %d sword/mace samples, normal standing cut unchanged\n",checked);
}
