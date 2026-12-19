#include "../Source/BBAEBIUS/ImpactFlow.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>

using namespace Sand;

namespace {
using Flow=ImpactFlow;
constexpr int Budget=27;
constexpr float Gap=.001f;
V unused(const Fighter&,int,bool){assert(false);return {};}

// Isolate one landing, with no attached filament or flight geometry.
Flow::Spot land(V at,V speed,float wet,int hz=60){
    Game g;Flow flow;
    const float z=at.z;
    g.climate.water=wet;g.climate.rain=0;
    flow.step(g,0,z,unused);
    assert(flow.drop(0,at+Up*.52f,speed,z,.01f,.015f));
    auto& arc=flow.arcs[0];
    arc.origin=arc.origin-V{speed.x,speed.y,0}*arc.land;
    const unsigned seed=flow.local.seed;
    for(int i=1;i<=hz;++i){
        g.roundTime=float(i)/hz;
        flow.step(g,1.f/hz,z,unused);
    }
    assert(flow.landed==1 && !arc.width && seed==flow.local.seed);
    assert((flow.marks[0].point-at-Up*.004f).len()<.00001f);
    return flow.marks[0];
}

struct Shape {
    float area=0,forward=0,back=0,left=0,right=0,high=0,turn=0,roundness=0;
    int points=0;
};

float gapAbove(const Flow::Spot& s,V p,float floor){
    return p.z-floor-s.bed.z-s.bed.x*(p.x-s.point.x)-s.bed.y*(p.y-s.point.y);
}

// Measure the plan outline and test the actual triangle list from a
// grazing view five degrees above the local tangent plane.
Shape measure(const Flow::Spot& spot,float z){
    Flow flow;
    flow.marks[0]=spot;
    Mesh m,again;
    flow.draw(m);flow.draw(again);
    assert(m.size==again.size && m.size>0 && m.size<=Budget && m.size%3==0);
    Shape s;
    V rim[Budget]{};
    const V along=spot.along,across=along.right();
    const V normal=V{-spot.bed.x,-spot.bed.y,1}.unit();
    const V tangent=(along-normal*dot(along,normal)).unit();
    const V eye=tangent*.9961947f+normal*.08715574f;
    float projected=0;
    for(int i=0;i<m.size;++i){
        const auto& v=m.data[i];
        const auto& b=again.data[i];
        assert((v.p-b.p).len()==0 && (v.n-b.n).len()==0 && v.color==b.color);
        assert(Flow::finitePoint(v.p) && (v.n-normal).len()<.00001f);
        const float gap=gapAbove(spot,v.p,z);
        assert(gap>0 && gap<=Gap);
        s.high=fmaxf(s.high,gap);
        V p=v.p-spot.point;p.z=0;
        const float x=dot(p,along),y=dot(p,across);
        s.forward=fmaxf(s.forward,x);s.back=fmaxf(s.back,-x);
        s.left=fmaxf(s.left,y);s.right=fmaxf(s.right,-y);
        bool seen=p.len()<.00001f;
        for(int j=0;j<s.points;++j)seen|=(p-rim[j]).len()<.000001f;
        if(!seen)rim[s.points++]=p;
        if(i%3)continue;
        const V face=cross(m.data[i+1].p-v.p,m.data[i+2].p-v.p);
        assert(face.z>0 && dot(face,eye)>0);
        s.area+=.5f*face.z;
        projected+=.5f*dot(face,eye);
    }
    assert(fabsf(projected/s.area-.08715574f/normal.z)<.00001f);
    assert(s.points>9);
    std::sort(rim,rim+s.points,[](V a,V b){return atan2f(a.y,a.x)<atan2f(b.y,b.x);});
    float perimeter=0,area=0;
    for(int i=0;i<s.points;++i){
        const V a=rim[i],b=rim[(i+1)%s.points],c=rim[(i+2)%s.points];
        const V u=b-a,v=c-b;
        perimeter+=u.len();
        area+=.5f*cross(a,b).z;
        s.turn=fmaxf(s.turn,fabsf(atan2f(cross(u,v).z,dot(u,v)))*360/Tau);
    }
    assert(fabsf(area-s.area)<s.area*.0001f);
    s.roundness=2*Tau*s.area/(perimeter*perimeter);
    return s;
}

void outline(int hz,float z,float wet){
    float largest=0,smallest=10,maxBend=0,quality=0,gap=0;
    int plus=0,minus=0;
    // Same drop, travel direction and moisture, only the landing point changes.
    for(int i=0;i<32;++i){
        const V p={.24f,(i-16)*.125f,z};
        const auto pool=land(p,{0,0,-1},wet,hz);
        const auto smear=land(p,{5,0,-1},wet,hz);
        const auto a=measure(pool,z),b=measure(smear,z);
        assert(a.roundness>.90f && a.forward+a.back<1.26f*(a.left+a.right));
        assert(b.forward>b.back*1.10f && b.forward+b.back>1.24f*(b.left+b.right));
        assert(b.area>3.1f*sq(smear.width) && b.area<5.6f*sq(smear.width));
        const float aspect=(b.forward+b.back)/(b.left+b.right);
        largest=fmaxf(largest,aspect);smallest=fminf(smallest,aspect);
        maxBend=fmaxf(maxBend,a.turn);quality+=a.roundness;
        gap=fmaxf(gap,fmaxf(a.high,b.high));
        plus+=b.left>b.right;minus+=b.left<b.right;
    }
    assert(plus>=5 && minus>=5 && largest-smallest>.08f && maxBend<65);
    std::printf("%3d Hz z=%.1f wet=%.0f: pool round %.4f turn %.2f deg, oblique aspect %.3f..%.3f, gap %.3f mm\n",
        hz,z,wet,quality/32,maxBend,smallest,largest,1000*gap);
}

// Probe both sides of the bridge and the gaps between the 52 boards. Even
// when the impact lies at a seam, the mesh must not bridge the empty space.
void deckEdges(){
    constexpr float X=DeckX+.38f,Y=DeckY+.38f,half=X/52;
    Flow flow;Mesh m;
    for(float sign:{-1.f,1.f})for(float wet:{0.f,1.f}){
        for(float x:{.00001f,2*half-.004f,X-.007f,X+.01f})
        for(float y:{-Y-.01f,-Y+.000001f,Y-.002f,0.f}){
            auto& spot=flow.marks[0];
            spot=land({sign*x,y,DeckZ},{sign*4,3,-1},wet);
            m.size=0;flow.draw(m);
            if(x>X || fabsf(y)>Y){assert(!m.size);continue;}
            assert(m.size>0 && m.size<=Budget);
            const float board=sign*(2*floorf(x/(2*half))+1)*half;
            for(int i=0;i<m.size;++i){
                const V p=m.data[i].p;
                assert(fabsf(p.x-board)<=half-.0034f+.000003f);
                assert(fabsf(p.y)<=Y+.000001f && p.z>DeckZ && p.z<DeckZ+Gap);
                if(i%3==0)assert(cross(m.data[i+1].p-p,m.data[i+2].p-p).z>0);
            }
        }
    }
}

void directionAndAge(){
    Flow flow;Mesh fresh,old;
    for(int i=0;i<24;++i){
        const V direction=dir(i*Tau/24);
        auto& s=flow.marks[0];
        s=land({.25f,0,0},direction*5-Up,.5f);
        assert(dot(s.along,direction)>.9999f);
        const auto shape=measure(s,0);
        assert(shape.forward>shape.back*1.1f);
        fresh.size=old.size=0;
        flow.draw(fresh);
        s.age=3;flow.draw(old);
        assert(old.size==fresh.size);
        for(int j=0;j<fresh.size;++j){
            assert((old.data[j].p-fresh.data[j].p).len()==0);
            assert((old.data[j].color>>16)<(fresh.data[j].color>>16));
        }
    }
    // At the far edge of the sand, a nearly expired 0.10 mm outline can
    // lose a triangle to coordinate rounding. Stop drawing before that.
    auto& last=flow.marks[0];
    last=land({176.83316f,-173.10017f,0},{0,0,-1},0);
    last.age=11-.0025f;
    old.size=0;flow.draw(old);
    assert(last.width>0 && !old.size);
}

// Rebuild the two 2 cm triangles of SandBed's innermost grid. Interpolate
// their material heights independently of the fitted stain plane.
float gridHeight(V p,float wet){
    assert(fabsf(p.x)<1.36f && fabsf(p.y)<1.36f);
    const float x=p.x*50,y=p.y*50,i=floorf(x),j=floorf(y);
    const float u=x-i,v=y-j;
    auto z=[&](float a,float b){return Flow::sandHeight((i+a)/50,(j+b)/50,wet);};
    return (1-fmaxf(u,v))*z(0,0)+fminf(u,v)*z(1,1)
        +fabsf(u-v)*(u>v?z(1,0):z(0,1));
}

void sandRelief(){
    // At the origin every M_Harena noise term and the ripple are zero.
    assert(fabsf(Flow::sandHeight(0,0,0)+.006674f)<.000001f);
    assert(fabsf(Flow::sandHeight(0,0,1)+.004512f)<.000001f);
    float low=0,high=0;
    for(int i=0;i<32;++i){
        const V p={.24f,(i-16)*.125f,0};
        const auto s=land(p,{0,0,-1},0);
        low=fminf(low,s.bed.z);high=fmaxf(high,s.bed.z);
        assert(fabsf(s.bed.z-Flow::sandHeight(p.x,p.y,0))<.002f);
        assert(land(p+Up*DeckZ,{0,0,-1},0).bed.len()==0);
    }
    assert(low<-.001f && high>.001f);
    const auto other=land({.24f,.125f,1.25f},{0,0,-1},1);
    assert(other.bed.len()==0);
    measure(other,1.25f);

    Flow flow;Mesh mesh;
    int count=0,hidden=0;
    low=high=0;
    for(int i=-10;i<=10;++i)for(float wet:{0.f,1.f})for(float vx:{0.f,5.f}){
        flow.marks[0]=land({.24f,.125f*i,0},{vx,0,-1},wet);
        mesh.size=0;flow.draw(mesh);
        const int previousVisible=count-hidden;
        for(int j=0;j<mesh.size;++j){
            const V p=mesh.data[j].p;
            bool duplicate=false;
            for(int k=0;k<j;++k)duplicate|=(p-mesh.data[k].p).len()==0;
            if(duplicate)continue;
            const float gap=p.z-gridHeight(p,wet);
            ++count;
            hidden+=gap<0;
            low=fminf(low,gap);high=fmaxf(high,gap);
        }
        assert(count-hidden>previousVisible);
    }
    assert(count==21*4*11 && hidden*20<count && low>-.001f && high<.003f);
    std::printf("2 cm sand grid: %d/%d rim points below, gap %.3f..%.3f mm\n",hidden,count,low*1000,high*1000);
}

struct Trace { float area=0,end=0,hidden=0; };
Trace landing(int hz,float z,float water,float rain){
    Game g;Flow flow;Mesh m;
    g.climate.water=water;g.climate.rain=rain;
    flow.step(g,0,z,unused);
    assert(flow.drop(0,{.24f,-.1f,z+.44f},{0,.72f,-.9f},z,.012f,.023f,.027f));
    const auto arc=flow.arcs[0];
    const float first=arc.land-arc.age,dt=1.f/hz;
    Trace result;
    float prev=0;
    for(int i=1;i<=13*hz;++i){
        g.roundTime=float(i)/hz;
        flow.step(g,dt,z,unused);
        if(g.roundTime<first-.00001f){assert(!flow.landed);continue;}
        assert(flow.landed==1 && !flow.arcs[0].width);
        const auto& s=flow.marks[0];
        assert(s.wet==water && (s.point-arc.point(arc.land)-Up*.004f).len()<.00001f);
        m.size=0;flow.draw(m);
        assert(m.size<=Budget);
        if(!m.size && !result.hidden)result.hidden=g.roundTime-first;
        if(result.hidden)assert(!m.size);
        if(!s.width){
            assert(!m.size);
            if(!result.end)result.end=g.roundTime-first;
            continue;
        }
        assert(!result.end);
        float area=0;
        for(int k=0;k<m.size;k+=3){
            const auto* t=m.data+k;
            const float a=cross(t[1].p-t[0].p,t[2].p-t[0].p).z;
            const float gap=gapAbove(s,t->p,z);
            assert(a>0 && gap>0 && gap<Gap);
            area+=a*.5f;
        }
        if(i==hz)result.area=measure(s,z).area;
        if(s.age<.10f)assert(area>=prev-.0000001f);
        if(s.age>11-4*water-.57f)assert(area<=prev+.0000001f);
        prev=area;
    }
    assert(result.area>0 && fabsf(result.end-(11-4*water)/(1+.94f*rain))<2*dt);
    assert(result.hidden>0 && result.end-result.hidden<=dt+.00001f);
    return result;
}

void capacity(int hz){
    Game g;Flow flow;Mesh mesh;
    flow.step(g,0,0,unused);
    const float hp=g.a.hp,bleed=g.a.bleed;
    const auto rng=g.rng.seed,effects=g.effects.seed;
    for(int i=0;i<Flow::Capacity;++i)
        assert(flow.drop(0,{i*.1f,0,.15f},{0,0,-1},0,.01f,.02f));
    for(int i=0;i<hz;++i)flow.step(g,1.f/hz,0,unused);
    assert(flow.landed==Flow::Capacity);
    for(int i=0;i<Flow::MaxMarks;++i){
        const int n=Flow::Capacity-1-i;
        assert(fabsf(flow.marks[n%Flow::MaxMarks].point.x-n*.1f)<.00001f);
    }
    mesh.put(Up,Up,Gold);
    flow.draw(mesh);
    assert(mesh.data[0].color==Gold && mesh.size==1+Flow::MaxMarks*Budget);
    for(int i=0;i<Flow::Capacity;++i)assert(flow.drop(0,Up,Up,0,.009f,.02f));
    mesh.size=0;flow.draw(mesh);
    assert(mesh.size==Flow::MaxMarks*Budget+Flow::Capacity*108);
    assert(hp==g.a.hp && bleed==g.a.bleed && rng==g.rng.seed && effects==g.effects.seed);
    g.roundTime=1;flow.step(g,0,0,unused);
    g.roundTime=0;flow.step(g,0,0,unused);
    mesh.size=0;flow.draw(mesh);
    assert(!mesh.size && !flow.landed && !flow.emitted);
    flow.marks[0]=land({.24f,0,0},Up,0);
    g.round();flow.step(g,0,DeckZ,unused);
    mesh.size=0;flow.draw(mesh);
    assert(!mesh.size && !flow.marks[0].width);
}
} // namespace

int main(){
    sandRelief();
    deckEdges();
    directionAndAge();
    for(float z:{0.f,DeckZ}){
        Trace reference{};
        for(int hz:{30,60,120}){
            for(float wet:{0.f,1.f})outline(hz,z,wet);
            const auto dry=landing(hz,z,0,0),soaked=landing(hz,z,1,0),rain=landing(hz,z,1,1);
            if(hz==30)reference=dry;
            assert(fabsf(dry.area/reference.area-1)<.0001f);
            assert(soaked.area>dry.area*1.45f && soaked.end<dry.end && rain.end<soaked.end);
            std::printf("%3d Hz z=%.1f: dry / wet / rain %.3f / %.3f / %.3f s\n",hz,z,dry.end,soaked.end,rain.end);
        }
    }
    for(int hz:{30,60,120})capacity(hz);
}
