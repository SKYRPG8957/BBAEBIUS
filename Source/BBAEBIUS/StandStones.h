#pragma once
#include "RailAct.h"
#include "Fieldstone.h"
#include <array>
#include <cmath>

namespace Sand {
// The five visual slots are separate from the interactive gravel field.
// A thrown stone can collide with the sand, poles and other thrown stones,
// but never enters the foot, horse, weapon or damage controllers.
struct StandStones {
    static constexpr int Capacity=5;
    static constexpr float WallHeight=3.14f;
    struct Shot {
        Gravel::Rock rock{};
        V hand{},aim{};
        unsigned serial=0;
        int seat=-1,model=0;
        bool landed=false;
    };
    std::array<Shot,Capacity> shots{};
    unsigned serial=0;
    float remaining=0;
    struct Reservation {
        Shot shot{};
        int slot=-1;
        float age=0; // negative during windup, zero at release
        bool held=false;
        RailAct::Pose pose()const{return RailAct::pose(shot.seat,age,shot.rock.v);}
    } act;
    void reset(){shots={};remaining=0;act={};}
    void cancel(){if(act.held)act={};}
    // One visual actor, one reserved slot. Never advance the ballistic
    // solver or publish a serial while the stone is still in the palm.
    bool prepare(V player,unsigned seed,float ice,float lead){
        if(act.slot>=0)return false;
        StandStones probe=*this;
        const auto* draft=probe.cast(player,seed,ice);
        if(!draft)return false;
        act={*draft,int(draft-probe.shots.data()),-cap(lead,.86f,RailAct::Lead),true};
        act.shot.rock.p=act.pose().centre;
        return true;
    }
    void advanceAct(float dt){
        if(act.slot<0||!(dt>0&&dt<=.1f))return;
        act.age+=dt;
        if(act.held){
            act.age=fminf(0,act.age);
            act.shot.rock.p=act.pose().centre;
        }else if(act.age>=RailAct::Follow)act={};
    }
    const Shot* release(){
        if(!act.held||act.slot<0||act.age<-.001f)return nullptr;
        act.held=false;act.age=0;
        act.shot.rock.p=act.shot.hand;
        auto& launched=shots[act.slot];
        launched=act.shot;
        serial=launched.serial;
        return &launched;
    }
    const Shot& visible(int index)const{
        // The hand first drops to the belt. Reveal the prop only when the
        // gesture has fully mixed into the take, avoiding a floating pickup.
        return act.held&&act.age>=-.80f&&index==act.slot?act.shot:shots[index];
    }
    int count()const{
        int n=0;
        for(const auto& s:shots)n+=s.serial!=0;
        return n;
    }
    // Solve for a patch of empty sand to one side of the player. Use the
    // existing front-row plan (including gate exclusions), in world metres.
    const Shot* cast(V player,unsigned seed,float ice){
        using Seats=AudienceSeats;
        if(act.held)return nullptr;
        player.z=0;
        const float distance=player.len();
        if(!(distance>=104.f&&distance<=Game::FieldRadius+.1f))return nullptr;
        Shot* slot=nullptr;
        for(auto& s:shots)if(!s.serial){slot=&s;break;}
        if(!slot)for(auto& s:shots)
            if(!s.rock.awake&&(s.rock.p-player).len()>35.f){slot=&s;break;}
        if(!slot)return nullptr;

        Dice random{seed*2654435761u+73u};
        const V out=player.unit();
        const float side=(random.roll()<.5f?-1.f:1.f)*(1.9f+random.roll()*1.8f);
        V aim=out*fminf(distance-.6f,117.f)+out.right()*side;
        const float radius=.051f+.016f*random.roll();
        aim.z=radius;
        const int start=int(std::round(atan2f(aim.y,aim.x)*Seats::Front/Tau));
        const int bias=random.roll()<.5f?-1:1;
        int seat=-1;
        // The widest processional opening spans fewer than 30 rail IDs.
        for(int n=0;n<36&&seat<0;++n){
            const int delta=((n+1)/2)*(n%2?bias:-bias);
            const int id=(start+Seats::Front+delta)%Seats::Front;
            if(Seats::open(id))seat=id;
        }
        if(seat<0)return nullptr;
        const V hand=RailAct::release(seat);
        const V travel=aim-hand;
        const V horizontal{travel.x,travel.y,0};
        const float range=horizontal.len();
        const float time=fmaxf(1.20f,range/(8.65f-2.70f*cap(ice)));
        if(!(time<=2.18f&&range>.1f))return nullptr;
        // Fieldstone integrates gravity before position at a fixed 240 Hz.
        const V velocity=travel*(1/time)+Up*(4.905f*(time+Gravel::Step));
        if(!(velocity.z>0&&velocity.len()<=13.4f))return nullptr;
        // Predict clearance at the INNER face; the entire stone must be
        // above the podium until it is inside the arena. A miss is skipped.
        const V radial{hand.x,hand.y,0};
        const float b=dot(radial,horizontal.unit());
        const float disc=sq(b)-dot(radial,radial)+sq(Game::FieldRadius-radius);
        if(!(disc>0))return nullptr;
        const float crossTime=(-b-sqrtf(disc))*time/range;
        const float z=hand.z+(velocity.z-4.905f*(crossTime+Gravel::Step))*crossTime;
        if(!(crossTime>0&&crossTime<time&&z>WallHeight+radius+.02f))return nullptr;

        *slot={};
        if(!++serial)++serial;
        slot->serial=serial;slot->hand=hand;slot->aim=aim;slot->seat=seat;
        slot->model=int((unsigned(seat)+serial)%2u);
        auto& stone=slot->rock;
        stone.p=hand;stone.v=velocity;stone.radius=radius;
        stone.spin=out.right()*(4.f+random.roll()*7.f)+Up*(2.5f*random.roll());
        stone.grounded=false;stone.wake();
        return slot;
    }

    template<class Landing>
    void step(float dt,const Gravel::Surface& ground,Landing onLanding){
        if(!(dt>0&&std::isfinite(dt)))return;
        remaining+=fminf(dt,.1f);
        while(remaining+1.e-7f>=Gravel::Step){
            remaining-=Gravel::Step;
            for(auto& shot:shots){
                auto& r=shot.rock;
                if(!shot.serial||!r.awake)continue;
                Gravel::Surface floor=ground;
                // The regular solver has an infinitely high side wall. Open
                // it only above the podium. All lower contacts keep its rim.
                floor.rim=r.p.z>WallHeight+r.radius?AudienceSeats::Rail+3:Game::FieldRadius;
                const float speed=-r.v.z;
                r.step(floor);
                if(!shot.landed&&r.grounded){
                    shot.landed=true;
                    onLanding(shot,r.p-Up*r.radius,cap(speed/11.f));
                }
            }
            for(int i=0;i<Capacity;++i)if(shots[i].serial&&shots[i].rock.awake){
                for(int j=0;j<Capacity;++j){
                    if(i==j||!shots[j].serial||(j<i&&shots[j].rock.awake))continue;
                    shots[i].rock.contact(shots[j].rock);
                }
            }
        }
    }
};
} // namespace Sand
