#include "../Source/BBAEBIUS/StoryEpilogue.h"
#include "../Source/BBAEBIUS/BodyReaction.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>

using namespace Sand;
using Film=StoryEpilogue;
static void fit(Film::Camera c,V p,float aspect,bool lowerBand){
    const V f=(c.aim-c.eye).unit(),side=f.right().unit(),up=cross(f,side);
    V r=p-c.eye;
    const float w=dot(f,r)*tanf(c.lens*Tau/720)*aspect*9/16;
    assert(w>0&&fabsf(dot(r,side))<w);
    const float y=dot(r,up)*aspect/w;
    assert(y<1&&y>(lowerBand?-.67f:-1.f));
}
static Game fallen(Condition cause,V axis){
    Game g;
    g.extendedStory=true;
    g.selectSeries(Series::Story);
    g.a.finish(cause);g.phase=Defeat;g.wait=0;
    g.a.face={1,0,0};g.a.push=axis;
    g.a.p={-3,9,.1f};g.a.trauma.kick=1.2f;
    return g;
}
int main(){
    int casts=0,frames=0;
    for(int hz:{30,60,120})for(int turn=0;turn<16;++turn)
    for(auto cause:{Condition::Immediate,Condition::Delayed,Condition::Incapacitated})
    for(int loss=0;loss<8;++loss){
        const V direction=dir(Tau*turn/16);
        Game g=fallen(cause,direction);
        auto& f=g.a;
        f.severed=loss&1;f.legLost=loss==2||loss==3||loss==4;
        f.bothLegsLost=loss==4;f.ankle=loss==5||loss==6;
        f.rightFoot=loss==5;f.headLost=loss==7;f.lastSide=turn%2;
        if(f.severed)g.debris[3].drop(f,3,direction);
        const auto before=g.debris[3];const int money=g.purse.gold;
        Film::LastMotion cue;
        int calls[4]={},fires=0;
        V velocity[4];
        auto apply=[&](const char* bone,V v){
            const char* names[]={"lowerarm_l","lowerarm_r","calf_l","calf_r"};
            int i=0;while(i<4&&std::strcmp(names[i],bone))++i;
            assert(i<4&&v.len()<=.95f&&v.z<0);
            velocity[i]=v;assert(!calls[i]++);
        };
        assert(!cue.release(g,false,false,apply)&&!cue.release(g,true,true,apply));
        for(int step=0;step<2*hz;++step){
            g.wait=float(step)/hz;
            fires+=cue.release(g,true,false,apply);
        }
        assert(g.purse.gold==money&&g.a.hp==0&&before.active==g.debris[3].active);
        assert((before.p-g.debris[3].p).len()==0&&(before.v-g.debris[3].v).len()==0);
        const bool dead=cause!=Condition::Incapacitated;
        BoutResult result;result.reset(g.boutId);
        assert(result.take(g).grandmother==dead&&!result.take(g).started());
        assert(fires==int(dead));casts+=fires;
        assert(calls[0]==int(dead&&!f.severed)&&calls[1]==int(dead));
        assert(calls[2]==int(dead&&!f.legLost&&!(f.ankle&&!f.rightFoot)));
        assert(calls[3]==int(dead&&!f.bothLegsLost&&!(f.ankle&&f.rightFoot)));
        if(!dead)continue;
        if(calls[0])assert((velocity[1]-velocity[0]).len()>.045f);
        if(calls[2]&&calls[3])assert((velocity[3]-velocity[2]).len()>.045f);
        ++g.boutId;
        assert(!cue.release(g,true,false,apply)); // late entry, never replay a fall
    }
    for(int angle=0;angle<32;++angle){
        const V line=dir(Tau*angle/32);
        auto g=fallen(Condition::Immediate,line);
        g.wait=.87f;
        Film f;assert(f.begin(g,false));
        int captions=0;
        const V focus=g.a.p+line*1.05f+Up*.26f;
        for(int i=0;i<470;++i){
            f.time=i/60.;
            const auto c=f.camera(g);
            assert(dot((c.eye-c.aim).unit(),line.right())>.53f);
            assert((c.eye-c.aim).z>.75f);
            const V along=dir(Tau*float(angle*3+i/15)/32);
            const V points[]={focus+along*.61f+Up*.31f,focus-along*1.40f-Up*.16f,
                focus-along*1.28f+along.right()*.47f-Up*.17f,
                focus+along.right()*1.20f,focus-along.right()*1.74f-Up*.15f,focus+Up*40};
            const auto tracked=f.follow(g,focus,points,6);
            fit(tracked,focus,16.f/9,true);
            assert((tracked.aim-focus).len()<1.1f);
            assert((tracked.eye-focus).len()<6.2f);
            for(float aspect:{16.f/9,21.f/9})for(int j=0;j<5;j++)fit(tracked,points[j],aspect,true);
            captions+=f.subtitle()!=nullptr;++frames;
        }
        assert(captions==393);
        assert((f.follow(g,focus+Up*88,{},0).eye-f.camera(g).eye).len()==0);
    }
    auto g=fallen(Condition::Immediate,{});
    assert(Film::impact(g.a).x<-.99f);
    g.a.trauma.arrival={0,-2,0};assert(Film::impact(g.a).y<-.99f);
    g.a.trauma.impulse={0,1,0};assert(Film::impact(g.a).y>.99f);
    g.a.push={1,0,1};assert(Film::impact(g.a).x>.99f);
    Film f;f.won=f.live=true;
    for(int i=0;i<579;++i){
        f.time=i/60.;
        const auto c=f.camera(g);
        if(f.shot()==Film::Summit){
            fit(c,Film::Top+Up*1.91f,16.f/9,false);
            fit(c,Film::Top+V{.69f,-.11f,1.34f},16.f/9,false);
        }
        if(f.shot()==Film::Pot)for(int j=0;j<16;++j)
            fit(c,Film::Bowl+dir(Tau*j/16)*.285f,16.f/9,false);
    }
    std::int16_t pcm[1920];
    for(bool win:{true,false}){
        f.won=win;int count=0;
        const int start=win?631200:28800,end=win?818880:343200;
        for(int i=start;i<end;i+=960){
            const int n=end-i<960?end-i:960;
            f.render(pcm,n,i,{},false,false);
            for(int k=0;k<2*n;k++)assert(pcm[k]==0);
            count+=n;
        }
        assert(count==(win?187680:314400));
        std::vector<std::int16_t> tone(count,27000);
        f.render(pcm,2,end-1,{tone.data(),count},false,false);
        assert(pcm[0]>0&&pcm[1]>0&&!pcm[2]&&!pcm[3]);
    }
    std::printf("Fall: %d one-shot releases, %d tracked views, subtitle reserve, prop and voice gaps OK\n",casts,frames);
}
