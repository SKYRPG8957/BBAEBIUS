#include "../Source/BBAEBIUS/StrikePath.h"
#include <cassert>
#include <cstdio>
#include <limits>
#include <initializer_list>
#include <utility>

using namespace Sand;
namespace {
using Path=StrikePath;
using Frame=Path::Frame;
using Action=Path::Action;
using Kind=Path::Kind;
using HitEvent=Path::Hit;
Action attack(){
    Action a;a.bout=5;a.swing=1;a.owner=0;a.victim=1;a.active=true;a.power=.7f;
    return a;
}
void add(Frame& f,V p,float r,int zone=Chest,int bone=2,bool shield=false){
    assert(f.rig.count<24);
    f.rig.body[f.rig.count++]={{p,p,r},bone,zone,bone==8||bone==11,bone==11,shield};
}
Frame cut(float y,float z=1.2f,float x=0){
    Frame f;f.hand={x,y,z};
    f.rig.blade={{x+.12f,y,z},{x+1.1f,y,z},.025f};
    return f;
}
void check(const HitEvent& h){
    assert(h.touch.valid()&&h.seconds>=0&&h.touch.velocity>0&&h.touch.closing>0);
    assert(std::fabs(h.touch.normal.len()-1)<.001f);
    assert(h.angle>=0&&h.angle<1.571f&&h.force>0&&h.force<=1);
    assert(h.touch.blade>=0&&h.touch.blade<=1);
    assert(std::fabs((h.bladeVelocity-h.bodyVelocity-h.touch.relative).len())<.002f);
}
HitEvent pass(int hz,int mode,bool reverse=false){
    Path path;Action a=attack();
    a.slide=mode==1;a.air=mode==2;a.thrust=mode==3;
    a.guarding=mode==4||mode==5||mode==6;a.parry=mode==5;
    Frame last;int hits=0;
    HitEvent saved;
    for(int i=0;i<=hz/5;i++){
        const float t=i*.1f*(10.f/hz),lateral=(reverse?-1.f:1.f)*(8*t-.8f);
        Frame f=cut(lateral);
        if(mode==1)f=cut(lateral,.26f);
        if(mode==2)f=cut(0,2.4f-7*t);
        if(mode==3)f=cut(0,1.2f,-.85f+6*t);
        add(f,{.8f,0,1.2f},.16f);
        add(f,{.87f,.01f,1.71f},.115f,Head,4);
        add(f,{.83f,0,.26f},.085f,Leg,11);
        add(f,{.72f,reverse?.36f:-.36f,1.2f},.073f,Arm,8);
        if(a.guarding)add(f,{.76f,-.57f,mode==6?1.8f:1.2f},.07f,Arm,-3,true);
        if(i%2)std::swap(f.rig.body[0],f.rig.body[2]);
        if(i){
            HitEvent h;
            if(path.sample(a,last,f,1.f/hz,h)){
                check(h);saved=h;saved.seconds+=(i-1.f)/hz;++hits;
                assert(!path.sample(a,last,f,1.f/hz,h)&&!h.touch.valid());
            }
        }
        last=f;
    }
    assert(hits==1);
    return saved;
}
void identity(){
    auto a=attack();
    Path path;HitEvent h;
    Frame x=cut(-.4f),y=cut(.4f);
    for(auto p:{&x,&y})add(*p,{.82f,0,1.2f},.09f);
    auto run=[&](){return path.sample(a,x,y,.08f,h);};
    a.active=false;assert(!run());a.active=true;
    a.victim=0;assert(!run());a.victim=1;
    assert(run()&&h.touch.zone==Chest&&!h.touch.shield);
    assert(!run());a.victim=2;assert(run());a.victim=1;assert(!run());
    a.swing++;assert(run());a.swing--;assert(!run());
    ++a.bout;assert(run());path.reset();assert(run());
    ++a.swing;
    y.rig.count=0;assert(!run());
    y.rig.count=1;y.rig.body[0].bone=4;assert(!run());
    y.rig.body[0]=x.rig.body[0];
    y.rig.count=25;assert(!run());y.rig.count=1;
    y.rig.extras=3;assert(!run());y.rig.extras=0;
    assert(!path.sample(a,x,y,0,h)&&!path.sample(a,x,y,.3f,h));
    y.hand.x=9;assert(!run());y.hand.x=0;
    auto malformed=y;
    malformed.rig.blade.b.z=std::numeric_limits<float>::quiet_NaN();
    assert(!path.sample(a,x,malformed,.08f,h));
    x.hand.z=y.hand.z=100;assert(!run()); // remote weapon without a hand
    x=cut(-.4f);y=cut(.4f);
    for(auto p:{&x,&y})add(*p,{.82f,0,1.2f},.09f);
    y.rig.blade.b.x+=.7f;assert(!run()); // weapon swap
    y=cut(.4f);add(y,{.82f,0,1.2f},.09f);
    a.guarding=true;add(y,{.82f,-.2f,1.2f},.08f,Arm,-2,true);
    assert(!run()); // no last pose for a newly attached shield
    a.guarding=false;
    for(unsigned i=1;i<=16;++i){a.victim=i;assert(run());}
    a.victim=17;assert(!run());a.victim=1;assert(!run());
}
void arcAndGuard(){
    auto a=attack();Path path;HitEvent h;
    Frame x,y;
    x.hand=y.hand={0,0,1};
    x.rig.blade={x.hand+dir(-.8f)*.15f,x.hand+dir(-.8f),.013f};
    y.rig.blade={y.hand+dir(.8f)*.15f,y.hand+dir(.8f),.013f};
    auto run=[&](){return path.sample(a,x,y,.065f,h);};
    for(auto p:{&x,&y})add(*p,{.99f,0,1},.025f);
    // Both endpoints and their straight chord miss the target at the outer arc.
    assert(run()&&h.touch.blade>.92f&&h.touch.zone==Chest);check(h);
    ++a.swing;
    x=cut(-.5f);y=cut(.5f);
    for(auto p:{&x,&y}){
        add(*p,{.78f,0,1.2f},.10f);
        add(*p,{.78f,0,1.2f},.10f,Arm,-4,true);
    }
    a.guarding=true;assert(run()&&h.kind==Kind::Guard&&h.touch.shield);
    a.guarding=false;++a.swing;assert(run()&&!h.touch.shield);
    // Contact with the torso strictly before a shield behind it wins.
    ++a.swing;a.guarding=true;
    for(auto p:{&x,&y})p->rig.body[1].axis={{.78f,.3f,1},{.78f,.3f,1.4f},.06f};
    assert(run()&&h.touch.zone==Chest&&!h.touch.shield);
    ++a.swing;
    x=cut(-.3f);y=cut(.3f);
    for(auto p:{&x,&y}){
        p->rig.blade.a.z=p->rig.blade.b.z=1.53f;
        p->rig.extras=1;p->rig.extra[0]={p->hand+V{.69f,0,0},p->hand+V{.96f,0,0},.016f};
        add(*p,{.86f,0,1.2f},.025f);
    }
    assert(run()&&h.piece==1);
    ++a.swing;
    x.rig.extras=y.rig.extras=0;
    assert(!run()); // airborne or sliding alone never selects a target
    a.air=a.slide=true;assert(!run());
    x=cut(-.6f);y=cut(.6f);
    for(auto p:{&x,&y})add(*p,{.02f,0,1.2f},.02f);
    assert(!run()); // through the hand but behind the edge
    x=cut(0);y=cut(.4f);
    for(auto p:{&x,&y})add(*p,{.7f,0,1.2f},.09f);
    assert(!run()); // moving away from pre-existing overlap
}
void kitShapes(){
    for(auto school:{School::Open,School::Murmillo,School::Thraex,School::Hoplomachus,
                    School::Retiarius,School::Secutor,School::Slinger}){
        for(bool mace:{false,true}){
            Path path;Action a=attack();HitEvent h;
            Frame x,y;
            FallingBlade::weapon(x.rig,school,mace);
            y=x;
            const float reach=x.rig.blade.b.z;
            for(auto p:{&x,&y}){
                p->hand={0,p==&x?-.4f:.4f,0};
                for(int i=0;i<=p->rig.extras;i++){
                    auto& blade=i?p->rig.extra[i-1]:p->rig.blade;
                    blade.a=blade.a+p->hand;blade.b=blade.b+p->hand;
                }
                add(*p,{0,0,reach-.025f},.043f,Head,4);
            }
            const bool found=path.sample(a,x,y,.05f,h);
            assert(found==(school!=School::Slinger));
            if(found){
                check(h);assert(h.touch.zone==Head);
                // The leading outer fork passes within reach before the centre.
                assert(h.piece==(school==School::Retiarius?2:0));
            }
        }
    }
}
void relativeMotion(){
    Dice random;
    for(int n=0;n<1500;n++){
        Path path;auto a=attack();HitEvent h;
        const float yaw=random.roll()*Tau;
        const V along=dir(yaw),across=along.right();
        const V offset{random.roll()*100-50,random.roll()*100-50,.8f+random.roll()};
        const float u=.21f+random.roll()*.6f;
        const float radius=.008f+.15f*random.roll();
        Frame x,y;
        x.hand=offset-across*.45f;y.hand=offset+across*.45f;
        for(auto p:{&x,&y})p->rig.blade={p->hand+along*.1f,p->hand+along,.013f};
        add(x,offset+along*u+across*.13f,radius);
        add(y,offset+along*u-across*.13f,radius);
        assert(path.sample(a,x,y,.05f,h));check(h);
        assert(std::fabs(h.touch.time-(.58f-radius-.013f)/1.16f)<.0001f);
        assert(std::fabs(h.touch.velocity-23.2f)<.003f);
        assert(std::fabs(h.touch.blade-(u-.1f)/.9f)<.001f);
        assert(h.angle<.01f);
        ++a.swing;
        for(auto p:{&x,&y}){
            auto& axis=p->rig.body[0].axis;
            axis.a.z+=radius+.014f;axis.b=axis.a;
        }
        assert(!path.sample(a,x,y,.05f,h));
    }
}
}
int main(){
    identity();arcAndGuard();kitShapes();relativeMotion();
    for(int hz:{30,60,120}){
        const auto arm=pass(hz,0),leg=pass(hz,1),head=pass(hz,2),point=pass(hz,3);
        assert(arm.kind==Kind::SideCut&&arm.touch.zone==Arm&&arm.touch.right);
        assert(pass(hz,0,true).touch.zone==Arm);
        assert(leg.kind==Kind::LowSweep&&leg.touch.zone==Leg&&leg.touch.foot);
        assert(head.kind==Kind::Overhead&&head.touch.zone==Head);
        assert(point.kind==Kind::Thrust&&point.touch.zone==Chest);
        assert(pass(hz,4).kind==Kind::Guard&&pass(hz,5).kind==Kind::Parry);
        assert(pass(hz,6).kind==Kind::SideCut);
        assert(std::fabs(arm.seconds-.04275f)<.0001f);
        std::printf("C03 %d Hz arm/leg/head/thrust %.3f %.3f %.3f %.3f ms, guard, parry, unique\n",
            hz,arm.seconds*1000,leg.seconds*1000,head.seconds*1000,point.seconds*1000);
    }
    std::puts("C03 1500 moving crossings + 1500 near misses and curved edge passed");
}
