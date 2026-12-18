#include "../Source/BBAEBIUS/GladiatorGear.h"
#define BBAEBIUS_SHIELD_SUPPORT_ONLY
#include "../Source/BBAEBIUS/ShieldBody.inl"
#undef BBAEBIUS_SHIELD_SUPPORT_ONLY
#include <algorithm>
#include <cassert>
#include <cstdio>

namespace {
using namespace Sand;
struct Options { int PositionIterations=8,VelocityIterations=2,ProjectionIterations=1; };
struct Body {
    bool local=false;
    int p=8,v=2,r=1;
    int GetPositionSolverIterationCount()const{return local?p:-1;}
    int GetVelocitySolverIterationCount()const{return local?v:-1;}
    int GetProjectionSolverIterationCount()const{return local?r:-1;}
    void SetPositionSolverIterationCount(unsigned char n){p=n;}
    void SetVelocitySolverIterationCount(unsigned char n){v=n;}
    void SetProjectionSolverIterationCount(unsigned char n){r=n;}
    void SetOverrideIterationCounts(bool value){local=value;}
};
void tuning(){
    Body a,b,c;
    FShieldSupport::Settle(a,Options{});
    assert(a.local&&a.p==12&&a.v==4&&a.r==1);
    b.local=true;b.p=18;b.r=3;
    FShieldSupport::Settle(b,Options{15,6,1});
    assert(b.p==18&&b.v==6&&b.r==3);
    FShieldSupport::Settle(c,Options{256,6,1});
    assert(!c.local&&c.p==8&&c.v==2&&c.r==1);
}
void audit(School kind){
    Mesh m;secondaryGear(m,kind,-1,false);
    ShieldHull old;old.fit(m);
    ShieldHull next=old;
    FShieldSupport::Complete(next,m,kind,false);
    assert(next.points.size()>=old.points.size()&&next.points.size()<550);
    std::vector<V> vertices;
    for(int i=0;i<m.size;++i)vertices.push_back(m.data[i].p);
    auto less=[](V a,V b){return a.x!=b.x?a.x<b.x:a.y!=b.y?a.y<b.y:a.z<b.z;};
    std::sort(vertices.begin(),vertices.end(),less);
    vertices.erase(std::unique(vertices.begin(),vertices.end(),[](V a,V b){
        return a.x==b.x&&a.y==b.y&&a.z==b.z;
    }),vertices.end());
    for(V p:next.points)assert(std::binary_search(vertices.begin(),vertices.end(),p,less));
    int checked=0;
    float worst=0,prior=0,grip=0,priorGrip=0;
    for(int az=0;az<108;++az)for(int el=-90;el<=90;++el){
        const float phi=Tau*el/360.f;
        const V axis=dir(Tau*az/108.f)*cosf(phi)+Up*sinf(phi);
        float floor=1e6f;
        for(auto p:vertices)floor=fminf(floor,dot(p,axis));
        const float was=old.minHeight(axis)-floor,now=next.minHeight(axis)-floor;
        assert(now>-.00001f&&now<=was+.00001f);
        prior=fmaxf(prior,was);worst=fmaxf(worst,now);
        if(axis.z>.70f){
            priorGrip=fmaxf(priorGrip,was);
            grip=fmaxf(grip,now);
        }
        ++checked;
    }
    assert(checked==19548&&worst<.0015f&&grip<.00045f);
    if(kind==School::Open||kind==School::Murmillo)assert(grip<priorGrip*.6f);
    std::printf("Shield %d: %d axes. Max %.3f -> %.3f mm, grip down %.3f -> %.3f mm, hull %zu -> %zu\n",
        int(kind),checked,1000*prior,1000*worst,1000*priorGrip,1000*grip,old.points.size(),next.points.size());
}
}
int main(){
    tuning();
    for(auto kind:{School::Open,School::Murmillo,School::Secutor,School::Hoplomachus})audit(kind);
}
