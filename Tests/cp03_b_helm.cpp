// Native C++17 regression for the head-socket geometry used by Equip.
// Coordinates in these measurements are millimetres from the head socket.
#define BBAEBIUS_HELM_GEOMETRY_ONLY
#include "../Source/BBAEBIUS/Armory.inl"
#undef BBAEBIUS_HELM_GEOMETRY_ONLY
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace {
using namespace Sand;
int errors=0;
#define CHECK(e) do { if(!(e)){if(errors<16)std::fprintf(stderr,"line %d, %s\n",__LINE__,#e);++errors;} } while(false)
V mm(const Vertex& v){return v.p*1000;}
float first(const Mesh& m,float y,float z,float origin=69.f){
    float nearX=999.f;
    for(int i=0;i<m.size;i+=3){
        const V a=mm(m.data[i]),b=mm(m.data[i+1])-a,c=mm(m.data[i+2])-a;
        const float den=b.y*c.z-b.z*c.y;
        if(fabsf(den)<.00001f)continue;
        const float u=((y-a.y)*c.z-(z-a.z)*c.y)/den;
        const float v=(b.y*(z-a.z)-b.z*(y-a.y))/den;
        if(u<-.00001f||v<-.00001f||u+v>1.00001f)continue;
        const float x=a.x+b.x*u+c.x*v;
        if(x>=origin)nearX=fminf(nearX,x);
    }
    return nearX;
}
struct Bounds {float high=0,half=0,front=0;};
Bounds inspect(School kit,int style,int gear=0,bool ally=false){
    Mesh m;
    int plume=-1;
    const int plate=ArenaHelm::make(m,kit,style,gear,ally,&plume);
    CHECK((plume>=plate)==(kit==School::Murmillo));
    CHECK(plate>0&&plate<=m.size&&plate%3==0);
    CHECK(m.size>0&&m.size%3==0&&m.size<=3*18000);
    const bool closed=kit==School::Murmillo||kit==School::Secutor;
    int sight=0,bad=0,flipped=0;
    for(float side:{-1.f,1.f})for(int y=26;y<=44;y+=2)for(int z=46;z<=58;z+=3)
        if(first(m,side*y,float(z))<999)++sight;
    CHECK(sight==0);
    // Include a low outer sight line and a higher oblique viewing ray.
    // These exercise the rim of the recessed eye, not just its centre.
    for(float s:{-1.f,1.f}){
        CHECK(first(m,s*48.5f,47)==999);
        CHECK(first(m,s*36,68)==999);
    }
    const float nose=first(m,0,10);
    if(closed){
        CHECK(nose>138&&nose<166);
        CHECK(first(m,0,52)<166);
        CHECK(first(m,76,51)<169);
        int clear=0,solid=0;
        for(int z=-44;z<0;z+=4)for(int y=-54;y<=54;y+=3){
            if(first(m,float(y),float(z))<999)++solid;
            else ++clear;
        }
        CHECK(clear>=8&&solid>100);
    }else CHECK(nose==999&&first(m,0,52)==999);
    Bounds out;
    for(int i=0;i<m.size;i+=3){
        const auto* f=m.data+i;
        const V a=mm(f[0]),b=mm(f[1]),c=mm(f[2]),n=cross(b-a,c-a);
        if(!(n.len()>.0001f)||!(dot(n,f[0].n+f[1].n+f[2].n)>0))++flipped;
        for(int j=0;j<3;++j){
            const V p=mm(f[j]);
            if(i<plate){
                const auto a=ArenaHelm::map(f[j]),b=ArenaHelm::map(f[(j+1)%3]);
                CHECK(a.u>0&&a.u<1&&a.v>0&&a.v<1);
                CHECK(fabsf(a.tangent.len()-1)<.002f&&fabsf(dot(f[j].n,a.tangent))<.003f);
                const float d=(p-mm(f[(j+1)%3])).len();
                CHECK(sqrtf(sq(b.u-a.u)+sq(b.v-a.v))<.006f*d+.0001f);
            }
            if(!(fabsf(f[j].n.len()-1)<.003f&&fabsf(p.x)<230&&fabsf(p.y)<200&&p.z> -92&&p.z<375))++bad;
            out.high=fmaxf(out.high,p.z);out.half=fmaxf(out.half,fabsf(p.y));out.front=fmaxf(out.front,p.x);
        }
    }
    std::printf("kit=%d gear=%d tris=%d high=%.1f half=%.1f blocked=%d nose=%.1f normals=%d winding=%d\n",
        int(kit),gear,m.size/3,out.high,out.half,sight,nose,bad,flipped);
    CHECK(bad==0&&flipped==0);
    return out;
}
void contact(int gear){
    Mesh m;
    int start=-1;
    ArenaHelm::make(m,School::Murmillo,0,gear,false,&start);
    CHECK(start>0&&start<m.size&&start%3==0);
    if(start<=0||start>=m.size)return;
    // Sweep the inverted crest past the sand and back out. The former
    // rigid tips extended more than 5 cm below the contact plane.
    float lowest=0;
    int compressed=0;
    for(int tilt=-8;tilt<=8;++tilt){
        const V up=V{tilt*.061f,-.128f,-1}.unit();
        for(int i=start;i<m.size;++i){
            const auto& p=m.data[i];
            const V t=cross(fabsf(p.n.z)>.91f?V{1,0,0}:Up,p.n).unit();
            const ArenaHelm::Tip rest={p.p,p.n,t};
            for(float plane:{-.43f,-.31f,-.266f,-.22f}){
                const auto bent=ArenaHelm::fold(rest,up,plane);
                CHECK(dot(bent.p,up)>=plane+.00048f);
                CHECK(fabsf(dot(bent.n,bent.t))<.001f);
                CHECK(fabsf(bent.n.len()-1)<.001f&&fabsf(bent.t.len()-1)<.001f);
                const float gap=dot(rest.p,up)-plane;
                if(gap>=.0121f)CHECK((bent.p-rest.p).len()==0);
                if(gap<0)++compressed;
                if(plane==-.266f)lowest=fminf(lowest,gap);
            }
        }
    }
    CHECK(compressed>0&&lowest<-.05f);
}
}
int main(){
    using namespace Sand;
    const auto broad=inspect(School::Murmillo,0);
    const auto bird=inspect(School::Thraex,1);
    const auto spear=inspect(School::Hoplomachus,2);
    const auto wrap=inspect(School::Retiarius,3);
    const auto smooth=inspect(School::Secutor,4);
    const auto boss=inspect(School::Murmillo,0,32);
    inspect(School::Open,2);inspect(School::Slinger,4);
    CHECK(broad.half>smooth.half+25&&broad.high>smooth.high+40);
    CHECK(boss.high>broad.high+12&&bird.front>wrap.front+12);
    CHECK(wrap.high+40<spear.high&&wrap.half<broad.half-25);
    const auto friendKit=inspect(School::Murmillo,5,0,true);
    CHECK(friendKit.high==broad.high&&friendKit.half==broad.half);
    // Campaign helmets and replacement damage sections are built from
    // the same shell but fit the skinned hero at a lower socket.
    for(auto kit:{School::Open,School::Murmillo,School::Thraex,School::Hoplomachus}){
        for(int stage=0;stage<=3;++stage){
            Mesh portrait,hero;
            int gear=CampaignKit{1,3,2}.outfit(0);
            ArenaHelm::make(portrait,kit,0,gear,false,nullptr,stage);
            ArenaHelm::make(hero,kit,-1,gear,false,nullptr,stage);
            CHECK(hero.size==portrait.size&&hero.size>0);
            float crown=0,top=0;
            for(int i=0;i<hero.size&&i<portrait.size;++i){
                crown=fmaxf(crown,hero.data[i].p.z);
                top=fmaxf(top,portrait.data[i].p.z);
                CHECK(std::isfinite(hero.data[i].n.len()));
            }
            CHECK(fabsf(crown-top-.067f)<.00001f);
        }
    }
    contact(0);contact(32);
    return errors?EXIT_FAILURE:EXIT_SUCCESS;
}
