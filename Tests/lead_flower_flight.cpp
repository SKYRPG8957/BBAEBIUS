#include "../Source/BBAEBIUS/FlowerFlight.h"
#include "../Source/BBAEBIUS/RailAct.h"
#include <cassert>
#include <cmath>
#include <cstdio>
using namespace Sand;
int main(){
    using Flight=FlowerFlight;
    float closest=99,lowest=10,highest=0,speed=0,wall=100;
    int trajectories=0;
    for(int seat=1;seat<840;seat+=29)for(int offset:{-7,-2,0,4,10}){
        const auto hand=RailAct::release(seat);
        const auto out=dir(AudienceSeats::angle((seat+840+offset)%840));
        const V middle=out*114;
        const Flight::DuelSpace duel{middle-out.right()*.8f,middle+out.right()*.8f};
        for(V wind: {V{},V{.35f,.17f},V{3.35f,1.51f},V{-2,.1f}}){
            V aim{};
            for(int hz:{30,60,120}){
                Flight flight({Game::FieldRadius,3.14f});
                const int k=flight.cast(hand,middle,wind,37u*seat+unsigned(offset+12),&duel);
                assert(k==0);
                const auto& f=flight.at(0);
                assert((f.p-hand).len()==0&&(f.aim-Up*Flight::Radius).len()<Game::FieldRadius);
                const float angle=atan2f(f.v.z,std::hypot(f.v.x,f.v.y))*360/Tau;
                lowest=fminf(lowest,angle);highest=fmaxf(highest,angle);
                speed=fmaxf(speed,f.v.len());
                assert(angle>8&&angle<64&&f.v.len()<19.5f&&dot(f.v,RailAct::inward(seat))>0);
                if(hz==30)aim=f.aim;
                else assert((f.aim-aim).len()<.001f);
                for(int n=0;n<5*hz&&!f.landed;++n){
                    flight.step(1.f/hz,wind);
                    assert(f.active&&!f.touched);
                    const float radius=std::hypot(f.p.x,f.p.y);
                    if(fabsf(radius-Game::FieldRadius)<.34f)wall=fminf(wall,f.p.z);
                    if(f.p.z<2.25f)for(auto actor:{duel.player,duel.rival})
                        closest=fminf(closest,std::hypot(f.p.x-actor.x,f.p.y-actor.y));
                }
                assert(f.landed&&(f.p-f.aim).len()<.17f);
                ++trajectories;
            }
        }
    }
    std::printf("Salute %d arcs elevation %.2f..%.2f deg peak %.2f m/s nearest %.3f m wall %.3f m\n",
        trajectories,lowest,highest,speed,closest,wall);
    assert(trajectories>=1700&&highest-lowest>8&&closest>.85f&&wall>3.5f);
}
