#include "../Source/BBAEBIUS/ArmoryVisit.h"
#include <cassert>
#include <cstdio>
#include <cwchar>
#include <initializer_list>

using namespace Sand;
using Visit=Shop::Visit;
using Guide=Visit::Guide;
static bool has(const wchar_t* text,const wchar_t* word){return text&&std::wcsstr(text,word);}
static unsigned mask=0,trips=0;
static float longest=0;
static void inspect(const Guide& h){
    int last=0,count=0;
    h.draw([&](const wchar_t* text,int y,int size,bool active){
        ++count;
        assert(text&&*text&&y>=670&&y<770&&y-last>30);
        assert(std::wcslen(text)*size<1080u&&size>=14);
        assert(active==(y==713));
        last=y;
    });
    assert(count==(h.target==Guide::Hidden?0:3));
    if(count)assert(has(h.saving,L"진행 저장")&&!has(h.saving,L"초기화"));
    if(h.movement){
        mask|=1u<<h.movement;
        assert(h.action&&has(h.action,L"W")==bool(h.movement&Forward));
        assert(has(h.action,L"A")==bool(h.movement&Left));
        assert(has(h.action,L"S")==bool(h.movement&Back));
        assert(has(h.action,L"D")==bool(h.movement&Right));
    }
}
static void follow(Visit& v,Game& g,int hz,bool bed){
    const int value=g.purse.gold;
    const unsigned receipt=g.purse.boughtBout;
    const V start=v.position;
    for(int n=0;n<=hz*6;++n){
        const auto h=v.guide(bed);
        inspect(h);
        assert(h.target==(bed?Guide::Rest:Guide::Exit));
        if(bed)assert(!has(h.action,L"출정")&&!has(h.task,L"경기장으로"));
        else assert(!has(h.task,L"침대")&&!has(h.action,L"눕기"));
        assert(g.purse.gold==value&&g.purse.boughtBout==receipt);
        if(!h.movement){
            assert(bed?v.atBed():v.atDoor());
            assert(has(h.action,L"E"));
            assert(!v.advance(g,1.f/hz,Shove));
            assert(v.stage==(bed?Visit::Recline:Visit::Depart));
            longest=fmaxf(longest,float(n)/hz);
            ++trips;return;
        }
        assert(!v.advance(g,1.f/hz,h.movement));
    }
    std::printf("blocked %.2f, %.2f -> %.2f, %.2f at yaw %.3f, %d Hz, bed %d\n",
        start.x,start.y,v.position.x,v.position.y,v.yaw,hz,int(bed));
    std::fflush(stdout);assert(false);
}
int main(){
    Visit v;v.lodging=true;
    assert(v.guide().target==Guide::Arrive&&has(v.guide().task,L"검투사"));
    inspect(v.guide());
    v.seen=true;v.position={-1.67f,0,0};
    assert(has(v.guide().task,L"말 걸기"));
    for(int i=Visit::Approach;i<=Visit::SitUp;i++){
        v.stage=Visit::Stage(i);
        assert(v.guide().target==Guide::Hidden);
        inspect(v.guide());
    }
    v.stage=Visit::Explore;v.sold=true;v.position={-2.60f,1.97f,0};
    assert(v.guide().target==Guide::Exit&&has(v.guide().action,L"경기장으로"));
    assert(v.guide(true).target==Guide::Rest);
    v.rested=true;
    assert(has(v.guide().action,L"출정"));
    Game g;g.extendedStory=true;g.selectSeries(Series::Story);g.restart();g.b.hp=0;
    for(int i=0;i<120;i++)g.tick(.01f,0);
    assert(g.phase==Reward&&g.purse.gold==100);
    for(int hz:{10,30,60,120})for(int angle=0;angle<32;++angle)
        for(int col=0;col<=8;++col)for(int row=0;row<=12;++row){
            V feet={-3.92f+col*2.565f/8,-1.52f+row*3.625f/12,0};
            if((feet.x< -3.16f&&feet.y>.12f)||(feet.x> -1.73f&&feet.y>1.67f))continue;
            for(int path:{0,1,2}){
                v.begin(g,0);v.enterRoom(g);v.seen=true;
                v.position=feet;v.yaw=angle*Tau/32-Tau*.5f;
                v.sold=path!=0;v.rested=path==2;
                follow(v,g,hz,path==1);
            }
        }
    assert(trips>30000&&longest<5.f);
    unsigned expected=0;
    for(int i:{int(Forward),Forward|Right,int(Right),Back|Right,int(Back),Back|Left,int(Left),Forward|Left})
        expected|=1u<<i;
    assert(mask==expected);
    std::printf("%u routes, eight headings, longest %.2f s, one action prompt, untouched wallet\n",trips,longest);
}
