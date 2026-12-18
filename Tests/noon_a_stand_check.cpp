#include "../Source/BBAEBIUS/Terraces.h"
#include <cassert>
#include <cstdio>

// Simulate the native fixture's exact inputs and clocks. Caption visibility,
// loaded component count and PCM lengths are doubles here; the UE fixture
// receives them from the actual HUD, mesh view and voice mixer.
struct Trial {
    Sand::Game Duel;
    Sand::Spectacle Spectators;
    int CheckFrame=0;
    bool Title=true;
    float Intro=0,Entrance=0,FrameStep=0;
    struct {bool Fresh=false;} Director;
#define BBAEBIUS_STAND_CHECK_NATIVE
#include "../Source/BBAEBIUS/StandCheck.inl"
#undef BBAEBIUS_STAND_CHECK_NATIVE
    float tight=1000,flight=1000,clearance=100,occlusion=100,oldSize=0;
    int air=0,rain=0,normal=0;
    void projection(int n){
        using namespace Sand;
        const auto cut=StandLens(n);
        if(!cut.lens)return;
        const V f=(cut.aim-cut.eye).unit(),right=cross(Up,f).unit(),up=cross(f,right);
        const float scale=800/tanf(Tau*cut.lens/720);
        auto pixels=[&](V p,float radius){
            const auto v=p-cut.eye;
            const float depth=dot(v,f);
            const float mul=scale/depth;
            if(depth<=0||fabsf(dot(v,right))*mul>780||fabsf(dot(v,up))*mul>440)return 0.f;
            return 2*radius*mul;
        };
        if(n==2448){
            // Default right shoulder, 1.70 m pivot, 16:9 and 80 degrees.
            // Correction() bypasses combat composition during Reward.
            const auto along=Duel.forward(),across=along.right();
            const auto ray=along*cosf(Duel.elevation)-Up*sinf(Duel.elevation);
            const auto eye=Duel.a.p+Up*1.70f-ray*2.48f+across*.84f;
            assert(eye.len()<Duel.radius()+.55f);
            const auto sky=cross(ray,across);
            for(int i=0;i<Spectators.MaxFlowers;i++){
                const auto& rose=Spectators.flowers.at(i);
                if(rose.active&&!rose.landed&&rose.age<Duel.wait+.002f){
                    ++air;
                    rain+=pixels(rose.p,FlowerFlight::Radius)>4;
                    const auto delta=rose.p-eye;
                    const float half=dot(delta,ray)*tanf(Tau*80/720);
                    normal+=fabsf(dot(delta,across))<half*.95f&&fabsf(dot(delta,sky))<half*.53f;
                }
            }
        }
        if(n<686||n>=790)return;
        const auto& s=Spectators.stones.visible(0);
        const auto& p=s.rock.p;
        assert(s.serial&&s.seat>=0);
        const float width=pixels(p,s.rock.radius);
        if(n<726){
            tight=fminf(width,tight);
            assert(pixels(RailAct::point(s.seat,{0,0,1.50f}),.10f)>50);
        }else flight=fminf(width,flight);
        if(n==721){
            const auto out=StandOut();
            const V oldEye=out*114-out.right()*8+Up*3.6f;
            const V oldLook=out*118+Up*3.14f;
            oldSize=1600*s.rock.radius/tanf(Tau*61/720)/dot(p-oldEye,(oldLook-oldEye).unit());
        }
        for(int k=0;k<80;++k){
            const auto q=mix(cut.eye,p,k/80.f);
            for(V origin:{Duel.a.p,Duel.b.p}){
                const auto delta=q-origin;
                const float d=(delta-Up*cap(delta.z,.07f,1.85f)).len();
                clearance=fminf(clearance,d);
            }
            if(q.z<4.30f)for(int j=0;j<172;++j){
                const auto& pole=Duel.posts[j];
                occlusion=fminf(occlusion,hypotf(q.x-pole.x,q.y-pole.y));
            }
        }
    }
    void run(bool film){
        Sand::V poles[172]{};
        Sand::Mesh arena;
        Sand::battlefield(arena,poles);
        Duel.posts=poles;
        StandFilm=film;
        unsigned cursor=0,visibleBout=0;
        float remaining=0;
        int frames=0;
        for(int step=1;step<=StandLast;++step){
            const int keys=StandKeys();
            assert(CheckFrame==step&&FrameStep==1.f/60);
            Duel.tick(1.f/60,keys);
            Spectators.step(Duel,1.f/60,Title,true);
            Sand::Spectacle::Event e;
            if(visibleBout!=Duel.boutId)remaining=0;
            remaining=std::fmax(remaining-1.f/60,0.f);
            while(Spectators.next(cursor,e)){
                if(e.kind==Sand::Spectacle::Reaction::King){
                    visibleBout=e.bout;remaining=3;
                }
            }
            StandObserve(remaining>0,Spectators.activeStones);
            projection(step);
            if(film&&StandWindow(CheckFrame)){
                StandSamples+=800;
                ++frames;
            }
        }
        std::printf("Stand fixture %s: checks=%d shots=%d samples=%d parry=%u hits=%d counter=%d streak=%d win=%d failures=%d\n",
            film?"film":"stills",CheckFrame,StandPictures,StandSamples,Duel.roundParries,Duel.hits,
            StandStats.Counters,StandStats.Streaks,StandStats.Wins,StandFaults);
        std::printf("Pixels hand %.1f flight %.1f old %.1f, sight clear fighters %.2fm poles %.2fm, victory %d/%d normal %d\n",
            tight,flight,oldSize,clearance,occlusion,rain,air,normal);
        assert(tight>75&&flight>48&&tight>oldSize*3);
        assert(clearance>.8f&&occlusion>.3f&&rain>=6&&normal>=4);
        assert(!StandFaults&&StandPictures==(film?525:32));
        assert(StandSamples==(film?840000:0)&&frames==(film?1050:0));
        assert(StandStats.PeakFlowers>0&&StandStats.Turned&&StandStats.Settled);
    }
};

int main(){
    Trial stills,film;
    stills.run(false);
    film.run(true);
}
