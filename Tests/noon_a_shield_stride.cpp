#include "../Source/BBAEBIUS/GladiatorGear.h"
#define BBAEBIUS_SHIELD_SUPPORT_ONLY
#include "../Source/BBAEBIUS/ShieldBody.inl"
#undef BBAEBIUS_SHIELD_SUPPORT_ONLY
#include <cassert>
#include <cstdio>
#include <limits>
using namespace Sand;
namespace {
using S=FShieldStride;
struct Block {
    S::Board board;
    V half{.24f,.325f,.03f},velocity{},spin{};
    explicit Block(float mass=4.35f,float z=.05f){
        board.mass=mass;
        board.massFrame.origin={0,0,z};
        board.inertia={(sq(half.y)+sq(half.z))*mass/3,
                       (sq(half.x)+sq(half.z))*mass/3,(sq(half.x)+sq(half.y))*mass/3};
    }
    S::Surface nearest(V p)const{
        const auto& a=board.massFrame;
        const V q=a.point(p);
        const V s=S::place(a,{cap(q.x,-half.x,half.x),cap(q.y,-half.y,half.y),cap(q.z,-half.z,half.z)});
        return {(s-p).len(),s};
    }
    V speed(V p)const{return velocity+cross(spin,p-board.massFrame.origin);}
    S::Hit step(S& track,const S::Pose& was,const S::Pose& now,float dt)const{
        return track.step(was,now,board,dt,[&](V p){return nearest(p);},[&](V p){return speed(p);});
    }
};
S::Pose feet(float x,int mask=1,float z=.045f,float y=.038f){
    S::Pose p;
    for(int i=0;i<2;++i)if(mask&(1<<i))
        p.add(Fighter{},i,{x-.15f,y,z},{x,y,z},{x-.12f,y,z+.035f},{x-.10f,y,z+.435f});
    return p;
}
struct Trial { float impulse=0,time=0;int count=0; };
Trial run(int hz,float mass,bool shin,bool moving,int mask){
    const float dt=1.f/hz;
    Block b(mass,shin?.180f:.05f);
    S track;
    S::Pose was{};
    Trial result;
    for(int i=0;i<=hz;++i){
        const float t=i*dt;
        if(moving){
            b.velocity={.26f,.014f,0};b.spin={0,0,.44f};
            b.board.massFrame.origin={.26f*t,.014f*t,shin?.18f:.05f};
            b.board.massFrame.x=dir(.44f*t);b.board.massFrame.y=dir(.44f*t+Tau*.25f);
        }
        const auto now=feet(-.64f+1.65f*t,mask);
        const auto hit=b.step(track,was,now,dt);
        was=now;
        if(hit.site<0)continue;
        const int site=hit.site%S::Sites;
        assert(site==(shin?3:1)&&hit.impulse.x>0&&hit.impulse.z==0);
        assert(hit.site/S::Sites==(mask==2?1:0));
        const auto j=hit.impulse;
        const float inv=b.board.inverse(hit.point,j.unit());
        const float gained=dot(j,b.speed(hit.point))+.5f*dot(j,j)*inv;
        const float lost=1.65f*j.x-.5f*dot(j,j)/(shin?3.2f:2.6f);
        assert(gained<=lost+.0001f&&j.len()<=mass*1.75f+.0001f);
        assert(track.repeated(4+hit.site/S::Sites)&&!track.repeated(1));
        ++result.count;result.impulse+=j.len();result.time=(i-1+hit.time)*dt;
    }
    assert(result.count==1&&result.impulse>.08f);
    return result;
}
// Along the support vertex's outward normal, the nearest point on
// the entire issued convex hull is exactly that vertex.
void issued(){
    for(auto school:{School::Open,School::Murmillo,School::Secutor,School::Thraex,School::Hoplomachus}){
        Mesh model;
        secondaryGear(model,school,-1,false);
        ShieldHull hull;
        FShieldSupport::Released(hull,model,school,false);
        assert(!hull.points.empty());
        const V forward=V{1,.27f,.15f}.unit();
        V point=hull.points.front();
        for(V v:hull.points)if(dot(v,forward)<dot(point,forward))point=v;
        const float kg=FShieldSupport::Rails(school)?7.9f:4.35f;
        const Block b(kg,0);
        S stride;
        S::Pose last{};
        int kicks=0;
        for(int i=0;i<9;++i){
            S::Pose now{};
            now.p[1]=point-forward*(.10f-.01f*i);now.mask=2;
            const auto hit=stride.step(last,now,b.board,1.f/60,[&](V p){
                return S::Surface{(p-point).len(),point};
            },[](V){return V{};});
            if(hit.site>=0){
                assert(hit.site==1&&(hit.point-point).len()<.00001f);
                assert(dot(hit.impulse,forward)>0&&hit.impulse.z==0);
                ++kicks;
            }
            last=now;
        }
        assert(kicks==1);
    }
}
void independent(){
    // Two shields 12 cm apart must not share one foot-wide cooldown.
    Block a,b;b.board.massFrame.origin.x=.12f;
    S track[2];int contacts[2]{};S::Pose was{};
    for(int i=0;i<120;++i){
        const auto now=feet(-.65f+1.25f*i/120);
        contacts[0]+=a.step(track[0],was,now,1.f/120).site>=0;
        contacts[1]+=b.step(track[1],was,now,1.f/120).site>=0;
        was=now;
    }
    assert(contacts[0]==1&&contacts[1]==1);
}
void continuous(){
    for(int hz:{30,60,120}){
        const float dt=1.f/hz;
        Block b;
        S sensor;S::Pose was{};
        int kicks=0;
        for(int i=0;i<3*hz;++i){
            const float t=i*dt;
            const float x=t<.25f?-.42f+t*.6f:t<1.5f?-.285f+.010f*sinf(t*46):
                t<1.80f?-.285f-(t-1.50f)*.7f:-.495f+(t-1.80f)*1.2f;
            const auto now=feet(x,3);
            kicks+=b.step(sensor,was,now,dt).site>=0;
            if(t>=.3f&&t<1.5f)assert(kicks==1);
            was=now;
        }
        assert(kicks==2);
    }
}
void exclusion(){
    Fighter f;
    for(int i=0;i<2;++i){
        auto allowed=[&]{return S::Pose::allowed(f,i);};
        f={};assert(allowed());f.mounted=true;assert(!allowed());
        f={};f.hp=0;assert(!allowed());
        f={};f.headLost=true;assert(!allowed());
        f={};f.legLost=true;assert(allowed()==bool(i));
        f.bothLegsLost=true;assert(!allowed());
        f={};f.ankle=true;f.rightFoot=i!=0;assert(!allowed());
        f.rightFoot=!f.rightFoot;assert(allowed());
    }
    Block b;S track;S::Pose p=feet(-.30f);
    for(int i=0;i<240;++i){
        b.board.massFrame.origin.x=.04f*sinf(.14f*i);
        b.velocity.x=.336f*cosf(.14f*i);
        assert(b.step(track,p,p,1.f/60).site<0);
    }
    auto other=feet(-.275f);
    assert(b.step(track,p,other,.25f).site<0&&!track.ready);
    assert(b.step(track,p,other,.01f).site<0); // new body
    b.board.inertia.x=std::numeric_limits<float>::quiet_NaN();
    assert(b.step(track,p,other,.01f).site<0&&!track.ready);
    b=Block{};
    assert(b.step(track,p,p,.01f).site<0);
    b.velocity={4,0,0};
    assert(b.step(track,p,other,.01f).site<0); // departing faster
    assert(b.step(track,other,feet(.60f),.01f).site<0); // teleport
    assert(b.step(track,other,{},.01f).site<0&&!track.ready);
}
}
int main(){
    float worst=0;
    for(float mass:{.75f,4.35f,7.9f})for(bool high:{false,true})
    for(bool moving:{false,true})for(int mask:{1,2,3}){
        const auto a=run(30,mass,high,moving,mask),b=run(60,mass,high,moving,mask),c=run(120,mass,high,moving,mask);
        worst=fmaxf(worst,fmaxf(fabsf(a.impulse-c.impulse),fabsf(b.impulse-c.impulse))/c.impulse);
        assert(fabsf(a.time-c.time)<.002f&&fabsf(b.time-c.time)<.002f);
    }
    assert(worst<.01f);
    std::printf("108 sweeps, single contact, worst relative impulse delta %.4f%%\n",100*worst);
    issued();independent();continuous();exclusion();
}
