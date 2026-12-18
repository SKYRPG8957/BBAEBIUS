#include "../Source/BBAEBIUS/GladiatorGear.h"
#include "../Source/BBAEBIUS/FallingBlade.h"
#include <cassert>
#include <cstdio>
namespace Sand {
#include "../Source/BBAEBIUS/WeaponRemnant.h"
}
using namespace Sand;

static float distance(const Segment& line,V point){
    const V delta=line.b-line.a;
    return (line.a+delta*cap(dot(point-line.a,delta)/dot(delta,delta))-point).len()-line.radius;
}
int main(){
    int cases=0;
    for(School kit:{School::Open,School::Murmillo,School::Secutor,School::Thraex,
                    School::Hoplomachus,School::Retiarius,School::Slinger}){
        for(bool club:{false,true}){
            const auto profile=WeaponRemnant::profile(kit,club);
            FallingBlade::Frame frame{};
            frame.count=1;frame.bout=3;frame.body[0].bone=21;
            assert(!WeaponRemnant::trim(frame,kit,club,true));
            FallingBlade::weapon(frame,kit,club);
            const auto intact=frame;
            assert(!WeaponRemnant::trim(frame,kit,club,false));
            assert((frame.blade.b-intact.blade.b).len()==0&&frame.extras==intact.extras);
            if(kit==School::Slinger){
                assert(!profile.active()&&!WeaponRemnant::trim(frame,kit,club,true));
                assert(!frame.blade.radius&&!profile.loss());
                continue;
            }
            Mesh mesh;primaryGear(mesh,kit,club);
            float top=-1;
            for(int i=0;i<mesh.size;++i)top=fmaxf(top,mesh.data[i].p.z);
            assert(profile.active()&&fabsf(profile.original-top)<.001f);
            assert(WeaponRemnant::trim(frame,kit,club,true));
            assert(!frame.extras&&frame.extra[0].radius==0&&frame.extra[1].radius==0);
            assert(frame.bout==3&&frame.count==1&&frame.body[0].bone==21);
            assert(fabsf(frame.blade.b.z+frame.blade.radius-profile.length)<.00001f);
            assert(frame.blade.a.z>frame.blade.radius&&frame.blade.b.z>frame.blade.a.z);
            assert(distance(frame.blade,Up*(profile.length-.045f))<0);
            assert(distance(frame.blade,Up*(profile.length+.03f))>.029f);
            for(int j=0;j<=intact.extras;++j)assert(distance(frame.blade,intact.edge(j).b)>0);
            assert(profile.blunt==(kit==School::Retiarius||kit==School::Hoplomachus||
                                  (kit==School::Open&&club)));
            if(kit==School::Murmillo||kit==School::Secutor)
                assert(profile.kind==WeaponRemnant::Kind::Sword);
            assert(profile.mass>profile.gripMass&&profile.gripMass>0);
            assert(profile.loss()>.35f&&profile.loss()<1.1f);
            std::printf("kit=%d club=%d hand %.3f -> %.3f m, end radius %.3f m\n",
                        int(kit),club,top,profile.length,frame.blade.radius);
            ++cases;
        }
    }
    assert(cases==12);
}
