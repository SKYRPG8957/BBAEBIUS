#include "../Source/BBAEBIUS/Physique.h"
#include "../Source/BBAEBIUS/LastBlow.h"
#include <cassert>
#include <cstdio>
using namespace Sand;
int main(){
    const School all[]={School::Open,School::Murmillo,School::Thraex,School::Hoplomachus,School::Retiarius,School::Secutor,School::Slinger};
    // The player's and the crowd's figure is untouched.
    for(int b=0;b<Physique::Bones;++b){const auto g=Physique{}.girth(b);assert(g.depth==1&&g.width==1);}
    assert(Physique{}.plain&&Physique{}.stature==1);
    for(School s:all)for(int boss=0;boss<2;++boss)for(int style=0;style<10;++style){
        const auto p=Physique::of(s,boss!=0,style);
        assert(!p.plain);
        // Blades and shields stay life-size. Keep the shoulder that carries
        // them within a hand's breadth of the authored height.
        assert(p.stature>.94f&&p.stature<1.12f);
        for(int b=0;b<Physique::Bones;++b){
            const auto g=p.girth(b);
            assert(g.depth>.66f&&g.depth<1.42f&&g.width>.66f&&g.width<1.42f);
        }
        const auto head=p.girth(4),hand=p.girth(8),foot=p.girth(11);
        assert(head.width==1&&hand.width==1&&foot.width==1);
        assert(fabsf(p.stoop)<.12f&&p.sway>=0&&p.sway<.07f);
    }
    // The schools read as different men.
    const auto big=Physique::of(School::Murmillo,true,0),net=Physique::of(School::Retiarius,false,0),
        wide=Physique::of(School::Secutor,false,0),tall=Physique::of(School::Hoplomachus,false,0);
    assert(big.arm>net.arm*1.3f&&big.chest>net.chest*1.12f);
    assert(tall.stature>wide.stature+.1f&&wide.belly>tall.belly*1.4f);
    std::puts("Seven builds, bosses and the untouched player figure");
}
