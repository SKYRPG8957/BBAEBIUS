// Run in project root. CP03_MERCHANT_REFERENCE measures the original
// scene visibility rule with a fully extended carrier on the Bed cut.
#include "../Source/BBAEBIUS/ArmorerGoods.h"
#include "../Source/BBAEBIUS/ArmoryVisit.h"
#ifndef CP03_MERCHANT_REFERENCE
#define BBAEBIUS_MERCHANT_FIT_ONLY
#include "../Source/BBAEBIUS/ArmoryScene.inl"
#undef BBAEBIUS_MERCHANT_FIT_ONLY
#endif
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cmath>

namespace {
using namespace Sand;
using namespace Sand::Shop;
#define CHECK(x) do { if(!(x)){std::fprintf(stderr,"merchant line %d: %s\n",__LINE__,#x);std::exit(1);} }while(false)
void bed(){
    Visit v;v.stage=Visit::Recline;v.reach=v.blend=1;v.sold=true;v.display=Armorer::Spear;
    for(const auto stage:{Visit::Recline,Visit::Night,Visit::Dawn,Visit::Wake,Visit::SitUp,Visit::Explore,Visit::Depart}){
        v.stage=stage;
#ifdef CP03_MERCHANT_REFERENCE
        const bool visible=v.reach>.0001f;
#else
        const bool visible=Merchant::serving(v);
#endif
        CHECK(!visible);
    }
}
#ifndef CP03_MERCHANT_REFERENCE
using Pose=Merchant::Arm;
void wares(){
    using namespace Merchant;
    Mesh item,pads,fixture;
    rails(fixture);
    CHECK(fixture.size>0&&fixture.size%3==0);
    float clearance=1;
    CHECK(BarY+.126f<HalfWidth);
    for(int id=0;id<Armorer::Count;++id){
        product(item,id);
        const int count=item.size;
        displayPiece(item,pads,id);
        CHECK(item.size+pads.size==count);
        CHECK(pads.size==(id==Armorer::Sword?72:id==Armorer::Mace?36:0));
        if(!Armorer::item(id)){CHECK(!item.size);continue;}
        CHECK(item.size>0);
        float high=-1,low=2;
        for(int i=0;i<item.size;++i){
            const auto v=item.data[i].p;
            high=std::max(high,v.z);low=std::min(low,v.z);
            CHECK(std::abs(v.y)<HalfWidth&&std::abs(v.x)<.207f);
            // The large blade and the raised mace must clear both posts
            // when resting on the tray, not just the centre of the bar.
            const float y=std::abs(v.y)-BarY;
            const V off={v.x-BarX,y-cap(y,-.108f,.108f),v.z-BarZ};
            clearance=std::min(clearance,off.len()-.017f);
            for(float end:{-Spacing,Spacing}){
                const V delta={v.x-FootX,y-end,v.z-Pad},axis={BarX-FootX,0,BarZ-Pad};
                const V nearPost=delta-axis*cap(dot(delta,axis)/dot(axis,axis));
                clearance=std::min(clearance,nearPost.len()-.0135f);
            }
        }
        CHECK(low>=Pad-.0001f&&high<1.46f);
        for(int i=0;i<pads.size;++i){
            CHECK(pads.data[i].p.z>=Pad-.0001f&&pads.data[i].color==Leather);
        }
    }
    CHECK(clearance>.035f);
    std::printf("5 products, fixed supports, min sampled fitting clearance %.2f mm\n",clearance*1000);
}
void interrupts(int hz){
    const float dt=1.f/hz;
    for(const int key:{int(Right),int(Aim)}){
        for(int stop=0;stop<int(.68f*hz);++stop){
            Game g;
            Visit v;v.stage=Visit::Inspect;v.blend=v.reach=1;
            g.phase=Reward;g.wait=5;g.boutId=g.purse.paidBout=v.bout=1;
            v.position={-1.55f,0,0};v.openCatalog(g);
            v.advance(g,dt,key);
            CHECK(v.stage==Visit::Inspect&&v.display==v.wanted);
            for(int n=0;n<stop;++n){
                const int from=v.display;
                v.advance(g,dt,n%7==2?Right:0);
                if(v.display!=from)CHECK(v.reach==1&&v.stage==Visit::Inspect&&!v.sold);
            }
            const int showing=v.display;
            v.advance(g,dt,Heavy);
            CHECK(v.stage==Visit::Withdraw&&v.wanted==showing);
            float prior=v.reach;
            for(int n=0;n<hz;++n){
                v.advance(g,dt,0);
                CHECK(v.reach<=prior&&v.display==showing);
                prior=v.reach;
            }
            CHECK(!Merchant::serving(v)&&!Merchant::shutter(v)&&!g.purse.boughtBout);
            v.advance(g,dt,Shove);
            CHECK(v.stage==Visit::Approach);
        }
    }
}
void interruptedReach(int hz){
    const float dt=1.f/hz;
    float maxElbow=0,maxWrist=0;
    for(int key:{Sand::Light,Right})for(int stop=1;stop<int(.66f*hz);++stop){
        for(float side:{-1.f,1.f}){
            Game g;Visit v;v.stage=Visit::Inspect;v.blend=v.reach=1;
            g.phase=Reward;g.wait=5;g.boutId=g.purse.paidBout=v.bout=1;
            v.position={-1.55f,0,0};v.openCatalog(g);
            v.advance(g,dt,key);
            auto current=Merchant::Gesture::at(v,side);
            auto previous=Merchant::solve(v,side,0,current);
            for(int n=1;n<stop+hz*.71f;++n){
                v.advance(g,dt,n==stop?Heavy:0);
                if(!Merchant::serving(v))break;
                auto next=Merchant::Gesture::at(v,side);
                next.follow(current,dt);
                const auto after=Merchant::solve(v,side,0,next);
                maxElbow=std::max(maxElbow,(after.elbow-previous.elbow).len()/dt);
                maxWrist=std::max(maxWrist,(after.wrist-previous.wrist).len()/dt);
                previous=after;current=next;
            }
        }
    }
    CHECK(maxElbow<2.5f&&maxWrist<3.4f);
    std::printf("%d Hz interruptions; peak elbow %.2f and wrist %.2f m/s\n",hz,maxElbow,maxWrist);
}
void order(int hz,int id){
    Game g;Visit v;
    const float dt=1.f/hz;
    g.phase=Reward;g.wait=5;g.boutId=g.purse.paidBout=v.bout=1;
    g.purse.gold=200;g.series=Series::Story;
    v.enterRoom(g);v.openCatalog(g);
    v.stage=Visit::Inspect;v.blend=v.reach=1;v.display=v.wanted=id;
    bool leading=false,braced=false,released=false,closed=false,withdrawn=false;
    for(int n=0;n<3*hz;++n){
        v.advance(g,dt,n==int(hz*1.88f)?Back:n%5==0?Shove:0);
        if(v.stage==Visit::Handover){
            const Pose r=Merchant::pose(v,-1,-1),l=Merchant::pose(v,1,1);
            if(v.elapsed<.4f&&r.load>l.load+.1f)leading=true;
            if(v.push>.99f&&r.clasp<.73f&&l.clasp>.95f)braced=true;
            if(v.lift>.48f&&r.clasp<.13f&&l.clasp<.27f)released=true;
            if(v.lift==1&&r.clasp>.98f&&l.clasp>.98f)closed=true;
            CHECK(!v.lift||v.push==1);
        }
        if(v.stage==Visit::Withdraw){
            CHECK(!v.hasProduct());
            withdrawn=true;
        }
    }
    CHECK(leading&&braced&&released&&closed&&withdrawn);
    CHECK(v.sold&&v.stage==Visit::Explore&&v.canRest());
    CHECK(g.purse.tier(id)==1&&g.purse.gold==200-g.purse.price(id));
    v.position={-2.90f,.75f,0};
    v.advance(g,dt,Shove);CHECK(v.resting()&&!Merchant::serving(v));
    v.advance(g,dt,Jump);
    for(int n=0;n<2*hz;++n)v.advance(g,dt,0);
    CHECK(v.rested&&v.stage==Visit::Explore&&!v.canRest());
    v.position.y=2;v.advance(g,dt,Shove);
    bool left=false;
    for(int n=0;n<hz;++n)left|=v.advance(g,dt,0);
    CHECK(left&&v.departed&&!Merchant::serving(v));
}
void sample(Visit& v,const std::array<Pose,2>* previous,float dt,float& speed){
    for(int k=0;k<2;++k){
        const float side=k?1.f:-1.f;
        auto p=Merchant::pose(v,side,0);
        CHECK(std::isfinite(p.wrist.len()+p.elbow.len()+p.shoulder.len()));
        CHECK(std::abs((p.wrist-p.elbow).len()-Merchant::Fore)<.00002f);
        CHECK(std::abs((p.elbow-p.shoulder).len()-Merchant::Upper)<.00002f);
        CHECK(p.elbow.y*side>.22f&&p.elbow.y*side<1.02f);
        CHECK(p.wrist.z>1.065f&&p.wrist.z<1.39f&&p.elbow.z<1.46f);
        CHECK(p.clasp>=0&&p.clasp<=1);
        if(p.clasp>.99999f){
            const auto center=p.point({.013f,side*.04319f,-.073196f});
            CHECK((center-p.handle).len()<.00002f);
            CHECK(std::abs(dot(p.x,cross(p.y,p.z))-1)<.00001f);
        }
        if(previous){
            speed=std::max(speed,(p.wrist-previous->at(k).wrist).len()/dt);
            CHECK((p.elbow-previous->at(k).elbow).len()<5.f*dt);
        }
    }
}
void exercise(int hz){
    const float dt=1.f/hz;
    float speed=0;
    auto play=[&](Visit v,float seconds,int press){
        Game g;g.phase=Reward;g.wait=5;g.boutId=g.purse.paidBout=v.bout=1;g.purse.gold=200;
        if(press==Sand::Light)g.purse.gold=0;
        std::array<Pose,2> prev{};
        for(int n=0;n<=int(seconds*hz);++n){
            sample(v,n?&prev:nullptr,dt,speed);
            for(int k=0;k<2;++k)prev[k]=Merchant::pose(v,k?1.f:-1.f,0);
            v.advance(g,dt,n==0?press:0);
        }
        return v;
    };
    Visit v;v.stage=Visit::Approach;
    v=play(v,1.f,0);CHECK(v.stage==Visit::Inspect&&Merchant::serving(v));
    const auto left=Merchant::pose(v,1,0),right=Merchant::pose(v,-1,0);
    CHECK(left.clasp==1&&right.clasp==1);
    CHECK(std::abs(left.elbow.z-right.elbow.z)>.002f);
    auto next=play(v,.9f,Right);CHECK(next.display==Armorer::Mace&&next.stage==Visit::Inspect);
    auto refused=play(next,.23f,Sand::Light);CHECK(!refused.sold&&refused.denial>0);
    CHECK(Merchant::pose(refused,1,0).clasp>.98f);
    CHECK(Merchant::pose(refused,-1,0).clasp<.85f);
    auto cancel=play(next,.82f,Back);CHECK(cancel.stage==Visit::Explore&&!cancel.sold);
    auto sale=play(v,2.6f,Shove);CHECK(sale.sold&&sale.stage==Visit::Explore);
    CHECK(speed<4.5f);
    std::printf("%d Hz merchant IK, display, transfer, denial and cancel; max wrist %.3f m/s\n",hz,speed);
}
#endif
}
int main(){
    bed();
#ifndef CP03_MERCHANT_REFERENCE
    wares();
    for(int hz:{30,60,120,240})interruptedReach(hz);
    for(int hz:{30,60,120}){
        exercise(hz);
        interrupts(hz);
        for(int i=0;i<Armorer::Count;++i)if(Armorer::item(i))order(hz,i);
    }
#endif
}
