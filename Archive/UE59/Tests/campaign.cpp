#include "../Source/BBAEBIUS/Duel.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
using namespace Sand;

// Same game used by the native executable. Exercise the full travel distances,
// changing weather, direction of attack and delays across seeds. No renderer.
int main(){
    for(int mode:{0,1})for(int hz:{30,60,120}){
        int wins=0,results[4]={},rides=0,falls=0,escapes=0;
        for(int seed=1;seed<=100;++seed){
            Game g;
            g.field=true;g.veteran=mode;
            g.rng.seed=seed;g.climate.random.seed=4000+seed;
            g.restart();
            for(int i=0;i<hz*240;++i){
                int keys=0;
                if(g.phase==Champion||g.phase==Defeat)break;
                if(g.phase==Reward){
                    if(g.wait>.98f)keys=One;
                }else{
                    if(!g.focused)keys|=Focus;
                    int focus=(seed%4==1?Leg:seed%4==2?Arm:Head);
                    if(g.b.severed&&focus==Arm)focus=Leg;
                    if(!g.a.prone()&&g.a.target!=focus&&!(g.prev&Aim))keys|=Aim;
                    if(g.distance()>1.7f)keys|=Forward;
                    if(g.b.swing>.38f&&g.b.swing<.54f&&g.distance()<2.5f)keys|=Guard;
                    else if(g.distance()<3.2f&&g.a.freeToAct()&&!g.a.cool&&g.b.swing<=.38f)
                        keys|=(seed%5==0?Heavy:Light);
                }
                const int oldLevel=g.level;
                const float last=g.a.hp;
                const bool up=g.a.trauma.falling()||g.b.trauma.falling();
                g.tick(1.f/hz,keys);
                if(g.level==4&&oldLevel==3)++rides;
                if(!up&&(g.a.trauma.falling()||g.b.trauma.falling()))++falls;
                if(g.a.crawling()&&g.a.swing>0)++escapes;
                for(const Fighter* f:{&g.a,&g.b}){
                    assert(f->p.len()<=Game::FieldRadius+.001f);
                    assert(f->hp>=0&&f->hp<=f->maxHp);
                    assert(!f->severed||!f->block);
                    assert(!f->prone()||!f->dodge);
                    if(f->hp==0)assert(!f->swing&&!f->block);
                    if(f->trauma.ending!=Condition::Active)assert(!f->hp);
                }
                if(g.level==oldLevel)assert(g.a.hp<=last);
            }
            if(g.phase!=Champion&&g.phase!=Defeat){
                fprintf(stderr,"timeout seed=%d hz=%d mode=%d round=%d dist=%.2f\n",seed,hz,mode,g.level,g.distance());
                return 1;
            }
            wins+=g.phase==Champion;
            auto& loser=g.phase==Champion?g.b:g.a;
            ++results[int(loser.trauma.ending)];
            g.restart();
            assert(g.phase==Fight&&!g.a.mounted&&!g.a.trauma.falling()&&!g.a.prone());
        }
        assert(results[0]==0);
        printf("field mode=%d hz=%d count=100 champions=%d mounted=%d falls=%d crawl_attack_frames=%d "
               "out=%d immediate=%d delayed=%d\n",mode,hz,wins,rides,falls,escapes,results[1],results[2],results[3]);
    }
}
