// Same atlas coordinates as the runtime. Define NOON_B01A_REFERENCE for
// the CP01 cheek patch and uncorrected rear skull in a checkout without UE.
#include "../Source/BBAEBIUS/CourtDress.h"
#include "../Source/BBAEBIUS/CourtPerformance.h"
#ifndef NOON_B01A_REFERENCE
#define BBAEBIUS_COURT_SKIN_ONLY
#include "../Source/BBAEBIUS/CourtPerformance.inl"
#undef BBAEBIUS_COURT_SKIN_ONLY
#endif
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace {
using namespace Sand;
using Throat=Court::Throat;
#define CHECK(x) do { if(!(x)){std::fprintf(stderr,"royal atlas %d: %s\n",__LINE__,#x);std::exit(1);} }while(false)
struct Model {
    std::vector<V> v,uv;
    std::vector<int> faces;
    bool load(){
        auto* f=std::fopen("Content/Field/Heads.bin","rb");
        if(!f)return false;
        for(int j=0;j<6;++j){
            int n[2];CHECK(std::fread(n,4,2,f)==2);
            CHECK(n[0]>507&&n[0]<4096&&n[1]>0&&n[1]<8192);
            v.resize(n[0]);uv.resize(n[0]);faces.resize(3*n[1]);
            for(int i=0;i<n[0];++i){
                float a[5];CHECK(std::fread(a,4,5,f)==5);
                v[i]=V{a[0],a[1],a[2]}*.01f;uv[i]={a[3],a[4],0};
            }
            CHECK(std::fread(faces.data(),4,faces.size(),f)==faces.size());
        }
        std::fclose(f);return true;
    }
    void fixture(){
        v.resize(507);uv.resize(507);
        uv[123]={.751f,.757f,0};uv[234]={.738f,.735f,0};
        uv[454]={.936f,.735f,0};uv[152]={.842f,.935f,0};
        v[152]={.096f,-.004f,-.082f};
        // Miniature underside, with the old rear-scalp coordinates.
        for(float radius:{.03f,.07f})for(int i=0;i<Throat::Sides;++i){
            const auto d=dir(Tau*i/Throat::Sides);
            v.push_back(d*radius+V{.005f,0,-.06f-.015f*d.x});
            uv.push_back({.838f+.025f*d.y,.532f,0});
        }
        for(int i=0;i<Throat::Sides;++i){
            const int a=507+i,b=507+(i+1)%Throat::Sides,c=a+Throat::Sides,d=b+Throat::Sides;
            faces.insert(faces.end(),{a,b,c,b,d,c});
        }
    }
};
float dx(V p){return p.x*1536-1024;}
float dy(V p){return p.y*1024-512;}
float pixels(V p){return std::hypot(p.x*1536,p.y*1024);}
void run(bool studio){
    Model m;
    if(studio){if(!m.load())return;}else m.fixture();
    const auto& point=m.v;
    auto pos=[&](int i){return point.at(i);};
    Throat throat;
    CHECK(throat.fit(int(m.faces.size()),pos,[&](int i){return m.faces.at(i);}));
    auto tex=m.uv;
#ifndef NOON_B01A_REFERENCE
    const Court::RoyalAtlas chart(tex[234],tex[454],tex[152],point[152]);
    for(int i=0;i<int(tex.size());++i){
        tex[i]=chart.head(i,pos(i),tex[i]);
        if(i<507||pos(i).z>.03f)CHECK(pixels(tex[i]-m.uv[i])==0);
    }
#endif
    float minX=512,maxX=0,minY=512,maxY=0,maxGap=0,minDepth=512,maxStep=0;
    std::array<V,Throat::Count> uv{};
    for(int i=0;i<Throat::Sides;++i){
        const auto top=throat.ring[i].sample([&](int k){return tex.at(k);});
        const auto axis=dir(Tau*i/Throat::Sides);
        for(int j=0;j<=Throat::Rows;++j){
            const float t=float(j)/Throat::Rows;
#ifdef NOON_B01A_REFERENCE
            const auto p=tex[123]+V{.007f*axis.y,.01f*(t-.5f),0};
#else
            const auto p=chart.neck(top,axis,t);
#endif
            uv[Throat::offset(i,j)]=p;
            CHECK(std::isfinite(p.x)&&std::isfinite(p.y));
            minX=std::min(minX,dx(p));maxX=std::max(maxX,dx(p));
            minY=std::min(minY,dy(p));maxY=std::max(maxY,dy(p));
            if(!j)maxGap=std::max(maxGap,pixels(top-p));
            if(j==Throat::Rows)minDepth=std::min(minDepth,dy(p)-dy(top));
        }
    }
    for(int i=0;i<Throat::Sides;++i)for(int j=0;j<=Throat::Rows;++j){
        const auto p=uv[Throat::offset(i,j)];
        maxStep=std::max(maxStep,pixels(p-uv[Throat::offset(i+1,j)]));
        if(j){const auto q=uv[Throat::offset(i,j-1)];CHECK(dy(p)>dy(q));}
    }
    std::printf("%s UV joint %.4f px, range %.1f..%.1f x %.1f..%.1f, depth %.1f, max step %.2f\n",
        studio?"king":"fixture",maxGap,minX,maxX,minY,maxY,minDepth,maxStep);
    CHECK(maxGap<.01f);
    CHECK(minX>129&&maxX<397&&minY>396&&maxY<507);
    CHECK(maxX-minX>190&&minDepth>30&&maxStep<17);
    std::vector<V> normals(point.size());
    for(size_t i=0;i<m.faces.size();i+=3){
        const int a=m.faces[i],b=m.faces[i+1],c=m.faces[i+2];
        auto n=cross(pos(b)-pos(a),pos(c)-pos(a));
        if(n.len()<1.e-10f)continue;
        if(dot(n,(pos(a)+pos(b)+pos(c))*(1.f/3)-Up*.04f)<0)n=n*(-1.f);
        n=n*(1/n.len());
        for(int k:{a,b,c})normals[k]=normals[k]+n;
    }
    for(auto& n:normals)n=n.unit();
    const CourtAct::Portrait jaw=studio?CourtAct::Portrait{(pos(13).z+pos(14).z)*.5f,pos(152).z}
                                        :CourtAct::Portrait{-.026f,-.082f};
    float maxAngle=0,oldAngle=0,maxTurn=0;
    auto angle=[](V a,V b){return std::acos(cap(dot(a,b),-1,1))*360/Tau;};
    for(int f=0;f<=120;++f){
        const float phase=Tau*f/120;
        FacePose pose;pose.jawOpen=.5f-.5f*std::cos(phase*5);
        auto moved=[&](int k){auto p=pos(k);return p+CourtAct::Portrait::offset(jaw.weight(p),pose);};
        auto normal=[&](int k){
            const auto n=normals[k];return (n+jaw.normalDelta(pos(k),n)*pose.jawOpen).unit();
        };
        const float tilt=.30f*std::sin(phase),turn=.31f*std::cos(phase);
        std::array<V,Throat::Count> v{};
        for(int i=0;i<Throat::Sides;++i){
            const auto a=Tau*i/Throat::Sides;
            const auto p=throat.ring[i].sample(moved);
            const auto rim=Court::neckOpening(a,{0,0,-.136f},{})+dir(a)*.0025f-Up*.002f;
            const float x=dot(rim,dir(turn));
            const V base={x*std::cos(tilt)-rim.z*std::sin(tilt),dot(rim,dir(turn).right()),
                          x*std::sin(tilt)+rim.z*std::cos(tilt)};
            for(int j=0;j<=Throat::Rows;++j)
                v[Throat::offset(i,j)]=Throat::section(p,base,dir(a),a,float(j)/Throat::Rows);
            CHECK(std::fabs(v[i].z-p.z-.0035f)<1.e-6f);
            CHECK(pixels(uv[i]-throat.ring[i].sample([&](int k){return tex.at(k);}))<.01f);
        }
        for(int i=0;i<Throat::Sides;++i){
            const auto target=throat.ring[i].sample(normal).unit();
            V last=target;
            auto get=[&](int k,int j){return v[Throat::offset(k,j)];};
            for(int j=0;j<=Throat::Rows;++j){
                const auto side=get(i+1,j)-get(i-1,j);
                const auto up=get(i,std::max(j-1,0))-get(i,std::min(Throat::Rows,j+1));
                const V geometric=cross(side*100,up*100).unit();
#ifdef NOON_B01A_REFERENCE
                const float weight=0;
                const auto smooth=geometric;
#else
                const float weight=Court::RoyalAtlas::jawWeight(j);
                const auto smooth=Court::RoyalAtlas::shade(target,dir(Tau*i/Throat::Sides),geometric,weight).unit();
#endif
                CHECK(std::fabs(smooth.len()-1)<.001f);
                maxTurn=std::max(maxTurn,angle(smooth,last));last=smooth;
                if(j>=7)CHECK(weight==0);
                if(j==1){
                    oldAngle=std::max(oldAngle,angle(geometric,target));
                    maxAngle=std::max(maxAngle,angle(smooth,target));
                }
            }
        }
    }
    std::printf("121 poses, worst jaw normal difference at first row %.2f -> %.2f degrees\n",oldAngle,maxAngle);
    std::printf("worst vertical step %.2f degrees\n",maxTurn);
    CHECK(maxAngle<8.f&&oldAngle>30&&maxTurn<45.f);
}
}
int main(){run(true);run(false);}
