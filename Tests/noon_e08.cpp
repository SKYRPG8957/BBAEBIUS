#include "../Source/BBAEBIUS/StoryEpilogue.h"
#include <cassert>
#include <cstdio>
#include <cwchar>
#include <vector>

using namespace Sand;
using Film=StoryEpilogue;
static Game result(bool won){
    Game g;g.selectSeries(Series::Story);g.level=won?18:4;
    g.phase=won?Champion:Defeat;g.wait=1;
    if(won)g.purse.settle(g.boutId,g.level,false);
    else g.a.hp=0;
    return g;
}
static void check(const Mesh& m){
    assert(m.size>0&&m.size%3==0);
    for(int i=0;i<m.size;i+=3){
        auto* a=m.data+i;
        for(int k=0;k<3;k++)assert(std::isfinite(a[k].p.len())&&fabsf(a[k].n.len()-1)<.005f);
        assert(cross(a[1].p-a[0].p,a[2].p-a[0].p).len()>1e-10f);
    }
}
int main(){
    for(bool won:{false,true})for(int hz:{10,30,60,120})for(int skip:{0,1,2}){
        auto g=result(won);int gold=g.purse.gold;
        Film f;assert(f.begin(g,true)&&!f.begin(g,false));
        f.advance(g,.1f,true,true);assert(f.time==0);
        int voices=0,seen=0;bool caption=false;
        for(int i=0;i<25*hz&&f.active();i++){
            f.advance(g,1.f/hz,i==0||(skip==1&&i>=2)||(skip==2&&i>=hz*5),false);
            if(!f.active())break;
            seen|=1<<int(f.shot());voices+=f.voiceStart;
            auto c=f.camera(g);
            assert((c.eye-c.aim).len()>.34f&&c.lens>30&&c.lens<90);
            if(auto line=f.subtitle()){
                caption=true;
                assert(!std::wcscmp(line,won?L"배비우스야… 제발 나 좀 구해다오.":L"배비우스야, 여기서 쓰러지면 안 된단다. 더 높은 곳을 바라보렴."));
            }
        }
        assert(!f.active()&&!f.begin(g,false)&&g.purse.gold==gold);
        if(!skip)assert(voices==1&&caption&&seen==(won?126:1));
        assert(voices<=1);
        if(won){
            if(skip)assert(!f.continueRun(g,true));
            f.continueRun(g,false);
            assert(f.continueRun(g,true)&&!f.continueRun(g,true));
            assert(g.series==Series::Infinite&&g.phase==Reward&&g.purse.gold==gold);
            assert(g.leaveArmory()&&g.level==19&&!g.leaveArmory());
        }else assert(!f.continueRun(g,true)&&g.phase==Defeat);
    }
    Game g=result(true);Film f;g.level=10;assert(!f.begin(g,false));
    g.level=18;assert(f.begin(g,false));
    Mesh set,actors;f.buildSet(set);check(set);
    int vertices=0;
    for(int i=0;i<210;i++){
        f.time=i*.1;f.draw(actors);check(actors);
        if(!i)vertices=actors.size;
        assert(actors.size==vertices);
    }
    int16_t pcm[1024];
    std::vector<int16_t> take(48000,9000);
    Film::Voice v{take.data(),int(take.size())};
    auto peak=[&](double t,bool mute=false,bool pause=false){
        f.render(pcm,512,int(t*48000),v,mute,pause);
        int p=0;for(auto a:pcm)if(abs(int(a))>p)p=abs(int(a));
        return p;
    };
    assert(peak(2)>0&&peak(12.6)==0&&peak(13.6)>0&&peak(17.6)>0&&peak(19)>0);
    assert(peak(13.6,true)==0&&peak(13.6,false,true)==0);
    f.advance(g,.01f,true,false);assert(peak(2)==0);
    printf("24 playback paths, one-shot voice, skip/mute/silence, endless 19, %d static + %d moving vertices OK\n",set.size,vertices);
}
