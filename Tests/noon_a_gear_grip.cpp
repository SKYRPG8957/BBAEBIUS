#define BBAEBIUS_GRIP_TEST
#include "../Source/BBAEBIUS/Armory.inl"
#include <cassert>
#include <cstdio>
#include <initializer_list>

using namespace Sand;
int main(){
    for(auto kit:{School::Open,School::Thraex,School::Murmillo,School::Secutor,School::Retiarius,School::Hoplomachus})
    for(bool mace:{false,true}){
        Fighter f;f.face={1,0};f.weapon=int(mace);f.school=kit;
        const V low={.2f,0,-.98f};
        const V intact=BladeMount::clearTip(f,mace,.31f,low);
        f.gear.weaponBroken=true;
        const V revised=BladeMount::clearTip(f,mace,.31f,low);
        assert(revised.z<intact.z-.08f);
        const auto cut=WeaponRemnant::profile(kit,mace);
        assert(.31f+revised.z*(cut.length-cut.radius)-cut.radius>=.0179f);
        for(bool mounted:{true,false}){
            f.mounted=mounted;f.start(Thrust,.41f,false);
            const V grip={.94f,.4f,mounted?1.99f:1.31f};
            const V palm=grip+V{-.31f,-.62f,.05f};
            for(int i=0;i<48;++i){
                f.swing=.54f-.01f*i;
                const auto motion=BladeMount::motion(f,0,{});
                const auto pose=BladeMount::solve(f,motion,mace,grip,palm);
                assert(pose.ready&&fabsf(dot(pose.x,pose.z))<.0001f);
                const V tip=pose.world(Up*cut.length);
                assert(fabsf((tip-grip).len()-cut.length)<.0001f);
                const Segment edge={pose.world(Up*cut.start),pose.world(Up*(cut.length-cut.radius)),cut.radius};
                assert(closest(edge,{palm,palm,BladeMount::Palm}).dist2>sq(edge.radius+BladeMount::Palm));
            }
        }
    }
    std::puts("12 broken fittings, floor clearance and 1152 mounted / unmounted poses passed.");
}
