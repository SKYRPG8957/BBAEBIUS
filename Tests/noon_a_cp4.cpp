// The historic silhouette regression keeps its 12 x 38 fixture. Probe the
// production cavea separately, including the 21/0 sector boundary. These are
// conservative synthetic footprints, not proof that the renderer uses them.
#include "../Source/BBAEBIUS/Terraces.h"
#include "../Source/BBAEBIUS/StandSilhouette.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace {
using S=Sand::StandSilhouette;
using Seat=Sand::AudienceSeats;
constexpr double turn=6.283185307179586,eps=1.e-5;
#define REQUIRE(x) do{if(!(x)){std::fprintf(stderr,"line %d: %s\n",__LINE__,#x);std::exit(1);}}while(false)
struct Location { int id; double theta,delta; };
void check(const S::Seat& cell,float view,int sign){
    S::Pose p{};
    p.part[S::Torso]=S::Box::around(-.08f,0,.108f,.19f);
    p.part[S::Head]=S::Box::around(.15f,0,.096f,.093f);
    p.part[S::LeftElbow]=S::Box::around(.16f,-.42f,.06f,.05f);
    p.part[S::RightElbow]=S::Box::around(.16f,.42f,.06f,.05f);
    p.part[S::LeftHand]=S::Box::around(.72f*sign,.47f*sign-.05f,.04f,.05f);
    p.part[S::RightHand]=S::Box::around(.72f*sign,.47f*sign+.05f,.04f,.05f);
    const auto correction=S::solve(cell,p,view,true);
    REQUIRE(correction.valid&&correction.id==cell.id&&!correction.tooLarge&&!correction.clapSplit);
    const auto& l=correction.offset[S::LeftHand];
    const auto& r=correction.offset[S::RightHand];
    REQUIRE(l.x==r.x&&l.y==r.y&&std::abs(l.x)>eps);
    for(int k=0;k<S::Parts;k++){
        const auto& b=p.part[k];
        const auto& d=correction.offset[k];
        REQUIRE(b.x0+d.x>=cell.bounds.x0-eps&&b.x1+d.x<=cell.bounds.x1+eps);
        REQUIRE(b.y0+d.y>=cell.bounds.y0-eps&&b.y1+d.y<=cell.bounds.y1+eps);
    }
    p.part[S::Torso]=S::Box::around(0,0,1.f,.5f);
    const auto oversize=S::solve(cell,p,view,true);
    REQUIRE(oversize.valid&&oversize.tooLarge==(1u<<S::Torso));
}
} // namespace
int main(){
    int rows=0,seats=0;
    for(int band=0;band<3;band++){
        const auto& plan=Sand::Cavea[band];
        for(int row=0;row<plan.rows;row++,rows++)for(int pass=0;pass<2;pass++){
            std::vector<Location> ring;
            for(int sector=0;sector<Sand::CrowdWave::Sectors;sector++)for(int i=0;i<plan.seats;i++){
                if(Sand::passage(band,row,i))continue;
                const int id=(rows*Sand::CrowdWave::Sectors+sector)*64+i;
                const bool right=(id+pass)%2;
                const double a=Seat::galleryAngle(band,sector,row,i,right?.21:0.);
                if(!Seat::reserved(band,row,a))ring.push_back({id,a,right?.045:-.045});
            }
            REQUIRE(plan.seats<=64&&ring.size()>2);
            for(size_t i=0;i<ring.size();i++){
                const auto& point=ring[i];
                const double prev=i?ring[i-1].theta:ring.back().theta-turn;
                const double next=i+1<ring.size()?ring[i+1].theta:ring.front().theta+turn;
                REQUIRE(prev<point.theta&&point.theta<next);
                const double radius=plan.distance(row)*.01+point.delta;
                const double half=plan.tread*.005;
                const auto cell=S::fromLayout(point.id,radius,half+point.delta,half-point.delta,
                                              (next-point.theta)*.5,(point.theta-prev)*.5);
                REQUIRE(cell.id==point.id);
                check(cell,7.f,-1);
                check(cell,139.f,1);
                ++seats;
            }
        }
    }
    REQUIRE(rows==42&&seats>70000);
    std::printf("CP4 production layout: %d rows, %d seat samples, %d pose checks\n",rows,seats,2*seats);
}
