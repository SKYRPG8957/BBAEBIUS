#include "../Source/BBAEBIUS/StirrupTransfer.h"
#include <cassert>
#include <cstdio>
#include <cstdint>
#include <cstring>

using namespace Sand;
namespace {
using Fit=StirrupFit;
using Clock=SaddleTransfer;
using Point=RiderOffset;
V xyz(Point p){return {p.forward,p.right,p.up};}
Point point(V p){return {p.x,p.y,p.z};}
Fit::Sample rider(bool right){
    const float s=right?1.f:-1.f;
    const V v=dir(s*.076f);
    const float a=SaddleFit::pitch(true);
    const V f=v*cosf(a)-Up*sinf(a);
    return {{2.43f,s*36.91f,93.65f},{-.4f,s*14.3f,171.1f},
            {0,s*36.50019f,128.86938f},{f,v.right(),cross(f,v.right())},
            38.09002f,37.65382f,right};
}
// Directly substituting the new bar positions in the old transfer accepts
// the site but folds the first leg too far as it comes up from the floor.
float uncorrected(int hz,bool down){
    Fit::Pose left,right;
    assert(Fit::solve(rider(false),left)==Fit::Status::Ready);
    assert(Fit::solve(rider(true),right)==Fit::Status::Ready);
    Clock::Site site{{0,0,172.7f},point(left.plate),point(right.plate),
                     {21,-21,163},{-12,-78,0},0,.047f};
    Clock clock;
    assert(clock.begin(down,site,down?Clock::seated(site):Clock::standing(site),0,true));
    float least=1000;
    while(clock.active()){
        const auto v=clock.tick(site,1.f/hz);
        assert(v.owns&&v.change!=Clock::Change::Fall);
        const auto& p=v.pose;
        const V f=dir(p.yaw);
        const V hip=xyz(p.pelvis)-f*.4f-f.right()*14.3f-Up*1.6f;
        const float c=cosf(p.leftPitch),s=sinf(p.leftPitch);
        const V ankle=xyz(p.left)-dir(p.leftYaw)*(9.25f*c-12.48f*s)+Up*(9.25f*s+12.48f*c);
        least=fminf(least,(hip-ankle).len());
    }
    return least;
}

using Transfer=StirrupTransfer;
using Status=Transfer::Status;
using Event=Clock::Change;
using Sample=Transfer::Sample;
using Step=Transfer::Step;
Sample site(bool right,float slope=0){
    const float s=right?1.f:-1.f;
    auto bind=[](V p){return p;};
    return {{0,0,172.7f},Transfer::handhold(right,bind,bind,bind),
            {-12,78*s,slope},rider(false),rider(true)};
}
void move(Sample& s,V d){
    s.seat=s.seat+d;s.grip=s.grip+d;
    for(auto* leg:{&s.left,&s.right}){
        leg->anchor=leg->anchor+d;leg->bearing=leg->bearing+d;leg->hip=leg->hip+d;
    }
}
const Transfer::Foot& shoe(const Step& q,bool right){return right?q.right:q.left;}
void close(V a,V b){assert((a-b).len()<.001f);}
void same(const Step& a,const Step& b){
    close(xyz(a.motion.pose.pelvis),xyz(b.motion.pose.pelvis));
    close(xyz(a.motion.pose.hand),xyz(b.motion.pose.hand));
    close(a.arm.shoulder,b.arm.shoulder);close(a.arm.elbow,b.arm.elbow);
    close(a.arm.wrist,b.arm.wrist);close(a.arm.hand.forward,b.arm.hand.forward);
    for(bool r:{false,true}){
        const auto& p=shoe(a,r);const auto& q=shoe(b,r);
        close(p.hip,q.hip);close(p.knee,q.knee);close(p.ankle,q.ankle);
        close(p.boot.forward,q.boot.forward);close(p.boot.up,q.boot.up);
    }
}
struct Stats {
    float shortest=999,longest=0,ankle=0,knee=0,sole=0,reach=0;
    int frames=0;
};
void inspect(const Sample& s,const Step& q,const Step& prev,float dt,Stats& stats){
    const bool side=s.ground.y>0;
    const auto& m=q.motion;
    const auto& p=m.pose;
    assert(q.status==Status::Ready&&m.owns&&m.change!=Event::Fall);
    assert(m.progress>=0&&m.progress<=1&&m.velocity.isFinite());
    close(xyz(m.velocity)*dt,xyz(p.pelvis)-xyz(prev.motion.pose.pelvis));
    assert(xyz(m.velocity).len()<270);
    const auto& arm=q.arm;
    const auto& w=q.load;
    const float t=m.progress;
    stats.reach=fmaxf(stats.reach,(arm.wrist-arm.shoulder).len());
    assert(stats.reach<s.upper+s.lower-.14f);
    assert(fabsf((arm.elbow-arm.shoulder).len()-s.upper)<.0002f);
    assert(fabsf((arm.elbow-arm.wrist).len()-s.lower)<.0002f);
    close(cross(arm.hand.forward,arm.hand.right),arm.hand.up);
    assert((arm.wrist-prev.arm.wrist).len()<435*dt);
    assert((arm.elbow-prev.arm.elbow).len()<525*dt);
    assert(w.leftFloor>=0&&w.rightFloor>=0&&w.leftBar>=0&&w.rightBar>=0&&w.grip>=0&&w.saddle>=0);
    assert(w.total()>.35f&&w.total()<1.65f);
    if(t>.14f&&t<.905f)assert(p.handWeight==1);
    if(w.grip>0)assert(p.handWeight==1);
    if(p.handWeight==1){
        close(xyz(p.hand),s.grip);
        const V pad=arm.wrist+arm.hand.rotate(Transfer::contact(side));
        const V clearance=V{.52f,side?.86f:-.86f,0}*.016f;
        close(pad,s.grip+clearance);
    }
    if(t>=.30f&&t<=.59f){
        assert(w.leftFloor+w.rightFloor+w.leftBar+w.rightBar+w.saddle==0&&w.grip==w.total());
        const float delta=t-prev.motion.progress;
        if(delta!=0)assert(m.velocity.up*(delta>0?1.f:-1.f)>18);
    }
    if(t>=.255f&&t<.30f){
        assert((side?w.rightFloor:w.leftFloor)==0);
        assert((side?w.leftFloor:w.rightFloor)>0);
    }
    if(t<.255f)assert(w.grip==0);
    if(t>=.72f)assert(w.grip==0);
    assert(fabsf(w.saddle-.72f*w.total()*p.seatWeight)<.0001f);
    for(bool r:{false,true}){
        const auto& f=shoe(q,r);const auto& old=shoe(prev,r);
        const auto& rig=r?s.right:s.left;
        const auto& b=f.boot;
        const float length=(f.hip-f.ankle).len();
        stats.shortest=fminf(stats.shortest,length);stats.longest=fmaxf(stats.longest,length);
        assert(length>11&&length<rig.thigh+rig.calf);
        assert(fabsf((f.knee-f.hip).len()-rig.thigh)<.0002f);
        assert(fabsf((f.ankle-f.knee).len()-rig.calf)<.0002f);
        assert(fabsf(b.forward.len()-1)<.0001f&&fabsf(b.right.len()-1)<.0001f);
        close(cross(b.forward,b.right),b.up);
        assert(dot(b.up,(f.knee-f.ankle).unit())>.68f);
        const V ball=xyz(r?p.right:p.left);
        close(f.ankle+b.rotate({SaddleFit::Toe,0,-SaddleFit::Depth}),ball);
        const float load=r?p.rightWeight:p.leftWeight;
        assert(load>=0&&load<=1);
        const float floor=r?w.rightFloor:w.leftFloor;
        const float bar=r?w.rightBar:w.leftBar;
        const bool lead=r==side;
        if(floor>0)assert(fabsf(ball.z-s.ground.z)<.002f&&bar==0);
        if(bar>0)assert(load>0&&floor==0);
        if(t<=(lead?.59f:.92f))assert(load==0&&bar==0);
        if(t>=(lead?.625f:.932f))assert(load==1&&bar>0);
        if(t>=(lead?.59f:.92f))close(ball,f.tack.plate);
        if(load>0){
            close(ball,f.tack.plate);close(b.forward,f.tack.boot.forward);
            close(b.up,f.tack.boot.up);
        }
        if(m.progress>.94f){
            close(f.ankle,f.tack.ankle);close(f.knee,f.tack.knee);
            assert(load==1&&p.seatWeight==1);
        }
        // At a flat sole sample above the metal, the sole must not come
        // up through the plate. Full triangle checks are in the handoff.
        for(float x:{6.5f,9.25f,12.f})for(float y:{-3.f,0.f,3.f}){
            const V sole=f.ankle+b.rotate({x,y,-SaddleFit::Depth});
            const V v=sole-f.tack.plate;
            if(fabsf(dot(v,f.tack.boot.forward))<Fit::HalfTread&&fabsf(dot(v,f.tack.boot.right))<9)
                assert(dot(v,f.tack.boot.up)>-.002f);
        }
        const V last=xyz(r?prev.motion.pose.right:prev.motion.pose.left);
        stats.sole=fmaxf(stats.sole,(last-ball).len()/dt);
        stats.ankle=fmaxf(stats.ankle,(f.ankle-old.ankle).len()/dt);
        stats.knee=fmaxf(stats.knee,(f.knee-old.knee).len()/dt);
        assert(stats.sole<580&&stats.ankle<420&&stats.knee<460);
        assert(dot(b.up,old.boot.up)>cosf(15*dt));
        assert(dot(b.forward,old.boot.forward)>cosf(15*dt));
    }
    ++stats.frames;
}
void path(int hz,bool right,bool down,float slope,bool idle,Stats& stats){
    Transfer x;
    const float dt=1.f/hz;
    const Sample start=site(right,slope);
    Clock::Pose pose;
    assert(Transfer::nominal(start,down,pose));
    assert(x.begin(down,start,pose,0,true)==Status::Ready);
    assert(x.begin(down,start,pose,0,true)==Status::Input&&x.active());
    auto last=x.current();
    inspect(start,last,last,dt,stats);
    int count=0,frame=0;
    while(x.active()){
        Sample s=start;
        const float time=dt*frame++;
        if(idle)move(s,V{.17f,0,.53f}*sinf(2*(time+dt)));
        const auto now=x.tick(s,dt);
        inspect(s,now,last,dt,stats);
        const auto& m=now.motion;
        const auto& p=m.pose;
        const bool lead=right;
        if(frame==1||!x.active())assert(xyz(m.velocity).len()<3.2f);
        assert((m.progress-last.motion.progress)*(down?-1:1)>0);
        if(m.progress<=.30f)assert(fabsf((lead?p.left:p.right).up-slope)<.002f);
        if(m.change!=Event::None){
            ++count;
            assert(m.change==(down?Event::Ground:Event::Mount));
            assert(m.seconds>=0&&m.seconds<=dt&&fabsf(time+m.seconds-.94f*Clock::Duration)<.0001f);
            if(x.active()){
                const auto frozen=x.tick(s,0);
                same(frozen,now);
                assert(frozen.motion.change==Event::None&&frozen.motion.seconds==0);
            }
        }
        assert(m.mounted==(count?!down:down)&&!m.cancelled);
        assert(time<Clock::Duration);
        last=now;
    }
    assert(count==1&&last.motion.progress==(down?0.f:1.f));
    assert(!x.tick(start,dt).motion.owns);
}
void released(Transfer& x,const Step& prev,const Step& q){
    assert(!x.active()&&q.status!=Status::Ready&&q.motion.owns);
    assert(q.motion.change==Event::Fall&&!q.motion.cancelled&&!q.motion.mounted);
    assert(q.motion.seconds==0&&q.motion.progress==prev.motion.progress);
    assert(q.load.total()==0);
    same(q,prev);close(xyz(q.motion.velocity),xyz(prev.motion.velocity));
    const auto& p=q.motion.pose;
    assert(p.leftWeight==0&&p.rightWeight==0&&p.handWeight==0&&p.seatWeight==0);
    assert(!x.tick(site(false),.01f,false,true).motion.owns);
}
void interrupt(int hz,bool right,bool down){
    const Sample s=site(right);
    const float dt=1.f/hz;
    Clock::Pose p;
    assert(Transfer::nominal(s,down,p));
    for(float time:{.06f,.27f,.72f,.91f,1.13f,1.41f,1.6f,1.96f,2.37f,2.48f,2.56f,2.61f}){
        Transfer x;
        assert(x.begin(down,s,p,0,true)==Status::Ready);
        const auto start=x.current();
        const int frames=int(time*hz);
        int switches=0;
        for(int i=0;i<frames;++i){
            const auto q=x.tick(s,dt);
            if(q.motion.change!=Event::None)++switches;
            assert(x.active()&&q.status==Status::Ready);
        }
        // Knockdown has priority over cancellation even after the handoff.
        const auto before=x.current();
        auto impact=x;
        const auto hit=impact.tick(s,dt,true,true);
        assert(hit.status==Status::Fall);
        released(impact,before,hit);
        Stats stats;
        auto last=before;
        int steps=0;
        while(x.active()){
            const auto q=x.tick(s,dt,steps==0);
            assert(q.motion.change==Event::None);
            inspect(s,q,last,dt,stats);
            last=q;
            assert(++steps<=frames+1);
        }
        if(switches==0){
            assert(last.motion.cancelled&&last.motion.mounted==down);
            same(last,start);
        }else{
            assert(switches==1&&!last.motion.cancelled&&last.motion.mounted!=down);
            assert(last.motion.progress==(down?0.f:1.f));
        }
    }
}
Step atPhase(const Sample& s,bool down,float t){
    Transfer x;
    Clock::Pose p;
    assert(Transfer::nominal(s,down,p)&&x.begin(down,s,p,0,true)==Status::Ready);
    const float seconds=(down?1-t:t)*Clock::Duration;
    constexpr int n=160;
    for(int i=0;i<n;++i)assert(x.tick(s,seconds/n).status==Status::Ready);
    assert(fabsf(x.current().motion.progress-t)<.00001f);
    return x.current();
}
void handoff(){
    for(bool right:{false,true}){
        const auto s=site(right);
        // Probe just before the boundary, including where 200 Hz
        // dismounts can round the complementary ground load to zero.
        const auto nearFloor=atPhase(s,true,.30f-1.e-6f);
        const auto& floor=nearFloor.load;
        assert((right?floor.leftFloor:floor.rightFloor)>0);
        assert((right?floor.rightFloor:floor.leftFloor)==0);
        assert(atPhase(s,false,.72f-1.e-6f).load.grip>0);
        auto contact=[](const Step& q,bool r){return xyz(r?q.motion.pose.right:q.motion.pose.left);};
        for(float t:{.30f,.34f,.435f,.525f,.59f,.67f,.86f,.92f}){
            const Step q=atPhase(s,false,t);
            const Step reverse=atPhase(s,true,t);
            same(q,reverse);
            assert(fabsf(q.load.grip-reverse.load.grip)<.0001f);
            const bool foot=t<.8f?right:!right;
            const auto& iron=shoe(q,foot).tack;
            if(t==.525f||t==.86f)
                close(contact(q,foot),iron.plate-iron.boot.forward*(foot==right?16.8f:18.f)+iron.boot.up*1.4f);
            if(t==.59f||t==.92f)close(contact(q,foot),iron.plate);
            if(t==.30f)assert(fabsf(contact(q,!right).z-s.ground.z)<.001f);
            if(t>=.30f&&t<=.59f){
                // Reconstruct the vertical acceleration from neighbouring
                // poses independently of the polynomial used by the solver.
                constexpr float dt=.014f;
                auto height=[&](float phase){return atPhase(s,false,phase).motion.pose.pelvis.up;};
                const float up=height(t+dt/Clock::Duration)-q.motion.pose.pelvis.up;
                const float down=q.motion.pose.pelvis.up-height(t-dt/Clock::Duration);
                assert(up>0&&down>0&&fabsf(q.load.grip-1-(up-down)/(981*dt*dt))<.005f);
            }
        }
    }
}
void badSamples(){
    const Sample s=site(false);
    // Read a damaged binary32 sample at runtime. Under fast math a
    // constant quiet_NaN() can be folded away before the call.
    volatile std::uint32_t raw=0x7fc00000u;
    const std::uint32_t value=raw;
    static_assert(sizeof(float)==sizeof(value));
    float nan;
    std::memcpy(&nan,&value,sizeof(nan));
    assert(!riderFinite(nan));
    Transfer x;
    Clock::Pose p;
    assert(Transfer::nominal(s,false,p));
    assert(x.begin(false,s,p,0,false)==Status::Input);
    assert(x.begin(false,s,p,.56f,true)==Status::Input);
    assert(x.begin(false,s,p,nan,true)==Status::Input);
    auto bad=p;
    bad.handWeight=nan;
    assert(x.begin(false,s,bad,0,true)==Status::Input);
    bad=p;bad.pelvis.up=nan;
    assert(x.begin(false,s,bad,0,true)==Status::Input);
    bad=p;bad.leftPitch=nan;
    assert(x.begin(false,s,bad,0,true)==Status::Input);
    bad=p;bad.pelvis.forward+=30;
    assert(x.begin(false,s,bad,0,true)==Status::Input);
    bad=p;bad.left.up-=8;
    assert(x.begin(false,s,bad,0,true)==Status::Leg&&!x.active());
    assert(Transfer::nominal(s,true,bad));
    bad.right.forward+=7;
    assert(x.begin(true,s,bad,0,true)==Status::Input&&!x.active());
    Sample a=s;
    a.left.boot.right.x=nan;
    assert(!Transfer::nominal(a,false,bad));
    assert(x.begin(false,a,p,0,true)==Status::Tack);
    a=s;a.left.right=true;
    assert(x.begin(false,a,p,0,true)==Status::Input);
    assert(x.begin(false,s,p,0,true)==Status::Ready);
    for(int i=0;i<75;++i)assert(x.tick(s,1.f/60).status==Status::Ready);
    const auto last=x.current();
    for(int i=0;i<13;++i){
        auto y=x;
        a=s;
        if(i==0)a.left.anchor.x=nan;
        if(i==1)a.ground.y=-a.ground.y;
        if(i==2)move(a,{12,0,0});
        if(i==3)a.right.calf=3;
        if(i==4)a.grip.z=nan;
        if(i==7)a.ground.z+=4;
        if(i==8)a.upper=nan;
        if(i==9)a.lower=1;
        if(i==10)a.upper=a.lower=6;
        if(i==11)a.ground.x=nan;
        if(i==12)a.seat.y=nan;
        const auto q=y.tick(a,i==5?nan:i==6?.13f:1.f/60);
        released(y,last,q);
    }
    x.reset();assert(!x.active()&&x.current().status==Status::Idle);
}
void observed(){
    for(bool right:{false,true})for(bool down:{false,true}){
        const Sample s=site(right);
        Transfer x;
        Clock::Pose p;
        assert(Transfer::nominal(s,down,p));
        p.pelvis.forward+=.3f;p.hand.up-=.6f;p.lean+=.01f;
        p.yaw+=.02f;p.left.forward+=down?.04f:.5f;p.right.forward-=down?.06f:.5f;
        if(!down){p.leftYaw+=.02f;p.rightYaw-=.02f;}
        assert(x.begin(down,s,p,0,true)==Status::Ready);
        const auto first=x.current();
        close(xyz(p.pelvis),xyz(first.motion.pose.pelvis));
        close(xyz(p.left),xyz(first.motion.pose.left));
        close(xyz(p.right),xyz(first.motion.pose.right));
        int i=0;
        while(x.active()){
            const auto q=x.tick(s,1.f/60,i++==97);
            assert(q.status==Status::Ready&&q.motion.change==Event::None&&i<205);
        }
        assert(x.current().motion.cancelled);
        same(x.current(),first);
        // Irregular frame times, including long and very short frames.
        assert(Transfer::nominal(s,down,p)&&x.begin(down,s,p,0,true)==Status::Ready);
        constexpr float frames[]={.001f,.018f,.022f,.041f,.011f,.062f,.008f,.125f};
        float when=0;
        int events=0;
        i=0;
        while(x.active()){
            const auto q=x.tick(s,frames[i%8]);
            assert(q.status==Status::Ready&&q.motion.change!=Event::Fall&&i<120);
            if(q.motion.change!=Event::None){
                assert(fabsf(when+q.motion.seconds-.94f*Clock::Duration)<.0001f);
                ++events;
            }
            when+=frames[i++%8];
        }
        assert(events==1&&x.current().motion.mounted!=down);
    }
}
}
int main(){
    badSamples();
    observed();
    handoff();
    for(int hz:{30,60,120,240}){
        Stats stats;
        for(bool down:{false,true}){
            assert(uncorrected(hz,down)<11);
            for(bool right:{false,true}){
                interrupt(hz,right,down);
                for(float slope:{-6.f,0.f,6.f})for(bool idle:{false,true})
                    path(hz,right,down,slope,idle,stats);
            }
        }
        std::printf("C16 %d Hz %d poses hip-ankle %.2f..%.2f cm, wrist %.2f cm, "
                    "peak ankle/knee/sole %.1f %.1f %.1f cm/s\n",
                    hz,stats.frames,stats.shortest,stats.longest,stats.reach,stats.ankle,stats.knee,stats.sole);
    }
}
