// Build with -DNOON_B01B_REFERENCE to exercise the B01 left-only arm rule.
#include "../Source/BBAEBIUS/CourtDress.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string_view>
#ifdef NOON_B01B_D02
#include "../Source/BBAEBIUS/ContactDrops.h"
#endif

#ifdef NOON_B01B_REFERENCE
namespace Sand {
// Head, left forearm, two legs and one uncut right forearm.
// These five slots must match Armory.inl::Separate's parent-relative cuts.
struct ImpactSite {
    static constexpr int RightLeg=4,Count=5;
    const char* bone;
    int slot;
    static constexpr ImpactSite select(int zone,bool right){
        if(zone==Arm)return {"lowerarm_l",Arm};
        if(zone==Leg)return right?ImpactSite{"calf_r",RightLeg}:ImpactSite{"calf_l",Leg};
        if(zone==Head)return {"head",Head};
        return {nullptr,Chest};
    }
    template<typename Source> const Source* cut(const Source (&sites)[Count])const{
        return slot>=0&&!sites[slot].Parent.IsNone()?&sites[slot]:nullptr;
    }
};
}
#else
#define BBAEBIUS_IMPACT_ORIGIN_ONLY
#include "../Source/BBAEBIUS/Performer.inl"
#undef BBAEBIUS_IMPACT_ORIGIN_ONLY
#endif

