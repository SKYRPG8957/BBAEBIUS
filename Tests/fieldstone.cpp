#include "../Source/BBAEBIUS/Fieldstone.h"
#include <cassert>
#include <cstdio>

using namespace Sand;
using namespace Sand::Gravel;

static Rock run(int hz,Surface material={},float radius=.052f,bool hoof=false){
    Field field;
    field.add({0,0,radius},radius);
    auto& r=field.stones[0];
    assert(r.strike({-.133f,0,.045f},{.021f,0,.045f},.033f,2,hoof));
    assert(!r.strike({-.133f,0,.045f},{.021f,0,.045f},.033f,2,hoof));
    assert(r.v.x>.1f&&r.spin.y>0&&r.kicks==1);
    for(int i=0;i<16*hz;++i)field.advance(1.f/hz,material);
    assert(!r.awake&&r.angle>2&&r.p.x>0&&fabsf(r.p.z-radius)<.0001f);
    assert(r.v.len()==0&&r.spin.len()==0);
    return r;
}
static void shapedSupport(){
    Footing::Terrain arena;
    arena.shapeSand();
    for(float x:{-30.f,30.f}){
        const float bed=arena.sand(x,0);
        assert(fabsf(bed)>.1f);
        const float radius=.05f;
        Field field;
        const V centre={x*.01f,0,bed*.01f+radius};
        field.add(centre,radius);
        auto patch=arena.nearby(x,0);
        field.support(patch,{centre.x,0,0});
        assert(patch.count==1);
        // A rolling stone's centre is already in world space, with sand
        // elevation included. Its upper pole must meet the rendered top.
        assert(fabsf(patch.height(x,0)-100*(centre.z+radius))<.0001f);
        assert(fabsf(patch.height(x,7)-arena.sand(x,7))<.0001f);
    }
}
int main(){
    shapedSupport();
    Surface wet,ice;
    wet.water=1;ice.ice=1;
    auto dry=run(60),mud=run(60,wet),snow=run(60,ice),heavy=run(60,{},.084f),hoof=run(60,{},.052f,true);
    printf("travel dry %.3f wet %.3f ice %.3f heavy %.3f hoof %.3f turn %.2f rad\n",
        dry.p.x,mud.p.x,snow.p.x,heavy.p.x,hoof.p.x,dry.angle);
    assert(mud.p.x<dry.p.x&&dry.p.x<snow.p.x&&heavy.p.x<dry.p.x&&hoof.p.x>dry.p.x);
    for(int hz:{24,30,75,120,144,240}){
        Rock shot=run(hz);
        assert(fabsf(dry.p.x-shot.p.x)<.001f&&fabsf(dry.angle-shot.angle)<.001f);
    }
    Rock r;r.p.z=r.radius;
    assert(!r.strike({-.1f,0,.27f},{.1f,0,.24f},.02f,0));
    assert(!r.strike({-.1f,0,.05f},{-.2f,0,.05f},.02f,0));
    assert(!r.strike({-.1f,0,.05f},{-.099f,0,.05f},.02f,0));
    assert(!r.strike({-3,0,.05f},{3,0,.05f},.02f,0));
    assert(!r.strike({-.1f,0,.05f},{.1f,0,.05f},0,0));
    assert(r.strike({-.17f,.064f,.05f},{.18f,.064f,.05f},.02f,1));
    assert(r.v.y<-.1f&&fabsf(r.spin.z)>.01f);
    r.lock=0;
    r.separate({.07f,0,.05f},{-.05f,0,.05f},1);
    assert(r.samePlant);
    r.separate({.45f,0,.05f},{.23f,0,.05f},1);
    assert(!r.samePlant);
    Field f;Surface ground;
    f.add({0,0,.05f},.05f);f.add({.35f,0,.06f},.06f);
    Footing::Patch near;
    f.support(near,{});
    assert(near.height(0,0)>9&&near.height(35,0)>11);
    assert(f.stones[0].strike({-.13f,0,.04f},{.02f,0,.04f},.03f,7));
    for(int i=0;i<360;++i)f.advance(1.f/60,ground);
    assert(f.stones[1].collisions&&f.stones[1].p.x>.48f&&!f.stones[1].awake);
    assert(f.stones[0].p.x+.109f<f.stones[1].p.x);
    near={};f.support(near,{});
    assert(!near.height(0,0));
    V post={.6f,0,1};ground.posts=&post;ground.count=1;
    Field flag;flag.add({0,0,.06f},.06f);
    auto& hit=flag.stones.front();hit.wake();hit.v.x=3;
    for(int i=0;i<360;++i){
        flag.advance(1.f/60,ground);
        assert(hit.p.x<.48f);
    }
    assert(hit.impact>.6f&&!hit.awake);
    Field edge;Surface deck;deck.bridge=true;
    edge.add({DeckX+.24f,0,DeckZ+.05f},.05f);
    auto& falling=edge.stones.front();falling.wake();falling.v.x=2.1f;
    for(int i=0;i<360;++i)edge.advance(1.f/60,deck);
    assert(falling.impact>6&&falling.grounded&&falling.p.x>DeckX+.38f&&!falling.awake);
    assert(fabsf(falling.p.z-.05f)<.0001f);
    Footing::Terrain fixed;fixed.add({0,0,1,0,9,8,3});
    Surface slope;slope.fixed=&fixed;
    Field bank;bank.add({.068f,0,.091f},.06f);
    bank.stones[0].wake();
    for(int i=0;i<200;++i)bank.advance(1.f/60,slope);
    assert(bank.stones[0].p.x>.068f&&!bank.stones[0].awake);
    puts("fieldstone ok");
}
