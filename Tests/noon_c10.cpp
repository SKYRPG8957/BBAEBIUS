#include "../Source/BBAEBIUS/HitMotion.h"
#include "../Source/BBAEBIUS/Duel.h"
#include "../Source/BBAEBIUS/Performance.h"
#define BBAEBIUS_EDGE_TEST
#include "../Source/BBAEBIUS/EdgeRig.inl"
#include <fstream>
#include <iterator>
#include <cassert>
#include <cstdio>
#include <limits>

using namespace Sand;
namespace {
static_assert(int(HitMotion::Torso)==Chest&&int(HitMotion::Upper)==Arm&&
              int(HitMotion::Lower)==Leg&&int(HitMotion::Skull)==Head);
Fighter struck(int zone,int side,float strength){
    Fighter f;
    f.face={1,0,0};f.push={-1,0,0};
    f.trauma.transfer(f.push,f.push,{},{},.5f,false);
    assert(f.receive(Slash,zone,strength,.65f,false,side)>0);
    f.decay(.11f);
    return f;
}
void mirror(){
    for(int site:{Arm,Leg})for(int side:{0,1}){
        const auto shallow=struck(site,side,.20f),deep=struck(site,side,1.f);
        const auto p=HitMotion::from(shallow),q=HitMotion::from(deep);
        const int sign=side?1:-1;
        assert(p.active&&q.active&&q.side==side);
        assert(q.turn*sign>0&&fabsf(q.turn)>fabsf(p.turn)*1.9f);
        if(site==Arm){
            assert(q.hand[side].back>p.hand[side].back*1.9f);
            assert(q.hand[1-side].back==0);
        }else{
            assert(q.shift*sign<0&&q.hipRoll*sign<0);
            assert(q.sink>p.sink*1.9f);
        }
    }
}

void controlled(){
    for(int side:{0,1}){
        auto f=struck(Arm,side,1.f);
        const HitMotion full=HitMotion::from(f);
        const float depth=f.receive(Slash,Arm,.2f,.12f,false,side);
        Contact hit;
        hit.time=.5f;hit.zone=Arm;hit.right=side;hit.relative={-3.f,0,0};
        const auto mark=HitMark::measured(hit,depth);
        f.decay(.11f);
        auto graze=HitMotion::from(f,mark);
        assert(graze.active&&fabsf(graze.turn)<.45f*fabsf(full.turn));
        assert(graze.hand[side].back<full.hand[side].back*.45f);
        hit.relative={3,0,0};
        const auto behind=HitMotion::from(f,HitMark::measured(hit,depth));
        assert(fabsf(graze.turn+behind.turn)<.00001f);
        auto expired=mark;expired.side=1-side;
        assert(!HitMotion::from(f,expired).active);
        hit.shield=true;assert(HitMark::measured(hit,.7f).zone==-1);
        hit.shield=false;hit.time=2;assert(HitMark::measured(hit,.7f).zone==-1);
        hit.time=.1f;hit.relative.x=std::numeric_limits<float>::quiet_NaN();
        assert(HitMark::measured(hit,.7f).zone==-1);
        for(int i=0;i<9;i++){
            auto g=f;
            switch(i){
                case 0:g.dodge=.2f;break;
                case 1:g.mounted=true;break;
                case 2:g.knock=.2f;break;
                case 3:g.finish(Condition::Immediate);break;
                case 4:g.topple(.6f);break;
                case 5:g.hitAge=std::numeric_limits<float>::quiet_NaN();break;
                case 6:g.hitAge=4.f;break;
                case 7:g.ankle=true;break;
                case 8:g.recoil=.18f;break;
            }
            const auto off=HitMotion::from(g,mark);
            assert(!off.active&&off.hand[side].down==0&&off.weight(8)==1);
        }
        auto busy=f;
        if(side)busy.start(Thrust,.3f,false);
        else busy.block=true;
        const auto held=HitMotion::from(busy,mark);
        assert(held.hand[side].back==0&&held.hand[side].down==0);
    }
    Fighter disarmed;
    disarmed.face={1,0,0};disarmed.push={-1,0,0};
    for(int i=0;i<2;i++)assert(disarmed.receive(Slash,Arm,1,1,false,0)>0);
    assert(disarmed.severed&&!disarmed.canBlock());
    disarmed.decay(.26f);
    const auto gone=HitMotion::from(disarmed);
    assert(gone.active&&gone.lookYaw<0&&gone.hand[0].down==0&&gone.hand[0].back==0);
    assert(bodyAllows(disarmed,Slash)&&!bodyAllows(disarmed,Bash));
    Fighter clean;clean.block=true;
    assert(clean.receive(Slash,Arm,1,1,true,0)==0&&clean.bleed==0);
    assert(!HitMotion::from(clean).active);
    clean.decay(.3f);assert(!HitMotion::from(clean).active);
}
// Send a real first C09a contact from either fighter through receive and
// the pose snapshot. Motion is forward along the victim's local -X here.
void contact(int hz){
    int bodies=0,guards=0,miss=0;
    const float dt=1.f/hz;
    for(int owner:{0,1})for(int side:{0,1})for(int zone:{Arm,Leg,Head,Chest})
    for(int outcome:{0,1,2})for(float strength:{.18f,.94f}){
        Fighter source,t;
        t.face=dir(owner?2.65f:-.5f);source.face=t.face*(-1);
        source.target=zone==Head?Leg:Head;
        t.p={1.7f,-2.1f,0};t.block=outcome==1;
        source.start(Slash,.5f,false);
        const float z=zone==Head?1.58f:zone==Leg?.22f:1.14f;
        V aim=t.p+Up*z+t.face.right()*(side?.28f:-.28f);
        auto pose=[&](float elapsed){
            MeasuredStrike::Pose p{};
            source.swing=p.remaining=.405f-elapsed;
            p.motion=AttackMotion::pose(source,owner);
            auto& fr=p.frame;
            const V pass=aim+t.face*(.101f-6.f*elapsed);
            fr.hand=pass-t.face.right()*.8f;
            fr.rig.blade={fr.hand+t.face.right()*.115f,fr.hand+t.face.right()*1.14f,.033f};
            const V at=aim+(outcome==2?Up*1.8f:V{});
            const int bone=zone==Arm?(side?7:14):zone==Leg?(side?11:18):zone==Chest?2:4;
            auto& r=fr.rig;
            r.body[r.count++]={{at,at,.042f},bone,zone,bool(side),zone==Leg,false};
            if(outcome==1)r.body[r.count++]={{at,at,.054f},-2,Arm,false,false,true};
            return p;
        };
        MeasuredStrike trace;
        StrikePath::Action a{};a.active=true;a.bout=17;a.swing=14;a.owner=owner;a.victim=1-owner;
        a.power=.5f;a.guarding=t.block;
        int count=0;
        for(unsigned i=0;i<=unsigned(hz/18+1);i++){
            auto frame=pose(i*dt);StrikePath::Hit h;
            if(!trace.sample(a,100+i,frame,dt,h))continue;
            ++count;
            const auto& c=h.touch;
            assert(c.shield==(outcome==1)&&h.owner==a.owner&&h.victim==a.victim);
            t.push={0,0,0}; // The measured direction must win over a stale push.
            const float depth=t.receive(Slash,c.zone,strength,.6f,c.shield,int(c.right),c.foot);
            HitMark mark=HitMark::measured(c,depth);
            if(c.shield){
                assert(depth==0&&mark.zone<0&&t.bleed==0&&!HitMotion::from(t,mark).active);
                ++guards;
            }else{
                assert(depth>0&&c.zone==zone&&mark.zone==zone&&mark.side==side&&mark.foot==(zone==Leg));
                auto before=t;
                t.decay(.11f);before.decay(.11f);
                const auto q=HitMotion::from(t,mark);
                assert(q.active&&q.side==side);
                if(zone==Arm||zone==Leg)assert(q.turn*(side?1:-1)>0);
                if(zone==Leg)assert(q.shift*(side?1:-1)<0);
                if(zone==Head)assert(q.lookYaw==0&&q.pitch<0);
                assert(t.hp==before.hp&&t.hitAge==before.hitAge&&t.bleed==before.bleed);
                ++bodies;
            }
            assert(!trace.sample(a,100+i,frame,dt,h)&&!h.touch.valid());
        }
        assert(count==(outcome==2?0:1));
        if(outcome==2){++miss;assert(t.hp==100&&!HitMotion::from(t).active);}
    }
    assert(bodies==32&&guards==32&&miss==32);
    std::printf("C10 %dHz measured %d shield %d miss %d duplicate 0\n",hz,bodies,guards,miss);
}
void timing(int hz){
    float yaw=0,knee=0,look=0,arm=0;
    int count=0;
    for(int zone:{Arm,Leg,Head,Chest})for(int side:{0,1})for(float strength:{.2f,1.f}){
        Fighter f=struck(zone,side,strength);
        f.hitAge=0;
        float last=0,first=10;
        for(int i=0;i<=hz*4;i++){
            const float sec=float(i)/hz;
            f.hitAge=sec;f.speed=2;f.step=sec*6.9f;
            f.slow=fmaxf(0,3.f-sec);
            const auto p=HitMotion::from(f);
            for(int j=0;j<=64;j++)assert(p.weight(j)>=0&&p.weight(j)<=1);
            assert(p.weight(0)==1&&p.weight(19)==1);
            if(!p.active)continue;
            ++count;
            assert(fabsf(p.sink-last)<1.35f&&fabsf(p.shift)<5.0f);
            assert(fabsf(p.turn)<.34f&&fabsf(p.roll)<.30f);
            assert(p.sink>=0&&p.sink<6&&p.hand[side].down<16&&p.hand[side].down>=-2);
            if(zone==Arm){
                const int struckBone=side?8:15,oppositeBone=side?15:8;
                assert(p.weight(struckBone)>=p.weight(oppositeBone));
                if(fabsf(p.lookYaw)>.0001f)first=fminf(first,sec);
                if(strength==1&&side){
                    yaw=fmaxf(yaw,p.turn);look=fmaxf(look,p.lookYaw);arm=fmaxf(arm,p.hand[side].down);
                }
                if(sec>.95f)assert(p.hand[side].down==0);
            }
            if(zone==Leg){
                if(i==0)assert(p.sink==0&&p.shift==0&&p.hipRoll==0);
                if(sec>1&&sec<2.5f)assert(p.lookPitch==0&&p.hand[side].back==0);
                knee=fmaxf(knee,p.sink);
            }
            last=p.sink;
        }
        if(zone==Arm)assert(first>.09f&&first<.15f);
        if(zone==Leg){
            f.slow=1;f.hitAge=4.f-1.f/hz;
            assert(HitMotion::from(f).sink<.04f);
            f.hitAge=4;
        }
        assert(!HitMotion::from(f).active);
    }
    assert(yaw>.12f&&look>.43f&&arm>9&&knee>2.5f);
    std::printf("C10 %dHz %d eligible samples, peak turn %.3frad glance %.3frad weapon drop %.2fcm hip drop %.2fcm\n",
                hz,count,yaw,look,arm,knee);
}
void recovery(){
    std::ifstream input("Content/Field/Movement.bin",std::ios::binary);
    if(!input){std::puts("C10 team capture unavailable, recovery keys unverified");return;}
    std::vector<std::uint8_t> bytes(std::istreambuf_iterator<char>{input},{});
    Performance bank;assert(bank.load(bytes.data(),bytes.size()));
    int frames=0;
    for(int i=0;i<6;++i){
        Fighter f=struck(Leg,1,1);f.topple(.8f);
        f.trauma.orientation=i>=4?2:i==2?3:i==3?4:i;
        for(int j=0;j<bank.range[i].frames;++j){
            const float t=float(j)/(bank.range[i].frames-1);
            const auto& tr=f.trauma;
            f.trauma.fallTime=tr.contact+tr.settle+tr.rise*t*.999f;
            auto cue=PerformanceCue::actor(f,i%2,false,0);
            Performance::Pose pose;
            assert(cue.clip==i&&bank.sample(i,cue.phase,pose));
            assert(!HitMotion::from(f).active);
            ++frames;
        }
    }
    std::printf("C10 recovery %d keys retain the team's 6 existing takes\n",frames);
}
}
int main(){
    mirror();controlled();recovery();
    for(int hz:{30,60,120}){contact(hz);timing(hz);}
}
