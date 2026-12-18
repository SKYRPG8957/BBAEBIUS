// Standalone C++17. The cut uses the same bind-space geometry as Init.
// No staged portraits or game installation required.
#define BBAEBIUS_NECK_GEOMETRY_ONLY
#include "../Source/BBAEBIUS/Performer.inl"
#undef BBAEBIUS_NECK_GEOMETRY_ONLY
#include "../Source/BBAEBIUS/Harness.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace {
using namespace Sand;
using Dress=RivalDress;
#define CHECK(cond) do { if(!(cond)){std::fprintf(stderr,"%d %s\n",__LINE__,#cond);std::exit(1);} } while(false)

struct Bounds {
    V lo{1,1,1},hi{-1,-1,-1};
    void include(V p){
        lo={fminf(lo.x,p.x),fminf(lo.y,p.y),fminf(lo.z,p.z)};
        hi={fmaxf(hi.x,p.x),fmaxf(hi.y,p.y),fmaxf(hi.z,p.z)};
    }
};
Bounds validate(const Mesh& m){
    CHECK(m.size>0&&m.size%3==0);
    Bounds b;
    for(int i=0;i<m.size;i+=3){
        const auto* p=m.data+i;
        const V face=cross(p[1].p-p[0].p,p[2].p-p[0].p);
        CHECK(face.len()>1.e-9f);
        for(int j=0;j<3;++j){
            const auto& v=p[j];
            CHECK(v.p.len()<.5f);
            CHECK(fabsf(v.n.len()-1)<.0002f);
            CHECK(dot(v.n,face)>0);
            b.include(v.p);
        }
    }
    return b;
}

void selection(){
    for(int gear=0;gear<64;++gear){
        CHECK(!Dress::applies(-1,gear,false,false)); // player
        CHECK(!Dress::applies(5,gear|8,false,false)); // court
        CHECK(!Dress::applies(1,gear,true,false)); // host
        CHECK(!Dress::applies(10,gear,true,false)); // front row
        for(int slot=0;slot<9;slot++){
            int costume=(slot*5+2)%6;
            CHECK(Dress::applies(costume,gear,false,slot>=5)==(slot<5&&!(gear&8)));
        }
        const auto cut=Dress::cut(School::Murmillo,gear);
        CHECK(cut.champion==bool(gear&32));
    }
}

struct Figure {float breadth,waist,drop,leftTop,rightTop;};
Figure figure(School school,int gear){
    const auto cut=Dress::cut(school,gear);
    Mesh dress;
    cut.facing(dress);
    const Bounds lining=validate(dress);
    CHECK(lining.hi.z>.035f&&lining.lo.z<-.04f&&lining.hi.x>.10f);
    const int liningSize=dress.size;
    dress.size=0;cut.mantle(dress);
    const Bounds collar=validate(dress);
    CHECK(collar.lo.y<-.241f&&collar.hi.y>.241f);
    CHECK(cut.yoke(0,0).z+.04f<cut.yoke(Tau*.25f,0).z);
    for(int j=0;j<=20;++j)
        CHECK((cut.yoke(0,j*.05f)-cut.yoke(Tau,j*.05f)).len()<.000002f);
    int budget=liningSize+dress.size;
    dress.size=0;cut.coif(dress);
    const Bounds hood=validate(dress);
    CHECK(hood.lo.z<-.045f&&hood.hi.z>.111f);
    CHECK(hood.lo.y<-.091f&&hood.hi.y>.091f&&hood.hi.x<.065f);
    budget+=dress.size;
    dress.size=0;cut.sash(dress);
    const Bounds wrap=validate(dress);
    CHECK(wrap.lo.z<.060f&&wrap.hi.z>.19f);
    CHECK(wrap.hi.y<.272f&&wrap.hi.x<.230f);
    budget+=dress.size;
    dress.size=0;cut.buckle(dress);
    const Bounds buckle=validate(dress);
    CHECK(buckle.lo.x<.25f&&buckle.hi.x>.26f);
    CHECK(buckle.lo.z<.016f&&buckle.hi.z>.060f);
    budget+=dress.size;
    dress.size=0;cut.shoulder(dress,-1);
    const Bounds l=validate(dress);
    budget+=dress.size;
    dress.size=0;cut.shoulder(dress,1);
    const Bounds r=validate(dress);
    // Do not let the outer cuff cut into the manica while moving. Both
    // pieces are rigidly mounted to upperarm_r so this test holds at any
    // shoulder rotation. Compare in the published upper arm coordinate frame.
    int ring=0;
    for(int i=0;i<dress.size;++i){
        const V p=dress.data[i].p;
        if(dress.data[i].color!=cut.cloth||p.z>.015f||p.z<-.065f)continue;
        const V axis=Harness::UpperArm*(p.z/Harness::UpperArm.z);
        CHECK((p-axis).len()>.126f);
        ++ring;
    }
    CHECK(ring>100);
    budget+=dress.size;
    CHECK(budget<80000);
    const Figure result={.478f+r.hi.y-l.lo.y,.544f*cut.waist,.372f*cut.hem,l.hi.z,r.hi.z};
    std::printf("school=%d champion=%d shoulder=%.1f belt=%.1f drop=%.1f cm triangles=%d\n",
        int(school),cut.champion,result.breadth*100,result.waist*100,result.drop*100,budget/3);
    return result;
}

// Check the armour's outermost ring against the sleeve clearance, using
// the actual sword sleeve asset in the original +X forward reference pose.
void manica(){
    Mesh arm,fore;
    CHECK(Harness::swordArm(arm,fore));
    int count=0;
    for(int i=0;i<arm.size;++i){
        const V p=arm.data[i].p;
        if(p.z>.022f||p.z<-.068f)continue;
        const V axis=Harness::UpperArm*(p.z/Harness::UpperArm.z);
        CHECK((p-axis).len()<.126f);
        ++count;
    }
    CHECK(count>1000);
}
}
int main(){
    selection();manica();
    const auto heavy=figure(School::Murmillo,0);
    const auto light=figure(School::Thraex,0);
    const auto spear=figure(School::Hoplomachus,0);
    const auto net=figure(School::Retiarius,0);
    const auto closed=figure(School::Secutor,0);
    const auto boss=figure(School::Murmillo,Dress::Champion);
    figure(School::Open,0);figure(School::Slinger,0);
    // Distinct in silhouette even with every material reduced to one colour.
    CHECK(boss.breadth>heavy.breadth+.03f&&heavy.breadth>light.breadth+.050f);
    CHECK(net.leftTop>net.rightTop+.05f&&light.rightTop>light.leftTop+.016f);
    CHECK(spear.drop>net.drop+.035f&&heavy.drop>spear.drop+.025f);
    CHECK(closed.waist>heavy.waist+.015f&&heavy.waist>light.waist+.035f);
    CHECK(boss.drop>heavy.drop+.02f);
}
