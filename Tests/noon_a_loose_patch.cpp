#define BBAEBIUS_NECK_GEOMETRY_ONLY
#include "../Source/BBAEBIUS/Performer.inl"
#undef BBAEBIUS_NECK_GEOMETRY_ONLY
#include <cassert>
#include <cstdio>
#include <initializer_list>
#include <limits>

using namespace Sand;
using Change=LooseCut::Change;
namespace {
struct Pose {
    V translation;
    float a;
    V turn(V p)const{
        return {cosf(a)*p.x+sinf(a)*p.z,p.y,-sinf(a)*p.x+cosf(a)*p.z};
    }
    V point(V p)const{return turn(p)+translation;}
};

void moving(int zone,bool ankle){
    // Rigid movement between the HUD's sample and a displayed physics
    // frame. The same local patch has to match a fresh world evaluation.
    const V p{-.046f,.025f,-.173f},n=V{.21f,.43f,-.78f}.unit(),x=cross(n,Up).unit();
    const Pose initial{{.44f,.99f,.57f},.22f};
    LooseCut clock;
    Mesh local;
    assert(clock.prepare(local,false,p,n,x,zone,.23f,ankle)==Change::Upload);
    clock.painted=.23f;
    const int vertices=local.size;
    assert(vertices>0&&vertices%3==0);
    for(const Pose frame:{initial,Pose{{.51f,1.02f,.61f},.54f},Pose{{.43f,.97f,.92f},1.04f}}){
        Mesh world;
        assert(WoundSurface::append(world,frame.point(p),frame.turn(n),frame.turn(x),zone,
            .23f,ankle,WoundSurface::radius(zone,ankle),true,true));
        assert(world.size==vertices);
        float stale=0;
        for(int i=0;i<vertices;++i){
            const auto& u=local.data[i];const auto& w=world.data[i];
            assert((frame.point(u.p)-w.p).len()<.000005f);
            assert((frame.turn(u.n)-w.n).len()<.000005f&&u.color==w.color);
            stale=fmaxf(stale,(initial.point(u.p)-w.p).len());
        }
        if(frame.a!=initial.a)assert(stale>.02f);
    }
    // Reusing cached colours must not touch another actor's shared buffer.
    Mesh scratch;
    scratch.put(Up,n,Gold);
    assert(clock.prepare(scratch,true,p,n,x,zone,.23f,ankle)==Change::Reuse);
    assert(scratch.size==1&&scratch.data[0].color==Gold);
    assert(clock.prepare(scratch,false,p,n,x,zone,.23f,ankle)==Change::Upload);
    assert(scratch.size==vertices);
    assert(clock.prepare(scratch,true,p,n,x,zone,0.f,ankle)==Change::Upload);
    assert(clock.prepare(scratch,false,p,n,n,zone,0.f,ankle)==Change::Fallback&&scratch.size==0);
}
void drying(int hz){
    Mesh m;
    LooseCut clock;
    int updated=0,reused=0;
    for(int i=0;i<=30*hz;++i){
        const float t=float(i)/hz;
        auto action=clock.prepare(m,i>0,{},Up,{1,0,0},Arm,t,false);
        assert(action!=Change::Fallback);
        if(action==Change::Upload){++updated;clock.painted=t;}else ++reused;
        assert(fabsf(LooseCut::wet(clock.painted)-LooseCut::wet(t))<1.f/96.f);
    }
    assert(clock.painted==30.f&&updated<97&&reused>8*updated);
    assert(clock.prepare(m,true,{},Up,{1,0,0},Arm,30,false)==Change::Reuse);
    assert(clock.prepare(m,true,{},Up,{1,0,0},Arm,-1,false)==Change::Fallback);
    const float nan=std::numeric_limits<float>::quiet_NaN();
    assert(clock.prepare(m,true,{},Up,{1,0,0},Arm,nan,false)==Change::Fallback);
    std::printf("%d Hz, %d uploads, %d reused frames in 30 s\n",hz,updated,reused);
}
}
int main(){
    moving(Arm,false);moving(Leg,false);moving(Leg,true);moving(Head,false);
    for(int rate:{30,60,120})drying(rate);
}
