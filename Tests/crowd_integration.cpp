#include <initializer_list>
#include "../Source/BBAEBIUS/Terraces.h"
#include "../Source/BBAEBIUS/ArenaAudio.h"
#include <cstdio>
#include <cstdlib>

using namespace Sand;
using W=CrowdWave;
#define REQUIRE(x) do { if(!(x)){ std::fprintf(stderr,"line %d: %s\n",__LINE__,#x); std::exit(1); } } while(false)

static void supportedSeats(){
    // Independent projection onto Forum.inl's 660 tangential stone blocks.
    constexpr double turn=6.283185307179586;
    for(int s=0;s<W::Sectors;++s)for(int row=0;row<12;++row){
        double previous=-1;
        for(int seat=0;seat<38;++seat)for(double jitter:{0.,.105,.21}){
            const double u=(seat+(row%2)*.43+jitter)/38.;
            const double a=gallerySeatAngle(s,u);
            REQUIRE(a>previous && a>=s*turn/W::Sectors && a<(s+1)*turn/W::Sectors);
            previous=a;
            for(double lateral:{-.25,0.,.25}){
                const double foot=a+lateral/(123.+.74*row);
                const int block=int(std::round(foot*660/turn));
                const int span=(block+2)/5;
                const int offset=block-span*5;
                REQUIRE((span%132)%5!=0 || std::abs(offset)>1);
                REQUIRE(std::abs(std::sin(foot-turn*block/660))<=.0048);
            }
        }
    }
    std::puts("D2 stone support, 22 sectors, 12 rows, both aisle edges and wrap OK");
}

static void quiet(const Spectacle& s){
    REQUIRE(s.cheer==0 && s.boo==0 && !s.activeFlowers);
    for(int i=0;i<W::Sectors;++i) for(int t=0;t<W::Tiers;++t){
        auto r=s.wave.at(i,t);
        REQUIRE(r.level==W::Response{}.level && r.arrival==W::Response{}.arrival);
    }
}

static void events(int hz){
    Game g;
    g.a.p={116,-1};
    g.b.p={116,1};
    g.roundTime=1;
    Spectacle s;
    const float dt=1.f/hz;
    g.sounds=Hit;
    s.step(g,dt,false);
    g.sounds=0;
    for(int n=1;n<hz/3;n++)s.step(g,dt,false);
    REQUIRE(s.wave.at(0,0).level[W::Cheer]>s.wave.at(21,0).level[W::Cheer]);
    REQUIRE(s.wave.at(21,0).level[W::Cheer]>0 && s.wave.at(11,0).level[W::Cheer]==0);
    REQUIRE(s.cheer>0 && !s.boo && !s.activeFlowers);
    g.sounds=Hit;g.a.flash=.2f;
    s.step(g,dt,false);
    g.sounds=0;
    for(int n=1;n<hz/3;n++)s.step(g,dt,false);
    REQUIRE(s.boo>0 && s.wave.at(21,0).level[W::Boo]>s.wave.at(0,0).level[W::Boo]);
    ArenaAudio mix,control;
    int16_t a[512],b[512];
    mix.atmosphere(s.boo,s.cheer,0,0,0);
    mix.render(a,512,0,false,Fight,false,false);
    control.render(b,512,0,false,Fight,false,false);
    int different=0;
    for(int i=0;i<512;i++)different+=a[i]!=b[i];
    REQUIRE(different>0);

    g.parries=1;
    g.sounds=Clash;
    g.perfect=.75f;
    g.climate.bolt=.37f;
    g.climate.impact={-80,0};
    int throws=0,rises=0;
    for(int n=0;n<hz*3;n++){
        s.step(g,dt,false);
        throws+=s.wave.at(21,0).arrival[W::Flowers]>0;
        rises+=s.wave.at(11,0).arrival[W::Rise]>0;
        if(n==hz/2)REQUIRE(s.activeFlowers>0);
    }
    REQUIRE(throws==1 && rises==1);
    quiet(s);
    g.sounds=0;
    g.climate.bolt=0;
    for(int n=0;n<hz*5;n++)s.step(g,dt,false);
    REQUIRE(s.boo>0); // Stalled in close range for seven seconds.
    s.step(g,dt,true);
    quiet(s);
    g.round();
    for(int n=0;n<hz;n++)s.step(g,dt,false);
    quiet(s); // A carried parry count cannot trigger a new throw.
}

// Hold the award screen for the full propagation, including Champion -> Reward.
static int victory(int hz,float rain,float snow){
    Game g;
    g.a.p={119,0};g.b.p={118,0};
    g.climate.rain=rain;g.climate.snow=snow;
    Spectacle s;
    g.phase=Champion;
    int arrivals=0,peak=0;
    const float dt=1.f/hz;
    for(int n=0;n<5*hz;n++){
        if(n==3*hz)g.phase=Reward;
        s.step(g,dt,false);
        float cheer=0;
        for(int i=0;i<W::Sectors;i++)for(int j=0;j<W::Tiers;j++){
            auto r=s.wave.at(i,j);
            arrivals+=r.arrival[W::Flowers]>0;
            cheer+=r.level[W::Cheer];
        }
        REQUIRE(std::abs(s.cheer-cheer/110.f)<1e-6f && s.boo==0);
        int active=0;
        for(const auto& f:s.flowers)if(f.t<Spectacle::FlowerLife){
            REQUIRE((f.start-f.end).len()<26 && f.start.z>1.7f);
            REQUIRE(f.end.len()<Game::FieldRadius);
            ++active;
        }
        REQUIRE(active==s.activeFlowers && active<=Spectacle::MaxFlowers);
        if(active>peak)peak=active;
        if(n==hz){
            Mesh mesh;
            s.petals(mesh,1);
            REQUIRE(mesh.size==Spectacle::MaxFlowers*33);
            for(int i=0;i<mesh.size;i++)REQUIRE(std::isfinite(mesh.data[i].p.len()));
        }
    }
    REQUIRE(arrivals==110 && peak>0);
    quiet(s);
    return peak;
}

static void resetAndDefeat(int hz){
    const float dt=1.f/hz;
    Game g;
    Spectacle s;
    g.phase=Reward;
    for(int i=0;i<hz;i++)s.step(g,dt,false);
    REQUIRE(s.activeFlowers>0);
    g.round();
    s.step(g,dt,false);
    quiet(s);
    g.phase=Defeat;
    for(int i=0;i<hz;i++)s.step(g,dt,false);
    REQUIRE(!s.cheer && s.boo>0 && !s.activeFlowers);
    g.restart();
    s.step(g,dt,false);
    quiet(s);
    g.roundTime=5;
    for(int i=0;i<4*hz;i++){
        s.applaud(dir(Tau*(i%22)/22),W::Reach::Local);
        s.step(g,dt,false);
        REQUIRE(s.activeFlowers>=0 && s.activeFlowers<=Spectacle::MaxFlowers);
    }
    REQUIRE(s.activeFlowers==Spectacle::MaxFlowers);
    g.round();
    s.step(g,dt,false);
    quiet(s);
}

int main(){
    supportedSeats();
    for(int s=0;s<22;s++)REQUIRE(Spectacle::sector(dir((s+.5f)*Tau/22))==s);
    for(int hz:{30,60,120}){
        events(hz);
        resetAndDefeat(hz);
        int dry=victory(hz,0,0),wet=victory(hz,1,0),snow=victory(hz,0,1);
        REQUIRE(dry>wet && wet>snow);
        std::printf("D2 host %d Hz, 110 arrivals, peak flowers dry/rain/snow %d/%d/%d\n",hz,dry,wet,snow);
    }
}
