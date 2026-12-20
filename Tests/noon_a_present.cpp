#include "../Source/BBAEBIUS/Duel.h"
#include "../Source/BBAEBIUS/BossEntrance.h"
#include <cassert>
#include <cstdio>
#include <string_view>
using namespace Sand;
int main(){
    using Title=std::wstring_view;
    const auto classic=BossEntrance::titleFor(StoryCard[0].school);
    const auto full=BossEntrance::titleFor(storyFixture(1).school);
    assert(Title(classic.name)==L"무르밀로"&&Title(classic.inscription)==L"M V R M I L L O");
    assert(Title(full.name)==L"세쿠토르"&&Title(full.inscription)==L"S E C V T O R");
    for(auto kind:{School::Murmillo,School::Thraex,School::Hoplomachus,School::Retiarius,School::Secutor,School::Slinger}){
        const auto label=BossEntrance::titleFor(kind);
        assert(Title(label.name)==BossEntrance::school(kind));
        assert(Title(label.inscription)!=BossEntrance::titleFor(School::Open).inscription);
    }
    for(auto series:{Series::Story,Series::Classic,Series::Infinite}){
        Game g;g.field=g.playerView=g.extendedStory=true;g.series=series;g.restart();
        BossEntrance b;
        for(int match=1;match<=(series==Series::Classic?5:18);++match){
            g.level=match;g.round();
            const V home=g.b.p;
            assert(b.present(g)&&!b.present(g)&&b.title()[0]);
            if(series==Series::Story)assert((b.challenger==nullptr)==storyBoss(match));
            int calls=0,feet=0,count=0;
            b.advance(1,true,true);assert(b.active()&&b.time==0);
            while(b.active()){
                b.advance(1.f/60,false);feet+=b.footfalls;
                if(b.call){++calls;b.speech(3.81f);}
                if(b.active()){
                    auto view=b.frame(g);
                    assert((view.eye-view.aim).len()>1&&view.lens>15);
                    if(b.company)assert((view.rival.p-home).len()==0);
                }
                assert(++count<420);
            }
            assert(calls==1&&!b.present(g)&&!g.roundTime);
            assert(b.time>b.plan().announce+3.8f&&feet==(b.company?0:b.plan().steps));
            assert((g.b.p-home).len()==0);
            g.round();assert(b.present(g));b.advance(.1f,true);assert(!b.active()&&!b.present(g));
            g.round();g.roundTime=.05f;assert(!b.present(g));
        }
    }
    puts("41 cards: one presentation, skip, hold for speech, keep formations still");
}