namespace {
using namespace Sand;
#define REQUIRE(x) do { if(!(x)){std::fprintf(stderr,"impact socket line %d: %s\n",__LINE__,#x);std::exit(1);} } while(false)
struct Name {
    const char* bone=nullptr;
    bool IsNone()const{return !bone;}
};
struct Mark { Name Parent; V relative; };
struct Rig {
    Mark wounds[ImpactSite::Count]{};
    V root,axis;
    float motion=0;
    V world(V p)const{return root+axis*p.x+axis.right()*p.y+Up*p.z;}
    V socket(std::string_view bone)const{
        // Measured SK_Minwoo bind positions in metres. Deliberately move
        // each parent and child by different amounts on a turning body.
        if(bone=="lowerarm_l")return world({-.033f+motion,-.321f,1.052f});
        if(bone=="lowerarm_r")return world({-.033f-motion,.321f,1.052f});
        if(bone=="calf_l")return world({.034f-motion,-.143f,.487f});
        if(bone=="calf_r")return world({.034f+motion,.143f,.487f});
        if(bone=="head")return world({0,0,1.548f+motion});
        if(bone=="neck_01")return world({0,0,1.412f+motion});
        if(bone=="clavicle_l")return world({.021f,-.032f,1.392f+motion});
        if(bone=="Pelvis")return world({0,0,.882f+motion*.2f});
        std::abort();
    }
    V from(const Mark& m)const{
        return socket(m.Parent.bone)+axis*m.relative.x+axis.right()*m.relative.y+Up*m.relative.z;
    }
    V hit(int zone,bool right)const{
        const auto selected=ImpactSite::select(zone,right);
        if(const auto* cut=selected.cut(wounds))return from(*cut);
        if(!selected.bone)return world({.155f,0,1.259f});
        return socket(selected.bone)+(zone==Head?axis*.085f:V{});
    }
};

void scenario(int hz){
    int count=0;
    float rightError=0,cutError=0,otherError=0;
    for(int fighter=0;fighter<2;++fighter)for(int frame=0;frame<=2*hz;++frame){
        const float t=frame/float(hz);
        Rig a;
        a.axis=dir(Tau*(t*.5f+fighter*.5f));
        a.root={2+t,float(fighter)*6-3,.2f*sinf(t*Tau)};
        a.motion=.12f*sinf(t*Tau*2);
        auto same=[&](V actual,V expected,float& worst){
            const float distance=(actual-expected).len();REQUIRE(std::isfinite(distance));
            worst=fmaxf(worst,distance);++count;
        };
        same(a.hit(Arm,false),a.socket("lowerarm_l"),otherError);
        same(a.hit(Arm,true),a.socket("lowerarm_r"),rightError);
        same(a.hit(Leg,false),a.socket("calf_l"),otherError);
        same(a.hit(Leg,true),a.socket("calf_r"),otherError);
        same(a.hit(Head,true),a.socket("head")+a.axis*.085f,otherError);
        // Only the left upper arm can currently separate. A right wound
        // must follow the right forearm even after a second impact.
        a.wounds[Arm]={{"clavicle_l"},{-.017f,-.207f,-.043f}};
        same(a.hit(Arm,true),a.socket("lowerarm_r"),cutError);
        same(a.hit(Arm,false),a.from(a.wounds[Arm]),otherError);
        a.wounds[4]={{"calf_r"},{-.034f,0,-.375f}};
        same(a.hit(Leg,true),a.from(a.wounds[4]),otherError);
        same(a.hit(Leg,false),a.socket("calf_l"),otherError);
        a.wounds[Leg]={{"calf_l"},{-.034f,0,-.375f}};
        same(a.hit(Leg,false),a.from(a.wounds[Leg]),otherError);
        // Both thigh sites share a parent, but never the local offset.
        a.wounds[Leg]={{"Pelvis"},{-.004f,-.143f,-.016f}};
        a.wounds[4]={{"Pelvis"},{-.004f,.143f,-.016f}};
        a.wounds[Head]={{"neck_01"},{0,0,.136f}};
        for(bool right:{false,true}){
            same(a.hit(Leg,right),a.from(a.wounds[right?4:Leg]),otherError);
            same(a.hit(Head,right),a.from(a.wounds[Head]),otherError);
            same(a.hit(Chest,right),a.world({.155f,0,1.259f}),otherError);
        }
        same(a.hit(Arm,true),a.socket("lowerarm_r"),cutError);
        same(a.hit(Arm,false),a.from(a.wounds[Arm]),otherError);
        // Fresh round, all parent bindings gone.
        for(auto& mark:a.wounds)mark=Mark{};
        same(a.hit(Arm,false),a.socket("lowerarm_l"),otherError);
        same(a.hit(Leg,true),a.socket("calf_r"),otherError);
        same(a.hit(Arm,true),a.socket("lowerarm_r"),rightError);
    }
    std::printf("%d Hz n=%d arm=%.3f mm after cut=%.3f mm other=%.3f mm\n",
        hz,count,rightError*1000,cutError*1000,otherError*1000);
    REQUIRE(rightError<1.e-5f&&cutError<1.e-5f&&otherError<1.e-5f);
}
#if defined(NOON_B01B_D02)
// Optional joint run once D02 is in the same checkout. This checks the
// caller's side bit as well as the selected bone on both roster entries.
void fromDrops(int hz){
    int calls=0;
    for(bool player:{false,true})for(bool right:{false,true}){
        Game g;
        auto& actor=player?g.a:g.b;
        actor.hp=300;
        actor.receive(Slash,Arm,1,.4f,false,int(right));
        REQUIRE(!actor.severed&&actor.bleed>0);
        ContactDrops drops;
        Rig rig;
        const int initial=calls;
        for(int i=0;i<hz;++i){
            const float dt=1.f/hz;
            rig.axis=dir(Tau*i/hz);
            rig.root={i*dt,player?1.f:-1.f,0};
            rig.motion=.15f*sinf(Tau*i/hz);
            if(i==hz/2)actor.receive(Swing,Chest,1,0);
            g.dripFrom(actor,dt);
            drops.align(g,dt,0,[&](const Fighter& target,int zone,bool side){
                REQUIRE(&target==&actor&&zone==Arm&&side==right);
                ++calls;
                auto p=rig.hit(zone,side);
                REQUIRE((p-rig.socket(right?"lowerarm_r":"lowerarm_l")).len()<1.e-5f);
                return p;
            });
        }
        REQUIRE(calls>initial&&calls-initial==g.count);
    }
    std::printf("D02 %d Hz, %d moving forearm outlets\n",hz,calls);
}
#endif
}
int main(){
    for(int hz:{30,60,120}){
        scenario(hz);
#ifdef NOON_B01B_D02
        fromDrops(hz);
#endif
    }
#ifndef NOON_B01B_REFERENCE
    Rig a;for(int z:{-1,4,5,255})REQUIRE(!ImpactSite::select(z,true).cut(a.wounds)&&!ImpactSite::select(z,false).bone);
#endif
}
