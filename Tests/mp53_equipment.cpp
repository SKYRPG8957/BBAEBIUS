#define BBAEBIUS_HELM_GEOMETRY_ONLY
#include "../Source/BBAEBIUS/Armory.inl"
#undef BBAEBIUS_HELM_GEOMETRY_ONLY
#define BBAEBIUS_NECK_GEOMETRY_ONLY
#include "../Source/BBAEBIUS/Performer.inl"
#undef BBAEBIUS_NECK_GEOMETRY_ONLY
#include "../Source/BBAEBIUS/ShieldFracture.h"
#include "../Source/BBAEBIUS/WeaponFracture.h"
#include <cassert>
#include <array>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <map>

namespace {
using namespace Sand;
using Kit=ArenaKit;
using Wear=ArenaWear;
School school(int weapon){return weapon==2?School::Hoplomachus:School::Open;}

struct Shape {int triangles=0;float high=-10,low=10,radius=0;double area=0;};
Shape examine(const Mesh& m,bool strict=true){
    assert(m.size>0&&!(m.size%3));
    Shape s;
    for(int i=0;i<m.size;i+=3){
        const auto* v=m.data+i;
        const V n=cross(v[1].p-v[0].p,v[2].p-v[0].p);
        assert(n.len()>1.e-12f);
        for(int j=0;j<3;++j){
            const auto& p=v[j].p;
            assert(std::isfinite(dot(p,p))&&p.len()<2.f);
            assert(v[j].n.len()>.999f&&v[j].n.len()<1.001f);
            if(strict)assert(dot(n,v[j].n)>0);
            s.low=fminf(s.low,p.z);s.high=fmaxf(s.high,p.z);
            s.radius=fmaxf(s.radius,sqrtf(sq(p.x)+sq(p.y)));
        }
        ++s.triangles;
        s.area+=.5*n.len();
    }
    return s;
}
bool identical(const Mesh& a,const Mesh& b){
    return a.size==b.size&&!std::memcmp(a.data,b.data,sizeof(Vertex)*a.size);
}
void weapons(){
    assert(Kit::pack(-1,0)==0&&Kit::pack(Kit::Count,1)==0&&Kit::pack(3,3)==0&&Kit::pack(0,0,2)==0);
    for(int i=0;i<64;++i)assert(!Kit::active(i));
    for(int w=0;w<3;++w){
        const School k=school(w);
        Mesh old;
        if(w==2)polearm(old,false);else blade(old,w==1);
        std::printf("weapon %d, MP52 %d triangles",w,old.size/3);
        for(int style=0;style<Kit::Count;++style){
            Mesh issue[2];
            for(int variant=0;variant<2;++variant){
                Mesh& m=issue[variant];
                const int gear=Kit::pack(style,w,variant);
                assert(Kit::active(gear)&&Kit::type(gear)==style&&Kit::variant(gear)==variant);
                for(int portrait:{-1,0,1,4,5})assert(BladeMount::mace(gear,portrait)==(w==1));
                primaryGear(m,k,w==1,gear);
                const auto s=examine(m);
                assert(s.low<-.1f&&s.triangles<3200);
                assert(s.radius<.145f);
                const auto profile=WeaponRemnant::profile(k,w==1);
                assert(fabsf(s.high-profile.original)<.00001f);
                FallingBlade::Frame frame{};
                FallingBlade::weapon(frame,k,w==1);
                assert(fabsf(s.high-frame.blade.b.z)<.011f);
                int grip=0;
                for(int i=0;i<m.size;++i)if(fabsf(m.data[i].p.z)<.058f){
                    assert(m.data[i].p.len()<.07f);
                    ++grip;
                }
                assert(grip>20);
                if(!style){
                    WeaponFracture::Pieces split;
                    assert(WeaponFracture::split(m,k,w==1,split));
                    assert(split.held.center.z<profile.length&&split.free.center.z>profile.length);
                    assert(split.held.groups>0&&split.free.groups>0);
                    assert(fabsf(split.held.mass+split.free.mass-profile.mass)<1.e-5f);
                    std::printf(" / variant %d %d triangles %.3fm",variant,s.triangles,s.high);
                }
            }
            const auto a=examine(issue[0]),b=examine(issue[1]);
            assert(fabs(a.area-b.area)>.001);
        }
        std::puts("");
    }
}
void shields(){
    Mesh original;
    secondaryGear(original,School::Open,0);
    std::printf("shield MP52 %d triangles\n",original.size/3);
    for(int pole:{0,1}){
        const auto k=pole?School::Hoplomachus:School::Open;
        double area[Kit::Count]{};
        const float target=pole?.252f:.35f;
        for(int type=0;type<Kit::Count;++type){
            Mesh m;
            ArenaForge::board(m,k,Kit::pack(type,pole?2:0),false);
            const auto shape=examine(m);
            assert(shape.triangles<original.size/3);
            assert(shape.radius<=target+.0001f&&shape.radius>=target-.001f);
            assert(shape.high>=.192f&&shape.high<.2f&&shape.low<0);
            for(int j=0;j<type;++j)assert(fabs(area[j]-shape.area)>.00001);
            area[type]=shape.area;
            ShieldFracture marks;
            GearStress::Result visual;
            marks.equip(3,6,k);
            const int sector=type%6;
            assert(!marks.stance(2,6,1,sector,.52f,false,visual));
            assert(!marks.stance(3,5,1,sector,.52f,false,visual));
            assert(!marks.stance(3,6,1,6,.52f,false,visual));
            assert(marks.stance(3,6,1,sector,.52f,false,visual));
            assert(!marks.stance(3,6,1,sector,.53f,false,visual));
            assert(!visual.local.valid()&&!visual.accepted&&!visual.energy);
            Mesh cracked;
            assert(marks.rebuild(m,cracked,0)&&!identical(m,cracked));
            assert(marks.stance(3,6,2,sector,1,true,visual)&&visual.shieldBroke);
            ShieldFracture::Pieces pieces;
            assert(marks.split(m,pieces,0)&&pieces.count==2);
            assert(!marks.stance(3,6,3,sector,1,true,visual));
            assert(fabsf(pieces.piece[0].share+pieces.piece[1].share-1)<.0001f);
            std::printf("shield %d size %.3fm %d triangles, fragments %d\n",type,shape.radius,
                        shape.triangles,pieces.count);
        }
    }
}
void upgraded(){
    for(auto k:{School::Open,School::Secutor,School::Murmillo}){
        Mesh m;
        primaryGear(m,k,false,1);
        const int before=m.size;
        BladeMount::inlay(m,k,1,-1);
        assert(m.size>before);
        examine(m);
        int seated=0,bead=0;
        for(int i=before;i<m.size;++i){
            // Project back to the actual forged face in the YZ plane.
            const V p=m.data[i].p;
            float surface=0;
            for(int j=0;j<before;j+=3){
                const V a=m.data[j].p,b=m.data[j+1].p-a,c=m.data[j+2].p-a;
                const float det=b.y*c.z-c.y*b.z;
                if(fabsf(det)<1.e-9f)continue;
                const V t=p-a;
                const float u=(t.y*c.z-t.z*c.y)/det,v=(b.y*t.z-b.z*t.y)/det;
                if(u<-.0001f||v<-.0001f||u+v>1.0001f)continue;
                surface=fmaxf(surface,fabsf((a+b*u+c*v).x));
            }
            const float lift=fabsf(p.x)-surface;
            if(fabsf(p.y)<1.e-7f){assert(lift>.0008f&&lift<.0009f);++bead;}
            else {assert(lift<0&&lift>-.0004f);++seated;}
        }
        assert(seated&&bead);
        WeaponFracture::Pieces pieces;
        assert(WeaponFracture::split(m,k,false,pieces));
    }
}
void build(Mesh& dst,int part,int gear,int stage){
    dst.size=0;
    if(part==Wear::Crown){
        int fringe=-1;
        const int shell=ArenaHelm::make(dst,School::Open,-1,gear,false,&fringe,stage);
        assert(shell>0&&shell<=dst.size);
        assert(fringe==-1||(fringe>=shell&&fringe<dst.size));
        if(stage==3)assert(fringe==-1);
    }else if(part==Wear::Breast)Wear::chest(dst,-1,gear,true,stage);
    else if(part==Wear::LeftArm)Wear::offHand(dst,gear,true,stage);
    else if(part==Wear::RightArm){
        Mesh upper;
        assert(Wear::swordArm(upper,dst,gear,stage));
    }else Wear::greave(dst,-1,gear,true,part==Wear::RightLeg,stage);
}
float distance(const Mesh& m,V eye,V direction){
    float hit=1.f;
    for(int i=0;i<m.size;i+=3){
        const V a=m.data[i].p,e=m.data[i+1].p-a,f=m.data[i+2].p-a;
        const V h=cross(direction,f),q=eye-a,k=cross(q,e);
        const float det=dot(e,h);
        if(fabsf(det)<1.e-11f)continue;
        const float u=dot(q,h)/det,v=dot(direction,k)/det,t=dot(f,k)/det;
        if(u>=-.0001f&&v>=-.0001f&&u+v<=1.0001f&&t>0)hit=fminf(hit,t);
    }
    return hit;
}
void localFit(){
    // The two heads do not share a socket origin. Project through both eye
    // boxes, not just the one centre line that can miss a misplaced rim.
    const V fwd{1,0,0};
    int clear=0;
    for(int type=0;type<Kit::Minwoo;++type)for(int stage=0;stage<4;++stage){
        Mesh hero,rival;
        const int gear=Kit::pack(type,0);
        ArenaHelm::make(hero,School::Open,-1,gear,false,nullptr,stage);
        ArenaHelm::make(rival,School::Open,type,gear,false,nullptr,stage);
        const bool mask=(type==0||type==3)&&stage<3;
        for(float side:{-1.f,1.f})for(float y:{.030f,.038f,.046f})for(float z:{.117f,.123f,.129f}){
            assert(distance(hero,{.065f,side*y,z},fwd)==1.f);
            assert(distance(rival,{.065f,side*y,z-.067f},fwd)==1.f);
            clear+=2;
        }
        const float nose=distance(hero,{0,0,.0725f},fwd);
        if(mask)assert(nose>.15f&&nose<.19f);
        else assert(nose==1.f);
        const auto roof=distance(hero,{.005f,0,0},Up);
        assert(roof>.25f&&roof<.28f);
        assert(distance(hero,{0,0,.156f},fwd*(-1))>.13f);
    }
    std::printf("hero and rival sight lines %d clear, fitted nasal and cranial clearance checked\n",clear);
}
void wear(){
    const int levels[]={0,47,48,143,144,254,255};
    for(int i=0;i<Wear::Count;++i)for(int j=0;j<7;++j){
        Fighter f;
        f.armorDamage[i]=static_cast<unsigned char>(levels[j]);
        for(int k=0;k<Wear::Count;++k)assert(Wear::level(f,k)==(i==k?j/2:0));
    }
    double areas[2][Kit::Count]{};
    for(int type=0;type<Kit::Count;++type){
        const int gear=Kit::pack(type,0);
        std::printf("kit %d (intact -> broken) ",type);
        for(int part=0;part<Wear::Count;++part){
            if(type==Kit::Minwoo&&part==Wear::Crown)continue; // bare-headed
            Mesh fresh,one,two,broken,reset;
            build(fresh,part,gear,0);
            build(one,part,gear,1);
            build(two,part,gear,2);
            build(broken,part,gear,3);
            build(reset,part,gear,0);
            assert(identical(fresh,reset));
            assert(!identical(fresh,one)&&!identical(one,two)&&!identical(two,broken));
            const Shape a=examine(fresh,false),b=examine(broken,false);
            const Shape first=examine(one,false),second=examine(two,false);
            assert(first.triangles>a.triangles&&second.triangles>first.triangles);
            if(part<=Wear::Breast&&type!=Kit::Minwoo){
                for(int j=0;j<type;++j)assert(fabs(areas[part][j]-a.area)>.00001);
                areas[part][type]=a.area;
            }
            assert(b.triangles<a.triangles);
            std::printf("%d:%d->%d ",part,a.triangles,b.triangles);
        }
        std::puts("");
    }
}
void lining(){
    using Point=std::array<float,3>;
    using EdgePair=std::pair<Point,Point>;
    auto boundary=[](const Mesh& m,Mesh& outside){
        std::map<EdgePair,int> edges;
        for(int i=0;i<m.size;i+=3){
            auto pt=[&](int j){const V p=m.data[i+j].p;return Point{p.x,p.y,p.z};};
            for(int j=0;j<3;++j){
                const auto& v=m.data[i+j];
                if(v.color!=0x39211c){outside.put(v.p,v.n,v.color);continue;}
                const EdgePair forward{pt(j),pt((j+1)%3)},back{forward.second,forward.first};
                if(!edges.erase(back))assert(edges.emplace(forward,1).second);
            }
        }
        return edges;
    };
    for(int k=0;k<6;++k){
        Mesh full,field,frontA,frontB;
        Cuirass::shell(full,k);
        Cuirass::shell(field,k,true);
        examine(field);
        const auto a=boundary(full,frontA),b=boundary(field,frontB);
        assert(a.size()>200&&a==b&&identical(frontA,frontB));
        assert(full.size-field.size>3*5000);
        if(!k)std::printf("lining saved %d triangles per cuirass, %zu confronting edges identical\n",
                           (full.size-field.size)/3,a.size());
    }
}
int legacy(int slot){
    // MP52 rotation and local hero, even slots allied with seat zero.
    constexpr int portraits[]={2,0,5,3};
    const int style=slot?portraits[slot%4]:-1;
    const bool ally=slot&&slot%2==0,heavy=slot!=0;
    const School k=school(slot%3);
    Mesh m,lower;
    if(slot)ArenaHelm::make(m,k,style,0,ally);
    Harness::cuirass(m,heavy,style);
    Harness::shieldArm(m,heavy);
    assert(Harness::swordArm(m,lower));
    for(bool right:{false,true})Harness::greave(m,right,style,heavy);
    if(k==School::Hoplomachus)polearm(m,false);else blade(m,slot%3==1);
    secondaryGear(m,k,style);
    if(RivalDress::applies(style,0,false,ally))
        for(float sign:{-1.f,1.f})RivalDress::cut(k,0).shoulder(m,sign);
    return (m.size+lower.size)/3;
}
void roster(){
    // Count all issued hard parts, with head, weapons and both shoulders.
    // Boots, skirt, face and skeletal LOD are unchanged and excluded.
    using Clock=std::chrono::steady_clock;
    int before=0;
    for(int slot=0;slot<20;++slot)before+=legacy(slot);
    const auto start=Clock::now();
    int total=0,largest=0;
    for(int slot=0;slot<20;++slot){
        const int gear=Kit::pack(slot%6,slot%3,(slot/3)%2);
        const School k=school(slot%3);
        Mesh m,upper;
        int n=0;
        for(int i=0;i<Wear::Count;++i){
            if(i==Wear::RightArm){
                m.size=0;
                assert(Wear::swordArm(upper,m,gear,0));
                n+=upper.size/3;
            }else build(m,i,gear,0);
            n+=m.size/3;
        }
        m.size=0;
        primaryGear(m,k,slot%3==1,gear);
        ArenaForge::board(m,k,gear,slot&&slot%2==0);
        const auto cut=RivalDress::cut(k,gear);
        for(float sign:{-1.f,1.f})cut.shoulder(m,sign);
        n+=m.size/3;
        total+=n;
        if(n>largest)largest=n;
    }
    std::printf("20 players, hard parts %d -> %d triangles total, max %d, CPU geometry %.1f ms\n",
                before,total,largest,std::chrono::duration<double,std::milli>(Clock::now()-start).count());
    assert(largest<95000&&total<before*1.10);
}
} // namespace
int main(){
    setvbuf(stdout,nullptr,_IONBF,0);
    weapons();upgraded();shields();lining();localFit();wear();roster();
    std::puts("MP53 socket equipment geometry and damage checks passed");
}
