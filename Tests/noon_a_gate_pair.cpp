#include "../Source/BBAEBIUS/Terraces.h"
#include "../Source/BBAEBIUS/DirectionLive.h"
#include "../Source/BBAEBIUS/RivalRhythm.h"
#include <cassert>
#include <cstdio>
using namespace Sand;
using Door=ArenaStory::Entry;
constexpr float inside=Door::Clearance-.40f, outside=Door::Width+.98f;

static void run(V* posts,int mode,int side,int hz,bool clear){
    Game g;
    g.field=g.playerView=g.requestEntry=true;
    g.series=Series::Classic;
    if(clear)g.climate.forced=Climate::Clear;
    g.climate.random.seed=1926;g.restart();g.posts=posts;
    DirectionLive blade;
    RivalRhythm brain;
    int invalid=0,frame=0;float peak=0;bool started=false;
    auto input=[&](int frames,int keys){
        for(int i=0;i<frames;i++){
            int key=keys;
            const float dt=1.f/(frame<665?60:hz);
            blade.input(g,key,dt,0,0,true);
            g.tick(dt,key);
            brain.step(g,dt);
            frame++;
            for(const Fighter* f:{&g.a,&g.b}){
                if(f->p.x>=Door::Exit)continue;
                const auto y=fabsf(f->p.y);
                invalid+=int(y>inside+.00002f&&y<outside-.00002f);
                if(frame>580&&f==&g.a)peak=fmaxf(peak,y);
            }
            started|=g.a.posture.airborne()||g.a.sliding()||g.a.posture.phase==ActionTravel::Phase::Recover;
            if(frame==665){assert(g.distance()>=1.03995f);}
            if(hz==60&&clear&&side==Right&&(frame==665||frame==711))
                std::printf("%d %d %d  frame %d  %.6f %.6f  %.6f %.6f  d=%.6f\n",hz,mode,side,frame,
                    g.a.p.x,g.a.p.y,g.b.p.x,g.b.p.y,g.distance());
        }
    };
    input(180,Forward);input(185,Back);input(40,0);input(40,side);
    input(135,0);input(85,Forward|side);input(1,Forward|side|mode);input(10*hz,0);
    if(hz==60&&clear&&side==Right)std::printf("invalid=%d entered=%d peak %.6f start=%d end %.6f %.6f\n",invalid,g.entry.entered,peak,started,g.a.p.x,g.a.p.y);
    assert(g.entry.entered&&invalid==0);
    assert(!g.a.posture.airborne());
    assert(peak<=inside+.0001f&&(!mode||started));
}
static void stuck(){
    // A restored position on either side must move to the nearest free face.
    for(float side:{-1.f,1.f}){
        V floor{Door::Exit-2,side*(inside+.0056f),.33f};
        V apron{Door::Exit-2,side*(outside-.006f),.52f};
        V nose{Door::Exit-.002f,side*3.2f};
        Game::recoverPassage(floor);Game::recoverPassage(apron);Game::recoverPassage(nose);
        assert(floor.y==side*inside&&floor.z==.33f);
        assert(apron.y==side*outside&&apron.z==.52f);
        assert(nose.x==Door::Exit&&nose.y==side*3.2f);
        // A valid position in front of the gate must remain free to cross.
        V open{Door::Exit+.01f,side*3.7f};
        Game::recoverPassage(open);assert(open.x==Door::Exit+.01f&&open.y==side*3.7f);
    }
}
int main(){
    stuck();
    setbuf(stdout,nullptr);
    V posts[Game::PoleCount]{};Mesh arena;battlefield(arena,posts);
    for(int hz:{60,30,120,15})for(bool clear:{false,true})
        for(int k:{Right,Left})for(int mode:{int(Jump),int(Creep),0})run(posts,mode,k,hz,clear);
}
