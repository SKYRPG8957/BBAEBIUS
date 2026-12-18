#include "../Source/BBAEBIUS/Duel.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

using namespace Sand;

int main(){
    for(auto school:{School::Murmillo,School::Secutor,School::Thraex,School::Hoplomachus,School::Retiarius}){
        Game g;
        g.series=Series::Story;g.level=6;g.round();
        Fighter& f=g.b;
        f.school=school;f.rank=3;g.equipGear(f,2);
        const int full=g.equipmentKey(f);
        const float before=g.meleeSpacing(f);
        f.gear.weaponBroken=true;
        assert(full!=g.equipmentKey(f));
        const int shortKey=g.equipmentKey(f);
        f.gear.shieldBroken=true;
        assert(shortKey!=g.equipmentKey(f));
        assert(g.meleeSpacing(f)<before-.19f&&g.meleeSpacing(f)>=1.19f);
        assert(g.pace(f,1.8f)>0);
        f.guard=0;
        float delay=0;
        for(int i=0;i<80;++i){
            g.choose(f,g.a,2.04f,delay,false);
            assert(!f.swing&&!f.block);
        }
        for(int i=0;i<100&&!f.swing;++i)g.choose(f,g.a,1.26f,delay,false);
        assert(f.swing>0&&f.move!=Bash&&f.reach()>1.26f);
        f.interrupt();f.rank=1;
        assert(g.pace(f,1.8f)>0);
        f.move=Net;f.throwing=Throw::CastNet;
        assert(g.meleeSpacing(f)<before-.19f);
        f.move=Bash;f.throwing=Throw::None;
        assert(g.meleeSpacing(f)<before-.19f);
    }
    Fighter classic;classic.gear.weaponBroken=true;
    assert(classic.classicPace(1.68f)>0);
    std::puts("Five schools close after break and avoid attacks beyond the retained edge.");
}
