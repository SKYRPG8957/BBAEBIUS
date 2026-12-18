#define BBAEBIUS_SLIDE_TEST
#include "../Source/BBAEBIUS/GroundPose.inl"
#undef BBAEBIUS_SLIDE_TEST
#include <cassert>
#include <cstdio>

namespace {
struct P {
    double X,Y,Z;
    P operator+(P b)const{return {X+b.X,Y+b.Y,Z+b.Z};}
    P operator-(P b)const{return {X-b.X,Y-b.Y,Z-b.Z};}
    P operator*(double k)const{return {X*k,Y*k,Z*k};}
    double flat()const{return std::hypot(X,Y);}
};
using Entry=FSlideEntry;
struct Approach { P from[2],replacement[2];bool right; };
// Boot positions in cm around the change of clip in Order1 and Order2.
constexpr Approach paths[]={
    {{{-20.8,-12,38.3},{-44,7.6,14.7}},{{-30.9,-15.9,28},{25.9,11.6,14.1}},true},
    {{{2.7,-8.6,12.2},{-32.9,14.7,37}},{{29.3,-11.6,14.4},{-30.1,16.6,26.6}},false},
    {{{-40.8,-7.6,23.5},{28.2,9.3,18.2}},{{-13.4,-12.4,16.8},{15.7,15.6,26.8}},false}
};
double check(Approach run,int hz,float angle,bool stop){
    constexpr double length=78;
    const float dt=1.f/hz;
    Sand::CombatStep step;
    Sand::ActionTravel::Input input;
    input.control=true;input.grounded=true;input.rightLead=run.right;input.wetness=!run.right;
    input.wish={1,0,0};input.velocity={run.right?6.44f:5.397f,0,0};
    FSlideMotion slide;
    P prev[2]={run.from[0],run.from[1]};
    double peak=0;
    bool reached=false;
    for(int tick=0;tick<hz;++tick){
        auto state=step.advance(input,dt,0,false,[&](auto,auto){
            Sand::ActionTravel::Contact contact;
            if(stop&&tick>=hz/16){contact.fraction=.2f;contact.normal={-1,0,0};}
            return contact;
        });
        const float dx=(state.position-input.position).x*100.f;
        input.position=state.position;
        slide.step(step.pose,true,dx*.01f/dt,dx*std::cos(angle),dx*std::sin(angle),dt);
        if(slide.blend<=0)break;
        const double hip=82.-step.pose.drop()+slide.rise();
        for(int i=0;i<2;++i){
            const double lift=(i==int(run.right)?13.6:21.3);
            auto leg=slide.leg(i,length,hip-lift);
            const P goal{leg.x+slide.forward()+step.pose.back(),leg.y+(i?7.:-7.)+slide.shift(),lift};
            const P next=Entry::travel(run.from[i],run.replacement[i],goal,prev[i],slide.age,slide.blend,dt,length);
            const double speed=(next-prev[i]).flat()/dt;
            assert(std::isfinite(speed)&&std::isfinite(next.Z));
            if(Entry::hold(slide.age)>0){
                assert(speed<=14*length+.001);
                peak=std::fmax(peak,speed/60);
            }
            if(Entry::hold(slide.age)==1){
                // Replacing the live strike clip midway cannot kick the ankle.
                const auto swapped=Entry::travel(run.from[i],P{90,4,53},goal,prev[i],slide.age,slide.blend,dt,length);
                assert((next-swapped).flat()<.0001&&std::abs(next.Z-swapped.Z)<.0001);
            }
            if(slide.age>.20&&slide.blend>=1){
                assert((next-goal).flat()<.01&&std::abs(next.Z-lift)<.01);
                reached=true;
            }
            prev[i]=next;
        }
    }
    assert(stop||reached);
    return peak;
}
}
int main(){
    int cases=0;
    double peak=0;
    for(auto p:paths)for(int hz:{30,60,120,240})for(float turn:{-.47f,0.f,.47f})for(bool stop:{false,true}){
        peak=std::fmax(peak,check(p,hz,turn,stop));++cases;
    }
    const P start{-44,7,15},live{26,11,14},goal{70,16,14};
    const auto paused=Entry::travel(start,live,goal,start,.07f,.5f,0,78.);
    assert((paused-start).flat()==0);
    for(float age:{0.f,.27f,.4f,1.f}){
        const auto out=Entry::travel(start,live,goal,start,age,0,1.f/60,78.);
        assert((out-live).flat()==0&&Entry::hold(age)==0);
    }
    assert(peak>0&&peak<18.21);
    std::printf("PASS %d slide entries, peak %.2f cm/60 Hz frame, switched clips and recovery\n",cases,peak);
}
