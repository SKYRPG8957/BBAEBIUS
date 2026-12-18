// Run in the project root. NOON_B01_REFERENCE measures the unbridged
// CP01 portrait/collar separation using the same points as the fit test.
#include "../Source/BBAEBIUS/CourtPerformance.h"
#include "../Source/BBAEBIUS/CourtDress.h"
#if !defined(NOON_B01_REFERENCE)
#define BBAEBIUS_NECK_GEOMETRY_ONLY
#include "../Source/BBAEBIUS/Performer.inl"
#undef BBAEBIUS_NECK_GEOMETRY_ONLY
#endif
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace {
using namespace Sand;
using Profile=Court::Throat;
#define REQUIRE(x) do { if(!(x)){std::fprintf(stderr,"neck check failed at %d: %s\n",__LINE__,#x);std::exit(1);} } while(false)

struct Face {
    std::vector<V> v;
    std::vector<int> idx;
    void read(std::FILE* f){
        int n[2];
        REQUIRE(std::fread(n,4,2,f)==2&&n[0]>478&&n[0]<4096&&n[1]>0&&n[1]<8192);
        v.resize(n[0]);idx.resize(n[1]*3);
        for(auto& p:v){
            float a[5];REQUIRE(std::fread(a,4,5,f)==5);
            p=V{a[0],a[1],a[2]}*.01f;
        }
        REQUIRE(std::fread(idx.data(),4,idx.size(),f)==idx.size());
        for(int i:idx)REQUIRE(i>=0&&i<n[0]);
    }
    // Covers the same bind and ring geometry in checkouts without Studio assets.
    void fixture(){
        constexpr int count=80;
        v.push_back({0,0,-.063f});
        for(int i=0;i<count;++i){
            v.push_back(dir(Tau*i/count)*.105f-Up*.063f);
            idx.insert(idx.end(),{0,1+i,1+(i+1)%count});
        }
    }
};
int separated=0,total=0;
float maxOpen=0,minOpen=1;
void check(const Face& f,int who){
    Profile neck;
    auto vertex=[&](int i){return f.v.at(i);};
    auto index=[&](int i){return f.idx.at(i);};
    REQUIRE(neck.fit(int(f.idx.size()),vertex,index));
    // Bind pose, neck_01 = 141.2 cm, head = 154.8 cm. The last Armory.inl
    // neck strip ends at -7.4 + 5 * 1.9 + 2.6 = 4.7 cm above neck_01.
    for(auto pin:neck.ring){
        const float distance=.136f+pin.sample(vertex).z-.047f;
        maxOpen=std::max(maxOpen,distance);minOpen=std::min(minOpen,distance);
        ++total;
        if(distance>0)++separated;
    }
#if defined(NOON_B01_REFERENCE)
    (void)who;
#else
    using Join=CastNeck;
    const bool actual=f.v.size()>478;
    const CourtAct::Portrait shape=actual?CourtAct::Portrait{
        .5f*(vertex(13).z+vertex(14).z),vertex(152).z}:CourtAct::Portrait{-.035f,-.085f};
    REQUIRE(shape.valid());
    float maxError=0,maxMotion=0,smallest=1;
    int folded=0;
    float margin=1,lidMargin=1;
    int crossings=0;
    for(int frame=0;frame<=120;++frame){
        const float phase=Tau*frame/120;
        FacePose pose;pose.jawOpen=.5f-.5f*std::cos(phase*5);
        auto moved=[&](int i){
            auto p=vertex(i);return p+CourtAct::Portrait::offset(shape.weight(p),pose);
        };
        // Transform the socket and the guard cap into the current head frame.
        const float yaw=std::cos(phase)*Tau/8,pitch=.32f*std::sin(phase*3);
        const float roll=.18f*std::sin(phase*2);
        auto transform=[&](V p){
            p=p-Up*.136f;
            const V a={dot(p,dir(yaw)),dot(p,dir(yaw).right()),p.z};
            const V b={a.x*cosf(pitch)-a.z*sinf(pitch),a.y,a.z*cosf(pitch)+a.x*sinf(pitch)};
            return V{b.x,b.y*cosf(roll)+b.z*sinf(roll),b.z*cosf(roll)-b.y*sinf(roll)};
        };
        const Join::Frame framePose(transform(Up*Join::Seat),yaw);
        const V lid=transform(Up*.047f),up=(transform(Up)-transform({})).unit();
        const V ex=(transform({1,0,0})-transform({})).unit(),ey=cross(up,ex);
        std::array<V,Profile::Count> skin{};
        for(int i=0;i<Profile::Sides;++i){
            const V jaw=neck.ring[i].sample(moved);
            const auto rim=Join::collar(i);
            auto ring=transform(rim);
            auto straight=Join::turn(ring-framePose.centre,framePose.undo);
            for(int j=0;j<=Profile::Rows;++j)
                skin[Profile::offset(i,j)]=Join::surface(i,j,jaw,straight,framePose);
            auto top=skin[Profile::offset(i,0)],end=skin[Profile::offset(i,Profile::Rows)];
            maxError=std::max(maxError,(top-jaw-Up*.0035f).len());
            maxError=std::max(maxError,(end-ring).len());
            maxMotion=std::max(maxMotion,(jaw-neck.ring[i].sample(vertex)).len());
            // The last armour rod is capped at z=.047. The low ring must be
            // inside all its sides and under the lid, even at the seam.
            REQUIRE(rim.z>-.074f&&rim.z<=.044f);
            float nearest=1;
            auto edge=[](int n){
                float a=Tau*n/32;return V{.097f*.85f*cosf(a),.097f*sinf(a),.047f};
            };
            for(int k=0;k<32;++k){
                V start=edge(k),d=edge(k+1)-start;
                float inward=cross(d,rim-start).z/d.len();
                nearest=std::min(nearest,inward);
            }
            REQUIRE(nearest>.009f);
            // Check actual crossings at the top of the guard in all poses.
            // A nod can bury a sector of the jaw under the cap entirely.
            for(int j=0;j<Profile::Rows;++j){
                V a=skin[Profile::offset(i,j)]-lid,b=skin[Profile::offset(i,j+1)]-lid;
                float x=dot(a,up),y=dot(b,up);
                if(x<=0||y>0)continue;
                V p=mix(a,b,x/(x-y));
                ++crossings;
                V inCap={dot(p,ex),dot(p,ey),.047f};
                for(int k=0;k<32;++k){
                    V q=edge(k),d=edge(k+1)-q;
                    lidMargin=std::min(lidMargin,cross(d,inCap-q).z/d.len());
                }
            }
        }
        // A close-up may see the background between two perfectly fitted
        // pins. Test the chord itself against the moving underside.
        if(frame%3==0){
            auto face=f.v;
            for(int k=0;k<int(face.size());++k)face[k]=moved(k);
            for(int i=0;i<Profile::Sides;++i){
                const V p=mix(skin[Profile::offset(i,0)],skin[Profile::offset(i+1,0)],.5f);
                float low=1,high=-1;
                for(size_t k=0;k<f.idx.size();k+=3){
                    V a=face[f.idx[k]],b=face[f.idx[k+1]],c=face[f.idx[k+2]];
                    if(p.x<std::min({a.x,b.x,c.x})||p.x>std::max({a.x,b.x,c.x}))continue;
                    const V n=cross(b-a,c-a);
                    if(std::abs(n.z)<1.e-10f)continue;
                    if(cross(b-a,p-a).z/n.z<-.00001f||cross(c-b,p-b).z/n.z<-.00001f||
                       cross(a-c,p-c).z/n.z<-.00001f)continue;
                    const float height=p.z+dot(n,a-p)/n.z;
                    low=std::min(low,height);high=std::max(high,height);
                }
                margin=std::min(margin,p.z-low);
                REQUIRE(!actual||p.z<high);
            }
        }
        // Both boundaries must stay closed through the wrap, with no bow-ties.
        for(int i=0;i<Profile::Sides;++i)for(int j=0;j<Profile::Rows;++j){
            auto a=skin[Profile::offset(i,j)],b=skin[Profile::offset(i+1,j)];
            auto c=skin[Profile::offset(i,j+1)],d=skin[Profile::offset(i+1,j+1)];
            auto s=cross(b-a,a-c),t=cross(d-c,b-d);
            smallest=std::min({smallest,s.len(),t.len()});
            if(dot(s,t)<=0)++folded;
            REQUIRE(std::isfinite(s.len())&&std::isfinite(t.len()));
        }
    }
    std::printf("portrait=%d contact error=%.5f mm jaw=%.2f mm buried=%.3f mm twice-area min=%.5f mm2 folds=%d\n",
                who,maxError*1000,maxMotion*1000,margin*1000,smallest*1.e6f,folded);
    std::printf("cap crossings=%d minimum inset=%.3f mm\n",crossings,lidMargin*1000);
    REQUIRE(crossings>0&&lidMargin>.001f);
    REQUIRE(margin>.001f&&maxError<.000002f&&maxMotion>.003f&&smallest>1.e-10f&&!folded);
#endif
}
}
int main(){
    auto* file=std::fopen("Content/Field/Heads.bin","rb");
    if(file){
        for(int i=0;i<6;++i){Face f;f.read(file);check(f,i);}
        std::fclose(file);
    }else{
        std::puts("No local Studio faces. Synthetic bind fixture only.");
        Face fixture;fixture.fixture();check(fixture,-1);
    }
    std::printf("Separate portrait and armour rings %d/%d, min %.2f max %.2f mm\n",
        separated,total,minOpen*1000,maxOpen*1000);
#if defined(NOON_B01_REFERENCE)
    REQUIRE(maxOpen<=.001f);
#else
    REQUIRE(separated>0&&maxOpen>.024f);
#endif
}
