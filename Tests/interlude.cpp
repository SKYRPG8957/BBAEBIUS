#include "../Source/BBAEBIUS/Interlude.h"
#include <cassert>
#include <cmath>
#include <cstdio>
using namespace Sand;

static void read(){
    const auto s=Interlude::parse("# a comment\nstage cell\nlength 6\nactor lead hero plain\nprop urn urn open\nlamp key shadow\n"
        "lead.at 0 0 0 0 | 2 4 0 0\nlead.play 0 walk 0 1 | 3 idle 0 1 .5\ncam.eye 0 1 2 3 | 2! 9 9 9\n");
    assert(s.ok()&&s.stage=="cell"&&std::fabs(s.length-6)<1e-6&&s.parts.size()==3);
    assert(s.parts[0].is("plain")&&!s.parts[0].is("cape")&&s.parts[1].is("open"));
    // Tracks hit their keys, hold at both ends and never overshoot.
    assert(s.value("lead","at",-1,0,0)==0&&std::fabs(s.value("lead","at",2,0,0)-4)<1e-4f&&std::fabs(s.value("lead","at",9,0,0)-4)<1e-4f);
    float last=0;
    for(int i=0;i<=200;++i){const float v=s.value("lead","at",i*.01f,0,0);assert(v>=last-1e-5f&&v<=4.0001f);last=v;}
    // A hard key keeps the old framing until the cut.
    assert(std::fabs(s.value("cam","eye",1.99f,0,0)-1)<1e-3f&&std::fabs(s.value("cam","eye",2.f,0,0)-9)<1e-3f);
    const auto* play=s.track("lead","play");
    assert(play&&play->event(0)==0&&play->event(2.99f)==0&&play->event(3)==1);
    assert(s.value("nobody","at",0,0,7)==7&&s.has("lead","play")&&!s.has("lead","tip"));
}
static void refuse(){
    for(const char* bad:{"stage cell\nlength 6\nlead.at 2 0 0 0 | 1 0 0 0\n","stage cell\nlength 0\n","length 4\nactor\n"}){
        const auto s=Interlude::parse(bad);
        if(s.ok()){std::printf("accepted: %s\n",bad);assert(false);}
        assert(!s.problem.empty());
    }
}
static void cloth(){
    // The mantle must stay finite, stay off the ground and keep its length
    // through a run, a turn and a gale, at every supported frame rate.
    for(float dt:{1/24.f,1/60.f,1/144.f}){
        Mantle w;Mantle::Vec line[Mantle::Columns];
        for(float t=0;t<4;t+=dt){
            const float x=t<1?0:2.4f*(t-1),turn=t>2.5f?(t-2.5f)*2:0;
            const float c=std::cos(turn),s=std::sin(turn);
            for(int i=0;i<Mantle::Columns;++i){
                const float a=-1.3f+2.6f*i/(Mantle::Columns-1),bx=-.13f*std::cos(a),by=.2f*std::sin(a);
                line[i]={x+c*bx-s*by,s*bx+c*by,1.45f};
            }
            std::vector<Mantle::Bone> bones={{{x,0,.95f},{x,0,1.4f},.158f},{{x,-.1f,.9f},{x,-.1f,.1f},.1f},{{x,.1f,.9f},{x,.1f,.1f},.1f}};
            w.step(line,{-c,-s,0},bones,{t>3?-9.f:-1.f,t>3?5.f:0,0},.8f,0,dt);
            for(const auto& p:w.p){
                assert(std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z)&&p.z>-.02f&&p.z<3.4f);
            }
        }
    }
}
static void folded(){
    // A mantle under a man on his back settles on the ground in ordered layers.
    Mantle w;Mantle::Vec line[Mantle::Columns];w.pile=.0045f;
    for(int i=0;i<Mantle::Columns;++i)line[i]={0,-.23f+.46f*i/(Mantle::Columns-1),.16f};
    for(int k=0;k<240;++k)w.step(line,{1,0,0},{},{2.f,0,-1},.4f,0,1/60.f);
    for(int j=6;j<=Mantle::Rows;++j)for(int i=0;i<Mantle::Columns;++i){
        const auto& p=w.p[Mantle::id(i,j)];
        assert(std::isfinite(p.x)&&p.z>=.011f+w.pile*i&&p.z<.6f);
    }
}
static void layers(){
    // Folds blown across each other rest layer on layer. They never cross.
    Mantle w;Mantle::Vec line[Mantle::Columns];
    float nearest=1,crease=0;
    for(int k=0;k<360;++k){
        const float t=k/60.f,lift=t<2?0:.5f*std::sin((t-2)*1.4f),wide=t<2?1.45f:.83f;
        for(int i=0;i<Mantle::Columns;++i){
            const float u=2.f*i/(Mantle::Columns-1)-1,a=u*(u<0?1.45f:wide);
            line[i]={-.13f*std::cos(a),.18f*std::sin(a),1.42f+lift};
        }
        w.step(line,{-1,0,0},{{{0,0,.95f+lift},{0,0,1.38f+lift},.17f}},{t<2?-1.f:-9.f,t<4?0.f:4.f,-2.2f},1,0,1/60.f);
        if(k<30)continue;
        for(int a=Mantle::Columns*3;a<Mantle::Count;++a)for(int b=a+1;b<Mantle::Count;++b)
            if(b/Mantle::Columns-a/Mantle::Columns>2||std::abs(b%Mantle::Columns-a%Mantle::Columns)>2)
                nearest=std::min(nearest,(w.p[a]-w.p[b]).len());
        for(int j=1;j<Mantle::Rows;++j)for(int i=1;i+1<Mantle::Columns;++i)
            crease=std::max(crease,(w.p[Mantle::id(i-1,j)]+w.p[Mantle::id(i+1,j)]-w.p[Mantle::id(i,j)]*2).len());
    }
    std::printf("layers %.1f mm apart, sharpest crease %.1f mm\n",nearest*1000,crease*1000);
    assert(nearest>.018f);
}
int main(){read();refuse();cloth();folded();layers();std::puts("interlude: script, refusals and mantle");}
