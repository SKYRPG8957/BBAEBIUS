#include "../Source/BBAEBIUS/Terraces.h"
#include <cassert>
#include <cstdio>

struct Replay {
    Sand::Game Duel;
    Sand::Spectacle Spectators;
    int CheckFrame=0;
    bool Title=true;
    float Intro=0,Entrance=0,FrameStep=0;
    struct {bool Fresh=false;} Director;
#define BBAEBIUS_STAND_CHECK_NATIVE
#include "../Source/BBAEBIUS/StandCheck.inl"
#undef BBAEBIUS_STAND_CHECK_NATIVE

    // Exercise real order/exit methods on copies, never in the filmed scene.
    void checkout()const{
        using A=Sand::Armorer;
        const unsigned receipt=Duel.boutId;
        auto g=Duel;
        const int gold=g.purse.gold;
        assert(gold==100&&g.purse.paidBout==receipt&&g.purse.boughtBout!=receipt);
        g.purse.settle(receipt,g.level,false);
        assert(g.purse.gold==gold);
        assert(g.purse.order(receipt,A::Sword,1,g.upgrades));
        const int after=g.purse.gold;
        assert(after==gold-g.purse.price(A::Sword));
        assert(!g.purse.order(receipt,A::Sword,1,g.upgrades));
        assert(!g.purse.order(receipt,A::Pass,0,g.upgrades));
        assert(g.purse.gold==after&&g.purse.tier(A::Sword)==1&&g.upgrades[0]==1);
        assert(g.leaveArmory()&&!g.leaveArmory());
        assert(g.purse.gold==after&&g.level==Duel.level+1);
        auto pass=Duel;
        assert(pass.leaveArmory()&&!pass.leaveArmory());
        assert(pass.purse.gold==gold&&pass.purse.boughtBout==receipt&&pass.upgrades[0]==0);
    }
    void run(bool film){
        using namespace Sand;
        V poles[172]{};Mesh arena;battlefield(arena,poles);Duel.posts=poles;
        StandEncore=true;StandFilm=film;
        int frames=0,air=0,visible=0,rings=0;
        float remaining=0,maxStep=0;
        FStandShot last{};
        unsigned cursor=0,bout=0;
        for(int n=1;n<=StandEnd();++n){
            const int keys=StandKeys();
            if(n>2415)assert(!keys);
            Duel.tick(1.f/60,keys);
            Spectators.step(Duel,1.f/60,Title,true);
            if(bout!=Duel.boutId)remaining=0;
            remaining=fmaxf(0,remaining-1.f/60);
            Spectacle::Event e;
            while(Spectators.next(cursor,e))if(e.kind==Spectacle::Reaction::King){
                remaining=3;bout=e.bout;
            }
            StandObserve(remaining>0,Spectators.activeStones);
            if(film&&StandWindow(n)){
                StandSamples+=800;
                ++frames;
            }
            if(n<2399)continue;
            const auto cut=StandLens(n);
            if(last.lens){
                maxStep=fmaxf(maxStep,(cut.eye-last.eye).len());
                assert((cut.aim-last.aim).len()<.036f&&fabsf(cut.lens-last.lens)<.4f);
            }
            last=cut;
            if(n<2448)continue;
            const V fw=(cut.aim-cut.eye).unit(),right=cross(Up,fw).unit(),up=cross(fw,right);
            auto screen=[&](V p){
                const V d=p-cut.eye;
                const float scale=800.f/(dot(d,fw)*tanf(Tau*cut.lens/720));
                return V{800+dot(d,right)*scale,450-dot(d,up)*scale,scale};
            };
            // Use the same 1600x900 frame and reserve the HUD strip.
            assert(screen(Duel.a.p).y<830&&screen(Duel.a.p+Up*1.86f).y>155);
            if(n!=2448&&n!=2556)continue;
            for(int i=0;i<Spectators.MaxFlowers;++i){
                const auto& f=Spectators.flowers.at(i);
                if(!f.active||f.age>Duel.wait+.002f)continue;
                const auto p=screen(f.p);
                if(p.x<40||p.x>1560||p.y<158||p.y>875||p.z<42)continue;
                if(n==2448&&!f.landed)++air;
                if(n==2556&&f.landed){
                    ++visible;
                    rings+=Spectators.stems[i].wreath;
                }
            }
        }
        assert(StandEnd()==2574&&!StandFaults);
        assert(StandPictures==(film?581:40)&&frames==(film?1162:0));
        assert(StandSamples==frames*800&&StandStats.Wins==1&&StandStats.WinFrame==2415);
        assert(maxStep<.14f&&air>=7&&visible>=7&&rings>=1);
        checkout();
        std::printf("Encore shots=%d samples=%d airborne=%d landed=%d wreaths=%d max camera step %.3fm gold=%d\n",
            StandPictures,StandSamples,air,visible,rings,maxStep,Duel.purse.gold);
    }
};

int main(){Replay{}.run(false);Replay{}.run(true);}
