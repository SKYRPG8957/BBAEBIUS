#include "../Source/BBAEBIUS/RivalRhythm.h"
#include <cassert>
#include <cstdio>
using namespace Sand;
using Gate=ArenaStory::Entry;
using Point=ActionTravel::Point;
static void checkFaces(){
    const float front=Gate::Exit;
    Game g;g.field=g.playerView=g.requestEntry=true;g.series=Series::Classic;g.round();
    g.entry.entered=true;g.entry.lift=4.54f;
    auto hit=[&](Point a,Point b){return g.sweepStep(a,b);};
    for(float s:{-1.f,1.f}){
        const auto fromLane=hit({front-3,0,0},{front-3,s*6,1});
        assert(fabsf(fromLane.fraction-1.99f/6)<.0001f&&fromLane.normal.y==-s);
        const auto fromOutside=hit({front-2,s*6,1},{front-2,0,0});
        assert(fabsf(fromOutside.fraction-1.67f/6)<.0001f&&fromOutside.normal.y==s);
        const auto diagonal=hit({front+1,s*6,0},{front-1,0,1});
        assert(fabsf(diagonal.fraction-.5f)<.0001f&&diagonal.normal.x==1);
        const auto corner=hit({front+1,0,1},{front-1,s*3,0});
        assert(corner.fraction>.65f&&corner.fraction<.67f&&corner.normal.y==-s);
        assert(hit({front-1,s*1.99f,0},{front+1,s*1.99f,0}).fraction==1);
        assert(hit({front-1,s*1.99f,0},{front-1,0,0}).fraction==1);
        assert(hit({front+1,0,1},{front+1,s*6,0}).fraction==1);
    }
    const auto rear=hit({Gate::Back+.96f,0,1},{Gate::Back-.04f,0,0});
    assert(fabsf(rear.fraction-.5f)<.0001f&&rear.normal.x==1);
    g.entry.enabled=false;
    assert(hit({front-1,0,0},{front-1,5,1}).fraction==1);
}
int main(){
 setbuf(stdout,nullptr);checkFaces();
 for(bool first:{false,true})for(int hz:{15,30,60,120})for(int key:{Left,Right})for(int mode:{Jump,Creep}){
    Game g;g.field=g.playerView=g.requestEntry=true;g.series=Series::Classic;
    g.climate.forced=Climate::Clear;
    g.round();g.firstView=first;g.b.root=g.think=95;
    for(int k=0;k<180;++k)g.tick(1.f/60,Forward);
    for(int k=0;k<185;++k)g.tick(1.f/60,Back);
    for(int k=0;k<40;++k)g.tick(1.f/60,0);
    for(int k=0;k<(mode==Jump?24:32);++k)g.tick(1.f/60,key);
    float x=g.a.p.x,y=g.a.p.y,maxY=0;bool used=false;
    for(int k=0;k<hz;++k){
        g.tick(1.f/hz,key|mode);
        used|=mode==Jump?g.a.posture.airborne():g.a.sliding()||g.a.posture.phase==ActionTravel::Phase::Recover;
        maxY=fmaxf(maxY,fabsf(g.a.p.y));
    }
    assert(used&&maxY<=1.9902f&&maxY>1.95f&&!g.a.posture.airborne());
    printf("%d Hz %d %d (%.3f,%.3f) used %d furthest %.3f\n",hz,key,mode==Jump,x,y,used,maxY);
 }
}
